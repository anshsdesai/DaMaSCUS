# Phase 7 — Multi-GPU via MPI

| Field        | Value                                                        |
|--------------|--------------------------------------------------------------|
| Status       | not started                                                  |
| Model rec    | Sonnet 4.6                                                   |
| Requires     | Phase 6                                                      |
| Produces     | a production build that runs across multiple GPUs (and multiple nodes) under MPI |
| Next phase   | Phase 8                                                      |
| Est. effort  | 3–5 days                                                     |

## Goal

Restore the existing MPI scaling layer on top of the single-GPU
simulator from Phase 6. One MPI rank per GPU. Each rank still does the
existing `MPI_Reduce` and `MPI_File_write` work; only the inner
trajectory loop is on the GPU.

## Why Sonnet 4.6

Integration work, not architecture. The hard MPI patterns are already in
`main.cpp:160–164`, `main.cpp:308–315`, `main.cpp:301–302`. The job is
to make them coexist with the GPU launch loop.

## Tasks

### 1. Rank → GPU mapping

- [ ] At MPI init, set `cudaSetDevice(myRank % devices_per_node)` (or use
      `CUDA_VISIBLE_DEVICES` from the launcher).
- [ ] Echo `(rank, hostname, gpu_id, gpu_name)` to the logfile so
      mis-assignments are obvious.

### 2. Per-rank workload split

- [ ] `Local_SampleSize_Velocity = ceil(Global / numprocs)` as today
      (`main.cpp:203`). Each rank's GPU launches its own batches against
      its own ring quotas.
- [ ] Per-rank base seed: `seed_for_rank = base_seed XOR myRank` (already
      established in Phase 1).

### 3. Reductions and file I/O

- [ ] After all batches finish on each GPU, perform the existing
      `MPI_Reduce`s for `Local_Counter_*`, `Local_N`, `Local_W`,
      `Local_Wsq`, `Local_N0`, `Local_W0`, `Local_W0sq`.
- [ ] Per-ring `MPI_File_write` with the existing offset scheme. The
      crossing-drain step (Phase 5) writes into these files directly.
- [ ] Confirm the velocity / weight files end up the same size and
      shape as a CPU run with the same `Global_SampleSize_Velocity`.

### 4. Backend selector

- [ ] Add a compile-time (CMake / Makefile) flag `DAMASCUS_BACKEND =
      cpu | gpu`.
- [ ] The CPU backend keeps using the Phase 2 streaming path. The GPU
      backend uses the Phase 5/6 kernels.
- [ ] Both should be buildable from the same `mpic++` invocation; only
      one is linked.

### 5. Validation

- [ ] Run the representative config on `numprocs = 1`, `4`, and a
      cluster-scale number. Densities should agree to within Poisson
      noise across all of them.
- [ ] Run with one rank on CPU backend and another on GPU backend (split
      `MPI_COMM_WORLD` by parity if you want a same-job comparison).
      Densities should agree statistically.

## Acceptance criteria

- Multi-GPU run reproduces single-GPU densities to within Poisson
  noise.
- Single binary supports both backends via build flag.
- No race conditions or deadlocks in 30 minutes of stress testing.

## Outputs

_Fill in as the phase runs._

- Rank → GPU mapping snippet: …
- Backend flag landed at: …
- Multi-GPU validation results: …
- Strong-scaling number (representative config, 1 / 2 / 4 / 8 GPUs): …

## Log

- _date · what happened_
