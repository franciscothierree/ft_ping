/*
 * signals.c — SIGINT and SIGALRM handlers.
 *
 * Signal handlers cannot accept user-data parameters, so the context pointer
 * is stored in a file-scope variable written once before any signals fire.
 */
#include "ft_ping.h"

#include <unistd.h>

static t_ping_ctx* g_ctx; /* written once in signals_setup(); read only inside handlers */

static void sigint_handler(int sig)
{
	(void)sig;
	g_ctx->flag_stop = 1;
}

static void sigalrm_handler(int sig)
{
	(void)sig;
	g_ctx->flag_alarm = 1;
	/* Re-arm for the next 1-second interval; the handler is its own scheduler. */
	alarm(1);
}

void signals_setup(t_ping_ctx* ctx)
{
	struct sigaction sa;

	g_ctx = ctx;

	/* sigemptyset(mask): initialise sa_mask to the empty set so no additional
	   signals are blocked while our handler runs. Without this, sa_mask would
	   contain garbage and could accidentally mask unrelated signals. */
	sigemptyset(&sa.sa_mask);
	/* sa_flags=0: no SA_RESTART, so blocking syscalls (recvfrom) return EINTR
	   when a signal fires instead of restarting silently. This is what wakes
	   the receive loop when SIGALRM fires. */
	sa.sa_flags = 0;

	sa.sa_handler = sigint_handler;
	/* sigaction(signum, act, oldact)
	   signum:  signal to intercept.
	   act:     new handler configuration (sa_handler, sa_mask, sa_flags).
	   oldact:  NULL — we don't need to save and restore the previous handler. */
	sigaction(SIGINT, &sa, NULL);

	sa.sa_handler = sigalrm_handler;
	sigaction(SIGALRM, &sa, NULL);

	/* alarm(seconds): schedule SIGALRM after this many seconds; alarm(0) cancels
	   a pending alarm. Returns the remaining time of the previous alarm (ignored).
	   The first call here starts the 1-second send cadence. */
	alarm(1);
}
