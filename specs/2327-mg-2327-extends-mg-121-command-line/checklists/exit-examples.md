# Exit Examples Requirements Checklist: MG-2327

**Purpose**: Validate that the documented-exit-example requirements are complete, clear and testable
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is every documented exit 4 and exit 6 example listed with its expected exit and message? [Completeness, Spec §User Story 1, contracts/exit-examples.md]
- [ ] CHK002 - Is the link between the assertions and the troubleshooting table required? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK003 - Is the failing batch item defined concretely? [Clarity, Spec §Clarifications]
- [ ] CHK004 - Is the table check defined (key phrases per row)? [Clarity, Spec §Clarifications]

## Consistency

- [ ] CHK005 - Do the expected codes agree with the docs/cli/README.md exit table (4 parse, 6 export/generation)? [Consistency]
- [ ] CHK006 - Is "no product change" consistent with every FR? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [ ] CHK007 - Is the planted fault named? [Traceability, Spec §Assumptions]
- [ ] CHK008 - Are SC-001 and SC-002 measurable? [Measurability, Spec §Success Criteria]

## Scenario and Edge Coverage

- [ ] CHK009 - Are the all-items-fail case and the made-up song.wav input addressed? [Edge Case, Spec §Edge Cases]

## Scope

- [ ] CHK010 - Are AC-1 and AC-2 described well enough to become their own ids, and is AC-3's coverage named? [Scope, Spec §Scope of this feature]

## Notes

- Reviewed right after generation and before `/speckit-analyze` (project rule).
