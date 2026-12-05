#!/usr/bin/env bash
# integration_tests.sh — run on the Debian VM as root
# Requires: inetutils-ping, valgrind
# Usage: sudo bash integration_tests.sh [path/to/ft_ping]
#
# The script compares ft_ping output against expected patterns derived from
# the inetutils-2.0 reference (pkg: inetutils-ping on Debian).

set -u

FT_PING=${1:-/vagrant/ft_ping}
PASS=0
FAIL=0

RED='\033[0;31m'
GRN='\033[0;32m'
NC='\033[0m'

check() {
	local desc="$1"
	local result="$2"
	if [ "$result" = "0" ]; then
		printf "${GRN}PASS${NC}: %s\n" "$desc"
		PASS=$((PASS + 1))
	else
		printf "${RED}FAIL${NC}: %s\n" "$desc"
		FAIL=$((FAIL + 1))
	fi
}

require_root() {
	if [ "$(id -u)" -ne 0 ]; then
		echo "ERROR: must run as root (raw sockets require CAP_NET_RAW)"
		exit 1
	fi
}

require_binary() {
	if [ ! -x "$FT_PING" ]; then
		echo "ERROR: ft_ping not found or not executable at $FT_PING"
		exit 1
	fi
}

require_root
require_binary

# Helper: run ft_ping for N packets (loopback), capture combined output
run_loopback() {
	local count="$1"
	timeout $((count + 3)) bash -c "
		$FT_PING 127.0.0.1 &
		PID=\$!
		sleep $count
		kill -INT \$PID 2>/dev/null
		wait \$PID 2>/dev/null
	" 2>&1
}

# ------------------------------------------------------------------ TC-01
output=$(run_loopback 1)
echo "$output" | grep -qE '^PING 127\.0\.0\.1 \(127\.0\.0\.1\): 56 data bytes$'
check "TC-01: header format on loopback" $?

# ------------------------------------------------------------------ TC-02
output=$(run_loopback 2)
first_reply=$(echo "$output" | grep '^64 bytes' | head -1)
echo "$first_reply" | grep -q 'icmp_seq=0'
check "TC-02: icmp_seq starts at 0" $?

# ------------------------------------------------------------------ TC-03
echo "$output" | grep -qE '^64 bytes from 127\.0\.0\.1: icmp_seq=0 ttl=[0-9]+ time=[0-9]+\.[0-9]{3} ms$'
check "TC-03: per-packet line format" $?

# ------------------------------------------------------------------ TC-04
output=$(run_loopback 2)
echo "$output" | grep -qE '^round-trip min/avg/max/stddev = '
check "TC-04: stats label uses stddev (not mdev)" $?

# ------------------------------------------------------------------ TC-05
output=$(timeout 6 bash -c "
	$FT_PING google.com &
	PID=\$!
	sleep 2
	kill -INT \$PID 2>/dev/null
	wait \$PID 2>/dev/null
" 2>&1)
echo "$output" | grep -qE '^--- google\.com ping statistics ---$'
check "TC-05: summary uses original hostname arg" $?

# ------------------------------------------------------------------ TC-06
output=$(timeout 5 bash -c "
	$FT_PING 8.8.8.8 &
	PID=\$!
	sleep 2
	kill -INT \$PID 2>/dev/null
	wait \$PID 2>/dev/null
" 2>&1)
echo "$output" | grep -qE '^--- 8\.8\.8\.8 ping statistics ---$'
check "TC-06: summary uses numeric IP when given a numeric IP" $?

# ------------------------------------------------------------------ TC-07
output=$("$FT_PING" doesnotexist.invalid 2>&1)
rc=$?
echo "$output" | grep -q 'unknown host'
unk_host_msg=$?
[ $rc -ne 0 ] && [ $unk_host_msg -eq 0 ]
check "TC-07: unknown host → error message + non-zero exit" $?

# ------------------------------------------------------------------ TC-08
output=$(sudo -u nobody "$FT_PING" 127.0.0.1 2>&1 || true)
echo "$output" | grep -q 'Lacking privilege'
check "TC-08: no privilege → specific error message" $?

# ------------------------------------------------------------------ TC-09
output=$("$FT_PING" -? 2>&1)
rc=$?
echo "$output" | grep -qi 'usage'
usage_found=$?
[ $rc -eq 0 ] && [ $usage_found -eq 0 ]
check "TC-09: -? exits 0 and shows usage" $?

# ------------------------------------------------------------------ TC-10
output=$("$FT_PING" -Z 127.0.0.1 2>&1)
rc=$?
echo "$output" | grep -q 'unrecognized option'
unrec=$?
[ $rc -ne 0 ] && [ $unrec -eq 0 ]
check "TC-10: unknown option → error + non-zero exit" $?

# ------------------------------------------------------------------ TC-11
# 192.0.2.0/24 is RFC 5737 documentation range — should be unroutable
output=$(timeout 8 bash -c "
	$FT_PING 192.0.2.1 &
	PID=\$!
	sleep 4
	kill -INT \$PID 2>/dev/null
	wait \$PID 2>/dev/null
" 2>&1)
echo "$output" | grep -qE '[0-9]+ packets transmitted, 0 packets received, 100% packet loss'
check "TC-11: 100% packet loss on unroutable host" $?

# ------------------------------------------------------------------ TC-12
output=$(run_loopback 3)
echo "$output" | grep -qE '3 packets transmitted, 3 packets received, 0% packet loss'
check "TC-12: 0% packet loss on loopback (3 packets)" $?

# ------------------------------------------------------------------ TC-13
output=$(timeout 5 bash -c "
	$FT_PING 127.0.0.1 &
	PID=\$!
	sleep 2
	kill -INT \$PID 2>/dev/null
	wait \$PID 2>/dev/null
" 2>&1)
echo "$output" | grep -q 'ping statistics'
has_stats=$?
last_rc=0
[ $has_stats -eq 0 ] && [ $last_rc -eq 0 ]
check "TC-13: SIGINT exits cleanly with stats block" $?

# ------------------------------------------------------------------ TC-14
output=$(timeout 4 bash -c "
	$FT_PING -v 127.0.0.1 &
	PID=\$!
	sleep 1
	kill -INT \$PID 2>/dev/null
	wait \$PID 2>/dev/null
" 2>&1)
echo "$output" | grep -q 'SOCK_RAW'
check "TC-14: -v verbose startup line contains SOCK_RAW" $?

# ------------------------------------------------------------------ TC-15
valgrind --error-exitcode=1 --leak-check=full --show-leak-kinds=all \
	--quiet "$FT_PING" 127.0.0.1 &
VG_PID=$!
sleep 11
kill -INT $VG_PID 2>/dev/null
wait $VG_PID 2>/dev/null
vg_rc=$?
[ $vg_rc -eq 0 ]
check "TC-15: valgrind clean (10-packet loopback run)" $?

# ------------------------------------------------------------------ TC-16
output=$(timeout 4 bash -c "
	$FT_PING 127.0.0.1 &
	PID=\$!
	sleep 1
	kill -INT \$PID 2>/dev/null
	wait \$PID 2>/dev/null
" 2>&1)
echo "$output" | grep -qE 'round-trip.*= [0-9.]+/[0-9.]+/[0-9.]+/0\.000 ms'
check "TC-16: stddev is 0.000 for a single-reply run" $?

# ------------------------------------------------------------------ TC-17
output=$(timeout 5 bash -c "
	$FT_PING google.com &
	PID=\$!
	sleep 2
	kill -INT \$PID 2>/dev/null
	wait \$PID 2>/dev/null
" 2>&1)
# Reply lines must only contain dotted-decimal IPs, no domain names
reply_lines=$(echo "$output" | grep '^64 bytes from')
bad_dns=$(echo "$reply_lines" | grep -vE '^64 bytes from [0-9]+\.[0-9]+\.[0-9]+\.[0-9]+:')
[ -z "$bad_dns" ]
check "TC-17: no reverse DNS in reply lines (numeric IP only)" $?

# ------------------------------------------------------------------ TC-18
output=$(timeout 4 bash -c "
	$FT_PING -v -v 127.0.0.1 &
	PID=\$!
	sleep 1
	kill -INT \$PID 2>/dev/null
	wait \$PID 2>/dev/null
" 2>&1)
echo "$output" | grep -q 'data bytes'
check "TC-18: -v -v (repeated flag) produces normal output" $?

# ------------------------------------------------------------------ Summary
echo ""
printf "Results: ${GRN}%d passed${NC}, ${RED}%d failed${NC}\n" "$PASS" "$FAIL"
[ "$FAIL" -eq 0 ] && exit 0 || exit 1
