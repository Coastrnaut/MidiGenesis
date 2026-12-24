# Privacy and Storage Requirements Checklist: Claude Code answers are not kept before Apply

**Purpose**: Unit tests for the requirements of MG-4607 (what is stored, where, when; owner gate; lost-work safety)
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [ ] CHK001 - Are all places where answer text could be written named (answer file, stream file, call record, panel state, song folder, logs)? [Completeness, Spec §FR-001, §FR-002, §FR-005]
- [ ] CHK002 - Are both studio entry points (AI verbs tab, New song with AI) covered by each requirement? [Coverage, Spec §User Story 1]
- [ ] CHK003 - Is the transcripts-on path specified for success, cipher missing, store refusal and size limit? [Completeness, Spec §FR-003, §Edge Cases]
- [ ] CHK004 - Is what happens to answer files written by earlier versions stated? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "transcripts on" tied to one setting the person can see (which page, which control)? [Clarity, Spec §Words]
- [ ] CHK006 - Is "except as part of the musical result the person applies" bounded (chart text yes, words around it no)? [Clarity, Spec §FR-001]
- [ ] CHK007 - Are the proposed sentences given word for word with their places? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK008 - Are the three reversed decisions (MG-3588 FR-016, MG-4067, MG-4398) each named with what replaces them? [Consistency, Spec §Conflicts]
- [ ] CHK009 - Is the "encrypted" promise consistent with the store the plan chooses (MG-491, not the unencrypted MG-179 store)? [Consistency, Plan §Finding]
- [ ] CHK010 - Do the lost-work rules (musical result stored before display, ask before closing an unused paid answer) agree with keeping the text only in memory? [Consistency, Spec §FR-004, §Clarifications]

## Owner Gate

- [ ] CHK011 - Is the owner decision (follow the new rule or keep the earlier decisions) stated with both outcomes? [Traceability, Spec §FR-007, §FR-008]

## Acceptance Criteria Quality

- [ ] CHK012 - Can SC-001 be measured by a plain search of the data and project folders for a planted phrase? [Measurability, Spec §SC-001]
- [ ] CHK013 - Does SC-004 name what the restart must show and what it must not send? [Measurability, Spec §SC-004, §FR-006]
- [ ] CHK014 - Is the test change of FR-009 listed per test? [Completeness, Spec §FR-009]

## Scope

- [ ] CHK015 - Is the API route's behaviour stated (checked, no files) rather than assumed? [Assumption, Spec §Assumptions]
- [ ] CHK016 - Is the exclusion of command-line factory batches stated with its rule? [Scope, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
