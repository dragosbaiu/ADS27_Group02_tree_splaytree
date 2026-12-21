# Splay Tree – Sleator & Tarjan (1985)

Group 02 – Algorithms and Data Structures, Part I, University of Trento, 2026/27

## Members
- Francesco Gissara
- Dragos Baiu

## Algorithm
Splay tree, from D. D. Sleator and R. E. Tarjan, "Self-Adjusting Binary Search Trees",
Journal of the ACM 32(3):652–686, 1985. https://doi.org/10.1145/3828.3835

Implementation of the splay tree in C++20, following the original paper, with tests and benchmarks.
The analysis and the history of the algorithm are in REPORT.md.

## Requirements
- Linux (or WSL2 on Windows), with `make` and g++ 12 or newer.
  Leak detection in `make asan` does not work on macOS.
- For the plots only: Python 3 with pandas and matplotlib
  (on Ubuntu: `sudo apt install python3-pandas python3-matplotlib`).

## Build and test
```bash
make test     # build with -std=c++20 -O2 -Wall -Wextra -Werror and run all tests
make asan     # same tests with AddressSanitizer (memory errors and leaks)
make clean    # remove build/
```
Both test commands exit with a non-zero status if any check fails.

## Benchmarks
```bash
./scripts/run_benchmarks.sh      # takes a few minutes
python3 scripts/plot_results.py
```
The first command rebuilds the benchmark from scratch, runs every structure
and workload, and writes `results/bench.csv` and `results/environment.txt`
(CPU, OS, compiler, commit). The second makes the plots in `results/plots/`
from the CSV. The files in `results/` are from the run described in
REPORT.md; running the script again overwrites them. Timings depend on the
machine, but with the same seeds the comparison and rotation counts should
be the same.

`make bench` builds the benchmark and prints the CSV to the terminal instead.

## Effort division
The group has two members.

**Dragos Baiu**
- Implementation (`include/`, `src/`): `Node` and `SearchTree` class, rotations,
  splay, insert, find, iterative inorder, iterative clear and destructor, tree metrics.
- Tests (`tests/`): test setup and edge cases, invariant checker and random tests,
  one test per rotation case, test with 1e6 sorted keys.
- Build: Makefile with the course flags, AddressSanitizer target.
- Notes and report: notes on splaying and updates (`docs/notes/`), pseudocode for
  splay, access and insert, ambiguities and our choices, terminology and curiosities.

**Francesco Gissara**
- Project structure and `ADS_metrics.hpp` in the repository.
- Benchmarks (`bench/`, `scripts/`, `results/`): benchmark program, plain BST and
  `std::map` baselines, uniform, sorted, Zipf and working set workloads, script to
  run everything, plots.
- Report: sources, authors and context, what existed before, amortized analysis,
  theorems and worst case, variants and open problems, implementation choices,
  testing, experiment setup, results, practical costs, real-world uses.

## Repository layout
- `include/`, `src/`: the splay tree (`SearchTree`) and the metrics header
- `tests/`: unit, random and large tests
- `bench/`: benchmark program and the two baselines (plain BST, `std::map` wrapper)
- `scripts/`: benchmark and plotting scripts
- `results/`: benchmark data and plots
- `docs/`: sources and notes on the paper
- `REPORT.md`: the report
