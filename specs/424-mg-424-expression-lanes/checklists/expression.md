# Requirements Quality Checklist: MG-424 Expression lanes

**Purpose**: Reviewer audit of the MG-424 requirements (reserved controller policy, event order, export compatibility, locks, regressions, keyboard access, durability, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is complete. Items are left unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all lane kinds with their value ranges and event mappings specified? [Completeness, Spec §FR-001, data-model]
- [x] CHK002 - Is the drawing rule (grid positions, endpoint, rounding, sustain threshold, collapse) fully defined? [Completeness, Spec §FR-002, US1/AC1-3]
- [x] CHK003 - Are erase semantics (span, Alt) defined? [Completeness, Spec §FR-002]
- [x] CHK004 - Is the articulation lane's input (keys 1-6) and display (text markers) specified? [Completeness, Spec §FR-006, FR-008]

## Requirement Clarity

- [x] CHK005 - Is the reserved controller list tied to a single named authority rather than restated? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK006 - Is "event order honored" stated as testable properties (canonical song order; exported order; controllers before note-ons)? [Clarity, Clarifications]
- [x] CHK007 - Is the target track (active track in scope) unambiguous? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the lane controller range (0-119) consistent with the export's articulation-controller range? [Consistency, Spec §FR-003]
- [x] CHK009 - Are expression edits consistent with note edits (one undo step, scope token, lock re-check)? [Consistency, Spec §FR-005]
- [x] CHK010 - Is it explicit that program changes and other lanes are never touched? [Consistency, Spec §FR-004, Edge Cases]

## Acceptance Criteria Quality

- [x] CHK011 - Is the policy criterion exhaustive over all 128 controller numbers? [Measurability, Spec §SC-001]
- [x] CHK012 - Are random sample sizes and pass thresholds stated for order and export checks? [Measurability, Spec §SC-002]
- [x] CHK013 - Is the articulation export oracle independently defined? [Measurability, Spec §SC-003, Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are locked/out-of-scope tracks, out-of-range ticks, no-op redraws and duplicate events at one tick covered? [Coverage, Edge Cases]

## Non-Functional Requirements

- [x] CHK015 - Is the edit sink the only write path, with a safe default for sinks that do not support expression edits? [Durability, Clarifications]
- [x] CHK016 - Is it explicit that the song schema and export format are unchanged? [Compatibility, Spec §NFR-002]
- [x] CHK017 - Is no network access required? [Offline, Spec §NFR-002]
- [x] CHK018 - Are accessible text (lane name, range, point count) and keyboard lane switching specified? [Accessibility, Spec §FR-008, plan]
- [x] CHK019 - Is preservation of existing roll, velocity lane and export behaviour required with regression coverage? [Regression, Spec §NFR-003]
- [x] CHK020 - Is human control explicit (only the musician's gestures and keys change expression data)? [Human control, Data ownership]

## Dependencies and Assumptions

- [x] CHK021 - Are dependencies on the MG-295 export policy/maps and sources S616/S617 documented? [Dependency, Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; cancel-restores-exactly drags, explicit paste mapping, bounded velocity, reserved-controller checks and colour-independent guides cross-checked against tests.
