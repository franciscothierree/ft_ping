#include "ft_ping.h"
#include "munit.h"

#include <string.h>

static MunitResult test_basic_host(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	char* argv[] = {"ft_ping", "google.com", NULL};
	t_ping_args args;
	int ret = parse_args(2, argv, &args);
	munit_assert_int(ret, ==, 0);
	munit_assert_string_equal(args.host, "google.com");
	munit_assert_int(args.verbose, ==, 0);
	munit_assert_int(args.help, ==, 0);
	return MUNIT_OK;
}

static MunitResult test_verbose_flag(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	char* argv[] = {"ft_ping", "-v", "8.8.8.8", NULL};
	t_ping_args args;
	int ret = parse_args(3, argv, &args);
	munit_assert_int(ret, ==, 0);
	munit_assert_int(args.verbose, ==, 1);
	munit_assert_string_equal(args.host, "8.8.8.8");
	return MUNIT_OK;
}

static MunitResult test_help_flag(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	char* argv[] = {"ft_ping", "-?", NULL};
	t_ping_args args;
	int ret = parse_args(2, argv, &args);
	munit_assert_int(ret, ==, 0);
	munit_assert_int(args.help, ==, 1);
	return MUNIT_OK;
}

static MunitResult test_verbose_idempotent(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	char* argv[] = {"ft_ping", "-v", "-v", "host", NULL};
	t_ping_args args;
	int ret = parse_args(4, argv, &args);
	munit_assert_int(ret, ==, 0);
	munit_assert_int(args.verbose, ==, 1);
	return MUNIT_OK;
}

static MunitResult test_unknown_option(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	char* argv[] = {"ft_ping", "-X", "host", NULL};
	t_ping_args args;
	int ret = parse_args(3, argv, &args);
	munit_assert_int(ret, ==, -1);
	return MUNIT_OK;
}

static MunitResult test_missing_host(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	char* argv[] = {"ft_ping", NULL};
	t_ping_args args;
	int ret = parse_args(1, argv, &args);
	munit_assert_int(ret, ==, -1);
	return MUNIT_OK;
}

static MunitResult test_flag_but_no_host(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	char* argv[] = {"ft_ping", "-v", NULL};
	t_ping_args args;
	int ret = parse_args(2, argv, &args);
	munit_assert_int(ret, ==, -1);
	return MUNIT_OK;
}

static MunitResult test_host_before_flag(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	char* argv[] = {"ft_ping", "host", "-v", NULL};
	t_ping_args args;
	int ret = parse_args(3, argv, &args);
	munit_assert_int(ret, ==, 0);
	munit_assert_string_equal(args.host, "host");
	munit_assert_int(args.verbose, ==, 1);
	return MUNIT_OK;
}

static MunitResult test_ttl_flag(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	char* argv[] = {"ft_ping", "--ttl", "1", "host", NULL};
	t_ping_args args;
	int ret = parse_args(4, argv, &args);
	munit_assert_int(ret, ==, 0);
	munit_assert_int(args.ttl, ==, 1);
	munit_assert_string_equal(args.host, "host");
	return MUNIT_OK;
}

static MunitResult test_ttl_invalid(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	char* argv[] = {"ft_ping", "--ttl", "256", "host", NULL};
	t_ping_args args;
	int ret = parse_args(4, argv, &args);
	munit_assert_int(ret, ==, -1);
	return MUNIT_OK;
}

static MunitResult test_ttl_missing_value(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	char* argv[] = {"ft_ping", "--ttl", NULL};
	t_ping_args args;
	int ret = parse_args(2, argv, &args);
	munit_assert_int(ret, ==, -1);
	return MUNIT_OK;
}

static MunitTest args_tests[] = {
	{"/basic_host", test_basic_host, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/verbose_flag", test_verbose_flag, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/help_flag", test_help_flag, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/verbose_idempotent", test_verbose_idempotent, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/unknown_option", test_unknown_option, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/missing_host", test_missing_host, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/flag_but_no_host", test_flag_but_no_host, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/host_before_flag", test_host_before_flag, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/ttl_flag", test_ttl_flag, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/ttl_invalid", test_ttl_invalid, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/ttl_missing_value", test_ttl_missing_value, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{NULL, NULL, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
};

static const MunitSuite args_suite = {
	"/args",
	args_tests,
	NULL,
	1,
	MUNIT_SUITE_OPTION_NONE,
};

int main(int argc, char* argv[])
{
	return munit_suite_main(&args_suite, NULL, argc, argv);
}
