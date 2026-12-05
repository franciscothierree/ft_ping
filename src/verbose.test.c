#include "ft_ping.h"
#include "munit.h"

static MunitResult test_dest_net_unreachable(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	munit_assert_string_equal(icmp_type_str(3, 0), "Destination Net Unreachable");
	return MUNIT_OK;
}

static MunitResult test_dest_host_unreachable(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	munit_assert_string_equal(icmp_type_str(3, 1), "Destination Host Unreachable");
	return MUNIT_OK;
}

static MunitResult test_dest_port_unreachable(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	munit_assert_string_equal(icmp_type_str(3, 3), "Destination Port Unreachable");
	return MUNIT_OK;
}

static MunitResult test_time_exceeded_ttl(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	munit_assert_string_equal(icmp_type_str(11, 0), "Time to live exceeded");
	return MUNIT_OK;
}

static MunitResult test_time_exceeded_frag(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	munit_assert_string_equal(icmp_type_str(11, 1), "Frag reassembly time exceeded");
	return MUNIT_OK;
}

static MunitResult test_source_quench(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	munit_assert_string_equal(icmp_type_str(4, 0), "Source Quench");
	return MUNIT_OK;
}

static MunitResult test_parameter_problem(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	munit_assert_string_equal(icmp_type_str(12, 0), "Parameter problem");
	return MUNIT_OK;
}

static MunitResult test_redirect_network(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	munit_assert_string_equal(icmp_type_str(5, 0), "Redirect Network");
	return MUNIT_OK;
}

static MunitResult test_unknown_type_returns_null(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	munit_assert_null(icmp_type_str(99, 0));
	munit_assert_null(icmp_type_str(200, 7));
	return MUNIT_OK;
}

static MunitResult test_no_crash_on_verbose_error(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	/* Calling with unknown type must not crash (fallback snprintf path) */
	print_verbose_error("192.168.1.1", 5, 99, 0);
	return MUNIT_OK;
}

static MunitTest verbose_tests[] = {
	{"/dest_net_unreachable", test_dest_net_unreachable, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/dest_host_unreachable",
	 test_dest_host_unreachable,
	 NULL,
	 NULL,
	 MUNIT_TEST_OPTION_NONE,
	 NULL},
	{"/dest_port_unreachable",
	 test_dest_port_unreachable,
	 NULL,
	 NULL,
	 MUNIT_TEST_OPTION_NONE,
	 NULL},
	{"/time_exceeded_ttl", test_time_exceeded_ttl, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/time_exceeded_frag", test_time_exceeded_frag, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/source_quench", test_source_quench, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/parameter_problem", test_parameter_problem, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/redirect_network", test_redirect_network, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/unknown_type_returns_null",
	 test_unknown_type_returns_null,
	 NULL,
	 NULL,
	 MUNIT_TEST_OPTION_NONE,
	 NULL},
	{"/no_crash_on_verbose_error",
	 test_no_crash_on_verbose_error,
	 NULL,
	 NULL,
	 MUNIT_TEST_OPTION_NONE,
	 NULL},
	{NULL, NULL, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
};

static const MunitSuite verbose_suite = {
	"/verbose",
	verbose_tests,
	NULL,
	1,
	MUNIT_SUITE_OPTION_NONE,
};

int main(int argc, char* argv[])
{
	return munit_suite_main(&verbose_suite, NULL, argc, argv);
}
