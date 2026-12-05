/*
 * resolve.c — hostname / numeric-IP resolution via getaddrinfo.
 *
 * Resolves once on startup; no re-resolution during the run.
 * Stores the canonical name for use in header and summary lines.
 */
#include "ft_ping.h"

#include <stdio.h>
#include <string.h>

int resolve_host(const char* host, struct sockaddr_in* out, char canon[NI_MAXHOST])
{
	struct addrinfo hints;
	struct addrinfo* res;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	/* SOCK_RAW + IPPROTO_ICMP don't affect DNS resolution, but they constrain
	   the result set to addresses usable with our raw ICMP socket. */
	hints.ai_socktype = SOCK_RAW;
	hints.ai_protocol = IPPROTO_ICMP;
	/* AI_CANONNAME asks the resolver to return the official hostname; the PING
	   header shows this canonical form even when the user typed an alias. */
	hints.ai_flags = AI_CANONNAME;

	/* getaddrinfo(node, service, hints, result)
	   node:    hostname or numeric IP string to resolve.
	   service: NULL — ICMP has no port concept, so no service lookup needed.
	   hints:   constraints on address family, socket type, protocol and flags.
	   result:  on success, *res points to a malloc'd linked list of addrinfo
				structs; caller must release with freeaddrinfo(). */
	int err = getaddrinfo(host, NULL, &hints, &res);
	if (err != 0) {
		fprintf(stderr, "ft_ping: unknown host\n");
		return -1;
	}

	*out = *(struct sockaddr_in*)res->ai_addr;

	if (res->ai_canonname != NULL && res->ai_canonname[0] != '\0')
		strncpy(canon, res->ai_canonname, NI_MAXHOST - 1);
	/* Some resolvers omit ai_canonname for numeric IPs; fall back to the
	   user-supplied argument so the PING header always echoes what was typed. */
	else
		strncpy(canon, host, NI_MAXHOST - 1);
	canon[NI_MAXHOST - 1] = '\0';

	/* freeaddrinfo(res): releases the entire linked list allocated by getaddrinfo.
	   Must be called exactly once per successful getaddrinfo call; we're done
	   with the list after copying the first address into *out. */
	freeaddrinfo(res);
	return 0;
}
