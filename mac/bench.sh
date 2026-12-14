#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
sources=(Sources/{Events,Protocol,Device,Quota,CodexClient}.swift Bench/main.swift)
target=.build/cael-bench
mkdir -p .build
for src in "${sources[@]}" bench.sh; do
    if [[ ! -x "$target" || "$src" -nt "$target" ]]; then
        tmp="$(mktemp -d .build/bench-XXXXXX)"
        trap 'rm -rf "$tmp"' EXIT
        xcrun swiftc "${sources[@]}" -o "$tmp/bin" >&2
        mv "$tmp/bin" "$target"
        rmdir "$tmp"
        trap - EXIT
        break
    fi
done
exec "$target" "$@"
