# Phase 6 — Profile divergence, choose load-balancing strategy

| Field        | Value                                                        |
|--------------|--------------------------------------------------------------|
| Status       | not started                                                  |
| Model rec    | Opus 4.7                                                     |
| Requires     | Phase 5                                                      |
| Produces     | profiler reports, a chosen load-balancing strategy, an implementation thereof |
| Next phase   | Phase 7                                                      |
| Est. effort  | 1–3 weeks                                                    |

## Goal

Measure how badly thread divergence is hurting the prototype, then
apply the simplest fix that closes the gap. This is the phase where the
"30 %-utilisation warp" picture in [`../gpu_refactor.html`](../gpu_refactor.html)
becomes a number on your machine.

## Why Opus 4.7

The analysis is the bulk of the work and it determines architecture
choices. The implementation that follows is mechanical, but only after
the analysis is right.

## Tasks

### 1. Profile the Phase 5 prototype

- [ ] Run under Nsight Compute (or rocprof on AMD). Capture for each of
      the four benchmark configs:
  - **Warp execution efficiency** — the central number. < 60 % means
    serious divergence; > 90 % means there's nothing to fix.
  - Branch efficiency.
  - Register pressure / occupancy.
  - Memory throughput vs roofline.
  - Atomic contention on the crossing buffer.
- [ ] Run under Nsight Systems for a timeline view. Look for stalls
      between kernel launches, host-drain bubbles, MemcpyD2H gaps.

### 2. Quantify the long-tail cost

Using Phase 1's scatter histogram + Phase 5's per-launch wall times,
estimate **wasted lane-cycles**: for each warp, lane-cycles spent idle
waiting on the longest trajectory. This is the upper bound on what a
load-balancing strategy can recover.

### 3. Choose the strategy

| If profile shows…                                | Strategy           |
|--------------------------------------------------|--------------------|
| Warp efficiency > 80 % across all configs        | Stop. Keep naive.  |
| Warp efficiency 50–80 %, with a clear long tail  | Sort + relaunch    |
| Warp efficiency < 50 % on the traffic-jam config | Persistent threads |

Record the decision in **Outputs** with the profile numbers that drove it.

### 4. Implement the chosen strategy

#### Sort + relaunch

- [ ] Every `k` propagation steps, stop the kernel, compact alive
      particles to the front of a state array (use `thrust::partition`
      or `cub::DevicePartition`), relaunch with reduced grid size.
- [ ] Tune `k`: too small → launch overhead dominates; too large →
      divergence isn't recovered.

#### Persistent threads

- [ ] Allocate a thread count sized to fill the GPU once
      (≈ SM count × max-threads-per-SM ÷ block size).
- [ ] Each thread loops: pull next trajectory index from a global
      atomic counter, simulate to completion, emit crossings, repeat.
- [ ] Use `cooperative_groups` or a simple `while (atomicAdd(&next,1)
      < total)` pattern.

### 5. Re-validate

- [ ] After the load-balancing change, the physics distributions must
      still match Phase 5's CPU baseline.
- [ ] Re-measure throughput on all four configs. Compare to Phase 5.

## Acceptance criteria

- Warp efficiency improvement documented and matched to expectation
  (rough rule: sort+relaunch should recover ~½ the wasted cycles;
  persistent threads should recover ~all of them on a heavy tail).
- No regression vs Phase 5 on the low-σ config (the easy case must not
  get slower).
- Statistical validation still passes.

## Outputs

_Fill in as the phase runs._

- Nsight Compute reports archived at: …
- Warp efficiency per config (before / after): …
- Strategy chosen: …
- Throughput per config (before / after, × CPU node): …
- Wasted-lane-cycle estimate from histogram: … %

## Log

- _date · what happened_
