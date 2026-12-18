# Implementation Plan: MG-3610 · F03 Baseline evidence and 200-title inventory

**Branch**: `speckit/f-catalogue-a` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3610-mg-3610-mgchart-baseline-evidence/spec.md`

**Note**: retrospective plan. The work was done on 2026-12-16 by two F03 agents (A: join and predeclaration; B: strict
recheck of the seven V3s). This plan records how it was built so that the tasks can be verified against it.

## Summary

Build one fixed, read-only inventory of the 200 funk titles from the private handoff files, check its counts and input
digests, record checkpoint 03.1 and every other uncertainty as unknown, predeclare the expected graph, decisions and the
F14 fault cases before any runner change, and recheck the seven reported installed V3 qualifiers against their V2
parents with the product scorer run from a copied Release binary. All records stay in the private working folder; the
repository holds this spec folder only, citing the records by path and SHA-256.

## Technical Context

**Language/Version**: product scorer `midigenesis suggest` (C++20, Release, built from slot-8 at 27fd91429 and run only
from a copy); short read-only helper scripts kept beside their outputs in the private folder (not repository tooling).

**Primary Dependencies**: the private handoff inputs (installed200.json, Installed baselines.csv, assignments.csv,
latest14.json, goldlatest.json, Verified pairs.json, Title scores.csv, Latest pairs.csv, Fixed timing limits.csv, Pilot
controls.csv) and the checkpoint 01/02/03/03.1 render and project folders.

**Storage**: files in `C:/GIT/MidiGenesis-tmp/f03` (join) and `C:/GIT/MidiGenesis-tmp/f03b` (recheck); never in git.

**Testing**: the join's own check record (counts, duplicates, ID-set equality, digest mismatches, missing files); the
recheck's per-title table; a second identical run of the join for determinism. No CTest test: the inputs are private
and cannot be committed.

**Target Platform**: Windows x64 (development run, not a run of record).

**Project Type**: evidence inventory (no product code change).

**Performance Goals**: not applicable (one-off read-only join of 200 rows).

**Constraints**: read only on all inputs; no provider, no network; private data out of git; fault copies only at F14.

**Scale/Scope**: 200 titles, 7 V3 rechecks, 18 predeclared fault cases, 7 checkpoint 03.1 projects.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Result |
|---|---|---|
| I. Native toolchains | Scorer is the native Windows Release build, run from a copy (never from a slot or gate tree). | Pass |
| II. Offline deterministic core | No provider or network; the join is deterministic over fixed inputs. | Pass |
| III. Optional integrations | No model, plugin or download involved. | Pass |
| V. Proportionate, honest verification | Development evidence, stated as such; what ran is named (binary digest, inputs, outputs). | Pass |
| VI. No unsupported claims | No listening claim (sound evidence unknown for all 200); no qualification claimed from the retrospective scorecard. | Pass |
| VII. Privacy | Private titles, sources, MIDI and scores stay out of git; only paths and digests are cited. | Pass |
| Workflow | Retrospective Spec Kit record of substantial evidence work; ledger untouched here. | Pass |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/3610-mg-3610-mgchart-baseline-evidence/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── checklists/
└── tasks.md
```

No `contracts/`: the feature exposes no interface; it produces private records read by people and later F-items.

### Source Code (repository root)

```text
(no repository source change)

C:/GIT/MidiGenesis-tmp/f03/      private, outside git
├── cohort.py, rpp31.py          read-only join and checkpoint 03/03.1 comparison
├── cohort.csv                   one row per title (200)
├── checks.json                  counts, duplicates, ID-set equality, mismatches, field issues
├── rpp31.json                   per-track checkpoint 03 vs 03.1 item hashes
└── predeclare.md                inputs, cohort, expected graph, expected decisions, fault cases, unknowns

C:/GIT/MidiGenesis-tmp/f03b/     private, outside git
├── bin/                         copied scorer binary
├── midicmp.py, score.py         structure parse and scorer driver
├── suggest-raw.json, score-out.txt, midicmp.json
├── v3-check.md                  strict recheck under 8C
└── v3-check-128.md              verdicts under decision 128
```

**Structure Decision**: no product structure; the repository holds only this spec folder.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|-----------|------------|-------------------------------------|
| Helper scripts in Python outside the repository | One-off read-only joins over private files that cannot enter git | Repository tooling (C++ under tests/tools) would need committed private fixtures; the inputs may not be committed |
