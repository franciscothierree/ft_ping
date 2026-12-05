#include "ft_ping.h"
#include "munit.h"

#include <float.h>
#include <math.h>
#include <string.h>

static t_ping_stats make_stats(void)
{
	t_ping_stats s;
	memset(&s, 0, sizeof(s));
	s.rtt_min = DBL_MAX;
	s.rtt_max = 0.0;
	return s;
}

static MunitResult test_single_sample(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	t_ping_stats s = make_stats();
	stats_record_rtt(&s, 10.0);
	munit_assert_double(s.rtt_min, ==, 10.0);
	munit_assert_double(s.rtt_max, ==, 10.0);
	munit_assert_double(s.rtt_sum, ==, 10.0);
	munit_assert_double(s.rtt_sum2, ==, 100.0);
	return MUNIT_OK;
}

static MunitResult test_two_equal_samples(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	t_ping_stats s = make_stats();
	stats_record_rtt(&s, 5.0);
	stats_record_rtt(&s, 5.0);
	/* avg = 5, stddev = sqrt(50/2 - 25) = sqrt(0) = 0 */
	double n = 2.0;
	double avg = s.rtt_sum / n;
	double variance = s.rtt_sum2 / n - avg * avg;
	if (variance < 0.0)
		variance = 0.0;
	double stddev = sqrt(variance);
	munit_assert_double_equal(avg, 5.0, 6);
	munit_assert_double_equal(stddev, 0.0, 6);
	return MUNIT_OK;
}

static MunitResult test_known_stddev(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	/* {10.0, 20.0}: avg=15, population stddev=5 */
	t_ping_stats s = make_stats();
	stats_record_rtt(&s, 10.0);
	stats_record_rtt(&s, 20.0);
	double n = 2.0;
	double avg = s.rtt_sum / n;
	double variance = s.rtt_sum2 / n - avg * avg;
	if (variance < 0.0)
		variance = 0.0;
	double stddev = sqrt(variance);
	munit_assert_double_equal(avg, 15.0, 6);
	munit_assert_double_equal(stddev, 5.0, 6);
	return MUNIT_OK;
}

static MunitResult test_min_max_tracking(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	t_ping_stats s = make_stats();
	stats_record_rtt(&s, 30.0);
	stats_record_rtt(&s, 10.0);
	stats_record_rtt(&s, 20.0);
	munit_assert_double(s.rtt_min, ==, 10.0);
	munit_assert_double(s.rtt_max, ==, 30.0);
	return MUNIT_OK;
}

static MunitResult test_no_crash_zero_received(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	/* stats_print with nreceived=0 must not divide by zero */
	t_ping_ctx ctx;
	memset(&ctx, 0, sizeof(ctx));
	ctx.args.host = "test.host";
	ctx.stats.ntransmitted = 3;
	ctx.stats.nreceived = 0;
	ctx.stats.rtt_min = DBL_MAX;
	/* Should not crash; round-trip line is omitted */
	stats_print(&ctx);
	return MUNIT_OK;
}

static MunitTest stats_tests[] = {
	{"/single_sample", test_single_sample, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/two_equal_samples", test_two_equal_samples, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/known_stddev", test_known_stddev, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/min_max_tracking", test_min_max_tracking, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/no_crash_zero_received",
	 test_no_crash_zero_received,
	 NULL,
	 NULL,
	 MUNIT_TEST_OPTION_NONE,
	 NULL},
	{NULL, NULL, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
};

static const MunitSuite stats_suite = {
	"/stats",
	stats_tests,
	NULL,
	1,
	MUNIT_SUITE_OPTION_NONE,
};

int main(int argc, char* argv[])
{
	return munit_suite_main(&stats_suite, NULL, argc, argv);
}
