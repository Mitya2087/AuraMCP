#!/usr/bin/env bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="$ROOT_DIR/build"

echo ">> Building and testing..."

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

cmake ..
cmake --build .

if [[ -f "mcp_tests" ]]; then
    echo ">> Running tests..."
    ./mcp_tests
else
    echo ">> Warning: mcp_tests not found"
fi

echo ">> Done."