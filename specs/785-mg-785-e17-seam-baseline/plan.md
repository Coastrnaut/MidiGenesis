# Implementation Plan: E17 seam baseline (MG-785, R6-055), pre-built to the pre-MG-769 boundary

**Branch**: `feat/mg-885-785-seam-chain` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/785-mg-785-e17-seam-baseline/spec.md`

## Summary

Implement the registered E17 analysis `scripts/experiments/e17/analysis.py` (`analyze(ctx)`, run by
`scripts/experiments/run_experiment.py E17`) and its test `research.r6_e17`. The analysis realises the 24 R6-004 plans
x 5 seeds x 2 engine modes through the studio CLI, unhumanised, reads the per-boundary seam report through one adapter
function (`studio_route`, targeting the MG-891 route), and computes the primary (PAC/IAC/HC rate per boundary, undefined
= 0, exact one-sided Wilcoxon, HL shift, percentile bootstrap CI) with every research ruling enforced in code: M4a
assertions and note identity, B1 definability check, defined-only secondary and bounds, related-by-construction
sensitivity row, M6 secondaries, MG-766-off equality and R6-200 attribution, `sep/1` refusal, and the exploratory
transition secondary (DiD, set-hash check, no p). The test drives the analysis on a simulated studio CLI only; the run of
record stays open until MG-769, MG-890 and MG-891.

## Technical Context

**Language/Version**: Python 3 (standard library only), run with `python -I` (constitution: the only Python tooling is
the experiment pipeline in `scripts/experiments/`).

**Primary Dependencies**: `scripts/experiments/stats.py` (validated methods: `wilcoxon_signed_rank`, `hodges_lehmann`,
`percentile_bootstrap_ci`, `tost_paired`, `sign_test`), `scripts/experiments/smf.py` (SMF reader for the signed density
step and the MG-766-off byte check), the runner's `Context` (`studio`, `check`, `exclude`, `log`, `seeds`, `root`,
`out_dir`, `bin_dirs`).

**Storage**: run folder files written by the runner (result.json, manifest.json, attempts.jsonl); realised songs kept by
the runner's `--out` rule under the run's songs folder. Nothing committed but code, tests and spec artifacts.

**Testing**: `research.r6_e17` (`python -I tests/r6/e17/test_e17.py`), registered in `tests/r6/experiments.cmake` with
the label `research`, pass regex `r6_e17: OK`; a `Sim` studio CLI (as in tests/r6/e14/test_e14.py) returns planted
envelopes and writes planted SMF bytes.

**Target Platform**: Windows x64 (the evidence build's `midigenesis_ws`).

**Project Type**: experiment analysis module plus test (no C++, no CMake target besides the test registration).

**Performance Goals**: the test finishes in under 60 s (24 x 5 x 2 simulated calls plus bootstrap at 10,000 resamples
for a handful of rows); the real run is bounded by 240 snapshot calls plus 240 analyze calls (480 more with the
exploratory set).

**Constraints**: offline, 0 USD, no provider; no seam or analyze call on MG-760/MG-766 output during the pre-build; one
primary p only (`primary.p_raw`); secondary p only as `secondaries[i].p_raw` with an id; no adjusted value in the result
(freeze.result_p_problems).

**Scale/Scope**: 24 songs, 5 seeds, 2 modes, about 93 boundaries per mode and seed.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I. Native Windows toolchain | no build change; the analysis calls the shipped studio CLI | pass |
| II. Local-first, offline, deterministic | no network, no provider; fixed seeds and bootstrap seed | pass |
| III. Modular engines, safe integrations | product reached only through the studio CLI (`midigenesis_ws`) | pass |
| IV. Verified MIDI correctness | SMF read with the shared reader; note identity and hashes asserted | pass |
| V. Test-first, evidence | `research.r6_e17` with planted cases for every ruling; run of record left open | pass |
| VI. Honest, no unsupported claims | refuses to grade without `sep/1` or the route; exploratory block claim-free; mocks never of record | pass |
| VII. Provenance, privacy, license | relative paths only in outputs (ctx.short); no copied music | pass |
| Python tooling rule | one analysis file plus one test file, stdlib only | pass |

Post-design re-check: unchanged (no new dependency, no new Python file beyond the two).

## Project Structure

### Documentation (this feature)

```text
specs/785-mg-785-e17-seam-baseline/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/e17-analysis.md     # result fields, adapter, refusals
└── checklists/
```

### Source Code (repository root)

```text
scripts/experiments/e17/analysis.py   # new: registered E17 analysis
scripts/experiments/README.md         # one row for E17
tests/r6/e17/test_e17.py              # new: research.r6_e17 on a simulated studio CLI
tests/r6/experiments.cmake            # register research.r6_e17
```

**Structure Decision**: follow the E13/E14/E15 layout (one analysis module per entry, one test per entry).

## Complexity Tracking

None.
