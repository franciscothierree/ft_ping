/*
 * stats.c — running RTT statistics and final summary printer.
 *
 * Tracks min, max, sum, and sum-of-squares to compute population standard
 * deviation in one pass, matching inetutils-2.0 behaviour.
 */

#include "ft_ping.h"

#include <float.h>
#include <math.h>
#include <stdio.h>

void stats_record_rtt(t_ping_stats* s, double rtt_ms)
{
	if (rtt_ms < s->rtt_min)
		s->rtt_min = rtt_ms;
	if (rtt_ms > s->rtt_max)
		s->rtt_max = rtt_ms;
	s->rtt_sum += rtt_ms;
	s->rtt_sum2 += rtt_ms * rtt_ms;
}

void stats_print(const t_ping_ctx* ctx)
{
	const t_ping_stats* s = &ctx->stats;
	uint32_t loss = 0;

	if (s->ntransmitted > 0)
		loss = 100 * (s->ntransmitted - s->nreceived) / s->ntransmitted;

	printf("\n--- %s ping statistics ---\n", ctx->args.host);
	printf("%u packets transmitted, %u packets received, %u%% packet loss\n",
		   s->ntransmitted,
		   s->nreceived,
		   loss);

	/* Duplicates feed RTT stats (min/avg/max/stddev) per inetutils behaviour,
	   but are not counted in nreceived. Sum both here to get the RTT sample count. */
	uint32_t n_rtt = s->nreceived + s->nduplicates;
	if (n_rtt > 0) {
		double n = (double)n_rtt;
		double avg = s->rtt_sum / n;
		/* Population variance: E[X²] - E[X]² = (rtt_sum2/n) - avg².
		   Equivalent to sum((rtt-avg)²)/n but computed in one pass without storing all samples. */
		double variance = s->rtt_sum2 / n - avg * avg;
		if (variance < 0.0) /* floating-point rounding can yield a tiny negative value; clamp */
			variance = 0.0;
		double stddev = sqrt(variance);
		printf("round-trip min/avg/max/stddev = %.3f/%.3f/%.3f/%.3f ms\n",
			   s->rtt_min,
			   avg,
			   s->rtt_max,
			   stddev);
	}
}
