# Versioned Rhythm Metric Requirements Checklist (MG-2074)

**Purpose**: Unit tests for the requirements of `rhythm.accent_alignment_v2` and the old-id freeze
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are formula, units, range, unknown rule and the note set (drums included) stated? [Completeness, Spec §FR-001]
- [x] CHK002 Is the source and syntax of a declared grouping specified, with the fit rule and malformed-value handling? [Completeness, Spec §FR-002, §Edge Cases]
- [x] CHK003 Is the default grouping defined for every metre, including very short x/8 bars (1/8, 2/8)? [Gap, Spec §Edge Cases]
- [x] CHK004 Is the group unit in ticks defined (bar length / numerator)? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK005 Is "strong position" defined exactly (group start tick, exact match)? [Clarity, Spec §FR-001, §Clarifications]
- [x] CHK006 Is the per-bar metre lookup stated as the difference from the old id? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK007 Does the 4/4 single-metre case equal the old id, and is that stated as an acceptance check? [Consistency, Spec §US1]
- [x] CHK008 Are the in-place versus versioned routes resolved consistently with the research ruling (versioned)? [Consistency, Spec §Clarifications, Plan §Research]

## Acceptance Criteria Quality

- [x] CHK009 Is the planted 3+3+2 answer measurable (strong eighths 1, 4, 7; v2 above 0.5)? [Measurability, Spec §US1]
- [x] CHK010 Is the identity criterion measurable (0 changed old values; chart bytes green)? [Measurability, Spec §FR-004]

## Scope

- [x] CHK011 Is it explicit that CHART, lock statistics and weight profiles keep reading the old id? [Scope, Spec §FR-003]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
