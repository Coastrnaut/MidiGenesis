# Section Marker Requirements Checklist: MG-433 Section markers

**Purpose**: Reviewer-owned unit tests for the requirements of section markers, exact time boundaries and click-to-region selection.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/markers-contract.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation completion. Generated unchecked for the lead. `/speckit-implement` reads checklist state but does not modify markers.

Defaults (autonomous run): depth Standard; audience lead reviewer at merge; focus exact time/meter boundaries and hit correctness.

## Requirement Completeness

- [x] CHK001 Are all marker fields (kind, label, type text, bar range, length, ticks, times, start meter/tempo, inner changes, lock, description) enumerated? [Completeness, Spec §FR-001, §FR-005]
- [x] CHK002 Is the full kind table written out, including the custom fallback and empty type? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK003 Are the typed errors for time computation listed with their triggers? [Completeness, data-model]

## Requirement Clarity

- [x] CHK004 Is "exact tempo boundaries" defined as integer microseconds with a stated rounding rule (floor) and boundary ownership of tempo changes? [Clarity, Spec §FR-004]
- [x] CHK005 Is "exact meter boundaries" tied to bar-start ticks of the canonical meter map? [Clarity, Spec §FR-003]
- [x] CHK006 Is the marker rectangle, including the minimum width, specified so drawing and hitting share one definition? [Clarity, Spec §FR-006, Clarifications]
- [x] CHK007 Is 1-based display versus 0-based storage of bars stated? [Clarity, Assumptions]

## Requirement Consistency

- [x] CHK008 Is the overlap rule for hits (later-starting wins) consistent with the draw order and with MG-432's region ownership (earlier section owns notes)? [Consistency, Spec §US2/AC3]
- [x] CHK009 Are the descriptions' bar numbers and times consistent with the displayed labels? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK010 Is the oracle for microsecond times independent of the implementation (tick-by-tick accumulation)? [Measurability, Spec §SC-001, Clarifications]
- [x] CHK011 Is the hit acceptance defined over every pixel column and several zoom/scroll states? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK012 Are no-section, sub-pixel section, overflow and boundary-tempo cases each specified? [Coverage, Spec §Edge Cases]
- [x] CHK013 Is the behaviour after a song change while a marker is selected assigned (MG-435) rather than left open? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK014 Are keyboard previous/next navigation and screen-reader text required so the row is usable without a pointer or colour? [Accessibility, Spec §FR-008, §FR-009]
- [x] CHK015 Is it explicit that marker clicks never modify or persist the song (selection only; edits via the document/workspace path)? [Consistency, Clarifications]
- [x] CHK016 Is it explicit that no network, provider or persistence is involved and the core part builds Qt-free? [Non-Functional, Spec §SC-005]
- [x] CHK017 Is preservation of the existing studio layout and TimelineWidget stated (new view optional, not default)? [Assumption, Spec §FR-011]

## Dependencies and Assumptions

- [x] CHK018 Is the dependency on the MG-432 read model and MG-408 viewport documented, with the recorded divergence? [Dependency, Spec header]
- [x] CHK019 Is section editing explicitly out of scope with a named later feature? [Assumption]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; read-only timeline model, exact boundaries, palette-matched lanes, stale-refusing range selection and shared playhead cross-checked against oracle tests.
