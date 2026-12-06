# Build Requirements Quality Checklist: Archive data-only renders and cross-version fixture

**Purpose**: Merge-gate review of how MG-676 requirements are written (build domain set)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Does every user story behaviour have Given/When/Then scenarios, including negative cases (altered, unlisted and misnamed render entries)? [Completeness, Spec §US1, §US2]
- [x] CHK002 Are the contents of the note list (fields, units, sort order) fully specified? [Completeness, Spec §FR-002]
- [x] CHK003 Are the contents of the render index fully specified, including shared heads and truncation? [Completeness, Spec §FR-003, §FR-008]
- [x] CHK004 Is the behaviour for branches without a head, archived branches and empty scores specified? [Completeness, Spec §Edge Cases]
- [x] CHK005 Is import behaviour for archives with renders specified? [Completeness, Spec §FR-009]
- [x] CHK006 Is the content of the committed fixture expectation file specified? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK007 Is "matching the score" defined precisely, including how the MIDI export's same-key overlap handling is reconciled with the score? [Clarity, Spec §FR-005, Plan §A2]
- [x] CHK008 Is "readable without MidiGenesis" defined in measurable terms (which tools, no database)? [Clarity, Spec §Assumptions, §SC-002]
- [x] CHK009 Is "opens and reproduces" for the fixture defined, for both core-only and full builds? [Clarity, Spec §US2]
- [x] CHK010 Are the render entry name rules stated exactly? [Clarity, Spec §FR-010]
- [x] CHK011 Is the size cost measure named (where it is reported)? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK012 Do the Clarifications (size, transcripts, offline) agree with FR-007, FR-012 and FR-013? [Consistency]
- [x] CHK013 Do the spec's note-list fields agree with data-model.md and the contract? [Consistency, Spec §FR-002]
- [x] CHK014 Do plan Assumptions (render source, cap, toggle) agree with the requirements? [Consistency, Plan §Assumptions]

## Error and Exit-Code Semantics

- [x] CHK015 Are diagnostic codes for each refusal named and taken from the existing archive codes (no new families)? [Spec §FR-004, §FR-010, Contract]
- [x] CHK016 Is it stated that a failure is never a silent pass (planted fault fails the test)? [Spec §US2 AS4]

## Traceability

- [x] CHK017 Does every acceptance scenario map to a named test (core.r6_archive_data_only or core.r6_archive_cross_version)? [Traceability]
- [x] CHK018 Is the evidence file for the feature named? [Traceability, Gap]

## Constraints

- [x] CHK019 Is the Qt-free core constraint stated for the product code, with the Qt-linked test part identified? [Constraints, Plan §Constitution Check]
- [x] CHK020 Are offline, privacy (no transcripts, prompts, credentials in renders) and 0 USD stated? [Constraints, Spec §FR-012, §FR-013]
- [x] CHK021 Is backward compatibility (old archives without renders keep opening; renders off reproduces the old layout) stated? [Constraints, Spec §FR-007, §FR-009]

## Notes

- Review per preamble S4.1 before /speckit-tasks.
