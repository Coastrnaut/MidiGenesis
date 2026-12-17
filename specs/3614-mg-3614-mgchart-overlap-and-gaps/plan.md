# Implementation Plan: MG-3614 · F07 Overlap and gaps

**Branch**: `speckit/f-catalogue-a` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3614-mg-3614-mgchart-overlap-and-gaps/spec.md`

**Note**: retrospective plan of the table built at 3dfe8f526 and committed in 40cb389c5, gated in batch gate
20261217T051341Z. The gated tasks.md (T001-T003 and its findings) is kept.

## Summary

A short private join script reads the F04 census, the F05 review slices, the F06 profile table and the MG-253 generator
pair report (tests/resources/generated/catalog/semantic-diversity.md), and writes one row per ID with a primary
category, flags, peers, close pairs, identical-effect peers, gaps and a recommendation. The resulting table is committed
as tests/catalog/overlap.tsv beside the verification matrix.

## Technical Context

**Language/Version**: the join is a private working script (C:/GIT/MidiGenesis-tmp/f-programme/F07/overlap.py, outside
git, cited by SHA-256); the shipped artefact is a TSV data file. No product code changes.

**Primary Dependencies**: MG-3611 census, MG-3612 review, MG-3613 profile table, MG-253 pair report.

**Storage**: tests/catalog/overlap.tsv (repo) and its private twin F07/overlap.tsv.

**Testing**: none reads the table; verification is a recount of its rows against the inputs (quickstart.md).

**Target Platform**: n/a (data).

**Project Type**: evidence table.

**Constraints**: no consolidation without proof; legacy names kept; private inputs never committed.

**Scale/Scope**: 292 rows, 9 columns.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Result |
|---|---|---|
| Tooling rule (C++/CMake; Python only for experiments and docs) | The join script stays private, outside the repository; nothing Python ships | Pass |
| VI. No unsupported claims | No equivalence claimed without differential proof | Pass |
| Privacy | Inputs cited by hash only | Pass |

Post-design re-check: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/3614-mg-3614-mgchart-overlap-and-gaps/
├── plan.md, research.md, data-model.md, quickstart.md
├── checklists/
└── tasks.md   (gated T001-T003 kept)
```

### Source Code (repository root)

```text
tests/catalog/overlap.tsv
C:/GIT/MidiGenesis-tmp/f-programme/F07/overlap.py, overlap.tsv, F07-summary.md   (outside git)
```

**Structure Decision**: data only; no contracts directory (no interface is exposed).

## Complexity Tracking

No violations.
