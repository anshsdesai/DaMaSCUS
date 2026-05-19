# GPU refactor — execution plan

This folder is the **execution log** for studying a GPU port of DaMaSCUS.
The full feasibility analysis (the "why") is in [`../gpu_refactor.html`](../gpu_refactor.html).
This folder is the "how" — one file per phase, updated as work proceeds.

## Branch

`gpu-refactor`, off `chargescreening`. All work happens here. The
feasibility HTML at the repo root moves with the branch.

## Status board

| #  | Phase                                       | Status      | Model rec  | File |
|----|---------------------------------------------|-------------|------------|------|
| 0  | Freeze baselines                            | not started | Haiku 4.5  | [phase-0-baseline.md](phase-0-baseline.md) |
| 1  | Instrument CPU code                         | not started | Sonnet 4.6 | [phase-1-instrument.md](phase-1-instrument.md) |
| 2  | CPU refactor → streaming crossings          | not started | Opus 4.7   | [phase-2-streaming.md](phase-2-streaming.md) |
| 3  | Remove global mutable form-factor state     | not started | Opus 4.7   | [phase-3-stateless.md](phase-3-stateless.md) |
| 4  | One-file CUDA/HIP prototype                 | not started | Opus 4.7   | [phase-4-prototype.md](phase-4-prototype.md) |
| 5  | GPU crossing buffer + host drain            | not started | Sonnet 4.6 | [phase-5-output-buffer.md](phase-5-output-buffer.md) |
| 6  | Profile divergence, pick load-balancing     | not started | Opus 4.7   | [phase-6-load-balance.md](phase-6-load-balance.md) |
| 7  | Multi-GPU via MPI                           | not started | Sonnet 4.6 | [phase-7-mpi-multi-gpu.md](phase-7-mpi-multi-gpu.md) |
| 8  | Decision write-up                           | not started | Opus 4.7   | [phase-8-decision.md](phase-8-decision.md) |

Statuses: `not started` · `in progress` · `blocked` · `done` · `skipped`.

## How to use this folder

1. Open the phase you're about to start.
2. Update its status to `in progress` here **and** in the phase file.
3. Work through the tasks. Tick them as you go.
4. When done: fill in the **Outputs** section with the actual numbers and
   file paths, write a one-line summary in **Log**, set status to `done`
   here and in the file.
5. If a phase produces a result that invalidates assumptions of a later
   phase, edit the later phase file (don't just hope you'll remember).

## Model recommendations — the short version

- **Opus 4.7** for phases where you're doing real design or correctness
  work that future phases depend on. The "must-not-get-wrong" phases are
  2, 3, 4, and 8.
- **Sonnet 4.6** for instrumentation, pattern-following implementation
  (output buffer, MPI integration), and profile-driven tweaks.
- **Haiku 4.5** for running existing code and capturing outputs (phase 0).

These are starting points, not rules — if a phase starts feeling
load-bearing in ways the doc didn't anticipate, bump the model up.

## Hard rules

1. **Phase 3 gates GPU work on non-`None` form factors.** Do not run a
   concurrent GPU implementation of `HelmApproximation`, `ChargeScreening`,
   or `LightMediator` until `Update_PREM`'s global mutation is gone.
2. **Validation is distribution-level, not bit-level.** RNG streams will
   differ once we move off `std::mt19937`. Plan accordingly.
3. **Stop at any phase whose acceptance criteria fail.** Investigate
   first, don't paper over.
4. **Every phase output goes into a `plan/outputs/<phase-id>/` subfolder.**
   Don't scatter artefacts across the repo.

## Out of scope (for now)

- AMD/HIP and Intel/SYCL backends — we focus on CUDA. Porting later is
  mechanical if the abstraction layer in Phase 7 is sane.
- Analysis-side binary (`DaMaSCUS-Analyzer`) — not on the hot path. Touch
  only if Phase 1 says otherwise.
- New physics. This is a performance/architecture project; physics edits
  belong on a different branch.
