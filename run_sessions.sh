#!/usr/bin/env bash
set -euo pipefail
count=${1:-20}
first_seed=${2:-1}
if ! [[ $count =~ ^[1-9][0-9]*$ && $first_seed =~ ^[0-9]+$ ]]; then
  echo 'Usage: bash run_sessions.sh [sessions=20] [first_seed=1]' >&2; exit 1
fi
cd "$(dirname "$0")"
for ((i=1; i<=count; ++i)); do
  seed=$((first_seed+i-1))
  printf '\n=== Spiel %d/%d | Seed %d ===\n' "$i" "$count" "$seed"
  ./poker 0 "$seed" --quiet | awk '/^=== Session after / { show=1 } show { print }'
done
