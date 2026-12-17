# Notes Contract Checklist: Song factory per-song listening notes (MG-3663)

**Purpose**: Unit tests for the requirements of notes.txt and the listen event
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement text adequate, not that the code is done.

## Requirement Completeness

- [x] CHK001 Is the record named as the only source of the notes, and is the order of every section fixed? [Completeness, Spec §FR-001]
- [x] CHK002 Are the shape and limits of the listen event (author kind, text length, place length, no files) specified? [Completeness, Spec §FR-003]
- [x] CHK003 Are all refusal codes and their triggers listed for writing and for checking? [Completeness, Spec §FR-006, §FR-007, contracts/notes.md]
- [x] CHK004 Is the source of each quoted list (facts, listen for, remarks, likeness, read-back, twist) named? [Completeness, Spec §FR-004, Clarifications]
- [x] CHK005 Is the treatment of secrets in a person's listen text specified? [Gap, Security]

## Requirement Clarity

- [x] CHK006 Is the "not listened to" wording given exactly? [Clarity, Spec §FR-002]
- [x] CHK007 Is the quality-word list given exactly, with its matching rule? [Clarity, Spec §Clarifications]
- [x] CHK008 Are the facts keys and their display forms specified? [Clarity, Spec §Clarifications, data-model.md]
- [x] CHK009 Is the time zone and source of every time shown specified? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK010 Is "a person may judge, a tool may not" consistent between US4 and FR-006? [Consistency]
- [x] CHK011 Is the "no notes event" decision consistent with FR-007's regenerate-and-compare check? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK012 Can SC-001 (a pinned expected text) be measured objectively? [Measurability, Spec §SC-001]
- [x] CHK013 Are held and stale outcomes measurable through exact first lines and codes? [Measurability, Spec §SC-002, §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 Are songs that are not finished (planned, uncertain, replied, failed) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Are missing optional header fields and a missing scores step addressed? [Edge Case, Spec §US1, §Edge Cases]
- [x] CHK016 Is a broken or tampered record addressed? [Exception Flow, Spec §US3]

## Non-Functional, Dependencies and Assumptions

- [x] CHK017 Is determinism (no clock reads, same bytes) stated as a requirement? [Non-Functional, Spec §FR-008]
- [x] CHK018 Is the dependency on the post-step for scores data documented as an assumption? [Assumption, Spec §Assumptions]
- [x] CHK019 Is the CLI surface (write, check, show, listen via record event) fully specified? [Completeness, Spec §FR-009]
- [x] CHK020 Is the use of dev fixtures only stated? [Assumption, Spec §Assumptions]
