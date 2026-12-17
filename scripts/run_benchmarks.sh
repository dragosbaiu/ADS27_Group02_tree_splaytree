#!/usr/bin/env bash
# Builds and runs all benchmarks. Output:
#   results/bench.csv        one row per structure/workload/n/repeat/phase
#   results/environment.txt  CPU, OS, compiler, commit, date
set -euo pipefail

# Run from the repository root, wherever the script is called from.
cd "$(dirname "$0")/.."
mkdir -p results

echo "Building..."
make clean
make build/bench

echo "Recording environment..."
{
    echo "date:     $(date -u '+%Y-%m-%d %H:%M:%S UTC')"
    echo "commit:   $(git rev-parse --short HEAD 2>/dev/null || echo unknown)"
    echo "cpu:      $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2 | sed 's/^ //')"
    echo "cores:    $(nproc)"
    echo "memory:   $(grep -m1 MemTotal /proc/meminfo | awk '{printf "%.1f GB", $2/1024/1024}')"
    echo "os:       $(grep -m1 PRETTY_NAME /etc/os-release | cut -d= -f2 | tr -d '"')"
    echo "kernel:   $(uname -sr)"
    echo "compiler: $(g++ --version | head -n1)"
    echo "flags:    $(make -s -p -n 2>/dev/null | grep -m1 '^CXXFLAGS' | cut -d= -f2- | sed 's/^ //')"
} > results/environment.txt
cat results/environment.txt

echo "Running benchmarks (this takes a few minutes)..."
./build/bench > results/bench.csv

echo "Done: $(($(wc -l < results/bench.csv) - 1)) rows in results/bench.csv"