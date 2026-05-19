# Phase 3 — Stateless form-factor physics

| Field        | Value                                                        |
|--------------|--------------------------------------------------------------|
| Status       | not started                                                  |
| Model rec    | Opus 4.7                                                     |
| Requires     | Phase 2                                                      |
| Produces     | `ParticleTrack` that uses no global mutable state during the hot loop |
| Next phase   | Phase 4                                                      |
| Est. effort  | 1–2 weeks                                                    |

## Goal

Eliminate the global-mutation pattern around `Update_PREM` and the
`std::function`-backed `Find_Root` call. After this phase, the entire
scattering loop reads only from per-thread / immutable state and is
safe to run concurrently across thousands of trajectories.

This is the **correctness hinge** for the GPU port.

## Why Opus 4.7

Correctness-critical, touches the physics in subtle places. The Helm /
ChargeScreening / LightMediator paths each have their own velocity
dependence that must be preserved.

## Background — what's mutable today

- `g_PREM[]` and `Scatter_Probability_Core/Mantle[]` are file-scope arrays
  in `PREM.cpp`. They are recomputed inside `Update_PREM` (`PREM.cpp:128`)
  every time `FreePathVector` is called with a non-`None` form factor
  (`PREM.cpp:327`).
- `Sample_Scattering_Angle` for `ChargeScreening` builds an
  `std::function<double(double)>` closure and passes it to `Find_Root`
  (`Trajectory_Simulation.cpp:44–52`). `std::function` is heap-allocating
  and not `__device__`-callable.

## Tasks

### 1. Plumb per-trajectory state

- [ ] Define a `FormFactorContext` (or pass-by-value struct):
  ```cpp
  struct FFContext {
      double g_core, g_mantle;
      double prob_core[9];
      double prob_mantle[14];
      double cached_velocity;
  };
  ```
- [ ] Refactor `g_Factor`, `ScatterNucleus`, `Initialize_PREM`,
      `Update_PREM` to operate on a context passed by reference.
- [ ] Plumb the context through `FreePathVector` and into the scattering
      loop. For `FormFactor == "None"` it is initialised once from the
      precomputed tables and never touched again.

### 2. Decide the per-form-factor strategy

Make a choice per form factor, write it here, and implement:

| Form factor       | Strategy (pick one)                       | Rationale |
|-------------------|-------------------------------------------|-----------|
| None              | precomputed, immutable                    | trivial   |
| HelmApproximation | option A: compute on demand · option B: velocity table | _decide_ |
| ChargeScreening   | option A: compute on demand · option B: velocity table | _decide_ |
| LightMediator     | option A: compute on demand · option B: velocity table | _decide_ |

Velocity tables: tabulate `TotalsigmaSI` and probabilities over the
relevant `v` range (use the `vcut..MaxwellSample` envelope). Interpolate
linearly; check error vs analytic across the range.

### 3. Replace `Find_Root` for ChargeScreening

- [ ] Replace the `std::function` lambda + `Find_Root` call with an
      inline, fixed-iteration bisection. Mirror the 60-iteration pattern
      in `SampleSRDMSpeed` (`SRDM_Flux.cpp:229`).
- [ ] Use the same convergence tolerance as `Find_Root` (1e-4 today) to
      keep physics consistent.
- [ ] Confirm: same RNG seed → same `cos_chi` to within tolerance.

### 4. Validation

- [ ] On each non-`None` form factor, run the Phase 0 baseline configs
      with the new stateless code, same seeds.
- [ ] Compare against Phase 2 output: ring densities, weight sums,
      scatter histograms, crossing counts.
- [ ] Allowed difference: floating-point noise plus tabulation error
      (if option B chosen). Document the tabulation error bound.

## Acceptance criteria

- No file-scope mutable physics state remains in `PREM.cpp` (only
  immutable composition tables and PREM coefficients).
- `std::function` does not appear in any function called from
  `ParticleTrackStream`.
- All non-`None` form factors validate against Phase 2 baseline within
  the documented tolerance.

## Stop / go gate

If this phase reveals that one of the form factors cannot be made
stateless without large physics changes, **stop the GPU work for that
form factor** but proceed with the others. Better to ship a partial
backend than a wrong one.

## Outputs

_Fill in as the phase runs._

- `FFContext` definition: …
- Per-form-factor strategy chosen: …
- Tabulation error bounds (if applicable): …
- Bisection iteration count for ChargeScreening that matches `Find_Root`
  to tolerance: …
- Validation diff per form factor: …

## Log

- _date · what happened_
