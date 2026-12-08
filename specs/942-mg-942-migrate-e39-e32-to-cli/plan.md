# Implementation Plan: Migrate E39 specification curve and E32 near-duplicate calibration to the CLI with their equivalence proofs

**Branch**: `feat/mg-942-944-migration-wave5` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/942-mg-942-migrate-e39-e32-to-cli/spec.md`

## Summary

Both entries follow M1's shared design D1-D9 (specs/930-mg-930-migrate-e02-to-cli/research.md on the M1 branch) and its
implementation in tools/evidence/entries/ (entry.h/entry.cpp, recorded.h/recorded.cpp, pyjson.h/pyjson.cpp, the
runner's `EVIDENCE_ENTRY` hook and `ctx.evidence`). Each script sets `EVIDENCE_ENTRY` and keeps only its step list.

- **E39** (census, no studio call): the step list calls `mg_evidence entry analyze --entry E39 --run <out_dir>
  --mode dry|registered --root <repo root>` once. e39.cpp reads the frozen registry, every source folder
  (result.json, manifest.json, raw.json with its sha256 in raw_tables), the planted controls, validated_methods.json
  and family-table.json read-only, builds one mg.multiverse.declaration/1 per primary, validates and runs the
  specification curve with the C++ multiverse of the stats port (MG-904 `validateMultiverse`, `specificationCurve`,
  `curveSvg`), counts zero_differences (C20 rule; C29-fixed test) and writes curves/<name>.json and .svg,
  frozen-beside.json and the result, byte for byte as the old script.
- **E32** (contrast, primary C18-R4): the step list records the catalog, calls the analysis in its route stage
  (`--stage route`) and stops on not_run; otherwise it records `lab plant` per song, type and seed, the album calls per
  song and per fixture pair, and the part-2 `auto album` and `album duplicates` calls per brief, guard and seed, writes
  steps.json mapping each call to its unit, and calls the full analysis once. e32.cpp rebuilds pair records and album
  rows from the recorded guard reports and computes `grade` exactly: folds, calibration, cross-fit, primary
  (cluster_mean_t vs 0.8 with limit p and sign-test fallback), t interval, Wilson rates, McNemar, AUC, Wilcoxon and
  Hodges-Lehmann, MDE, outcome, reason and notes, with mg_core statistics in process (D4).

Equivalence uses `mg_evidence equiv run` (MG-907) on the classes the rows allow (E39: S; E32: D and P; I never needed);
reports go to docs/lab/engineering/rounds/round7/equivalence/e39.md and e32.md.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset), Python 3.12 for the step lists (`python -I` in tests)
**Primary Dependencies**: M1 entry framework (tools/evidence/entries), mg_evidence_lib (MG-906 envelope, MG-907
equiv, canonjson/pyjson Python-compatible writer), mg_core statistics (`mg::xstats`: clusterMeanT, tSf, signTest,
wilson, mcnemarExact, aucMannWhitney, wilcoxonSignedRank, hodgesLehmann, median; MG-904 multiverse), MG-909 recording
step; studio commands `lab plant`, `album create|add-track|duplicates`, `auto album` (existing)
**Storage**: run folder files (JSON, SVG, recorded listing, steps.json); repository files read-only
**Testing**: CTest `research.r7_equiv_e39` and `research.r7_equiv_e32` (shared C++ test program of M1 plus a cmake -P
equivalence step each); existing `research.r6_e39` and `research.r6_e32` (Python, load path only changed)
**Target Platform**: Windows x64 for runs of record; portable standard C++
**Project Type**: CLI tooling (mg_evidence) plus experiment step scripts
**Performance Goals**: each equivalence and pinned test finishes inside its CTest timeout (E39 1800 s as today, E32
600 s as today); the C++ curve is expected faster than the Python one
**Constraints**: byte-identical run files; no Qt in mg_evidence; no outbound connection; no provider call; never
registered inputs, out/r6-holdout, its backup or the sealed briefs; deterministic resampling only through the stats
port's PyRandom/RandomStream
**Scale/Scope**: two entries; about 60 + 110 lines of Python, about 350 (e39.cpp) + 550 (e32.cpp) lines of C++

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass: existing presets, no new toolchain |
| II Offline, deterministic core | pass: mg_core unchanged; entry code deterministic and offline |
| III Modular, safe integrations | pass: mg_evidence links mg_core only; Qt-free guard applies |
| IV Verified MIDI correctness | pass: no MIDI reading or writing in the entry code |
| V Test-first, evidence-backed | pass: pinned, refusal, failing-verdict and equivalence tests with the code; reports are the evidence |
| VI Honest, measurable quality | pass: no estimate on S inputs is written into a report; E39 adds no p-value |
| VII Provenance, privacy, license | pass: no attribution lines, no home paths in committed files; holdout never read |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/942-mg-942-migrate-e39-e32-to-cli/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/entry-e39.md, contracts/entry-e32.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tools/evidence/entries/e39.cpp        # new: E39 constants and analysis
tools/evidence/entries/e32.cpp        # new: E32 constants, route stage and analysis
tools/evidence/entries/entry.h/.cpp   # M1 shared: two declarations, two allEntries() lines; --root and --stage (R1)
tools/evidence/CMakeLists.txt         # two source lines
scripts/experiments/run_experiment.py # ctx.evidence passes --root; analysis_error record (R1, R8), small shared edits
scripts/experiments/e39/analysis.py   # step list (50-120 lines)
scripts/experiments/e32/analysis.py   # step list (50-120 lines)
tests/evidence/entries/e39/, e32/     # fixtures (planted sources, controls copies, D9 captures, planted P recordings)
tests/evidence/entries/test_entries.cpp  # M1 shared program: E39 and E32 cases
tests/evidence/entries/equiv_entry.cmake # M1 shared equivalence step, called per entry
tests/r6/e39/test_e39.py, tests/r6/e32/test_e32.py  # load path only -> equiv export of the oracle revision
tests/r6/experiments.cmake            # two add_test blocks for research.r7_equiv_e39/e32
docs/lab/engineering/rounds/round7/equivalence/e39.md, e32.md
```

**Structure Decision**: new files under tools/evidence/entries/ and tests/evidence/entries/; the shared M1 files get
only registration lines and the two optional arguments of R1, each added once and reused by MG-943/944.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|---|---|---|
| `--stage route`: a second analysis call for E32 before the other studio calls | the old route rule refuses before any other call; the step list must not hold that rule | a Python route check would keep catalog-parsing logic in Python |
| `--root DIR` read-only repository root | E39 reads frozen repository files, E32 the pair fixture and brief list; neither is a studio output | recording repository files as studio calls would fake calls and break O10 |
| e32.cpp keeps a 200-step t-quantile bisection | E32's own oracle code, not a stats.py method | adding a quantile to the stats port would change a G7a file outside this group |
