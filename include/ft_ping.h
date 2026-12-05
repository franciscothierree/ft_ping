/*
 * ft_ping.h — single shared header for ft_ping.
 *
 * Contains all wire-format structs, constants, and function prototypes.
 * Design rule: one header, included everywhere; no function-local typedefs.
 */
#ifndef FT_PING_H
#define FT_PING_H

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdint.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>

/* ------------------------------------------------------------------ */
/*  ICMP type constants (avoid platform-specific ip_icmp.h)           */
/* ------------------------------------------------------------------ */

#define FT_ICMP_ECHOREPLY 0
#define FT_ICMP_DEST_UNREACH 3
#define FT_ICMP_SOURCE_QUENCH 4
#define FT_ICMP_REDIRECT 5
#define FT_ICMP_ECHO 8
#define FT_ICMP_TIME_EXCEEDED 11
#define FT_ICMP_PARAMETERPROB 12

/* ------------------------------------------------------------------ */
/*  Wire-format structs (packed to match the actual protocol layout)  */
/* ------------------------------------------------------------------ */

typedef struct s_icmp_hdr {
	uint8_t type;
	uint8_t code;
	uint16_t checksum; /* host byte order before in_cksum(), network byte order after */
	uint16_t id;	   /* always network byte order on the wire */
	uint16_t seq;	   /* always network byte order on the wire */
} __attribute__((packed)) t_icmp_hdr;

typedef struct s_ip_hdr
/* All multi-byte fields are in network byte order as delivered by the kernel. */
{
	uint8_t vhl;
	uint8_t tos;
	uint16_t tot_len;
	uint16_t id;
	uint16_t frag_off;
	uint8_t ttl;
	uint8_t protocol;
	uint16_t check;
	struct in_addr saddr;
	struct in_addr daddr;
} __attribute__((packed)) t_ip_hdr;

/* Internet Header Length in bytes: low nibble of vhl × 4 (vhl stores version in high nibble). */
#define IP_HL(iph) (((iph)->vhl & 0x0f) * 4)

/* ------------------------------------------------------------------ */
/*  Ping packet (ICMP header + 56-byte payload)                       */
/* ------------------------------------------------------------------ */

#define FT_PING_DATA_LEN 56
#define FT_PING_PKT_LEN 64
#define FT_PING_TTL_DEFAULT 64

typedef struct s_icmp_pkt {
	t_icmp_hdr hdr;
	uint8_t data[FT_PING_DATA_LEN];
} __attribute__((packed)) t_icmp_pkt;

/* ------------------------------------------------------------------ */
/*  Arguments                                                         */
/* ------------------------------------------------------------------ */

typedef struct s_ping_args {
	const char* host;
	int verbose;
	int help;
	int ttl; /* outgoing IP TTL; default FT_PING_TTL_DEFAULT */
} t_ping_args;

/* ------------------------------------------------------------------ */
/*  Statistics                                                        */
/* ------------------------------------------------------------------ */

typedef struct s_ping_stats {
	uint32_t ntransmitted;
	uint32_t nreceived;
	uint32_t nduplicates;
	uint32_t nerrors;
	double rtt_min;
	double rtt_max;
	double rtt_sum;
	double rtt_sum2;
} t_ping_stats;

/* ------------------------------------------------------------------ */
/*  Duplicate detection bitset (65536 sequence numbers)              */
/* ------------------------------------------------------------------ */

#define FT_PING_SEQ_MAX 65536
#define SEEN_WORDS (FT_PING_SEQ_MAX / 32) /* 65536 seq numbers ÷ 32 bits per word = 2048 words */

/* Flat bitset: one bit per sequence number (0–65535). Bit (seq%32) of word (seq/32). */
typedef struct s_seen_set {
	uint32_t bits[SEEN_WORDS];
} t_seen_set;

/* ------------------------------------------------------------------ */
/*  Central context                                                   */
/* ------------------------------------------------------------------ */

typedef struct s_ping_ctx {
	t_ping_args args;
	int sockfd;
	struct sockaddr_in dest;
	char dest_str[INET_ADDRSTRLEN];
	char canon[NI_MAXHOST];
	uint16_t pid;
	uint16_t seq_next;
	t_ping_stats stats;
	t_seen_set seen;
	volatile sig_atomic_t flag_stop; /* set by SIGINT handler; volatile required — modified outside
										normal control flow */
	volatile sig_atomic_t
		flag_alarm; /* set by SIGALRM handler; triggers the next send in the main loop */
} t_ping_ctx;

/* ------------------------------------------------------------------ */
/*  Function prototypes                                               */
/* ------------------------------------------------------------------ */

/* args.c */
int parse_args(int argc, char* argv[], t_ping_args* out);
void print_usage(const char* progname);

/* checksum.c */
uint16_t in_cksum(const void* buf, size_t len);

/* resolve.c */
int resolve_host(const char* host, struct sockaddr_in* out, char canon[NI_MAXHOST]);

/* socket.c */
int open_raw_socket(void);
int set_socket_ttl(int fd, int ttl);
int set_socket_rcvtimeo(int fd, int ms);

/* send.c */
int send_echo(t_ping_ctx* ctx);

/* recv.c */
int recv_one(t_ping_ctx* ctx);

/* stats.c */
void stats_record_rtt(t_ping_stats* s, double rtt_ms);
void stats_print(const t_ping_ctx* ctx);

/* verbose.c */
const char* icmp_type_str(uint8_t type, uint8_t code);
void print_verbose_error(const char* from_ip, uint16_t seq, uint8_t type, uint8_t code);

/* signals.c */
void signals_setup(t_ping_ctx* ctx);

#endif /* FT_PING_H */
