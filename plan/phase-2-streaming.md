# Phase 2 — CPU refactor: streaming crossings

| Field        | Value                                                        |
|--------------|--------------------------------------------------------------|
| Status       | not started                                                  |
| Model rec    | Opus 4.7                                                     |
| Requires     | Phase 1                                                      |
| Produces     | a CPU code path that emits depth-crossings online (no full event list) |
| Next phase   | Phase 3                                                      |
| Est. effort  | 1 week                                                       |

## Goal

Remove the dependency on building a full `std::vector<Event>` per
trajectory. Crossings should stream out of `ParticleTrack` as they
happen. This is a CPU-only win **and** a prerequisite for the GPU port.

## Why Opus 4.7

This is a real refactor that must preserve all of the existing
semantics — per-ring weight sums, per-ring saved-sample quotas, the
initial-pass without scatterings, the `Trajectory_Type` classification.
Easy to subtly break.

## Tasks

### 1. Define the sink interface

```cpp
struct CrossingEmit {
    double  time;
    Eigen::Vector3d position;
    Eigen::Vector3d velocity;
    double  weight;     // computed from speed_ratio
    int     ring;       // resolved via RingIndex()
};

struct TrackSummary {
    int  scatter_count;
    int  trajectory_type; // 1, 2, 3 as today
    int  crossing_count;
    bool reached_vcut;
};

template <class Sink>
TrackSummary ParticleTrackStream(double mX, double sigman0, Event ic,
                                 double vcut, std::mt19937& PRNG, Sink&& sink,
                                 double rFinal = 1*km);
```

The sink receives one `CrossingEmit` per crossing, in trajectory order.

### 2. Implement the streaming variant

- [ ] Port the existing `ParticleTrack` body into `ParticleTrackStream`.
- [ ] Track the previous and current event (just two `Event`s, no vector)
      to compute crossings on the fly. The geometry is the same as in
      `Trajectory::DepthCrossing` today — solve the quadratic between
      consecutive points.
- [ ] Resolve `RingIndex` and `DataWeight` inline at emit time so the
      sink already gets ring + weight.
- [ ] Don't lose the surface-entry / surface-exit / "final point past
      Earth" Event sequence behaviour.

### 3. Wire it into `main.cpp`

- [ ] Write two sinks:
  - **Production sink** — does what the current loop does: increments
    `Local_N`, `Local_W`, `Local_Wsq`; writes velocity/weight to the
    per-ring `MPI_File`s up to `Local_SampleSize_Velocity`.
  - **Validation sink** — also collects the full crossing list so the
    old `DepthCrossing()`-based path can be diff'd against it.
- [ ] Keep the old `ParticleTrack` + `DepthCrossing` path behind a compile-
      time flag (`#ifdef LEGACY_TRACK`) so both can be built and compared.
- [ ] Apply the same refactor to the **initial pass** at `main.cpp:140`
      (the no-scattering / no-form-factor run that fills `Global_W0`).

### 4. Validate

- [ ] Build both legacy and streaming binaries.
- [ ] Run Phase 0 benchmark grid with Phase 1 seed config.
- [ ] Compare:
  - ring densities ρ(θ): equal to ≤ floating-point noise.
  - per-ring weight sums and squared weight sums: equal.
  - `Global_Counter_Scatterings`, `Free`, `vCutoff`, `Crossings`: equal.
  - saved velocity/weight files: byte-identical when seeded the same.
- [ ] Time both. Streaming should be ≥ legacy in throughput. If slower,
      figure out why before continuing (likely cache or branch
      pessimization).

## Acceptance criteria

- All four equality checks above pass on all four benchmark configs.
- Streaming wall time ≤ legacy wall time on the representative config.
- Code compiles cleanly without `#ifdef LEGACY_TRACK`; legacy path can
  later be deleted.

## Outputs

_Fill in as the phase runs._

- Sink header file: …
- `ParticleTrackStream` definition: …
- Validation diff results (per config): …
- Streaming vs legacy wall time delta: …

## Log

- _date · what happened_
