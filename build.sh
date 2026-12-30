#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
umask 077
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
g++ -std=c++17 -O2 tests/test_panel.cpp -o "$tmp/panel"
"$tmp/panel"
bash driver/build.sh
