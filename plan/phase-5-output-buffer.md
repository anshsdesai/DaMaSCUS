# Phase 5 — GPU crossing buffer + host drain

| Field        | Value                                                        |
|--------------|--------------------------------------------------------------|
| Status       | not started                                                  |
| Model rec    | Sonnet 4.6                                                   |
| Requires     | Phase 4                                                      |
| Produces     | a faithful single-GPU simulator that writes the same per-ring velocity/weight files as the CPU build |
| Next phase   | Phase 6                                                      |
| Est. effort  | 1 week                                                       |

## Goal

Turn the Phase 4 prototype into a full simulator by adding the
depth-crossing pipeline: device-side buffer, host drain, and per-ring
quota preservation. Also extend coverage to the remaining form factors
and the SRDM halo.

## Why Sonnet 4.6

Pattern-following implementation: atomic-append buffer, pinned-memory
DMA, batch draining. Standard GPU plumbing — no new architectural
choices once the design is fixed.

## Tasks

### 1. Device-side crossing buffer

- [ ] Allocate a fixed-size device buffer of `CrossingEmit` records.
      Sized so a typical kernel launch can fill ≤ 50 % of it.
- [ ] Per-thread, emit crossings via `atomicAdd` on a global write
      index. Cap-check before writing.
- [ ] If the buffer fills mid-launch: set an overflow flag, return,
      relaunch with a larger buffer or with fewer trajectories per
      launch.

### 2. Host drain

- [ ] After each kernel launch, `cudaMemcpy` the buffer prefix back to
      pinned host memory.
- [ ] On the host: bin crossings by ring, update `Local_N` / `Local_W` /
      `Local_Wsq`, write to per-ring `velocity.*` / `weights.*` files
      using the same format as today (so existing analysis tooling works).
- [ ] Respect the per-ring quota at `main.cpp:293`: only save velocity
      samples up to `Local_SampleSize_Velocity`. **All** crossings still
      contribute to the weight sums.

### 3. Loop until quota met

- [ ] Outer host-side loop launches batches until every ring has its
      quota of saved velocity samples (mirror the existing while loop at
      `main.cpp:264`).
- [ ] Track which rings are starved and bias the next launch's seed
      offset accordingly — or just accept some extra trajectories
      (probably fine for the prototype).

### 4. Extend form-factor and halo coverage

- [ ] Add device-side specialisations for `HelmApproximation`,
      `ChargeScreening`, and `LightMediator`, using the Phase 3
      `FFContext` strategy.
- [ ] Add the SRDM halo: copy `GlobalSRDMFlux` arrays to device-side
      tables, implement `SRDMSpeedSample` and `SRDMInitialCondition` on
      device, switch `RingIndex` to the `SRDMRing` version when the
      halo model is `SRDMBeam`.

### 5. Validation

- [ ] Re-run the Phase 0 benchmark grid (all configs) on GPU.
- [ ] Per case, compare ring densities ρ(θ), weight sums, scatter
      histograms, crossing counts against the Phase 2 streaming CPU
      output. Same statistical tolerance as Phase 4.
- [ ] Confirm the velocity / weight binary files are usable by the
      existing analyser without modification.

## Acceptance criteria

- All Phase 0 benchmark configs validate statistically.
- Output file format byte-compatible with current CPU build (consumed
  by `DaMaSCUS-Analyzer` without change).
- No crossing buffer overflow in normal operation; documented
  fall-back if it happens.

## Outputs

_Fill in as the phase runs._

- Crossing buffer size chosen: … records (bytes: …)
- Drain pattern: synchronous / pinned async / cuda stream …
- Validation results per config: …
- Throughput per config: …

## Log

- _date · what happened_
