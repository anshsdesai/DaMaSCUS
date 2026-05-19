# Phase 8 — Decision write-up

| Field        | Value                                                        |
|--------------|--------------------------------------------------------------|
| Status       | not started                                                  |
| Model rec    | Opus 4.7                                                     |
| Requires     | Phases 0–7 (whichever ran)                                   |
| Produces     | a measured, opinionated recommendation                       |
| Next phase   | — (terminal)                                                 |
| Est. effort  | 1–3 days                                                     |

## Goal

Convert every number collected during phases 0–7 into a single
recommendation that the project can act on. The feasibility doc
[`../gpu_refactor.html`](../gpu_refactor.html) had a four-option
decision matrix in §10 / Phase 8; this is where one of those options
gets chosen with evidence.

## Why Opus 4.7

Synthesis across many sources, careful framing of an irreversible
decision (commit to / shelve / partial-ship the GPU backend). Worth the
extra reasoning depth.

## Tasks

### 1. Assemble the numbers

- [ ] Pull from each phase's **Outputs** section:
  - Phase 0: baseline CPU wall times.
  - Phase 1: scatter histograms (median, p99, p99/median), wall-time
    breakdown per config.
  - Phase 2: streaming-refactor CPU speedup, if any.
  - Phase 3: per-form-factor strategy and tabulation error bounds.
  - Phase 4: first GPU speedup vs one CPU core.
  - Phase 5: GPU speedup vs full CPU MPI node (per config).
  - Phase 6: warp efficiency before / after load balancing.
  - Phase 7: strong-scaling across GPUs.

### 2. Pick the outcome

Decide between the four options from `../gpu_refactor.html` §8:

- **Ship CPU refactor only** — the Phase 2 and Phase 3 work is enough.
- **Ship naive GPU backend** — low/moderate-σ science cases dominate,
  Phase 4 / 5 alone beats the CPU node enough.
- **Invest in engineered GPU backend** — high-σ traffic-jam matters,
  Phase 6 delivered the warp-efficiency improvement, ship the full
  thing.
- **Defer GPU work** — hardware is fp64-poor, output/quota overhead
  dominates, or precision sensitivity erases the GPU advantage.

Write 1–2 paragraphs justifying the pick, with explicit reference to the
measurements that drove it.

### 3. Update the feasibility doc

- [ ] Edit `../gpu_refactor.html` §11 "Bottom line" to replace the
      *predicted* speedups with the *measured* ones.
- [ ] Add a note in §8 (pros/cons table) flagging which entries were
      borne out and which were too optimistic.
- [ ] Update the branch context callout: this is no longer a
      feasibility study, it is a record of a completed (or aborted)
      project.

### 4. Branch hygiene

- [ ] If shipping a backend: prepare `gpu-refactor` → `master` (or
      whichever branch the team uses) merge. Squash where it helps.
- [ ] If shelving: write a short HOW-TO-RESUME at the bottom of this
      file for whoever picks it up later.

## Acceptance criteria

- One clear recommendation written here in plain English.
- All four bullet outcomes considered and the rejected three explained.
- Feasibility doc reflects measured numbers.
- The team / advisor has read it and concurs or pushes back in writing.

## Outputs

_Fill in as the phase runs._

- Recommendation: …
- Headline measured speedup (representative config, full node): …
- Headline measured speedup (traffic-jam config, full node): …
- Energy-efficiency measurement (if available): …
- Top 3 surprises during the study: …
- What I'd do differently next time: …

## Log

- _date · what happened_
