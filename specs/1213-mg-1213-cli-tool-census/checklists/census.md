# Requirements Quality Checklist: CLI tool census (MG-1213)

**Purpose**: Unit tests for the requirements of the digest, fault coverage, session-start check and record contract
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Digest

- [x] CHK001 - Is the digest input (fields, canonical form, hash, encoding) fully defined? [Clarity, Spec §FR-001, Clarifications, contracts/census.md]
- [x] CHK002 - Is the treatment of `strict` (excluded from the digest, recorded as divergence) stated consistently? [Consistency, Spec §FR-005, Clarifications]
- [x] CHK003 - Is it stated that order does not matter? [Clarity, Clarifications]

## Fault coverage

- [x] CHK004 - Are all fault kinds (extra, missing, changed, duplicate, unexpected CLI tool, unoffered call) listed with the field that names them? [Completeness, Spec §FR-002..FR-004, contracts/census.md]
- [x] CHK005 - Is each fault kind tied to an acceptance scenario or success criterion? [Measurability, Spec §SC-002]
- [x] CHK006 - Is the empty tool set (plan-only) case defined? [Edge Case, Spec Edge Cases]

## Session-start check

- [x] CHK007 - Is the source of the session-start list named, with its dependency? [Dependency, Spec Assumptions]
- [x] CHK008 - Is the behaviour without a session-start list defined without being a silent pass? [Edge Case, Spec §FR-003]
- [x] CHK009 - Is the expected CLI name of each tool defined? [Clarity, Spec US2]

## Record contract

- [x] CHK010 - Are the record keys stable and the extension rule stated? [Completeness, Spec §FR-007, contracts/census.md]
- [x] CHK011 - Is `pass` defined as a function of the fault fields? [Clarity, data-model.md]
- [x] CHK012 - Are `backend` and `mock` required so a census of a fake never counts as a real run? [Consistency, Spec §FR-006]

## Scope and rulings

- [x] CHK013 - Is the GEN T arm's coverage boundary (this feature vs MG-1215) stated? [Scope, Spec Assumptions]
- [x] CHK014 - Are the owner's CLI-default rulings that apply cited with time and wording? [Traceability, Spec Assumptions]
- [x] CHK015 - Is "no provider request, no CLI process" measurable? [Measurability, Spec §SC-003]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
