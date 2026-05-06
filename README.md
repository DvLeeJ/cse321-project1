# CSE321 Project #1

This repository contains a C++ implementation and evaluation framework for the
three tree-based index structures required in the assignment:

- `B-tree`
- `B+-tree`
- `B*-tree`

The project uses the provided student CSV dataset, loads all records into an
in-memory array, uses `Student ID` as the search key, and uses the array index
as the `RID` (Record Identifier).

## Environment

- Language: `C++17`
- Build tools: `make` or `cmake`
- Tested compiler: `clang++`

## Build

### Recommended build

```bash
make build
```

### Alternative build

```bash
cmake -S . -B build
cmake --build build
```

If `cmake` is not available, use the provided `Makefile`.

## Quick Check

Run the self-test before experiments:

```bash
make test
```

You can also verify that the dataset is loaded correctly:

```bash
make summary
```

## Executables

After building, the main program is:

```bash
./build/cse321_project1
```

The local correctness test executable is:

```bash
./build/cse321_self_test
```

## Supported Commands

### 1. Summary

Prints a short dataset summary.

```bash
./build/cse321_project1 summary
```

### 2. Insertion experiment

Builds an empty tree, inserts all 100,000 records, and writes insertion
statistics.

```bash
./build/cse321_project1 insert btree 3
./build/cse321_project1 insert bplustree 5
./build/cse321_project1 insert bstartree 10
```

### 3. Point search experiment

Runs random point queries after building the selected tree.

```bash
./build/cse321_project1 search btree 3 10000
./build/cse321_project1 search bplustree 5 10000
./build/cse321_project1 search bstartree 10 10000
```

### 4. Range query experiment

Runs the same range query workload on the selected tree.

```bash
./build/cse321_project1 range btree 3 202000000 202100000
./build/cse321_project1 range bplustree 5 202000000 202100000
./build/cse321_project1 range bstartree 10 202000000 202100000
```

### 5. Deletion experiment

Deletes a fixed number of random keys after bulk insertion.

```bash
./build/cse321_project1 delete btree 3 2000
./build/cse321_project1 delete bplustree 5 2000
./build/cse321_project1 delete bstartree 10 2000
```

### 6. Run all default experiments

Runs the preset experiment suite for all three trees and writes CSV results.

```bash
./build/cse321_project1 all
```

## Commands Used For Reported Experiments

The report results were generated using the following workflow:

```bash
make build
make test
./build/cse321_project1 all
```

The preset suite runs insertion, point search, range query, and deletion
experiments for:

- `btree`
- `bplustree`
- `bstartree`

with the tree orders:

- `d = 3`
- `d = 5`
- `d = 10`

The workloads used in the experiments are:

- Point search: `10,000` random keys
- Range query interval: `[202000000, 202100000]`
- Deletion workload: `2,000` random deletions

## Output Files

Experimental results are written as CSV files under:

- `results/insertion/`
- `results/search/`
- `results/range_query/`
- `results/deletion/`

Each file is named by tree type and order, for example:

- `results/insertion/btree_d3.csv`
- `results/search/bplustree_d5.csv`
- `results/deletion/bstartree_d10.csv`

Each CSV file is overwritten when the same experiment is re-run, so the stored
row always reflects the most recent execution for that tree and order.

## Project Layout

```text
project/
  CMakeLists.txt
  Makefile
  README.md
  data/
    student.csv
  src/
    main.cpp
    config.h
    record.h
    csv_loader.h
    csv_loader.cpp
    tree_common.h
    metrics.h
    timer.h
    btree.h
    btree.cpp
    bplustree.h
    bplustree.cpp
    bstartree.h
    bstartree.cpp
    validator.h
    validator.cpp
    experiment.h
    experiment.cpp
    tree_factory.cpp
  tests/
    self_test.cpp
  results/
    insertion/
    search/
    range_query/
    deletion/
```

## File Roles

- `src/btree.*`: B-tree implementation
- `src/bplustree.*`: B+-tree implementation
- `src/bstartree.*`: B*-tree implementation
- `src/csv_loader.*`: CSV parsing and record loading
- `src/record.h`: student record definition
- `src/tree_common.h`: shared tree interfaces and types
- `src/experiment.*`: experiment runner and CSV output
- `src/validator.*`: structural validation helpers
- `tests/self_test.cpp`: small functional regression test

## Assignment Requirements Reflected In The Code

- `Student ID` is used as the search key.
- The in-memory array index is used as the `RID`.
- The tree order `d` is configurable.
- `B-tree` supports `search`, `insert`, and `delete`.
- `B+-tree` supports `search`, `insert`, `delete`, and `range query`.
- `B+-tree` stores actual key-RID pairs in leaf nodes and supports linked-leaf
  range traversal.
- `B*-tree` uses a redistribution-first insertion policy before fallback split
  handling.
- Experimental outputs are separated from tree implementations and saved to CSV.

## Notes

- `B-tree` and `B+-tree` currently use stricter structural validation than
  `B*-tree`.
- `B*-tree` supports the required experiment flow, but its internal validation
  is more relaxed than the other two trees. This should be kept in mind when
  interpreting its structural metrics.
- The repository intentionally includes generated CSV outputs in `results/`
  because they are part of the reported experimental evidence.
