# Campaign Resume Checklist: resume without replay (MG-1322)

**Purpose**: Requirements quality of the campaign resume, rerun limits, caps, campaign check and no-resend boundary
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 Is "finished cell" defined so that both an accepted output and a written finish line count? [Completeness, Spec §FR-001]
- [ ] CHK002 Are the modes allowed to rerun listed explicitly, and the refused modes named? [Completeness, Spec §FR-003, §FR-008]
- [ ] CHK003 Are all caps the check enforces named with their limits (attempts, calls, size, budget)? [Completeness, Spec §FR-005, US2]

## Requirement Clarity

- [ ] CHK004 Is the rerun record specified (same cell identity, attempt number, reference to the interrupted attempt)? [Clarity, Spec §FR-008]
- [ ] CHK005 Is "one output per planned cell" defined for every no-send mode, including dry run? [Clarity, Spec §FR-009, Clarifications]
- [ ] CHK006 Are the check's exit outcomes defined for pass, fail, malformed folder and wrong usage? [Clarity, Spec §FR-009]

## Requirement Consistency

- [ ] CHK007 Is the old-route rule (no option = unchanged behaviour) consistent between US1 scenario 2, FR-002 and SC-004? [Consistency]
- [ ] CHK008 Do the two-attempt limit of FR-004 and the "interrupted twice" edge case agree? [Consistency, Spec §FR-004, §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK009 Are the counts in SC-001 and SC-002 stated as exact numbers that can be checked on a planted campaign? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK010 Is the planted full restart described precisely enough that the expected refusal and named cells are unambiguous? [Acceptance, Spec §US3, §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK011 Is the stop after the output was written but before the finish line addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 Are a cell failing for its own reason, a plan mismatch on resume and a torn journal line addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK013 Is a campaign where every cell was not run (environment mismatch, refused mode) addressed by the check? [Edge Case, Spec §Edge Cases]

## Non-Functional (safety, no resend)

- [ ] CHK014 Is the no-automatic-resend rule for modes that can send stated as a requirement with its refusal point (before any cell runs)? [Security, Spec §FR-003]
- [ ] CHK015 Is it stated plainly which parts are operator-only and never done by an agent? [Boundary, Spec §Who runs what]
- [ ] CHK016 Are the check's read-only, no-program, no-network properties and the mock-only tests stated? [Security, Spec §FR-007]

## Dependencies and Assumptions

- [ ] CHK017 Is the reliance on the existing test stop point (no new kill mechanism) stated? [Assumption, Spec §Assumptions]
- [ ] CHK018 Is the meaning of "output" for operations without an artifact stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
