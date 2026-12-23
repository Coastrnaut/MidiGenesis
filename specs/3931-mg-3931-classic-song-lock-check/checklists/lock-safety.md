# Lock Safety Checklist: A lock holds in a classic song as it does in a song folder

**Purpose**: Test whether the requirements say completely and clearly which changes the locks stop, and which they do not
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that the reviewer found the requirement well written. It does not mean that the code is done.

## Requirement Completeness

- [x] CHK001 Are all ways to change a classic song named or bounded, so that none is left without a rule? [Completeness, Spec §FR-001] - met: FR-001 bounds it to the edit path and lists nine ways (added in this review); approval is FR-004, loading FR-006
- [x] CHK002 Are all five kinds of lock, and what each protects, covered by the rule? [Completeness, Spec §FR-002] - met: FR-002 names tracks, notes, chords, sections, regions and that locked bars are heard as before
- [x] CHK003 Is every change that is not checked listed by name? [Completeness, Spec §FR-005, §FR-006, §FR-007] - met: FR-005 Undo and Redo, FR-006 loading, FR-007 comparison; FR-009 for three track settings
- [x] CHK004 Does the spec say what stays unchanged after a refusal? [Completeness, Spec §FR-003] - met: FR-003: song, undo steps, unsaved mark, files

## Requirement Clarity

- [x] CHK005 Is it clear which song an edit is compared with? [Clarity, Spec §Clarifications] - met: Clarifications, first answer; FR-001 "the song shown at that moment"
- [x] CHK006 Are the refusal codes and the content of the message specified exactly? [Clarity, Spec §FR-003] - met: FR-003 gives both codes and the content; the exact texts are in contracts/lock-rule.md
- [x] CHK007 Is "a step that changes locks and locked music together" separated from a step that sets a new lock and changes other music? [Clarity, Spec §FR-002] - met: FR-002 last sentences and the second clarification
- [x] CHK008 Is it stated which settings of a locked track may change? [Clarity, Spec §FR-009] - met: FR-009 lists both sides

## Requirement Consistency

- [x] CHK009 Do both song forms follow one rule, with each remaining difference named? [Consistency, Spec §FR-002, §FR-009] - met: FR-002 now names the only differences (added in this review)
- [x] CHK010 Is the order of the check and the tempo question free of contradiction with MG-2213? [Consistency, Spec §FR-008] - met: FR-008, story 4; Assumptions say which part of MG-2213 is replaced
- [x] CHK011 Is it clear which answer comes first when the piano roll refuses too? [Consistency, Spec §Assumptions] - met: Edge Cases ("its answer is shown") and Assumptions, first item
- [x] CHK012 Is undo in a passage treated the same way in every section of the spec? [Consistency, Spec §FR-001, §FR-005] - met: FR-001, story 1 scenario 4 (an edit) against FR-005 "plain Undo"

## Acceptance Criteria Quality

- [x] CHK013 Can "every way to edit against every kind of lock" be counted? [Measurability, Spec §SC-001] - met: SC-001: nine ways (FR-001) by five kinds of lock where the way can reach it; undo in a passage counts in a classic song only (Opened again and corrected 2026-12-23; right in the second reading of rechecks/round3-boxes-n.md: SC-001 excepts undo in a passage for song folders, and the code refuses it there for every song, document.cpp:566-569, so the count can be reached.)
- [x] CHK014 Does each planted fault name the test that must fail? [Measurability, Spec §SC-003] - met: SC-003: table, approval test, comparison test, passage undo test
- [x] CHK015 Can "the same project file as before" be measured without the old build? [Measurability, Spec §SC-004] - met: SC-004 compares with the same edit on a plain copy (reworded in this review)

## Scenario and Edge Case Coverage

- [x] CHK016 Are requirements given for an approval that also sets or clears locks? [Coverage, Spec §FR-004] - met: FR-004, story 2 scenario 2, fourth clarification
- [x] CHK017 Are locked bars that are only heard differently covered (tempo, metre, key, controllers)? [Coverage, Spec §Edge Cases] - met: Edge Cases, third item; FR-002 "heard as before"; FR-008 for tempo, metre, key
- [x] CHK018 Is the behaviour given when the stored region locks cannot be read? [Edge Case, Spec §Edge Cases] - met: Edge Cases, first item
- [x] CHK019 Are two sections with one name covered? [Edge Case, Spec §Edge Cases] - met: Edge Cases, second item
- [x] CHK020 Is it stated how the person gets out: unlocking, going back, loading another song? [Coverage, Recovery, Spec §US3] - met: Story 3 scenarios 1, 3 and 4

## Non-Functional, Dependencies and Assumptions

- [x] CHK021 Is the cost for songs without locks addressed? [Non-Functional, Plan §Technical Context] - met: plan.md Technical Context, research.md D6
- [x] CHK022 Are the borders to MG-3928, 3932, 3934 and 3938 written down? [Dependency, Spec §Assumptions] - met: Assumptions, items 1 to 3; FR-009 for MG-3938
- [x] CHK023 Are network, privacy and storage effects stated? [Non-Functional, Spec §Assumptions] - met: Assumptions, last item: offline, no stored field, no new setting

## Notes

- `/speckit-implement` reads the state of these items and does not change them.
