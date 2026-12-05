/*
 * socket.c — raw ICMP socket creation and configuration.
 *
 * Requires CAP_NET_RAW or root.  Uses SOCK_RAW + IPPROTO_ICMP so the kernel
 * delivers the full IP header, which we need for TTL and source address.
 */
#include "ft_ping.h"

#include <errno.h>
#include <stdio.h>

int open_raw_socket(void)
{
	/* socket(domain, type, protocol)
	   AF_INET:       IPv4 addresses only.
	   SOCK_RAW:      kernel delivers the full IP packet (header + payload) to us,
					  rather than stripping the header as SOCK_DGRAM would.
	   IPPROTO_ICMP:  kernel pre-filters incoming packets to ICMP only;
					  other protocols (TCP, UDP) are silently dropped before recvfrom. */
	int fd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
	if (fd < 0) {
		/* EPERM/EACCES specifically mean missing privilege, not a programming error;
		   use the user-facing message from the spec rather than perror. */
		if (errno == EPERM || errno == EACCES)
			fprintf(stderr, "ft_ping: Lacking privilege for icmp socket.\n");
		else
			perror("ft_ping: socket");
		return -1;
	}
	return fd;
}

int set_socket_ttl(int fd, int ttl)
{
	/* setsockopt(fd, level, optname, optval, optlen)
	   IPPROTO_IP / IP_TTL: sets the outgoing Time To Live field in every IP
	   header we send. inetutils default is 64. The value also appears in
	   TTL-exceeded error messages received back from routers. */
	return setsockopt(fd, IPPROTO_IP, IP_TTL, &ttl, sizeof(ttl));
}

int set_socket_rcvtimeo(int fd, int ms)
{
	/* setsockopt(fd, level, optname, optval, optlen)
	   SOL_SOCKET / SO_RCVTIMEO: socket-layer receive timeout. After this
	   duration without data, recvfrom returns -1 with errno=EAGAIN instead of
	   blocking forever, so the main loop can check flag_stop between packets.
	   optval must be a struct timeval; optlen must be sizeof(struct timeval). */
	struct timeval tv;
	tv.tv_sec = ms / 1000;
	tv.tv_usec = (ms % 1000) * 1000;
	return setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
}
