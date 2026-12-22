# Import Messages Requirements Quality Checklist: MG-1831

**Purpose**: Unit tests for the requirements of the place form and the missing-path refusal
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Is the exact place form (line, column, code, message, hint) specified? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the code, exit code and message of the missing-path refusal specified? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the order of the missing-path check relative to other option checks specified? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK004 - Is "not found" defined for a folder given as the source? [Clarity, Spec §Edge Cases]
- [ ] CHK005 - Is the form for an error without a known line specified? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK006 - Is the "unchanged code and exit" rule consistent across FR-002 and the shared-reader clarification? [Consistency]
- [ ] CHK007 - Is the not-found code consistent with the other not-found refusals of the same command line tool? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [ ] CHK008 - Do the two ledger fail texts each map to a scenario that would catch the skipped step? [Traceability, Spec §SC-003]
- [ ] CHK009 - Are SC-001 and SC-002 countable? [Measurability, Spec §SC]

## Scenario and Edge Coverage

- [ ] CHK010 - Are both parse and compile errors covered? [Coverage, Spec §US1]
- [ ] CHK011 - Are a missing journal and an unknown-extension missing path covered? [Coverage, Spec §US2]
- [ ] CHK012 - Is the order between "source inside the target" and "source missing" stated? [Coverage, Gap]

## Non-Functional and Dependencies

- [ ] CHK013 - Is terminal-safe text (control characters in plan text) addressed for the new form? [Security, Gap]
- [ ] CHK014 - Are the shared-file dependencies with MG-1829, MG-1830 and MG-1607 named? [Dependency, Spec §Source]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
