# Phase 0 — Freeze baselines

| Field        | Value                                                        |
|--------------|--------------------------------------------------------------|
| Status       | not started                                                  |
| Model rec    | Haiku 4.5                                                    |
| Requires     | —                                                            |
| Produces     | reference CPU outputs for 3–4 benchmark configurations       |
| Next phase   | Phase 1                                                      |
| Est. effort  | 1–2 days                                                     |

## Goal

Lock down what the current CPU code on `gpu-refactor` actually produces on
a handful of benchmark configurations, so every later phase has something
concrete to validate against.

## Why Haiku 4.5

This phase is run-the-existing-code, capture-files, and write a small
helper script. No architectural decisions; cheap model is fine.

## Tasks

- [ ] Pick benchmark configurations (start with these three, add the
      fourth if `ChargeScreening` is a target science case):
  - **Low-σ / short tracks** — most particles scatter 0–1 times.
        `FormFactor = "None"`, standard halo.
  - **Representative science point** — the (m_χ, σ_0) you actually scan.
        Note which form factor and halo it uses.
  - **Traffic-jam / high-σ** — many scatters, high length variance.
        Whatever form factor produces the worst tail for you.
  - **(Optional) ChargeScreening** — the new code path that uses
        `Find_Root` inside `Sample_Scattering_Angle`. Worth a baseline.
- [ ] Smoke-test each config at small sample size (`Global_SampleSize_*`
      ~1k) to confirm it runs end-to-end on this branch.
- [ ] Run each config at production-like sample size with **≥3 seeds**.
      Today the seed comes from `std::random_device` (`main.cpp:102`), so
      "different seeds" = different runs; record `MPI_COMM_WORLD` rank
      counts and wall times.
- [ ] Save per run: config file, full stdout/stderr log, `*.rho` density
      output, all `velocity.*` and `weights.*` files, total wall time,
      and the resulting `data/<SimID>/` folder.
- [ ] Write a 5-line README into each `plan/outputs/phase-0/<case>/`:
      command line used, FormFactor, HaloModel, m_χ, σ_0, numprocs,
      wall time.
- [ ] Compute summary stats per isodetection ring (mean ρ, σ_ρ, count,
      saved-sample count). Save as CSV.

## Acceptance criteria

- All four (or three) configurations finish without errors.
- For each, ≥3 seeds produce visibly different but statistically
  consistent ring densities (variation looks Poissonian).
- Outputs archived under `plan/outputs/phase-0/<case>/`.

## Outputs

_Fill in as the phase runs._

- Baseline directory: `plan/outputs/phase-0/`
- Low-σ wall time (per seed): …
- Representative wall time (per seed): …
- Traffic-jam wall time (per seed): …
- ChargeScreening wall time (per seed): …
- Notable observations / surprises: …

## Log

- _date · what happened_
