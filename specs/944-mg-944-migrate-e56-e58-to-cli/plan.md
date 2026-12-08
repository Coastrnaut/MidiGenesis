# Implementation Plan: Migrate E56 recorded-arm re-analysis and E58 recorded-plan drift to the CLI with their equivalence proofs

**Branch**: `feat/mg-942-944-migration-wave5` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/944-mg-944-migrate-e56-e58-to-cli/spec.md`

## Summary

Both entries use M1's entry framework, MG-942's R1 (`--root`, `--stage`), R8 (analysis_error) and R12, and MG-943's
`inputs_read` where needed. Each script sets `EVIDENCE_ENTRY` and keeps the step list:

- **E56**: record `corpus census` and `corpus read --kind cell`; `entry analyze --entry E56 --stage plan` (missing
  sources -> not_estimable result; else the ordered cells to realise with plan path, seed and brief text, and the A4
  cells with the shared plan); per realisable cell: write the brief into the temp folder, `snapshot --input PLAN --seed
  S --out TMP/NNNNN.mid --overwrite`, and when written `adherence --plan PLAN --brief B --score F`; per A4 cell `lab
  critique-loop --song PLAN --compile-seed S --seed S --mode a1`; then the full analysis. e56.cpp rebuilds the cell rows
  (key verdicts by the MG-923 rule in process), A4 rows, arms, pairings (Hodges-Lehmann from the stats port), census,
  X8 rows, the three run files and the outcome.
- **E58**: record the corpus calls; `--stage plan` (accepted cells in order with plan paths, seeds; excluded mismatch
  cells); per accepted plan: `snapshot` with the cell seed, then per engine seed `metrics --mgl PLAN --seeds s`,
  `snapshot` and `adherence --plan PLAN --score F`; then the full analysis. e58.cpp rebuilds drift rows (realised hash
  from the snapshot result), keyword use (grammar via `--root`, plan text regex), funnel, variance split, run files and
  outcome.

Equivalence via `mg_evidence equiv run` on P (all fields) and I (intermediates only); reports equivalence/e56.md, e58.md.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset), Python 3.12 step lists (`python -I` in tests)
**Primary Dependencies**: M1 framework; MG-942 R1/R8/R12; MG-913 `studio corpus census|read`; MG-923 attribute rule
(key_met core function, Qt-free mg_core); mg_core stats (`mg::xstats::hodgesLehmann`, `mean`, `pyRound6`); studio
`snapshot`, `adherence`, `metrics`, `lab critique-loop`
**Storage**: run folder files; temp folder for realisations (file names only in records, as before); repository files
read-only via `--root`
**Testing**: CTest `research.r7_equiv_e56` (900 s), `research.r7_equiv_e58` (600 s); old `research.r6_e56`,
`research.r6_e58` with load path only changed
**Target Platform**: Windows x64 for runs of record; portable C++
**Project Type**: CLI tooling plus experiment step scripts
**Performance Goals**: within the old timeouts
**Constraints**: byte-identical run files; zero provider calls; Qt-free; no outcome on I inputs; never the holdout
**Scale/Scope**: about 100 + 90 lines of Python, about 450 (e56.cpp) + 350 (e58.cpp) lines of C++

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass |
| II Offline, deterministic core | pass: recorded data only, zero provider calls |
| III Modular, safe integrations | pass: Qt-free mg_evidence; MG-923 rule from mg_core |
| IV Verified MIDI correctness | pass: SMF hash from the studio's own result |
| V Test-first, evidence-backed | pass |
| VI Honest, measurable quality | pass: no statistic or outcome on I inputs reported; descriptive only kept |
| VII Provenance, privacy, license | pass: recorded transcripts not copied; temp paths as file names only; no home paths |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/944-mg-944-migrate-e56-e58-to-cli/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/entry-e56.md, contracts/entry-e58.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tools/evidence/entries/e56.cpp, e58.cpp   # new
tools/evidence/entries/entry.h/.cpp       # two declarations, two allEntries() lines
tools/evidence/CMakeLists.txt             # two source lines
scripts/experiments/e56/analysis.py, e58/analysis.py   # step lists
tests/evidence/entries/e56/, e58/         # planted corpora (P), I capture manifests (hashes only), D9-style captures
tests/evidence/entries/test_entries.cpp   # E56/E58 cases
tests/r6/e56/test_e56.py, tests/r6/e58/test_e58.py     # load path only
tests/r6/experiments.cmake                # research.r7_equiv_e56/e58
docs/lab/engineering/rounds/round7/equivalence/e56.md, e58.md
```

**Structure Decision**: new files only, plus registration lines.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|---|---|---|
| `plan` stage per entry | cell selection from the corpus records and the brief text are logic | keeping them in Python keeps corpus.py logic in the step list |
| Brief written by the step list from returned text | preserves the old temp numbering and argv | writing all briefs up front changes NNNNN.mid numbering and argv |
