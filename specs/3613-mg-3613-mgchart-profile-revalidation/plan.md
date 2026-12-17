# Implementation Plan: MG-3613 · F06 Profile revalidation

**Branch**: `speckit/f-catalogue-a` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3613-mg-3613-mgchart-profile-revalidation/spec.md`

**Note**: retrospective plan of 79c326497 (check and CTest) and the private table at 3dfe8f526, gated in batch gate
20261217T051341Z.

## Summary

A Qt-free test command runs each of the 175 profiles on four synthetic lanes made by fixed catalogue generators in a
D minor fixture context, compares the result with the input note by note, classifies the outcome, checks the profile
contract and repeats each run to prove determinism. It can write the per-run table; the CTest fails on any violation.

## Technical Context

**Language/Version**: C++20, test program `mg_core_tests` (`catalog_verify_tool profiles [OUT.tsv]`).

**Primary Dependencies**: the profile editors (src/generators/performance_edit.cpp, performance_curves.cpp,
performance_selection.h, performance_windows.h), catalogue metadata (MG-3617) for declared fields and the
attack-motion flag, MG-3611 census.

**Storage**: table written to `C:/GIT/MidiGenesis-tmp/f-programme/F06/profiles.tsv` (outside git, cited by SHA-256).

**Testing**: CTest `catalog.f06_profiles`, pass expression `profiles: 0 contract violations, 0 nondeterministic`.

**Target Platform**: Windows x64 of record; Linux and macOS CI.

**Project Type**: verification tool.

**Performance Goals**: within the 300 s CTest timeout (700 runs twice).

**Constraints**: Qt-free; read-only (no source or fixture writes); deterministic seeds.

**Scale/Scope**: 175 profiles, 4 lanes, 700 runs.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Result |
|---|---|---|
| I/Qt-free core | Tool links mg_core only | Pass |
| II. Deterministic core | Each run repeated; any difference fails | Pass |
| V. Proportionate verification | One CTest, product guard label | Pass |
| VI. No unsupported claims | Field locks and rounded-away changes marked not exercised; MG-3605 per-profile comparison stated as impossible | Pass |

Post-design re-check: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/3613-mg-3613-mgchart-profile-revalidation/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/profiles-command.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/tools/catalog_verify_tool.cpp   `profiles` command (lanes, run, contract check, table)
tests/catalog/CMakeLists.txt          catalog.f06_profiles
C:/GIT/MidiGenesis-tmp/f-programme/F06/profiles.tsv, F06-summary.md   (outside git)
```

**Structure Decision**: one command in the existing catalogue verification tool shared with F08 and F09.

## Complexity Tracking

No violations.
