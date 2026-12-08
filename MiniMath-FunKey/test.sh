#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
BIN=$(mktemp)
trap 'rm -f "$BIN"' EXIT
gcc -O2 -std=c99 engine.c cli.c -lm -o "$BIN"
check() { local got; got=$("$BIN" "$1"); if ! grep -Fq "$2" <<<"$got"; then echo "FAIL: $1 => $got"; exit 1; fi; echo "PASS: $1"; }
check 'solve 2sin(x)^2=1 on [0,2*pi)' '4 real solutions:'
check 'solve sin(2x)=0 on [0,2*pi)' 'x = 3*pi/2'
check 'solve sin(x)=1/2' 'x = 5*pi/6 + 2*pi*n'
check 'solve cos(x)=-sqrt(2)/2 on [0,2*pi)' 'x = 5*pi/4'
check 'solve tan(x)=1 on [0,2*pi)' 'x = 5*pi/4'
check 'solve sin(x)=0 on [0,2*pi]' '3 real solutions:'
check 'solve x^2-5x+6=0' 'x = 3'
check 'solve 2x+5=15' 'x = 5'
check 'solve sin(x)=3' 'No real solutions.'
check 'solve sin(x)=cos(x)' 'I cannot solve'
check 'solve sin(x)=1/2 on [0,360) in degrees' 'x = 150'
check 'solve sin(x)=1/2 on [0,pi/6)' 'No solutions'
printf 'let a=3\nsolve a*x=12\n' | "$BIN" | grep -F 'x = 4'
echo 'PASS: stored numeric variable'
