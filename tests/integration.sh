#!/usr/bin/env bash
# tests/integration.sh — local integration tests for ft_ping
#
# Runs WITHOUT a VM.  Tests that need root are skipped (not failed) when the
# runner is unprivileged.  Tests that need DNS are skipped when .invalid
# domains resolve (captive portals, split-horizon DNS).
#
# Usage:
#   make          # build first
#   bash tests/integration.sh [path/to/ft_ping]
#
# Exit code: 0 if PASS+SKIP only, 1 if any FAIL.

set -u

BINARY=${1:-./ft_ping}

PASS=0
FAIL=0
SKIP=0

RED='\033[0;31m'
GRN='\033[0;32m'
YLW='\033[0;33m'
NC='\033[0m'

# ------------------------------------------------------------------ helpers

is_root() { [ "$(id -u)" -eq 0 ]; }

# Returns 0 if .invalid TLD reliably fails (i.e., resolver does not hijack it)
invalid_tld_fails() {
    ! host doesnotexist.invalid >/dev/null 2>&1
}

pass() { printf "${GRN}PASS${NC}: %s\n" "$1"; PASS=$((PASS + 1)); }
fail() { printf "${RED}FAIL${NC}: %s\n" "$1"; FAIL=$((FAIL + 1)); }
skip() { printf "${YLW}SKIP${NC}: %s — %s\n" "$1" "$2"; SKIP=$((SKIP + 1)); }

require_binary() {
    if [ ! -x "$BINARY" ]; then
        printf "${RED}ERROR${NC}: binary not found or not executable at %s\n" "$BINARY"
        printf "       Run 'make' first.\n"
        exit 1
    fi
}

# run_binary <args...>  — captures combined stdout+stderr, stores in $OUT, sets $RC
run_binary() {
    OUT=$("$BINARY" "$@" 2>&1)
    RC=$?
}

# run_timed <seconds> <args...>  — runs binary, sends SIGINT after N seconds
run_timed() {
    local secs="$1"; shift
    OUT=$(timeout $((secs + 3)) bash -c "
        \"$BINARY\" \"\$@\" &
        PID=\$!
        sleep $secs
        kill -INT \$PID 2>/dev/null
        wait \$PID 2>/dev/null
    " _ "$@" 2>&1)
    RC=$?
}

require_binary

# ==================================================================
# NO-ROOT TESTS — always run
# ==================================================================

# ------------------------------------------------------------------ N-01
# -? exits 0 and prints usage to stderr
run_binary -?
if [ "$RC" -eq 0 ] && printf '%s' "$OUT" | grep -qi 'usage'; then
    pass "N-01: -? exits 0 and shows usage"
else
    fail "N-01: -? exits 0 and shows usage (rc=$RC, output='$OUT')"
fi

# ------------------------------------------------------------------ N-02
# -? output mentions -v flag
run_binary -?
if printf '%s' "$OUT" | grep -q '\-v'; then
    pass "N-02: usage text mentions -v flag"
else
    fail "N-02: usage text mentions -v flag (output='$OUT')"
fi

# ------------------------------------------------------------------ N-03
# no args → 'missing host operand' on stderr, exit nonzero
run_binary
if [ "$RC" -ne 0 ] && printf '%s' "$OUT" | grep -q 'missing host operand'; then
    pass "N-03: no args → 'missing host operand' + nonzero exit"
else
    fail "N-03: no args → 'missing host operand' + nonzero exit (rc=$RC, output='$OUT')"
fi

# ------------------------------------------------------------------ N-04
# unknown option -Z → 'unrecognized option' + nonzero exit
run_binary -Z 127.0.0.1
if [ "$RC" -ne 0 ] && printf '%s' "$OUT" | grep -q "unrecognized option '-Z'"; then
    pass "N-04: unknown option -Z → correct error + nonzero exit"
else
    fail "N-04: unknown option -Z → correct error + nonzero exit (rc=$RC, output='$OUT')"
fi

# ------------------------------------------------------------------ N-05
# unknown option -x → 'unrecognized option' + nonzero exit
run_binary -x 127.0.0.1
if [ "$RC" -ne 0 ] && printf '%s' "$OUT" | grep -q "unrecognized option '-x'"; then
    pass "N-05: unknown option -x → correct error + nonzero exit"
else
    fail "N-05: unknown option -x → correct error + nonzero exit (rc=$RC, output='$OUT')"
fi

# ------------------------------------------------------------------ N-06 / N-07
# unknown host → 'unknown host' + nonzero exit
# Only run if .invalid TLD is guaranteed to fail
if invalid_tld_fails; then
    run_binary doesnotexist.invalid
    if [ "$RC" -ne 0 ] && printf '%s' "$OUT" | grep -q 'unknown host'; then
        pass "N-06: unknown host → 'unknown host' on stderr"
        pass "N-07: unknown host → nonzero exit code"
    else
        fail "N-06: unknown host → 'unknown host' on stderr (rc=$RC, output='$OUT')"
        fail "N-07: unknown host → nonzero exit code (rc=$RC)"
    fi
else
    skip "N-06" "DNS stub hijacks .invalid (captive portal / split-horizon)"
    skip "N-07" "DNS stub hijacks .invalid"
fi

# ------------------------------------------------------------------ N-08
# non-root: raw socket fails with specific privilege message
if is_root; then
    skip "N-08" "running as root — privilege error path unreachable"
else
    run_binary 127.0.0.1
    if [ "$RC" -ne 0 ] && printf '%s' "$OUT" | grep -q 'Lacking privilege for icmp socket'; then
        pass "N-08: non-root → 'Lacking privilege for icmp socket' + nonzero exit"
    else
        fail "N-08: non-root → 'Lacking privilege for icmp socket' + nonzero exit (rc=$RC, output='$OUT')"
    fi
fi

# ==================================================================
# ROOT-REQUIRED TESTS — skip gracefully when unprivileged
# ==================================================================

if ! is_root; then
    skip "R-01 through R-10" "not root — raw socket tests require CAP_NET_RAW"
    printf "\n"
    printf "Results: ${GRN}%d passed${NC}, ${RED}%d failed${NC}, ${YLW}%d skipped${NC}\n" \
        "$PASS" "$FAIL" "$SKIP"
    [ "$FAIL" -eq 0 ] && exit 0 || exit 1
fi

# Helper: run ft_ping against loopback for N seconds then SIGINT
loopback_run() {
    local secs="$1"
    run_timed "$secs" 127.0.0.1
}

# ------------------------------------------------------------------ R-01
loopback_run 1
if printf '%s' "$OUT" | grep -qE '^PING 127\.0\.0\.1 \(127\.0\.0\.1\): 56 data bytes$'; then
    pass "R-01: header format — PING <ip> (<ip>): 56 data bytes"
else
    fail "R-01: header format (output='$OUT')"
fi

# ------------------------------------------------------------------ R-02
loopback_run 2
first_reply=$(printf '%s' "$OUT" | grep '^64 bytes' | head -1)
if printf '%s' "$first_reply" | grep -q 'icmp_seq=0'; then
    pass "R-02: icmp_seq starts at 0 (not 1)"
else
    fail "R-02: icmp_seq starts at 0 (first_reply='$first_reply')"
fi

# ------------------------------------------------------------------ R-03
if printf '%s' "$OUT" | grep -qE \
    '^64 bytes from 127\.0\.0\.1: icmp_seq=[0-9]+ ttl=[0-9]+ time=[0-9]+\.[0-9]{3} ms$'; then
    pass "R-03: per-packet line format matches spec"
else
    fail "R-03: per-packet line format (output='$OUT')"
fi

# ------------------------------------------------------------------ R-04
loopback_run 2
if printf '%s' "$OUT" | grep -qE '^round-trip min/avg/max/stddev = '; then
    pass "R-04: stats label uses 'stddev' (not mdev)"
else
    fail "R-04: stats label uses 'stddev' (output='$OUT')"
fi

# ------------------------------------------------------------------ R-05
loopback_run 2
if printf '%s' "$OUT" | grep -qE '[0-9]+ packets transmitted, [0-9]+ packets received, 0% packet loss'; then
    pass "R-05: 0% packet loss on loopback"
else
    fail "R-05: 0% packet loss on loopback (output='$OUT')"
fi

# ------------------------------------------------------------------ R-06
loopback_run 1
if printf '%s' "$OUT" | grep -q 'ping statistics'; then
    pass "R-06: SIGINT exits cleanly with stats block"
else
    fail "R-06: SIGINT exits cleanly with stats block (output='$OUT')"
fi

# ------------------------------------------------------------------ R-07
run_timed 1 -v 127.0.0.1
if printf '%s' "$OUT" | grep -qE '^PING.*id 0x[0-9a-f]+ = [0-9]+$'; then
    pass "R-07: -v startup line contains id hex = decimal"
else
    fail "R-07: -v startup line contains id hex = decimal (output='$OUT')"
fi

# ------------------------------------------------------------------ R-08
run_timed 2 127.0.0.1
replies=$(printf '%s' "$OUT" | grep -c '^64 bytes' || true)
if [ "$replies" -eq 1 ]; then
    if printf '%s' "$OUT" | grep -qE 'round-trip.*= [0-9.]+/[0-9.]+/[0-9.]+/0\.000 ms'; then
        pass "R-08: stddev is 0.000 for single-reply run"
    else
        fail "R-08: stddev is 0.000 for single-reply run (output='$OUT')"
    fi
else
    skip "R-08" "got $replies replies — timing window too wide for single-packet check"
fi

# ------------------------------------------------------------------ R-09
loopback_run 2
reply_lines=$(printf '%s' "$OUT" | grep '^64 bytes from')
bad_dns=$(printf '%s' "$reply_lines" | grep -vE '^64 bytes from [0-9]+\.[0-9]+\.[0-9]+\.[0-9]+:' || true)
if [ -z "$bad_dns" ] && [ -n "$reply_lines" ]; then
    pass "R-09: no reverse DNS in reply lines (numeric IP only)"
else
    fail "R-09: no reverse DNS in reply lines (bad='$bad_dns')"
fi

# ------------------------------------------------------------------ R-10
run_timed 1 -v -v 127.0.0.1
if printf '%s' "$OUT" | grep -q 'data bytes'; then
    pass "R-10: -v -v (repeated flag) produces normal output"
else
    fail "R-10: -v -v repeated flag (output='$OUT')"
fi

# ==================================================================
# Summary
# ==================================================================
printf "\n"
printf "Results: ${GRN}%d passed${NC}, ${RED}%d failed${NC}, ${YLW}%d skipped${NC}\n" \
    "$PASS" "$FAIL" "$SKIP"
[ "$FAIL" -eq 0 ] && exit 0 || exit 1
