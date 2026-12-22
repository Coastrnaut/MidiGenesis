# Consent Checklist: an assistant merge never changes the song consent (MG-2443)

**Purpose**: Validate the consent requirements before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is every field that "unchanged" covers listed for a song grant (project, anchor, scope, actor, recorded time)? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the whole consent record (provider grants too) covered, not only song grants? [Completeness, Spec §FR-002]
- [x] CHK003 - Are both assistant write paths (merge and promotion) named? [Coverage, Spec §US1]

## Requirement Clarity

- [x] CHK004 - Is "reopen" defined as one concrete step? [Clarity, Spec §Assumptions]
- [x] CHK005 - Is it stated that reading the consent after the reopen writes nothing? [Clarity, Spec §FR-002]
- [x] CHK006 - Is "consent record" defined as the store the studio and CLI read? [Clarity, Spec §Assumptions]

## Scenario and Edge Coverage

- [x] CHK007 - Are refused merges (stale token, wrong target) given a stated consent outcome? [Edge Case, Spec §Edge Cases]
- [x] CHK008 - Is the outcome for a song that never had consent stated? [Edge Case, Spec §FR-004]
- [x] CHK009 - Is the absence of any consent tool stated for both grant states, with a refused "consent" argument? [Coverage, Spec §FR-003]

## Privacy and Safety

- [x] CHK010 - Is it stated that the check never touches the person's real consent store? [Privacy, Spec §FR-005]
- [x] CHK011 - Is "no provider, no network" stated? [Offline, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK012 - Is the test name tied to the requirements and to a named planted fault? [Measurability, Spec §FR-006]
- [x] CHK013 - Are the ledger's other acceptance lines given an explicit disposition with the covering tests named? [Scope, Spec §Scope notes]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
