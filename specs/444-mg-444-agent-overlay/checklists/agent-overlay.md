# Requirements Quality Checklist: MG-444 Agent overlay

**Purpose**: Reviewer audit of the MG-444 requirements (real ids on click, stored statuses without invented progress, read-only, offline, keyboard access, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. Generated items are left unchecked for the lead (autonomous run: depth standard, audience
reviewer).

## Requirement Completeness

- [x] CHK001 Are all record sources of AI work named (session tasks, session proposals, agent candidates on draft branches)? [Completeness, Spec §FR-001]
- [x] CHK002 Is every id a cell lists specified (proposal id, candidate revision id, branch, task index)? [Completeness, Spec §FR-003]
- [x] CHK003 Are the harmony row, new-tracks row and outside-sections column defined? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK004 Is the comparison baseline (current main head) and the meaning of added/removed/changed stated precisely? [Clarity, Spec §Clarifications, §FR-002]
- [x] CHK005 Is "agent candidate" defined so person-made alternatives are excluded? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "stale" defined by a concrete token comparison? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 Is the no-percentage rule consistent across cells, detail list, status line and text equivalents? [Consistency, Spec §FR-004, §SC-003]
- [x] CHK008 Is task coverage consistent with tasks storing only a role (no invented scope)? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK009 Can "click resolves real ids" be verified by comparing with stored records? [Measurability, Spec §SC-002]
- [x] CHK010 Can "read only" be verified objectively (heads, versions, checkpoint unchanged)? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK011 Are no-workspace, unreadable record and missing-candidate states covered? [Exception, Spec §Edge Cases, §FR-006]
- [x] CHK012 Is the refresh behaviour (open, song change, explicit) defined without polling? [Coverage, Spec §Clarifications]

## Non-Functional Requirements

- [x] CHK013 Is the no-network requirement explicit? [Security, Spec §FR-009]
- [x] CHK014 Are keyboard and text-equivalent requirements stated for the grid? [Accessibility, Spec §FR-008]
- [x] CHK015 Is it stated that no prompt or transcript text is shown (only stored summaries and ids)? [Privacy, Gap]

## Dependencies and Assumptions

- [x] CHK016 Is it stated that accepting/rejecting stays with the existing composer session and workbench? [Assumption, Spec §Assumptions]

## Notes

- Gap noted for CHK015: the overlay shows proposal summaries from the session record (already shown by the composer session panel) and never transcripts; the plan reads no transcript table. Left for the reviewer.
- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; non-overwriting templates, shared region-lock check, read-only overlay and comparison and the large-fixture phase gate cross-checked against tests.
