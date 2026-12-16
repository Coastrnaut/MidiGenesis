# Planted refusals checklist: MG-3076

**Purpose**: Is every refusal described so that a test can plant it?
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Is each of the three refusals of the record named with its planted case? [Completeness, Spec FR-001 to FR-004]
- [X] CHK002 Is the reason text fixed for each? [Clarity, Contract]
- [X] CHK003 Is it stated which check cannot be reached through the role? [Assumption, Spec Assumptions]
- [X] CHK004 Is the behaviour at the limit stated? [Edge Case, Spec Edge Cases]
- [X] CHK005 Is it stated that the role does not change? [Scope, Spec FR-006]
- [X] CHK006 Can the value of the tests be measured? [Measurability, Spec SC-002]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts where there are any.

- CHK001: Met: one requirement per case, the outside check included.
- CHK002: Met: the contract lists them.
- CHK003: Met: the outside check, with the reason.
- CHK004: Met: refused today, pinned, not changed.
- CHK005: Met: results, reasons and seeds.
- CHK006: Met: removing a check makes a test fail.

## Second review 2026-12-13

All items were unticked and read again, with revision_checks.h, revision_specialist.cpp and both test slots at hand. All six are met, read together
with amendment 001, which replaced the old answers to CHK004 (a distance of exactly 0.1 is accepted), CHK005 (FR-007 is the one exception)
and CHK006 (the check for the rest of the song is tested only as a function).
