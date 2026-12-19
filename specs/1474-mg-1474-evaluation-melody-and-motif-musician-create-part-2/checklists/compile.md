# Requirements Quality Checklist: Song-level theme stream (MG-1474)

**Purpose**: Unit tests for the requirements of the song-level theme stream (determinism, default byte-identity, report
format, reproduce, scope)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the exact stream key for name and position cell keys specified? [Completeness, Spec §FR-002]
- [x] CHK002 Is it stated which per-cell substreams keep their per-section keys? [Completeness, Spec §FR-002]
- [x] CHK003 Are the report's fields (track, section, index, labels) and its order specified? [Completeness, Spec §FR-004, data-model]
- [x] CHK004 Is the metadata key and its value defined, including the "off" case? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 Is the phrase labelling rule (unit, descriptor, exact/prime/new, empty) defined without undefined terms? [Clarity, Spec §FR-005]
- [x] CHK006 Is "lead-role track" defined? [Clarity, Assumptions]
- [x] CHK007 Is the CLI output line format specified exactly? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 Do the clarifications (chord following, families, base locks) agree with FR-002/FR-003? [Consistency]
- [x] CHK009 Is the report's "per lead section" consistent with the edge case for sections without notes? [Consistency, Edge Cases]

## Acceptance Criteria Quality

- [x] CHK010 Is "the idea recurs" measurable (count of later sections whose first phrase carries the song's first letter)? [Measurability, Spec §SC-001]
- [x] CHK011 Is default byte-identity stated as a measurable comparison? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK012 Are non-lead tracks, THEME/PHRASE cells, fallback engines and repeated sections addressed? [Coverage, Edge Cases]
- [x] CHK013 Is replay of a stored song with the option covered? [Coverage, Spec §US3]

## Non-Functional and Constraints

- [x] CHK014 Are determinism, offline/Qt-free and "no CHART or metric change" stated? [Spec §FR-008, §FR-009]
- [x] CHK015 Is the out-of-scope surface (GUI, MCP, grammar) stated? [Scope, Assumptions]
