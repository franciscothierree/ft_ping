/*
 * verbose.c — ICMP type/code to human-readable string mapping (inetutils-2.0 wording).
 *
 * icmp_type_str() returns NULL for unknown types; callers must handle NULL
 * before printing (see print_verbose_error).
 */

#include "ft_ping.h"

#include <stdio.h>

const char* icmp_type_str(uint8_t type, uint8_t code)
{
	switch (type) {
	case FT_ICMP_DEST_UNREACH:
		switch (code) {
		case 0:
			return "Destination Net Unreachable";
		case 1:
			return "Destination Host Unreachable";
		case 2:
			return "Destination Protocol Unreachable";
		case 3:
			return "Destination Port Unreachable";
		case 4:
			return "Frag needed and DF set";
		case 5:
			return "Source Route Failed";
		default:
			return "Destination Unreachable";
		}
	case FT_ICMP_SOURCE_QUENCH:
		return "Source Quench";
	case FT_ICMP_REDIRECT:
		switch (code) {
		case 0:
			return "Redirect Network";
		case 1:
			return "Redirect Host";
		case 2:
			return "Redirect TOS Network";
		case 3:
			return "Redirect TOS Host";
		default:
			return "Redirect";
		}
	case FT_ICMP_TIME_EXCEEDED:
		switch (code) {
		case 0:
			return "Time to live exceeded";
		case 1:
			return "Frag reassembly time exceeded";
		default:
			return "Time Exceeded";
		}
	case FT_ICMP_PARAMETERPROB:
		return "Parameter problem";
	default:
		return NULL;
	}
}

void print_verbose_error(const char* from_ip, uint16_t seq, uint8_t type, uint8_t code)
{
	const char* msg = icmp_type_str(type, code);
	char fallback[48]; /* "ICMP 255 Code 255" = 18 chars + NUL; 48 is safe for any 8-bit values */

	/* NULL means no named mapping exists for this type/code; fall back to numeric format. */
	if (msg == NULL) {
		snprintf(fallback, sizeof(fallback), "ICMP %d Code %d", (int)type, (int)code);
		msg = fallback;
	}
	printf("From %s icmp_seq=%u %s\n", from_ip, seq, msg);
}
