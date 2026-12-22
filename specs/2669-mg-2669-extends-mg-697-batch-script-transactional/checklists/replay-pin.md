# Replay Pin Requirements Checklist: MG-2669

**Purpose**: Validate that the pinned-build replay requirements are complete, clear and testable
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the flag named for both the command line and the request parameter? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the refusal's code, exit class and message content stated? [Completeness, Spec §FR-002, data-model.md]
- [x] CHK003 - Are catalog and docs updates required? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK004 - Is "the pinned build" defined (which object, compared how)? [Clarity, Spec §Key Entities, §Clarifications]
- [x] CHK005 - Is the order of the build check against parse, pin and start checks stated? [Clarity, Spec §Edge Cases, §Clarifications]

## Requirement Consistency

- [x] CHK006 - Is the refused exit class consistent with the existing "nothing was replayed" refusal? [Consistency, Spec §Assumptions]
- [x] CHK007 - Do FR-003 (same build with flag) and FR-004 (no flag) agree on byte identity? [Consistency, Spec §FR-003, §FR-004]

## Acceptance Criteria Quality

- [x] CHK008 - Can "nothing replayed" be measured (version counts, heads, draft branches)? [Measurability, Spec §FR-005, §SC-001]
- [x] CHK009 - Is the planted fault named for the new test? [Traceability, Spec §Assumptions]

## Scenario Coverage

- [x] CHK010 - Are same-build, other-build with flag and other-build without flag each specified? [Coverage, Spec §User Story 1]
- [x] CHK011 - Are the AC-1 transaction parts (failed batch unchanged, one commit) covered with named tests? [Coverage, Spec §Scope, §User Story 2]

## Edge Cases

- [x] CHK012 - Are an absent header build and the dry-run case addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is a transcript that does not parse addressed? [Edge Case, Spec §Edge Cases]

## Notes

- Reviewed right after generation and before `/speckit-analyze` (project rule).
