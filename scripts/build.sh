#!/usr/bin/env bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="$ROOT_DIR/build"

echo ">> Building..."

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# CMake configure (быстро, если кэш на месте)
cmake ..

# Сборка (только изменённые файлы)
cmake --build .

echo ">> Done."