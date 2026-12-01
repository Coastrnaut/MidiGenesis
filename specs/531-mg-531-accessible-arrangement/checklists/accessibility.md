# Accessibility Requirements Checklist: MG-531 Accessible arrangement

**Purpose**: Reviewer-owned requirements-quality review of keyboard parity and textual task status
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer (lead) judged the requirement-quality criterion satisfied, not that the code is
done. Generated unchecked; `/speckit-implement` reads but never toggles these markers. Depth: standard; audience: lead.

## Requirement Completeness

- [ ] CHK001 - Is every pointer gesture of the arrangement timeline enumerated with its keyboard equivalent? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the "end state" that defines parity (focused section, active and selected tracks, range, viewport, notifications) listed explicitly? [Completeness, Spec §US1]
- [ ] CHK003 - Are the parts of the cell status text (track, position among tracks, section, bars, recorded work) fully specified? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is the content of the full arrangement listing (tracks, sections, note counts, work, unscoped items) specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 - Is the starting bar of the keyboard bar cursor defined unambiguously, including clamping? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is it clear that arrow browsing of sections does not change the selection while Enter does? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is the wording used when no overlay is supplied or a cell has no work defined exactly? [Clarity, Spec §US2 AS2]

## Requirement Consistency

- [ ] CHK008 - Are the new keys consistent with the MG-527 keymap conventions (no window-key conflict, reserved keys untouched)? [Consistency, Spec §FR-009]
- [ ] CHK009 - Is the status wording consistent with the MG-444 overlay's stored status words (no new progress vocabulary)? [Consistency, Spec §FR-005]
- [ ] CHK010 - Are existing timeline keys (MG-436) preserved without changed meaning? [Consistency, Spec §NFR-002]

## Acceptance Criteria Quality

- [ ] CHK011 - Can SC-001 (identical end state) be measured by comparing two views without human judgement? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is SC-003 (reference equals code table) objectively checkable? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are songs without sections, without tracks, and with a failed timeline build covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the stale-overlay case (candidate against an older version) covered in the wording? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is leaving the timeline by Tab/F6 (no keyboard trap) required? [Coverage, Spec §FR-009]
- [ ] CHK016 - Is multi-track scope for the bar cursor (several selected tracks) specified as for the pointer? [Coverage, Spec §Clarifications]

## Non-Functional Requirements

- [ ] CHK017 - Is it stated that nothing in this feature writes the song or the workspace (locks and revisions untouched)? [Non-Functional, Spec §NFR-001]
- [ ] CHK018 - Is "no network" stated? [Non-Functional, Spec §NFR-001]
- [ ] CHK019 - Does the listing avoid exposing anything beyond the song's own track/section names and stored ids (privacy)? [Gap, Privacy]

## Dependencies and Assumptions

- [ ] CHK020 - Is the concurrent MG-530 work and the file boundary recorded? [Dependency, Spec §Dependency]
- [ ] CHK021 - Is the absence of a Narrator run recorded as owner-pending rather than claimed? [Assumption, Spec §Assumptions]

## Notes

- Agent note: CHK019 is inherent (the listing uses only song names and stored ids from the overlay); left unchecked for the lead.
