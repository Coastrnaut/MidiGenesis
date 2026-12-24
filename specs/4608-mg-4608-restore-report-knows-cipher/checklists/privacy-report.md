# Privacy and Report Requirements Checklist: Restore's report knows the transcript cipher

**Purpose**: Unit tests for the requirements of MG-4608
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [ ] CHK001 - Are both restore forms (into a workspace, import as a new workspace) named in the requirements? [Coverage, Spec §Clarifications]
- [ ] CHK002 - Are all three transcript reasons (excluded, protected, never recorded) covered by an acceptance scenario? [Coverage, Spec §User Story 1]
- [ ] CHK003 - Is the behaviour on a platform without a cipher stated? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 - Is "openable here" defined in terms a test can set up (same scheme, decrypts, magic header)? [Clarity, Spec §Words]
- [ ] CHK005 - Is it clear that only counts change and no wording changes? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK006 - Does the "only caller" fact agree with the clarification on restore forms? [Consistency, Spec §Facts]
- [ ] CHK007 - Is the hash-mismatch case consistent with how the report already counts? [Consistency, Spec §Edge Cases]

## Privacy and Safety

- [ ] CHK008 - Is it stated that no transcript text is printed, logged or written while counting? [Completeness, Spec §FR-004]
- [ ] CHK009 - Is it stated that the report never changes the restore result or exit code? [Completeness, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK010 - Can SC-001 and SC-002 be measured from the command's text and JSON alone? [Measurability]
- [ ] CHK011 - Does the planted fault turn exactly one named test red? [Measurability, Spec §SC-003]

## Dependencies

- [ ] CHK012 - Is the dependency on MG-2535's report and MG-491's cipher scheme stated? [Dependency, Spec §Input]

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
