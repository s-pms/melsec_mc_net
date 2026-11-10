#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
test_dir=$(mktemp -d)
trap 'rm -rf "$test_dir"' EXIT HUP INT TERM
sources=$(find melsec_mc_net -maxdepth 1 -name '*.c' ! -name main.c)
${CC:-gcc} -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie \
    -Imelsec_mc_net tests/test_binary_reply.c $sources -pthread -o "$test_dir/test_reply"
"$test_dir/test_reply" "$@"
