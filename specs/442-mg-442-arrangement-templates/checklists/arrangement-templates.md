# Requirements Quality Checklist: MG-442 Arrangement templates

**Purpose**: Reviewer audit of the MG-442 requirements (draft alternative without overwrite, lock/revision invariants, offline, durability, human control, privacy, keyboard access, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated items are left unchecked for the lead (autonomous run: depth standard, audience
reviewer).

## Requirement Completeness

- [x] CHK001 Are both storage outcomes (workspace alternative branch, legacy new file) specified with what is created and what stays unchanged? [Completeness, Spec §FR-008, §FR-010]
- [x] CHK002 Is every refusal reason listed together with "nothing stored"? [Completeness, Spec §FR-009]
- [x] CHK003 Are the preview contents (mapping, repeats/cuts, silent tracks, totals, notices, locks) all enumerated? [Completeness, Spec §FR-007]
- [x] CHK004 Is the ownership rule for notes, controllers, chords and key changes defined, including material outside every section and tick-0 program changes? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK005 Is the source-matching order (type, cycle, closest energy, earliest tie, whole song) unambiguous? [Clarity, Spec §FR-004]
- [x] CHK006 Is the branch naming rule, including collision suffixes, stated exactly? [Clarity, Spec §Clarifications]
- [x] CHK007 Is "stale" defined by a concrete comparison (fingerprint and revision token)? [Clarity, Spec §Clarifications]
- [x] CHK008 Are note-id rules for repeated placements precise enough to test uniqueness? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK009 Is the lock rule consistent with the workspace's own commit rule and with MG-437's fail-closed convention? [Consistency, Spec §Clarifications]
- [x] CHK010 Do the Edge Cases and FR-009 agree on the multi-metre refusal? [Consistency, Spec §Edge Cases, §FR-009]
- [x] CHK011 Is the "no overwrite" acceptance consistent across user story 3, FR-008 and FR-010 (main head, open song, undo history, files)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 Can "main branch unchanged" be verified objectively (token and content)? [Measurability, Spec §SC-003]
- [x] CHK013 Is the large-fixture outcome stated as a measurement without an unsupported performance claim? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK014 Are read-only workspace and concurrent change (stale) scenarios covered? [Coverage, Spec §US3]
- [x] CHK015 Are empty song, song without sections, metre mismatch, unknown template and existing file covered? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is a partial failure after branch creation (commit refused) addressed? [Recovery, Plan §Thread and transaction boundaries]

## Non-Functional Requirements

- [x] CHK017 Is the no-network requirement explicit? [Security, Spec §FR-012]
- [x] CHK018 Are keyboard access and accessible names required for every action? [Accessibility, Spec §FR-011]
- [x] CHK019 Is it specified that the alternative is authored by the person (not an agent) and never written to main? [Human control, Plan §Summary]
- [x] CHK020 Are privacy expectations stated (no prompt or provider data involved; file path chosen by the person)? [Privacy, Gap]

## Dependencies and Assumptions

- [x] CHK021 Is reuse of the unchanged MG-251 catalog and the existing compose path stated (regression)? [Dependency, Spec §Assumptions]
- [x] CHK022 Is the decision to drop later tempo changes documented with a notice? [Assumption, Spec §Assumptions]
- [x] CHK023 Is the evidence expected (red phase, targeted tests, core-only build, research source) identified? [Traceability, Plan §Technical Context]

## Notes

- Gap found for CHK020 and resolved: FR-012 now states that no prompts, transcripts or credentials are handled and writes go only to the open workspace or the chosen file.
- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; non-overwriting templates, shared region-lock check, read-only overlay and comparison and the large-fixture phase gate cross-checked against tests.
