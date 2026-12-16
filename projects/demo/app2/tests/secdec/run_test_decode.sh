#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(dirname -- "${BASH_SOURCE[0]}")"
ROOT_DIR="$(git -C "${SCRIPT_DIR}" rev-parse --show-toplevel)"

rm "/tmp/test" || true
gcc -std=gnu2x -Wall -Wextra -I"$ROOT_DIR/lib/include" \
	"$SCRIPT_DIR/decode.c" \
	"$ROOT_DIR/projects/demo/app2/secdec.c" \
	-o "/tmp/test"
"/tmp/test"