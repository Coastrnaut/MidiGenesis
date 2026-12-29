# Merge-Path and Provenance Requirements Quality Checklist: MG-4704

**Purpose**: Unit tests for the requirements of MG-4704 (Promote draft outside the merge commit; author lost on reopen)
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.
Outside review 2026-12-25: all items judged against spec, plan and contracts after the lead decision of 2026-12-25
(FR-008: a partial promotion still runs the MG-2011 refusal). CHK018: the open owner decision ("author not recorded"
wording) is recorded with its default, so the item is met; the decision itself stays open for the owner.

## Requirement Completeness

- [x] CHK001 - Are all four gaps of the old promote path (semantic hold, remembered merge, partial commit, left-out parts unseen) each covered by a requirement? [Completeness, Spec §Background, §FR-001..FR-005]
- [x] CHK002 - Are both modes (collaborative and autonomous) in scope and named? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is the saved author's content (fields and bounds) specified? [Completeness, Spec §Clarifications, data-model.md]
- [x] CHK004 - Is behaviour for records written before the change specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "left out" defined (locked on main, outside scope, other leftOut reasons) so the summary content is unambiguous? [Clarity, Spec §FR-002]
- [x] CHK006 - Is the fast-forward promise stated precisely (content equal to the draft, two parents, decision Promote)? [Clarity, Spec §FR-004]
- [x] CHK007 - Is the semantic-hold hint's wording marked owner wording and its location (studio line) stated? [Clarity, Spec §US2]

## Requirement Consistency

- [x] CHK008 - Is promotion's partial-merge behaviour consistent with Edit > Merge from branch (MG-4263)? [Consistency, Spec §SC-002]
- [x] CHK009 - Is the decision kind (Promote) consistent with MG-2011's rejected-candidate refusal that keys on it? [Consistency, research.md R2]
- [x] CHK010 - Do the live and the reopened approval use the same author label rule? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK011 - Does every FR carry a Given/When/Then and a planted fault naming the test that turns red? [Measurability, Spec §FR-001..FR-007]
- [x] CHK012 - Is SC-002 ("same stored content as Edit > Merge") measurable by content hash? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK013 - Is the later re-merge of a partially promoted draft covered? [Coverage, Spec §US1 scenario 2, §FR-005]
- [x] CHK014 - Are unchanged refusals (unsaved edits, conflicts, rejected candidate) listed so they are not regressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is a malformed saved author handled? [Edge Case, Spec §Edge Cases]

## Non-Functional, Privacy and Dependencies

- [x] CHK016 - Does the spec state that only labels are saved for the author (no prompt, reply or key)? [Privacy, Spec §Edge Cases]
- [x] CHK017 - Is compatibility of the saved record both ways (old reader, new record; new reader, old record) stated? [Dependency, Spec §Assumptions]
- [x] CHK018 - Is the open owner decision on old-record wording recorded with its default? [Assumption, Spec §Clarifications]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
- Ticked by hand on 2026-12-28 from the outside reader's report: C:/GIT/MidiGenesis-tmp/closeout/converge-lostwork-g14.md, "Third reading", (2).
