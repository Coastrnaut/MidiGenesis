# Importer Requirements Quality Checklist: chart-import lane by part

**Purpose**: Unit tests for the MG-3728 requirements (lane rule, fallbacks, report, round trip, determinism)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is a "part" defined unambiguously, including files with one track (format 0)? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK002 Is the source of a part's track name defined when a track has several or no FF03 events? [Completeness, Spec §FR-002]
- [ ] CHK003 Are all three name forms that name a lane listed, with the comparison rule (case, spaces)? [Completeness, Spec §FR-003]
- [ ] CHK004 Is the GM program table given for all 128 programs in both dialects? [Completeness, Spec §FR-011, Plan research R2]
- [ ] CHK005 Is the drum-part fallback (most frequent pitch, tie rule, unmapped pitch) specified? [Completeness, Spec §FR-004, research R3]
- [ ] CHK006 Are the report fields of a part and of a diagnostic each named? [Completeness, Spec §FR-007, contracts/cli.md]

## Requirement Clarity

- [ ] CHK007 Is the choice order between named, program and order parts stated so that no fallback can take a named lane? [Clarity, Spec §FR-005]
- [ ] CHK008 Is the exact standard-error warning text and its exit code stated? [Clarity, Spec §FR-006, contracts/cli.md]
- [ ] CHK009 Is "the program at the part's first note" defined when two parts share a channel? [Clarity, Spec §FR-008]
- [ ] CHK010 Is it clear whether overlap lanes count as order fallbacks? [Clarity, Spec §FR-009, Edge Cases]

## Requirement Consistency

- [ ] CHK011 Do the acceptance lanes in the stories (TPT, BASS, SNARE) agree with the name rule and the program table? [Consistency, Spec §US1-US2, research R2]
- [ ] CHK012 Is the self-check (per channel) consistent with parts now being per track and channel? [Consistency, Spec §FR-010]
- [ ] CHK013 Is the report schema name kept, with only additive fields, consistent with MG-3714's contract? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK014 Does each ledger acceptance item AC-1..AC-4 map to a measurable success criterion? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK015 Is research P8's "planted unnamed track falls back to its program, with a diagnostic" covered by a criterion? [Coverage, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK016 Are duplicate names, multi-channel tracks, names that name no lane and taken program lanes each addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 Is the too-many-lanes refusal kept and stated? [Exception Flow, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK018 Is determinism (byte-identical reruns) required? [Non-Functional, Spec §FR-012, SC-005]
- [ ] CHK019 Is the MG-3714 performance bound (10,000 notes under 5 s) kept? [Non-Functional, Plan Technical Context]
- [ ] CHK020 Is it stated that tests use planted MIDI only and that real-song validation is outside the committed tests? [Assumption, Spec §Assumptions]
- [ ] CHK021 Is the boundary with MG-3729 (track-name round trip, sections, title) and MG-3720 stated? [Scope, Spec §Assumptions]
- [ ] CHK022 Is the MCP tool's behaviour stated? [Dependency, Clarifications]

## Notes

- `/speckit-implement` reads this checklist's state and never changes its markers.
