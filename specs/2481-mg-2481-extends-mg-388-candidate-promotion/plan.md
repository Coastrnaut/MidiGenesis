# Implementation Plan: Promotion preview and note lineage (MG-2481)

**Branch**: `feat/r7-g132-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2481-mg-2481-extends-mg-388-candidate-promotion/spec.md`

## Summary

A new Qt-free workspace unit with two read-only functions. `previewPromotion(service, request, target?)` reads the
candidate and its first parent with verified content (`snapshotAt`), decides one state in the FR-003 order (author not
`agent:` -> not a candidate; hash differs -> stale; a `candidate.promoted` event with the version as subject -> already
promoted; a branch name equal ignoring ASCII case -> name taken; else ready) and fills the note delta from MG-383's
`diffEnvelopes(base, candidate)`. `promotionLineage(service, branch)` requires an alternative branch forked from a
promoted candidate, then credits each head note: changed on the first-parent line after the candidate -> later (newest
version), else changed by the candidate (diff base->candidate) -> candidate, else base; removed notes from the same diff.
One check program with two planted variants.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang CI)

**Primary Dependencies**: mg_core workspace (service snapshots, branches, events; version_diff)

**Storage**: none written

**Testing**: CTest; program `promotion_view_check` (modes preview, preview-planted, lineage, lineage-planted) in `mg_core_tests`; tests/candidate_decisions.cmake

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: desktop application plus Qt-free core library

**Performance Goals**: each test under 30 s

**Constraints**: promoteCandidate, candidate_promotion.h and their tests unchanged; CLI/MCP files untouched (slot 3)

**Scale/Scope**: 2 functions, 4 structs, 1 check program, 4 tests

## Constitution Check

- Person in control: the preview never promotes; promotion stays MG-388's explicit act. PASS.
- II Offline deterministic core: Qt-free, read-only, deterministic order. PASS.
- Preserve historical outputs: new files only. PASS.

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2481-mg-2481-extends-mg-388-candidate-promotion/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/promotion-view.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/promotion_view.h   # new
src/workspace/promotion_view.cpp                 # new
tests/core_standalone/promotion_view_check.cpp   # new
tests/candidate_decisions.cmake                  # four tests
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # four rows
```

**Structure Decision**: separate unit beside candidate_promotion; shared seam with slot 3 is only this new header, which a CLI may call later.

## Complexity Tracking

None.
