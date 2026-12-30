#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
umask 077
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
g++ -std=c++17 -O2 display/kmdod43/test_panel.cpp -o "$tmp/panel"
"$tmp/panel"
bash display/kmdod43/build.sh
bash gpu155/panel/build.sh
if [[ ${1:-} == --legacy ]]; then bash display/runtime/build.sh; fi
