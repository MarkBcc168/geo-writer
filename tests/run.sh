#!/bin/sh
set -eu
tmp=$(mktemp -d)
cleanup() {
    if [ $? -ne 0 ] && [ -f "$tmp/log" ]; then
        tail -20 "$tmp/log" >&2
    fi
    rm -rf "$tmp"
}
trap cleanup EXIT
"${CXX:-c++}" -std=c++20 tests/linear.cpp -o "$tmp/linear"
"$tmp/linear"

check_proofs() {
    ./geo-writer "$1" >"$tmp/out"
    if grep -Eq 'NOT PROVED|MISMATCH' "$tmp/out"; then
        cat "$tmp/out"
        exit 1
    fi
    test "$(grep -c ' PROVED$' "$tmp/out")" = "$(grep -c '^prove ' "$1")"
}
reject() {
    if ./geo-writer >"$tmp/out" 2>&1; then
        echo "Unexpected success"
        exit 1
    fi
    grep -q 'error:' "$tmp/out"
}

for suite in proof recovery antipode arc_midpoint configurations generation report generalizations rewrites parameters tangency; do
    echo "Testing $suite"
    ( set -x; . "tests/$suite.sh" ) 2>"$tmp/log"
done
echo 'All tests passed'
