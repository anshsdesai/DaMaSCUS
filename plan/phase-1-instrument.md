# Phase 1 — Instrument the CPU code

| Field        | Value                                                        |
|--------------|--------------------------------------------------------------|
| Status       | not started                                                  |
| Model rec    | Sonnet 4.6                                                   |
| Requires     | Phase 0                                                      |
| Produces     | per-trajectory side-channel logs; per-phase timing CSVs; scatter histograms |
| Next phase   | Phase 2 (only if trajectory loop is the bottleneck)          |
| Est. effort  | 2–4 days                                                     |

## Goal

Make the CPU code self-measuring and deterministic. This is the phase
that answers "is the GPU port even attacking the right bottleneck?"

## Why Sonnet 4.6

Light, careful C++ edits scattered across `main.cpp`, `Trajectory_Simulation.cpp`,
and `PREM.cpp`. No architectural decisions, but enough surface area
that a strong model is worth it.

## Tasks

### 1. Deterministic seeding

- [ ] Add a `Seed` config option (read in `Read_Config_File`).
- [ ] In `main.cpp:102–103`, use the config seed if present; otherwise fall
      back to `std::random_device`.
- [ ] Per-rank seed: derive `seed_for_rank = base_seed XOR myRank` so each
      MPI rank gets a distinct, deterministic stream.
- [ ] Echo the actual seed used into the logfile and into the per-rank
      stdout banner.

### 2. Per-trajectory side-channel

- [ ] In `Trajectory_Simulation.cpp::ParticleTrack`, return (or write through
      a sink) a small `TrackSummary { scatter_count, trajectory_type,
      crossings, reached_vcut, wall_us }`.
- [ ] In `main.cpp` near the hot loop at line 264, open a per-rank binary
      file `track_summary.<rank>` and append one record per trajectory.
- [ ] Cost target: <2% wall-time overhead on the representative
      benchmark. If higher, switch to an in-memory buffer flushed
      periodically.

### 3. Per-phase timers

- [ ] Add thin scoped-timer macros (or `high_resolution_clock` pairs)
      around:
  - `GenerateIC` (`main.cpp:23`)
  - `ParticleTrack`
  - inside `ParticleTrack`: `FreePathVector`, `ScatterNucleus`, `Scatter`,
    `Sample_Scattering_Angle` (with form-factor label)
  - inside `FreePathVector`: Newton iteration count (just count, no per-iter timer)
  - `Trajectory::DepthCrossing`
  - the MPI writes at `main.cpp:301–302`
- [ ] Accumulate into per-rank tallies, write summary at the end of the
      run.

### 4. Re-run benchmarks + produce plots

- [ ] Re-run the Phase 0 benchmark grid with instrumentation on, same
      seeds.
- [ ] Confirm density outputs are bit-identical to Phase 0 (with the same
      seed) — if not, the instrumentation has perturbed something.
- [ ] Write a small Python notebook (or extend `damascus_helper.py`)
      that ingests the side-channel + timers and produces:
  - Scatter-count histogram per case: mean, median, p90, p99, p99.9, max.
  - Wall-time breakdown pie / bar.
  - Per-ring saved-sample fill-curve over time (do any rings starve?).
  - Newton iterations: mean, max, distribution.

## Acceptance criteria

- Density outputs reproduce Phase 0 bit-for-bit when given the Phase 0
  seed.
- The three (or four) plots exist under `plan/outputs/phase-1/<case>/`.
- A short markdown answer (≤200 words) at the bottom of **Outputs**
  states: which phase dominates wall time, what the scatter-count tail
  looks like, and whether any rings starve.

## Stop / go gate

After this phase, decide:

- **Continue to Phase 2** if `ParticleTrack` + crossing emission is
  ≥70 % of wall time.
- **Re-scope** if the dominant cost is MPI I/O, ring quota starvation,
  or analysis post-processing. A GPU port doesn't attack those.

## Outputs

_Fill in as the phase runs._

- Configured-seed flag landed at: …
- track_summary record layout: `(uint32, uint8, uint16, uint8, uint32)`
  bytes — confirm and document.
- Low-σ wall-time breakdown: …
- Representative wall-time breakdown: …
- Traffic-jam wall-time breakdown: …
- Scatter histogram (representative): median = …, p99 = …, p99/median = …
- Gate decision: continue / re-scope / stop

## Log

- _date · what happened_
