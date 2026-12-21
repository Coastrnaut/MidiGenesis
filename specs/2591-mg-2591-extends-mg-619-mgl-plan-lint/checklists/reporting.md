# Requirements Quality Checklist: Per-section collisions and lint purity (MG-2591)

**Purpose**: Unit tests for the requirements of MG-2591 (reporting, compatibility, determinism, privacy/offline)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Are the fields of each per-section entry (section, notes, colliding notes, rate, pairs) all specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the rule for assigning a colliding note to exactly one section defined? [Completeness, Spec §Clarifications]
- [x] CHK003 - Are both compositions that are broken down (current plan, chosen layout) and their seed identified? [Completeness, Spec §Clarifications]
- [x] CHK004 - Are the CLI text, CLI JSON and MCP output surfaces all covered by requirements? [Completeness, Spec §FR-003]
- [x] CHK005 - Is the AC-2 disposition (citation of MG-625 evidence by test name) recorded? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 - Is "collision" defined by reference to the song-total definition (time overlap, 2 semitones, once per note)? [Clarity, Spec §FR-002]
- [x] CHK007 - Is the ordering of pairs and the bound on pairs per section stated? [Clarity, Spec §FR-001, §FR-003]
- [x] CHK008 - Is "lint purity" broken into measurable properties (canonical text, repeat, call order, no Qt/file/network)? [Clarity, Spec §FR-006]
- [x] CHK009 - Is it stated when the "after" text lines are printed? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK010 - Is the invariant "sections plus outside equals song total" consistent between FR-002, SC-001 and the data model? [Consistency]
- [x] CHK011 - Do the MCP schema statements (optional fields) agree between Clarifications, FR-003 and the contract? [Consistency]
- [x] CHK012 - Is the "no metric change" rule (decision 325) consistent across Clarifications, FR-004 and Assumptions? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 - Can SC-001 (exact sums) and SC-002 (0 in a single-part section) be checked objectively? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK014 - Is "unchanged pre-existing output" measurable by field and fixture? [Measurability, Spec §SC-003]
- [x] CHK015 - Does every user story have Given/When/Then scenarios or a cited test? [Acceptance Criteria]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are no-pitched-parts, empty-section, compile-failure and outside-section cases addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is the case "layout unchanged" (after equals before) specified? [Coverage, Spec §Clarifications]

## Non-Functional, Privacy and Dependencies

- [x] CHK018 - Is the offline, Qt-free, deterministic constraint stated for the breakdown and the purity check? [Non-Functional, Spec §FR-005, §FR-006]
- [x] CHK019 - Is it stated that nothing is stored, sent or applied (no new I/O, no provider)? [Privacy, Spec §Assumptions]
- [x] CHK020 - Is a performance bound or "no extra compile" statement given? [Non-Functional, Spec §SC-005, Plan]
- [x] CHK021 - Are dependencies (MG-638 planner, MG-619 lint, MG-625 evidence) and the stacked branch documented? [Dependency, Plan §Divergence]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
