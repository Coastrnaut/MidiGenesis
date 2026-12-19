# Diagnostic Requirements Quality Checklist: zero-length notes in the chart writer

**Purpose**: Unit tests for the requirements of the zero-length diagnostic
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the item satisfied (reviewed in the autonomous run at the lead's request; no
spec fix needed).

## Requirement Completeness

- [x] CHK001 - Is the diagnostic's code, severity and message content (lane, count, first tick) specified? [Completeness, Spec §FR-001, §Key Entities]
- [x] CHK002 - Is the treatment of the written bytes (unchanged) stated? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the callers that must surface the diagnostic named? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the census requirement (counts only, where it is recorded) stated? [Completeness, Spec §SC-002]

## Requirement Clarity

- [x] CHK005 - Is "zero-length note" defined, and distinguished from short pattern notes the writer drops? [Clarity, Spec §Key Entities, §Edge Cases]
- [x] CHK006 - Is per-lane grouping (one diagnostic per lane) stated? [Clarity, Spec §Clarifications, §FR-001]

## Requirement Consistency

- [x] CHK007 - Is "diagnose and keep writing" consistent with MG-3714's faithful round trip and research P2's "refuses or diagnoses"? [Consistency, Spec §Clarifications]
- [x] CHK008 - Is warning severity consistent with "no export refused"? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK009 - Do AC-1..AC-3 map to SC-001..SC-003? [Measurability, Spec §SC]
- [x] CHK010 - Is the clean-chart case (no diagnostic, same bytes) an acceptance scenario? [Coverage, Spec §User Story 1]

## Dependencies and Assumptions

- [x] CHK011 - Is the assumption that verbatim notes are the only source of written zero-length notes stated with its reason? [Assumption, Spec §Assumptions]
