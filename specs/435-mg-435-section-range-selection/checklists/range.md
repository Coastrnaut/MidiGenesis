# Range Selection Requirements Checklist: MG-435 Section range selection

**Purpose**: Reviewer-owned unit tests for the requirements of exact range scopes, their export and visible scope.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/range-contract.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation completion. Generated unchecked for the lead. `/speckit-implement` reads checklist state but does not modify markers.

Defaults (autonomous run): depth Standard; audience lead reviewer at merge; focus exactness, staleness and visibility.

## Requirement Completeness

- [x] CHK001 Are all scope fields (ticks, bars, alignment, tracks, notes, held-over, locked, sections, fingerprint) enumerated? [Completeness, Spec §FR-001]
- [x] CHK002 Are all ways of creating, extending and clearing a selection listed (marker, lane, shift-click, keys, Escape)? [Completeness, Spec §FR-009]
- [x] CHK003 Are all typed refusals listed with triggers? [Completeness, Spec §FR-004, data-model]

## Requirement Clarity

- [x] CHK004 Is note membership (start in [begin, end)) and the held-over rule unambiguous? [Clarity, Spec §FR-003]
- [x] CHK005 Is the bar chosen by a mid-bar click and the extension rule defined? [Clarity, Clarifications]
- [x] CHK006 Are 0-based storage and 1-based display of bars stated consistently? [Clarity, Spec §FR-001]
- [x] CHK007 Is the scope document's format and version stated exactly? [Clarity, Clarifications, data-model]

## Requirement Consistency

- [x] CHK008 Is start-based membership consistent with MG-432 clip ownership? [Consistency, research Decision 1]
- [x] CHK009 Is the lock policy consistent with Round 3 lock rules (visible counts, refusal left to the edit path)? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK010 Is the oracle for exact ticks and IDs independent and over a stated number of songs? [Measurability, Spec §SC-001]
- [x] CHK011 Is "visible scope" measurable (band geometry, text content, accessible text)? [Measurability, Spec §FR-008]

## Scenario and Edge Case Coverage

- [x] CHK012 Are stale scope, remap after edits and removed tracks covered? [Coverage, Spec §US2, §FR-005]
- [x] CHK013 Are empty, out-of-range, unknown-track/section and very large scopes covered? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK014 Is the privacy content of the exported document bounded (IDs and counts only)? [Privacy, Spec §FR-006]
- [x] CHK015 Are keyboard and single-pointer paths required for every range operation? [Accessibility, Spec §US3]
- [x] CHK016 Is it explicit that selection never changes or persists the song and that no network is involved? [Non-Functional, Spec §FR-010, Assumptions]

## Dependencies and Assumptions

- [x] CHK017 Is it stated which later features consume the scope (edit commands, orchestration footprints) and that persistence is theirs? [Assumption]
- [x] CHK018 Is the dependency on MG-432..MG-434 and the recorded divergence documented? [Dependency, Spec header]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; read-only timeline model, exact boundaries, palette-matched lanes, stale-refusing range selection and shared playhead cross-checked against oracle tests.
