# Market Data Merger

A high-performance C++ solution to the classic HFT infrastructure problem: merge 10,000+ per-symbol market data files (100GB+ total) into a single chronologically sorted file — efficiently.

## Problem Statement

A market data vendor provides one file per equity symbol (~10,000 files). Each file is pre-sorted by timestamp. The goal is to produce a single merged file, globally sorted by timestamp, with alphabetical symbol ordering as a tiebreaker for simultaneous timestamps. The total data volume exceeds 100 GB, so in-memory loading is not viable.

## Solution: Multi-Threaded K-Way Merge

The core algorithm is a **k-way merge** using a **min-heap (priority queue)**:

```
┌─────────────────────────────────────────────────────────────────┐
│  Phase 1 — Initial Load                                         │
│  Spawn k threads, each reading `chunkSize` lines from one file  │
│  → push all records into shared min-heap                        │
├─────────────────────────────────────────────────────────────────┤
│  Phase 2 — Drain & Refill loop                                  │
│  Pop `chunkSize` smallest records from heap → write to output   │
│  For each drained symbol: spawn thread to refill from that file │
│  Repeat until all files reach EOF and heap is empty             │
└─────────────────────────────────────────────────────────────────┘
```

### Complexity Analysis

| Dimension | Value |
|-----------|-------|
| **Time** | O(N log k) — each of N records is pushed/popped once from a heap of size ≤ k·chunkSize |
| **Space** | O(k · chunkSize) — at most k·chunkSize records in RAM at any point |
| **File handles** | At most k open simultaneously — respects OS limits (Windows: ~2048, optimal: <100) |

### Why Timestamps as `std::string` Work

Input timestamps are formatted as `YYYY-MM-DD HH:MM:SS.mmm`. Because the most-significant time components are leftmost, **lexicographic (string) ordering is equivalent to chronological ordering** — no numeric parsing required.

## Project Structure

```
MarketDataMerger/
├── include/
│   ├── FileManager.h          # Singleton tracking per-symbol read state
│   ├── MarketData.h           # MarketData struct + min-heap comparator
│   └── MarketDataReader.h     # k-way merge engine interface
├── src/
│   ├── FileManager.cpp        # FileManager implementation
│   ├── MarketDataReader.cpp   # Core merge logic (multi-threaded)
│   └── main.cpp               # CLI entry point
├── test/
│   └── test_market_data_merger.cpp  # Functional correctness tests
├── trading_data_files/        # Sample input: 100 symbols × 1,000 records each
├── Makefile
└── .gitignore
```

## Build

Requires: C++17, `g++`, `make`

```sh
make
```

Produces:
- `bin/market_data_merger` — main binary
- `bin/test_market_data_merger` — test binary

Clean build artifacts:
```sh
make clean
```

## Usage

```sh
./bin/market_data_merger <chunkSize> <k> <outputFile> <inputFolder>
```

| Argument | Description |
|----------|-------------|
| `chunkSize` | Records read per file per chunk. Larger = faster I/O, more RAM usage. |
| `k` | Max concurrent reader threads. Keep ≤ 100 to respect file descriptor limits. |
| `outputFile` | Path for the merged output file. |
| `inputFolder` | Directory containing per-symbol `.txt` files. |

### Example

```sh
./bin/market_data_merger 1000 99 output.txt ./trading_data_files
```

### Output Format

```
Symbol, Timestamp, Price, Size, Exchange, Type
SYM_000001, 2024-01-01 09:30:00.001, 150.25, 100, NYSE, Q
SYM_000003, 2024-01-01 09:30:00.001, 75.10, 200, NASDAQ, T
SYM_000002, 2024-01-01 09:30:00.002, 320.00, 50, NYSE, Q
...
```

## Testing

The test suite validates two properties on the included 100-symbol dataset (100 files × 1,000 records = 100,000 total records):

1. **Completeness**: Output contains exactly 100,001 lines (header + all records)
2. **Sort correctness**: Every consecutive pair of records satisfies timestamp ≤ next timestamp, with alphabetical symbol order for ties

```sh
# Run from the MarketDataMerger/ directory
./bin/test_market_data_merger
```

Expected output:
```
All tests passed!
```

## Key Design Decisions

- **Singleton FileManager**: Provides a single source of truth for per-symbol file positions across all threads. The map is fully pre-populated before any threads spawn, ensuring reference validity with no risk of reallocation.
- **Chunked I/O**: File position is persisted via `std::streampos` after each chunk, allowing reads to resume without re-scanning from the beginning.
- **Bounded concurrency**: Processing files in batches of `k` threads prevents exceeding OS file descriptor limits while maximizing parallelism.
