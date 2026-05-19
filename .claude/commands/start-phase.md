---
description: Launch a phase from the GPU-refactor plan
argument-hint: <phase number 0-8>
---

Start Phase $ARGUMENTS of the GPU refactor. The plan file is
`plan/phase-$ARGUMENTS-*.md` (the matching file in `plan/`).

## Before any tool calls

1. Read `plan/phase-$ARGUMENTS-*.md` end-to-end.
2. Read the **Outputs** section of the previous phase file. If it is
   empty or the acceptance criteria weren't met, stop and tell me — do
   not proceed.
3. Restate in 3–5 sentences: what this phase produces, what counts as
   done, what's out of scope.
4. Check whether the current model matches the **Model rec** field in
   the phase file. If not, mention it; I'll run `/model` to switch if I
   agree.

## Then work the phase

- One task at a time, in the order they're listed.
- Tick the checkboxes in the phase file as you complete tasks.
- Save artefacts under `plan/outputs/phase-$ARGUMENTS/` (create the
  directory if it doesn't exist).
- After each task, append a one-line entry to the **Log** section at
  the bottom of the phase file.
- At any **Stop/go gate**, stop and report. Do not push through.

## When all acceptance criteria are met

- Fill in the **Outputs** section with the actual numbers and file
  paths.
- Update the status to `done` in both the phase file and
  `plan/README.md`'s status board.

## Don't

- Touch any phase other than $ARGUMENTS.
- Edit `gpu_refactor.html` (that's the Phase 8 deliverable).
- Make physics changes outside scope.

## Phase-specific guardrail (apply if your phase number matches)

- **Phase 0** — Before running anything, propose the 3–4 benchmark
  (m_χ, σ_0, FormFactor, HaloModel) tuples and wait for approval.
- **Phase 1** — Land the deterministic-seed change first and confirm
  the build reproduces Phase 0 bit-identically before adding the
  per-trajectory side-channel.
- **Phase 2** — Keep the legacy `ParticleTrack` + `DepthCrossing` path
  behind a compile-time flag until validation passes. Don't delete it
  during this phase.
- **Phase 3** — For each non-`None` form factor, propose option A
  (compute on demand) vs option B (velocity table) with a paragraph of
  justification, and wait for my pick before implementing.
- **Phase 4** — Confirm what GPU and CUDA version are available before
  writing any kernel code.
- **Phase 5** — Do not change the on-disk velocity/weight file format.
  The existing `DaMaSCUS-Analyzer` must still read them.
- **Phase 6** — Run the profiler and present numbers before proposing
  a load-balancing strategy. Don't pre-commit to one.
- **Phase 7** — Validate single-GPU output is unchanged before scaling
  to multiple ranks.
- **Phase 8** — Do not update `gpu_refactor.html` until I sign off on
  the recommendation written in `plan/phase-8-decision.md`.
