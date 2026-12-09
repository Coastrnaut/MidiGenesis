# Governance Check Requirements Quality Checklist: MG-1000

**Purpose**: Unit tests for the requirements of the freeze-pass and authority-matrix checks (refusals, data contract,
phase evaluation, read-only/offline constraints)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Are all nine original tasks (T015-T023) and both committed evidence records named explicitly? [Completeness, Spec §FR-001]
- [x] CHK002 Is the behaviour for every MG-769 state (pass, pending, blocked, absent) specified? [Completeness, Spec §FR-002, §FR-003, Edge Cases]
- [x] CHK003 Are every authority-matrix field and its allowed values defined? [Completeness, Spec §FR-005, §FR-009]
- [x] CHK004 Is the behaviour defined when the matrix file itself is missing or malformed? [Gap, Edge Cases]
- [x] CHK005 Are the CTest names and the evidence each run leaves (pass lines, logs) named? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK006 Is "ticked" defined (accepted marks) and distinguished from a missing task line? [Clarity, Edge Cases]
- [x] CHK007 Is "committed/tracked" defined without ambiguity (tracked list vs disk)? [Clarity, Spec §FR-001, Clarifications]
- [x] CHK008 Is "successor" defined, including where it is named and what makes it distinct? [Clarity, Spec §FR-004]
- [x] CHK009 Are the phase outcomes (applies, not yet, closed, not mapped) defined for every scope value? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK010 Is the not-mapped rule (empty effect, scope none) consistent between FR-007 and the user story scenarios? [Consistency, Spec §FR-007, US2]
- [x] CHK011 Do exit codes agree across scenarios, edge cases and requirements (0 ok/pending, 1 defects, 2 input errors)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 Are the success criteria countable (9/9 tasks, 2/2 records, 100% of planted defects)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK013 Does every refusal in FR-002, FR-004, FR-007 and FR-008 have a planted case required by FR-010? [Coverage, Spec §FR-010]

## Non-Functional and Safety

- [x] CHK014 Are read-only, no-process, no-network and no-holdout constraints stated? [Non-Functional, Spec §FR-011]
- [x] CHK015 Is it stated that the check never changes or suggests a ledger state and never manufactures a pass? [Safety, Spec §FR-003]
- [x] CHK016 Is it stated whether privacy, consent, no-resend and no-silent-switch rules apply (they do not: no provider path)? [Gap]

## Dependencies and Assumptions

- [x] CHK017 Are the base-revision facts (MG-769 pass, missing amendment 002) and the X06 state stated as assumptions? [Assumption]
- [x] CHK018 Are out-of-scope items (constitution 2.4.0 text, runbook ACs, ledger schema change) stated? [Scope, Assumptions, Clarifications]
