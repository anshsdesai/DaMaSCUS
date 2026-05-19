# Phase 4 — One-file CUDA/HIP prototype

| Field        | Value                                                        |
|--------------|--------------------------------------------------------------|
| Status       | not started                                                  |
| Model rec    | Opus 4.7                                                     |
| Requires     | Phase 3                                                      |
| Produces     | a single `.cu` (or `.hip.cpp`) that runs N trajectories on one GPU and validates against CPU |
| Next phase   | Phase 5                                                      |
| Est. effort  | 1–2 weeks                                                    |

## Goal

Prove the physics ports to the GPU. Speed is a secondary concern at this
stage — the deliverable is **statistical agreement with the CPU baseline
on `FormFactor == "None"` and the standard halo model**, plus a first
measurement of single-GPU vs single-CPU-core throughput.

## Why Opus 4.7

First contact with the GPU code generator and physics device-side. Many
small choices that compound. Easy to get a fast wrong answer.

## Scope — what's in / out

In:
- `FormFactor == "None"` only.
- Standard halo (not SRDM).
- Fixed number of trajectories, no per-ring quota logic.
- One GPU, one CPU process, no MPI.
- One summary record per trajectory written back to host. No velocity
  files yet (Phase 5).

Out:
- Helm / ChargeScreening / LightMediator (Phase 3 enables these but
  validate them in Phase 5).
- SRDM halo.
- MPI.
- Performance tuning (Phase 6).

## Tasks

### 1. Build glue

- [ ] Add a `.cu` source under `src/simulation/gpu/` (or similar).
- [ ] Extend the Makefile: `nvcc` rule for `.cu`, link with
      existing `mpic++`-compiled objects.
- [ ] CMake conversion is optional; if you go that way, do it now while
      the surface is small.

### 2. Device-side primitives

- [ ] `struct vec3 { double x, y, z; };` with `__host__ __device__`
      operators. ~40 lines, no Eigen on device.
- [ ] Philox4x32 (cuRAND) RNG state per thread, seeded as
      `(global_seed, trajectory_index)`. Wrap `ProbabilitySample`,
      `ThetaSample`, `PhiSample`, `MaxwellSample` as `__device__`
      functions.
- [ ] PREM coefficient tables (`PREM_Radii`, `a..d`, composition tables)
      copied to `__constant__` memory.
- [ ] `FFContext` (from Phase 3) initialised once on host for
      `FormFactor=="None"` and copied to `__constant__` memory too.

### 3. The kernel

- [ ] `__device__ TrackSummary particle_track(...)` — direct port of
      `ParticleTrackStream` (no Eigen, no `std::vector`, no `std::function`).
- [ ] `__global__ void simulate_kernel(uint64_t base_seed, int N, ...,
      TrackSummary* out)` — one thread = one trajectory; thread `i`
      writes its summary to `out[i]`.
- [ ] No depth-crossing recording yet: that's Phase 5. The summary
      already contains scatter count, type, crossing count.

### 4. Host driver

- [ ] Small `main_gpu.cpp` (or extend the existing simulation main with
      a flag) that:
  1. Reads the config.
  2. Initialises PREM and `FFContext` on host.
  3. `cudaMemcpyToSymbol` the constants.
  4. Launches the kernel.
  5. `cudaMemcpy` the summary buffer back.
  6. Writes the summaries in the same binary format as Phase 1's
     `track_summary.<rank>` file.

### 5. Validation

- [ ] Run CPU and GPU on the **low-σ / `None`** benchmark with N = 100k
      trajectories. Same `base_seed`.
- [ ] Compare distributions, not bytes:
  - scatter_count: KS test or Chi² between CPU and GPU histograms.
  - trajectory_type fractions: ≤ 1σ Poisson agreement per bin.
  - crossing_count: same.
- [ ] Repeat at N = 1M to confirm convergence.

### 6. First throughput measurement

- [ ] Wall time / N for CPU (1 core) vs GPU on the same case.
- [ ] Wall time / N for CPU (full MPI node) vs GPU.
- [ ] Record device name, fp64 rate spec, driver / CUDA / nvcc versions.

## Acceptance criteria

- KS / Chi² statistical agreement at N = 1M between CPU and GPU on the
  three summary distributions.
- Some speedup over one CPU core (any factor is fine; the value goes
  into Phase 8's decision).
- Build cleanly with both CUDA and CPU-only configurations.

## Outputs

_Fill in as the phase runs._

- Device used: …
- CUDA / driver versions: …
- N = 1M validation p-values: scatter_count = …, type = …, crossings = …
- CPU-1-core wall time @ N=1M: …
- GPU wall time @ N=1M: …
- Speedup vs 1 core: …× · Speedup vs full MPI node: …×
- Major surprises: …

## Log

- _date · what happened_
