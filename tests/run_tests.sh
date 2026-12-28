#!/usr/bin/env bash
# Builds the solver and checks it against real in-game scores and hand-calculated rules (1 point tolerance for rounding).
set -u
cd "$(dirname "$0")"
bin="$(mktemp -d)/balatro_solver"
"${CXX:-c++}" -O2 -std=c++17 -pthread -o "$bin" ../balatro-autoplay/scripts/balatro_solver.cpp || exit 1
pass=0; fail=0
for file in real_scores.tsv rules.tsv; do
  while IFS=$'\t' read -r want args; do
    case "$want" in \#*|"") continue ;; esac
    out="$(eval "\"$bin\" score $args" 2>&1)"
    got="$(printf '%s\n' "$out" | sed -n 's/.* = \([0-9]*\)$/\1/p')"
    if [ -n "$got" ] && [ $((got - want)) -le 1 ] && [ $((want - got)) -le 1 ]; then pass=$((pass + 1))
    else fail=$((fail + 1)); echo "FAIL $file: expected $want, got: $out  ($args)"; fi
  done < "$file"
done
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
