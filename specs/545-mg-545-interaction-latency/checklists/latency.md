# Interaction Latency Requirements Checklist: MG-545 Interaction latency

**Purpose**: Unit tests for the requirements of the input-feedback measurement (definition, realism, durability, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated
unchecked for the lead (autonomous run; depth standard; audience PR reviewer).

## Requirement Completeness

- [x] CHK001 Is "input feedback" defined per interaction with its start and end events? [Completeness, Clarifications]
- [x] CHK002 Are all four interactions plus the core hit test enumerated with sample counts? [Completeness, Clarifications, Spec §FR-001]
- [x] CHK003 Is the effect that each sample must produce specified (selection, preview, song change, restore)? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 Is "no fake benchmark" turned into checkable conditions (real events, real widget/editor/document/workspace, effect checks)? [Clarity, Clarifications]
- [x] CHK005 Is it explicit which rows the 100 ms target applies to and which are reported only? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK006 Is the separation of visible commit and durable flush consistent with the MG-342 debounced-durability decision? [Consistency, Clarifications]
- [x] CHK007 Is the view configuration consistent with MG-544 so frame and input numbers can be related? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK008 Can SC-001..SC-003 be verified from the recorded report alone? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [x] CHK009 Are refused drags (locks), empty-space clicks and loaded hosts addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK010 Is restoring the song after every drag required so repetitions are comparable? [Recovery, Spec §FR-006]

## Non-Functional: durability, revisions, privacy, regressions

- [x] CHK011 Is it required that edits go through the editor, document and workspace commit path (revision sequence advances once per commit)? [Durability, Plan]
- [x] CHK012 Are lock and revision invariants stated as unaffected (no product change)? [Coverage, Spec §FR-007]
- [x] CHK013 Is the user's data protected (temporary workspace only, no personal paths in reports)? [Privacy, Spec §FR-006]
- [x] CHK014 Is regression coverage of roll and workspace tests required? [Coverage, Spec §SC-004]

## Dependencies and Assumptions

- [x] CHK015 Are exclusions (OS input queue, display) named so the numbers are not read as end-to-end latency? [Assumption, Clarifications]
- [x] CHK016 Is the missing reference host recorded as an owner blocker? [Assumption, Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured misses are reported as measured per the spec's met/missed contract, not hidden
