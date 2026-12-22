# Import Messages Requirements Quality Checklist: MG-1831

**Purpose**: Unit tests for the requirements of the place form and the missing-path refusal
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the exact place form (line, column, code, message, hint) specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the code, exit code and message of the missing-path refusal specified? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the order of the missing-path check relative to other option checks specified? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK004 - Is "not found" defined for a folder given as the source? [Clarity, Spec §Edge Cases]
- [x] CHK005 - Is the form for an error without a known line specified? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK006 - Is the "unchanged code and exit" rule consistent across FR-002 and the shared-reader clarification? [Consistency]
- [x] CHK007 - Is the not-found code consistent with the other not-found refusals of the same command line tool? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK008 - Do the two ledger fail texts each map to a scenario that would catch the skipped step? [Traceability, Spec §SC-003]
- [x] CHK009 - Are SC-001 and SC-002 countable? [Measurability, Spec §SC]

## Scenario and Edge Coverage

- [x] CHK010 - Are both parse and compile errors covered? [Coverage, Spec §US1]
- [x] CHK011 - Are a missing journal and an unknown-extension missing path covered? [Coverage, Spec §US2]
- [x] CHK012 - Is the order between "source inside the target" and "source missing" stated? [Coverage, Gap]

## Non-Functional and Dependencies

- [x] CHK013 - Is terminal-safe text (control characters in plan text) addressed for the new form? [Security, Gap]
- [x] CHK014 - Are the shared-file dependencies with MG-1829, MG-1830 and MG-1607 named? [Dependency, Spec §Source]

## Notes

- Review 2026-12-22: 14/14 ticked. Fixes: Edge Cases state the order against "inside the target" (CHK012); FR-003a and an edge
  case make the text terminal-safe (CHK013).
- `/speckit-implement` reads checklist state but does not change markers.
