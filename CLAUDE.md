# DaMaSCUS — project context

DaMaSCUS is a C++ Monte Carlo simulator of dark-matter scattering as
particles propagate through Earth (PREM model). Already parallelized
with OpenMPI. We're currently studying a GPU port.

## Current branch: `gpu-refactor` (off `chargescreening`)

## The two load-bearing documents

- `gpu_refactor.html` — feasibility analysis. The **why**.
- `plan/` — staged execution plan. The **how**. Status board in
  `plan/README.md`. One file per phase (0–8).

When the user asks to "start phase N," use `/start-phase N` — the slash
command bakes in the launch protocol.

## Hard rules

1. **Phase 3 gates GPU work on non-`None` form factors.** Do not run a
   concurrent GPU implementation of `HelmApproximation`,
   `ChargeScreening`, or `LightMediator` until `Update_PREM`'s global
   mutation is gone.
2. **Validation = distributions, not bytes.** RNG streams will diverge
   once we move off `std::mt19937`. Use KS / Chi² on histograms.
3. **Stop at any failed acceptance gate.** Investigate, don't paper
   over.
4. **All phase outputs go under `plan/outputs/<phase>/`.** Don't
   scatter artefacts across the repo.

## Codebase gotchas (verified against current source)

- Hot loop: `src/simulation/main.cpp:264` — `while
  (Local_Counter_DatapointsTotal < Isodetection_Rings *
  Local_SampleSize_Velocity)`.
- RNG: `std::random_device` + `std::mt19937` at `main.cpp:102–103`,
  until Phase 1 makes it config-driven.
- Stopping rule is per-ring quota (`main.cpp:293`), not a fixed
  trajectory count.
- Four form factors: `None`, `HelmApproximation`, `ChargeScreening`,
  `LightMediator`. All three non-`None` paths mutate global
  `g_PREM`/`Scatter_Probability_*` arrays through `Update_PREM`
  (`PREM.cpp:128`, called from `PREM.cpp:327`).
- `ChargeScreening` samples its angle via `Find_Root` + `std::function`
  closure (`Trajectory_Simulation.cpp:52`) — not GPU-portable; must be
  replaced with typed fixed-iteration bisection in Phase 3.
- `Scatter()` kinematics are now uniform across form factors after the
  `Sample_Scattering_Angle()` factoring (commit `ac36eff`) — good for
  the port.
- Two halo models: standard Maxwellian and `SRDMBeam` (tabulated flux
  loaded once from file, immutable after load).
- Trajectories use `std::vector<Event>` (`Trajectory_Class.hpp`).
  Phase 2 replaces this with a streaming `CrossingSink`.

## Out of scope on this branch

- Physics changes — different branch.
- AMD/HIP and Intel/SYCL backends — CUDA only for now.
- `DaMaSCUS-Analyzer` — not on the hot path.

## Conventions

- Markdown for plan docs. HTML reserved for the feasibility doc.
- Commit messages: `phase N: <one-line summary>` after each phase.
- Don't edit `gpu_refactor.html` until Phase 8.
