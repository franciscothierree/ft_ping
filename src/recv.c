/*
 * recv.c — receive and dispatch one ICMP packet.
 *
 * recv_one() returns:
 *   1  — packet received and dispatched (reply or error)
 *   0  — benign skip (timeout, EINTR, too-short, wrong PID, bad checksum)
 *  -1  — fatal recvfrom error; caller should break the loop
 */

#include "ft_ping.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

/* Wraps inet_ntop so callers don't repeat the AF_INET + buffer-size arguments.
   Takes void* (matching inet_ntop) to stay safe with packed-struct members. */
static void inet_saddr_to_str(const void* addr, char out[INET_ADDRSTRLEN])
{
	/* inet_ntop(af, src, dst, size)
	   AF_INET:          interpret src as a struct in_addr (4-byte IPv4 address).
	   src:              pointer to the binary address to convert.
	   dst:              output buffer for the dotted-decimal string (e.g. "1.2.3.4").
	   INET_ADDRSTRLEN:  compile-time constant (16) guaranteed large enough for
						 any IPv4 address string including the NUL terminator. */
	inet_ntop(AF_INET, addr, out, INET_ADDRSTRLEN);
}

static int seen_test_and_set(t_seen_set* s, uint16_t seq)
{
	/* seq maps to bit (seq % 32) within word (seq / 32) of the 2048-word bitset.
	   Returns 1 if the bit was already set (duplicate packet), 0 if first time seen. */
	uint32_t word = seq / 32;
	uint32_t bit = seq % 32;
	int was_set = (int)((s->bits[word] >> bit) & 1u);
	s->bits[word] |= (1u << bit);
	return was_set;
}

static void
handle_reply(t_ping_ctx* ctx, const t_ip_hdr* iph, const t_icmp_hdr* icmph, size_t remaining)
{
	/* remaining = bytes from start of ICMP header to end of received data.
	   Must hold at least ICMP header + timeval to be a valid echo reply. */
	if (remaining < sizeof(t_icmp_hdr) + sizeof(struct timeval))
		return;

	uint16_t seq = ntohs(icmph->seq);
	int dup = seen_test_and_set(&ctx->seen, seq);

	/* Timestamp placed at data[0] by send_echo(); extracted here to compute RTT. See send.c. */
	struct timeval sent_tv;
	memcpy(&sent_tv, (const uint8_t*)icmph + sizeof(t_icmp_hdr), sizeof(sent_tv));

	/* gettimeofday(tv, tz): fills tv with current wall-clock time; tz is obsolete,
	   always NULL. Subtracting sent_tv from now gives the round-trip time. */
	struct timeval now;
	gettimeofday(&now, NULL);
	double rtt_ms = (double)(now.tv_sec - sent_tv.tv_sec) * 1000.0 +
					(double)(now.tv_usec - sent_tv.tv_usec) / 1000.0;

	char from_ip[INET_ADDRSTRLEN];
	inet_saddr_to_str(&iph->saddr, from_ip);

	if (dup) {
		printf("64 bytes from %s: icmp_seq=%u ttl=%d time=%.3f ms (DUP!)\n",
			   from_ip,
			   seq,
			   (int)iph->ttl,
			   rtt_ms);
		ctx->stats.nduplicates++;
	} else {
		printf("64 bytes from %s: icmp_seq=%u ttl=%d time=%.3f ms\n",
			   from_ip,
			   seq,
			   (int)iph->ttl,
			   rtt_ms);
		ctx->stats.nreceived++;
	}
	stats_record_rtt(&ctx->stats, rtt_ms);
}

static void
handle_error(t_ping_ctx* ctx, const t_ip_hdr* iph, const t_icmp_hdr* icmph, size_t remaining)
{
	if (remaining < sizeof(t_icmp_hdr) + sizeof(t_ip_hdr) + 8)
		return;

	/* RFC 792 §3.2: an ICMP error payload contains the IP header of the
	   offending datagram plus its first 8 bytes of data.  For our echo
	   requests those 8 bytes are the ICMP header — so inner_icmp points
	   directly to the original echo request's header, which carries our PID. */
	const t_ip_hdr* inner_ip = (const t_ip_hdr*)((const uint8_t*)icmph + sizeof(t_icmp_hdr));
	int inner_ihl = IP_HL(inner_ip);
	if (inner_ihl < 20)
		return;
	if (remaining < sizeof(t_icmp_hdr) + (size_t)inner_ihl + 8)
		return;

	const t_icmp_hdr* inner_icmp = (const t_icmp_hdr*)((const uint8_t*)inner_ip + inner_ihl);
	if (inner_icmp->id != htons(ctx->pid))
		return;

	ctx->stats.nerrors++;

	if (!ctx->args.verbose)
		return;

	char from_ip[INET_ADDRSTRLEN];
	uint16_t seq = ntohs(inner_icmp->seq);
	inet_saddr_to_str(&iph->saddr, from_ip);
	print_verbose_error(from_ip, seq, icmph->type, icmph->code);
}

int recv_one(t_ping_ctx* ctx)
{
	uint8_t buf[65535];
	struct sockaddr_in from;
	socklen_t fromlen = sizeof(from);

	/* recvfrom(fd, buf, len, flags, src_addr, addrlen)
	   flags=0:           no MSG_WAITALL — return on first packet regardless of size.
	   src_addr/addrlen:  filled with the sender's address; port is always 0 for ICMP.
						  We don't use src_addr directly — the authoritative source IP
						  is inside buf, in the IP header delivered by SOCK_RAW. */
	ssize_t n = recvfrom(ctx->sockfd, buf, sizeof(buf), 0, (struct sockaddr*)&from, &fromlen);
	if (n < 0) {
		if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
			return 0;
		return -1;
	}

	if ((size_t)n < sizeof(t_ip_hdr) + sizeof(t_icmp_hdr))
		return 0;

	const t_ip_hdr* iph = (const t_ip_hdr*)buf;
	int ihl = IP_HL(iph);
	if (ihl < 20 || (size_t)ihl + sizeof(t_icmp_hdr) > (size_t)n)
		return 0;

	const t_icmp_hdr* icmph = (const t_icmp_hdr*)(buf + ihl);
	size_t remaining = (size_t)(n - ihl);

	/* Re-summing a correctly checksummed ICMP packet yields 0 (one's-complement
	   round-trip identity).  Non-zero means the packet is corrupt; drop silently. */
	if (in_cksum(icmph, remaining) != 0)
		return 0;

	if (icmph->type == FT_ICMP_ECHOREPLY) {
		if (icmph->id == htons(ctx->pid))
			handle_reply(ctx, iph, icmph, remaining);
	} else {
		handle_error(ctx, iph, icmph, remaining);
	}

	return 1;
}
