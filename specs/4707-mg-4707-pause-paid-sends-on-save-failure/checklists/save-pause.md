# Save-Failure Pause Requirements Quality Checklist: MG-4707

**Purpose**: Unit tests for the requirements of MG-4707 (paid sends while saving fails; workbench unsaved preview)
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.
Outside review 2026-12-25: all items judged against spec, plan and contracts after the lead decision of 2026-12-25
(FR-008: the Provider studio's real test call, and its batch send, pause too).

## Requirement Completeness

- [x] CHK001 - Is every paid send door listed (window, AI panel, brief editor, AI song flow, AI connection, Claude Code route, factory, Provider studio test call)? [Completeness, Spec §Background, §FR-001..FR-005]
- [x] CHK002 - Is the request journal's tracker wiring stated as its own requirement? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the workbench's two buttons both covered? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK004 - Is it defined which requests count as paid, and that local and mock ones wait too, except the mock test call? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "saving fails" defined per door (song tracker, call record, factory record and event)? [Clarity, Spec §Clarifications]
- [x] CHK006 - Are the refusal code and the order (before consent, budget and journal) stated? [Clarity, Spec §Clarifications, §Edge Cases]
- [x] CHK007 - Are the new texts marked owner wording? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK008 - Is the new check consistent with the composer session's existing MG-833 check (same state, same meaning)? [Consistency, Spec §Background]
- [x] CHK009 - Is the factory's new stop consistent with its existing "no record, no send" stop? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK010 - Does every FR carry a Given/When/Then and a planted fault naming the red test? [Measurability, Spec §FR-001..FR-007]
- [x] CHK011 - Is "zero requests" measurable at a counting fake for every door? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is the recovery path (save succeeds, person sends again, exactly one request) specified? [Recovery, Spec §US1 scenario 4, §FR-007]
- [x] CHK013 - Is the in-flight answer case specified (not cancelled, saved later)? [Edge Case, Spec §Clarifications]
- [x] CHK014 - Is the "no song folder" case specified? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the race (failure clears between check and send) addressed? [Edge Case, Spec §Edge Cases]

## Dependencies and Overlaps

- [x] CHK016 - Are overlaps with MG-833, MG-4698, MG-4647 and MG-4666 named with what each keeps? [Dependency, Spec §Assumptions]
- [x] CHK017 - Is it stated that a paused send reserves no budget and counts no request? [Non-Functional, Spec §Clarifications]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
- Ticked by hand on 2026-12-28 from the outside reader's report: C:/GIT/MidiGenesis-tmp/closeout/converge-lostwork-g14.md, "Third reading", (2).
