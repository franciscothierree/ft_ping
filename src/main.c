/*
 * main.c — entry point.
 *
 * Three stages: parse config → connect (resolve + socket) → run loop.
 */
#include "ft_ping.h"

#include <errno.h>
#include <float.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static void main_loop(t_ping_ctx* ctx)
{
	while (!ctx->flag_stop) {
		if (ctx->flag_alarm) {
			ctx->flag_alarm = 0;
			send_echo(ctx);
		}
		int ret = recv_one(ctx);
		if (ret < 0) {
			perror("ft_ping: recvfrom");
			break;
		}
	}
}

/* Resolve host, open and configure the raw socket, print startup headers.
 * Returns 0 on success; -1 on failure (error already printed to stderr). */
static int ping_connect(t_ping_ctx* ctx)
{
	if (resolve_host(ctx->args.host, &ctx->dest, ctx->canon) < 0)
		return -1;

	/* inet_ntop(af, src, dst, size)
	   AF_INET:  interpret src as a 4-byte IPv4 address (struct in_addr).
	   dst/size: output buffer; sizeof(dest_str) == INET_ADDRSTRLEN, guaranteed
				 large enough for any IPv4 dotted-decimal string + NUL.
	   Cached once here; every per-packet output line reuses this string. */
	inet_ntop(AF_INET, &ctx->dest.sin_addr, ctx->dest_str, sizeof(ctx->dest_str));

	ctx->sockfd = open_raw_socket();
	if (ctx->sockfd < 0)
		return -1;

	if (set_socket_ttl(ctx->sockfd, ctx->args.ttl) < 0) {
		perror("ft_ping: setsockopt IP_TTL");
		return -1;
	}
	/* 900 ms leaves 100 ms margin within the 1-second SIGALRM cadence so
	   recvfrom returns before the next alarm fires instead of blocking across it. */
	set_socket_rcvtimeo(ctx->sockfd, 900);

	/* ICMP identifier field is 16 bits (RFC 792 §4.1); mask avoids truncation warning. */
	ctx->pid = (uint16_t)(getpid() & 0xffff);

	if (ctx->args.verbose)
		printf("PING %s (%s): %d data bytes, id 0x%04x = %u\n",
			   ctx->args.host, ctx->dest_str, FT_PING_DATA_LEN, ctx->pid, (unsigned)ctx->pid);
	else
		printf("PING %s (%s): %d data bytes\n", ctx->args.host, ctx->dest_str, FT_PING_DATA_LEN);
	return 0;
}

int main(int argc, char* argv[])
{
	t_ping_ctx ctx;

	setlinebuf(stdout);
	memset(&ctx, 0, sizeof(ctx));
	ctx.stats.rtt_min = DBL_MAX; /* sentinel so stats_record_rtt can use plain < on first sample */

	if (parse_args(argc, argv, &ctx.args) < 0)
		return 1;
	if (ctx.args.help) {
		print_usage(argv[0]);
		return 0;
	}

	if (ping_connect(&ctx) < 0)
		return 1;

	signals_setup(&ctx);
	send_echo(&ctx);
	main_loop(&ctx);

	alarm(0); /* cancel pending SIGALRM before teardown to avoid a spurious send_echo after close */
	stats_print(&ctx);
	close(ctx.sockfd);

	/* exit 1 on total loss, matching inetutils */
	return (ctx.stats.nreceived == 0 && ctx.stats.ntransmitted > 0) ? 1 : 0;
}
