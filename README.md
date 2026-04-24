# Project 1: Cache Emulator
**MPCS 52018 - Spring 2026**
**Author: Gulesh Shukla**

## Overview
A CPU cache emulator that simulates a configurable memory hierarchy and 
measures cache performance (hits, misses, instruction counts) for three 
algorithms: DAXPY, matrix-matrix multiply, and blocked matrix-matrix multiply.

## Compile
```bash
make
```
Produces the `cache-sim` executable.

## Run
```bash
./cache-sim [options]
```

| Option | Description | Default |
|--------|-------------|---------|
| `-c`   | Cache size in bytes | 65536 |
| `-b`   | Block size in bytes | 64 |
| `-n`   | N-way associativity (`-n 1` = direct-mapped) | 2 |
| `-r`   | Replacement policy: `LRU`, `FIFO`, `random` | LRU |
| `-a`   | Algorithm: `daxpy`, `mxm`, `mxm_block` | mxm_block |
| `-d`   | Matrix/vector dimension | 480 |
| `-f`   | Blocking factor (`mxm_block` only) | 32 |
| `-p`   | Print the result vector/matrix after emulation | off |
| `-m`   | Enable two-level cache hierarchy | off |

**Example:**
```bash
./cache-sim -a mxm_block -d 400 -n 16 -f 8
```

## Implementation

### Memory Hierarchy
- **RAM** (`ram.c`): Flat array of `DataBlock`s sized to hold exactly the 
  data structures for the chosen algorithm (3 vectors for DAXPY, 3 n×n 
  matrices for MXM).
- **Cache** (`cache.c`): N-way set-associative; supports direct-mapped (n=1) 
  and fully associative (n=total blocks). Each `CacheLine` holds a `DataBlock`,
  a tag, a valid bit, and LRU/FIFO counters.
- **Address** (`address.c`): Decodes a raw 32-bit address into tag, index, 
  and offset via bit-masking.

### CPU Operations (`cpu.c`)
- `load_double`: Checks cache; on hit updates LRU counter and returns value; 
  on miss fetches block from RAM, evicts a victim via the replacement policy, 
  installs the new block, and returns the value.
- `store_double`: Write-through to RAM on every store; write-allocate on miss 
  (block is fetched into cache before writing).
- `add_double` / `mult_double`: Floating-point arithmetic with instruction 
  counting.
- `find_victim`: Prefers invalid lines (cold miss); otherwise applies LRU 
  (minimum `lru_counter`), FIFO (minimum `fifo_counter`), or random eviction.

### Algorithms (`algorithms.c`)
- `run_daxpy`: Computes `C = D*A + B` (D=3) for vectors of length `dim`.
- `run_mxm`: Standard triple-loop matrix-matrix multiply C = A×B.
- `run_mxm_block`: Tiled matrix-matrix multiply using `blocking_factor`.

All three algorithms initialize their data structures in RAM via `store_double` 
before running.

### Two-Level Cache (`-m` flag)
When enabled, L1 misses are forwarded to a fixed L2 cache (128 KB, 8-way, 
64-byte blocks, LRU) before accessing DRAM. L2 hits are promoted to L1. 
L2 evictions invalidate the corresponding L1 line to maintain inclusivity.

### Testing
Test scripts in `scripts/` were used to verify functional correctness of 
the emulator across standard inputs.

## Shortcomings
- Only three fixed algorithms are supported; custom workloads cannot be added.
- All matrix values are generated internally; user-provided input is not supported.
- `DataBlock` is hardcoded to store `double` values only.
- Every memory access is counted as one clock cycle regardless of cache level.
- Fully associative configurations are slow for large cache sizes as lookup 
  time scales linearly with block count.
- Two-level cache parameters (L2 size, associativity, block size, policy) 
  are fixed and not configurable via command-line flags.
- No edge case testing was performed (e.g., dimension=1, non-power-of-2 
  cache sizes).
- Write-through policy between cache levels was not explicitly verified 
  against theoretical behavior.
- See the report for full details.