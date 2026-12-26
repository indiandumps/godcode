#!/bin/sh
# Build beside the source in a writable, executable directory.
set -eu
cd "$(dirname "$0")"
if [ -n "${CXX:-}" ]; then
    compiler=$CXX
elif command -v c++ >/dev/null 2>&1; then
    compiler=c++
elif command -v clang++ >/dev/null 2>&1; then
    compiler=clang++
else
    echo "A C++17 compiler is required. The offline HTML explorer works without one." >&2
    exit 1
fi
if [ ! -x ./universe ] || [ universe.cpp -nt ./universe ]; then
    "$compiler" -std=c++17 -O3 -pthread universe.cpp -o universe
fi
exec ./universe "$@"
