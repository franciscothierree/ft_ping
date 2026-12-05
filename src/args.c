/*
 * args.c — CLI argument parsing.
 *
 * Parses argv into t_ping_args. Returns 0 on success, -1 on error.
 * All error messages go to stderr — POSIX convention for diagnostic output
 * so that errors never mix with normal stdout output in pipelines.
 */

#include "ft_ping.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void print_usage(const char* progname)
{
	/* stderr is intentional: usage text is diagnostic output, not program output. */
	fprintf(stderr, "Usage: %s [-v] [--ttl TTL] [-?] host\n", progname);
	fprintf(stderr, "  -v         Verbose output (show ICMP errors)\n");
	fprintf(stderr, "  --ttl TTL  Set IP Time To Live (1-255, default 64)\n");
	fprintf(stderr, "  -?         Show this help message\n");
}

int parse_args(int argc, char* argv[], t_ping_args* out)
{
	memset(out, 0, sizeof(*out));
	out->ttl = FT_PING_TTL_DEFAULT;

	for (int i = 1; i < argc; i++) {
		if (argv[i][0] == '-') {
			if (strcmp(argv[i], "-v") == 0) {
				out->verbose = 1;
			} else if (strcmp(argv[i], "--ttl") == 0) {
				if (i + 1 >= argc) {
					fprintf(stderr, "ft_ping: option '--ttl' requires an argument\n");
					return -1;
				}
				char* end;
				long v = strtol(argv[++i], &end, 10);
				if (*end != '\0' || v < 1 || v > 255) {
					fprintf(stderr, "ft_ping: invalid TTL value '%s' (must be 1-255)\n", argv[i]);
					return -1;
				}
				out->ttl = (int)v;
			} else if (strcmp(argv[i], "-?") == 0) {
				/* Help is terminal: no host is required. Return immediately so the
				   missing-host check at the end of this function is bypassed. */
				out->help = 1;
				return 0;
			} else {
				fprintf(stderr, "ft_ping: unrecognized option '%s'\n", argv[i]);
				return -1;
			}
		} else {
			if (out->host == NULL)
				out->host =
					argv[i]; /* first positional arg only; extras ignored (inetutils behaviour) */
		}
	}

	/* Host is required for all non-help invocations. */
	if (out->host == NULL) {
		fprintf(stderr, "ft_ping: missing host operand\n");
		print_usage(argv[0]);
		return -1;
	}

	return 0;
}
