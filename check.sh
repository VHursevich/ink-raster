#!/bin/sh
set -eu
out=$(printf 'P2\n# two tones\n2 2\n10\n0 10 10 0\n' | ./ink-raster)
test "$out" = "$(printf 'P1\n2 2\n1 0\n0 1')"
test "$(printf 'P2 4 1 10 5 5 5 5' | ./ink-raster | tail -1)" = "0 1 0 1"
if printf 'P2 1 1 4 9' | ./ink-raster >/dev/null; then exit 1; fi
