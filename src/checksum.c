/*
 * checksum.c — RFC 1071 one's-complement Internet checksum.
 *
 * Used both to fill the checksum field before sending and to verify
 * received packets (a valid packet re-summed yields 0).
 */
#include "ft_ping.h"

#include <string.h>

uint16_t in_cksum(const void* buf, size_t len)
{
	uint32_t sum = 0;
	const uint8_t* p = (const uint8_t*)buf;

	while (len >= 2) {
		uint16_t w;
		/* memcpy instead of a cast: avoids undefined behaviour from
		   strict-aliasing violations and potential unaligned access. */
		memcpy(&w, p, 2);
		sum += w;
		p += 2;
		len -= 2;
	}
	if (len == 1)
		sum += (uint16_t)*p;
	/* Fold any carry bits from the high 16 bits back into the low 16 bits. */
	while (sum >> 16)
		sum = (sum & 0xffff) + (sum >> 16);
	return (uint16_t)~sum;
}
