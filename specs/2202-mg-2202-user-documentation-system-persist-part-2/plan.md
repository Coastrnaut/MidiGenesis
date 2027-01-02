# Implementation Plan: A patch that fails leaves the song unchanged

**Branch**: `feat/specs-done-b-0101` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. The work was done under MG-155, MG-159 and MG-144 and is on main (89f1c1d619). This plan names the code
and the tests.

## Technical Context

**Language/Version**: C++20, Qt-free core; the two tests use QtTest

**Where it is**:

| Part | Place |
|---|---|
| PATCH statements: work on a copy, which replaces the song only at the end | `applyPatches()` in `src/mgl/patch.cpp` |
| Operations: work on a copy of the project, which replaces it only at the end | `applyTransactionImpl()` and `runOps()` in `src/mgl/transaction.cpp` |
| Threat register, entry T20 | `docs/architecture/threat-register.json` |
| Page generated from it | `tests/resources/generated/engineering/security/threat-model.md` |

**Testing**:

- `test_mgl_transaction`: `atomicityAtEveryPosition` (each place), `randomTransactionsProperty`; the helper
  `expectRefused` compares song, plan and revision.
- `test_mgl_patch`: `locksRefuseAndLeaveScoreUnchanged` (the last of two statements fails), `negativeManifest`,
  `randomPatchProperty` (1,000 patches).
- `governance.threat_model`: the tests that the register names exist, and the generated page is current.

**Constraints**: offline; the songs are made by the tests.

## Constitution Check

No product, test or build file changes, so no principle is touched. Specs have one home: this folder links to the three
earlier specs and copies nothing from them. Passes before and after design.

## Project Structure

```text
specs/2202-mg-2202-user-documentation-system-persist-part-2/
├── spec.md
├── plan.md
├── research.md
├── quickstart.md
├── tasks.md
└── checklists/
```

No data model (no new data) and no contract of its own.

## Complexity Tracking

None.
