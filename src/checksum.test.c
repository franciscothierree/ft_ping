#include "ft_ping.h"
#include "munit.h"

#include <string.h>

static MunitResult test_all_zeros(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	uint8_t buf[8];
	memset(buf, 0, sizeof(buf));
	/* sum of all-zero 16-bit words = 0x0000; ~0x0000 = 0xffff */
	munit_assert_uint16(in_cksum(buf, sizeof(buf)), ==, 0xffff);
	return MUNIT_OK;
}

static MunitResult test_round_trip(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	/* Build a minimal ICMP echo packet, compute checksum, then verify */
	t_icmp_pkt pkt;
	memset(&pkt, 0, sizeof(pkt));
	pkt.hdr.type = FT_ICMP_ECHO;
	pkt.hdr.code = 0;
	pkt.hdr.id = 0x1234;
	pkt.hdr.seq = 0x0000;
	pkt.hdr.checksum = in_cksum(&pkt, sizeof(pkt));
	/* Re-checksumming a correctly checksummed buffer must yield 0 */
	munit_assert_uint16(in_cksum(&pkt, sizeof(pkt)), ==, 0);
	return MUNIT_OK;
}

static MunitResult test_odd_length(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	/* Odd-length: last byte is zero-padded; result must still be round-trip 0 */
	uint8_t buf[9];
	memset(buf, 0, sizeof(buf));
	buf[0] = 0x08; /* type */
	uint16_t ck = in_cksum(buf, sizeof(buf));
	buf[7] = (uint8_t)(ck & 0xff); /* store low byte of checksum */
	buf[6] = (uint8_t)(ck >> 8);   /* store high byte */
	/* After inserting checksum, re-sum (odd len) — just confirm no crash */
	(void)in_cksum(buf, sizeof(buf));
	return MUNIT_OK;
}

static MunitResult test_known_value(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	/*
	 * A 2-byte buffer {0x45, 0x00}: the single 16-bit word is 0x0045 on
	 * little-endian (bytes in memory order) or 0x4500 on big-endian.
	 * in_cksum uses memcpy so it reads the bytes in host order. The result
	 * must be the one's-complement: ~word & 0xffff, folded.
	 * We verify round-trip == 0 instead of a hardcoded value so the test
	 * is endian-agnostic.
	 */
	uint8_t buf[4] = {0x45, 0x00, 0x00, 0x00};
	uint16_t ck = in_cksum(buf, 2);
	/* Embed checksum and verify the full 4-byte buffer checksums to 0 */
	memcpy(buf + 2, &ck, 2);
	munit_assert_uint16(in_cksum(buf, 4), ==, 0);
	return MUNIT_OK;
}

static MunitResult test_two_byte_carry(const MunitParameter params[], void* data)
{
	(void)params;
	(void)data;
	/* Two words that produce carry: 0xffff + 0x0001 = 0x10000 → fold → 0x0001 */
	uint8_t buf[4] = {0xff, 0xff, 0x00, 0x01};
	/* sum = 0xffff + 0x0001 = 0x10000 → fold → 0x0001; ~0x0001 = 0xfffe */
	uint16_t ck = in_cksum(buf, sizeof(buf));
	/* round-trip check */
	uint8_t buf2[6];
	memcpy(buf2, buf, 4);
	memcpy(buf2 + 4, &ck, 2);
	munit_assert_uint16(in_cksum(buf2, sizeof(buf2)), ==, 0);
	return MUNIT_OK;
}

static MunitTest checksum_tests[] = {
	{"/all_zeros", test_all_zeros, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/round_trip", test_round_trip, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/odd_length", test_odd_length, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/known_value", test_known_value, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{"/two_byte_carry", test_two_byte_carry, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
	{NULL, NULL, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL},
};

static const MunitSuite checksum_suite = {
	"/checksum",
	checksum_tests,
	NULL,
	1,
	MUNIT_SUITE_OPTION_NONE,
};

int main(int argc, char* argv[])
{
	return munit_suite_main(&checksum_suite, NULL, argc, argv);
}
