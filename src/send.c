/*
 * send.c — constructs and transmits one ICMP echo request.
 *
 * Embeds the current time in the payload so recv.c can compute RTT
 * without any shared state between send and receive paths.
 */
#include "ft_ping.h"

#include <string.h>

int send_echo(t_ping_ctx* ctx)
{
	t_icmp_pkt pkt;
	struct timeval tv;

	memset(&pkt, 0, sizeof(pkt));
	pkt.hdr.type = FT_ICMP_ECHO;
	pkt.hdr.code = 0;
	/* RFC 792 §4.1: id and seq are transmitted in network byte order. */
	pkt.hdr.id = htons(ctx->pid);
	pkt.hdr.seq = htons(ctx->seq_next);

	/* gettimeofday(tv, tz)
	   tz: obsolete timezone argument, always NULL.
	   Fills tv with current wall-clock time (tv_sec since epoch + tv_usec).
	   Wall clock is sufficient here because recv.c uses the same source for
	   RTT subtraction; monotonicity is not required, only a consistent clock. */
	gettimeofday(&tv, NULL);
	memcpy(pkt.data, &tv, sizeof(tv));

	pkt.hdr.checksum = in_cksum(&pkt, sizeof(pkt));

	/* sendto(fd, buf, len, flags, dest_addr, addrlen)
	   flags=0:      default blocking send; MSG_DONTWAIT not needed because
					 SO_RCVTIMEO already prevents the receive side from blocking.
	   dest_addr:    target sockaddr_in cast to the generic sockaddr pointer
					 that sendto requires; addrlen must match the actual struct size.
	   On SOCK_RAW + IPPROTO_ICMP, the kernel prepends the IP header automatically;
	   buf contains only the ICMP header + payload. */
	ssize_t n =
		sendto(ctx->sockfd, &pkt, sizeof(pkt), 0, (struct sockaddr*)&ctx->dest, sizeof(ctx->dest));
	if (n < 0)
		return -1;

	ctx->seq_next++;
	ctx->stats.ntransmitted++;
	return (int)n;
}
