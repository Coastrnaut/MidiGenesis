# Registration Guard Checklist: Arm D registration check (MG-1340)

**Purpose**: Requirements quality of the paid arm D registration check (counts, budget, no-send, refusal reporting,
operator-only boundary)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Are all fields of the registration record named with their allowed ranges? [Completeness, Spec §FR-001]
- [x] CHK002 Is every dry-run field the check relies on named (command, model, effort, repairs, mock, sent, spy, cells, total, verdict)? [Completeness, Spec §FR-003, §FR-005]
- [x] CHK003 Are the outcomes for both an accepted and a refused check specified, including what each reports? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK004 Is "plan" defined so that a repeated seed or a repair turn cannot count as an extra plan? [Clarity, Spec §Assumptions, §FR-002]
- [x] CHK005 Is "matching budget" quantified with a unit and an explicit rounding allowance? [Clarity, Spec §FR-004]
- [x] CHK006 Are exit codes defined for accepted, refused, malformed input and wrong usage? [Clarity, Spec §FR-009]

## Requirement Consistency

- [x] CHK007 Do the "equal within allowance" rule for the registered worst and the Clarifications answer agree? [Consistency, Spec §FR-004, Clarifications]
- [x] CHK008 Is the one-arm rule consistent between the Clarifications, FR-002 and the edge cases? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Does each success criterion name a planted record and an expected outcome that can be checked objectively? [Measurability, Spec §SC-001..SC-004]
- [x] CHK010 Is the ledger's planted fault "k-1 plans for one brief accepted" stated as a must-refuse case naming the brief? [Acceptance, Spec §SC-001, §FR-008]

## Scenario and Edge Case Coverage

- [x] CHK011 Are malformed inputs (wrong schema, no cells, duplicate brief, k out of range) covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Are mock, refused-verdict and non-zero-sent dry runs addressed as refusals? [Coverage, Spec §FR-003, §FR-005]
- [x] CHK013 Is the behaviour defined when several rules fail at once (all listed, fixed order)? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is brief and cell order explicitly declared irrelevant? [Coverage, Spec §FR-009]

## Non-Functional (safety, privacy)

- [x] CHK015 Is the offline, read-only, no-program, no-credential rule stated as a requirement? [Security, Spec §FR-007]
- [x] CHK016 Is it stated plainly which parts are researcher/operator-run (registration, real dry run, paid calls) and never done by an agent? [Boundary, Spec §Who runs what]
- [x] CHK017 Are tests restricted to planted records with zero outbound connections? [Security, Spec §FR-008, §SC-004]

## Dependencies and Assumptions

- [x] CHK018 Is the dependency on the paid tool's existing dry-run record stated, with no change to that tool? [Dependency, Spec §Assumptions]
- [x] CHK019 Is the new registration record's ownership and author stated? [Assumption, Spec §Assumptions, Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
