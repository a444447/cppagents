#!/usr/bin/env bash
# Build all labs and run their tests.
#
# Usage:
#   scripts/run_all_tests.sh              # all labs
#   scripts/run_all_tests.sh lab00        # only lab00
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO_ROOT"

LAB="${1:-}"
BUILD_DIR="build"

if [[ -n "$LAB" ]]; then
    cmake -B "$BUILD_DIR" -S . -DCPPAGENTS_LAB="$LAB"
else
    cmake -B "$BUILD_DIR" -S .
fi

cmake --build "$BUILD_DIR" --parallel
ctest --test-dir "$BUILD_DIR" --output-on-failure