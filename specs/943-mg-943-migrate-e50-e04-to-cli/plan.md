# Implementation Plan: Migrate E50 diagnostic fix effectiveness and E04 detector calibration to the CLI with their equivalence proofs

**Branch**: `feat/mg-942-944-migration-wave5` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/943-mg-943-migrate-e50-e04-to-cli/spec.md`

## Summary

Both entries use M1's entry framework (tools/evidence/entries) and MG-942's shared R1 (`--root`, `--stage`), R8
(analysis_error record) and T005 (raw-table writer). Each script sets `EVIDENCE_ENTRY` and keeps only the step list.

- **E50**: steps = `--help` (recorded), `mgl diagnostics --list`, then per error code (registry order): `mgl diagnostics
  --explain C`, `entry analyze --entry E50 --stage seed --code C` (writes items/<code>--example.mgl and the song
  candidates, says whether the explain gave a plan example), `mgl validate --mgl EXAMPLE --fixes`, `entry analyze
  --stage reachable --code C` (first error equals C?), and when reachable `mgl validate` per song candidate; then per
  item and arm `mgl repair --mgl F --provider mock --info code|locator|hint|fix`; then one full analysis. e50.cpp
  reproduces build_items, the repairer pin, items.json, raw.json, contrasts, McNemar rows, per-code.json, rates and
  the outcome; cluster counts go to the runner's MG-721 gate.
- **E04**: steps = `--help`, `studio corpus census` and `corpus read --kind cell` (declared calls replacing corpus.py),
  `entry analyze --entry E04 --stage plan` (case grid, seeds, negative targets with files, MG-286 list or reason), then
  per case `lab plant ... --labels-out --overwrite`, the occurrence check, `lab detect` motif and development, the screen
  reference preparation and `screen`, and per (song, transform) the negatives for sources a, b, c; then one full
  analysis. e04.cpp reproduces positive_result, the negative flags, cases.json, recall, recall by transform, false
  positives, AUC, calibration, primary test, outcome.

Equivalence via `mg_evidence equiv run` (E50: S; E04: D, P); reports equivalence/e50.md and e04.md.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset), Python 3.12 step lists (`python -I` in tests)
**Primary Dependencies**: M1 entry framework; MG-942 R1/R8/T005; mg_core statistics (`mg::xstats`: clusterMeanT,
signTest, clusterBootstrapCi, bootClusterIndexed, limits, wilson, mcnemarExact); MG-909 recording; MG-913 `studio
corpus census|read`; studio `mgl diagnostics|validate|repair`, `lab plant|detect`, `screen`
**Storage**: run folder files; repository files read-only via `--root`
**Testing**: CTest `research.r7_equiv_e50`, `research.r7_equiv_e04` (shared C++ program, cmake -P equivalence step);
existing `research.r6_e50` (1800 s) and `research.r6_e04` (600 s), load path only changed
**Target Platform**: Windows x64 for runs of record; portable C++
**Project Type**: CLI tooling plus experiment step scripts
**Performance Goals**: tests within the existing timeouts (E50 1800 s, E04 600 s)
**Constraints**: byte-identical run files; Qt-free; offline; mock provider only (0 USD, never resent); never registered
inputs or the holdout; seeded draws only through the stats port generators
**Scale/Scope**: two entries; about 110 + 115 lines of Python, about 500 (e50.cpp) + 550 (e04.cpp) lines of C++

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass |
| II Offline, deterministic core | pass: mock provider in process, 0 USD, no network |
| III Modular, safe integrations | pass: no provider path; mg_evidence Qt-free |
| IV Verified MIDI correctness | pass: no MIDI handling in the entry code |
| V Test-first, evidence-backed | pass: pinned, refusal, failing-verdict, equivalence tests |
| VI Honest, measurable quality | pass: S estimates never reported; E04 pre-run-row gap disclosed, not hidden |
| VII Provenance, privacy, license | pass: items.json paths shortened; no home paths; holdout never read |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/943-mg-943-migrate-e50-e04-to-cli/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/entry-e50.md, contracts/entry-e04.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tools/evidence/entries/e50.cpp, e04.cpp   # new
tools/evidence/entries/entry.h/.cpp       # two declarations, two allEntries() lines
tools/evidence/CMakeLists.txt             # two source lines
scripts/experiments/e50/analysis.py, e04/analysis.py   # step lists
tests/evidence/entries/e50/, e04/         # S/D/P fixtures, D9 captures
tests/evidence/entries/test_entries.cpp   # E50/E04 cases (shared program)
tests/r6/e50/test_e50.py, tests/r6/e04/test_e04.py     # load path only
tests/r6/experiments.cmake                # research.r7_equiv_e50/e04
docs/lab/engineering/rounds/round7/equivalence/e50.md, e04.md
```

**Structure Decision**: new files only, plus registration lines in the shared M1 files.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|---|---|---|
| E50 `seed`/`reachable` stages (two analysis calls per code) | later validate calls depend on the example's first error | a Python check would read studio output and hold the seeding text rules |
| E04 `plan` stage plus two declared corpus calls | case/negative selection and the MG-286 list are logic; corpus.py is replaced by MG-913 | keeping selection in Python breaks the 120-line limit and the no-logic rule |
| E04 occurrence check stays in Python (one line) | the detect calls exist only when labels hold an occurrence | 672 extra analysis calls for a one-line control check |
| E04 mid-rank AUC kept in e04.cpp | oracle code used inside the bootstrap; byte-identical draws and values | substituting auc_mann_whitney could change the float result |
