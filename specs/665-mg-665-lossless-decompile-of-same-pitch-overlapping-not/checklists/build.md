# Build Requirements Quality Checklist: Lossless decompile of same-pitch overlapping notes

**Purpose**: Unit tests for the requirements of MG-665 (R6-224) at the merge gate (build domain set)
**Created**: 2026-12-04
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation
is complete. `/speckit-implement` reads the markers and never changes them.

## Requirement Completeness

- [x] CHK001 - Does every behaviour in the functional requirements have at least one Given/When/Then acceptance scenario? [Completeness, Spec §FR-001..FR-013]
- [x] CHK002 - Are negative cases specified (a lost note and an added note must both be detectable)? [Completeness, Spec §FR-012]
- [x] CHK003 - Are requirements defined for inputs without overlaps (no lane, unchanged output)? [Completeness, Spec §FR-008]
- [x] CHK004 - Is the behaviour for triple and deeper overlaps (more than one lane) specified? [Coverage, Spec §FR-002, Edge Cases]
- [x] CHK005 - Is the handling of controller changes and pitch bends on a track with lanes specified? [Completeness, Spec §FR-004]
- [x] CHK006 - Are lane-name collisions (existing `<track>_overlap`, long names) addressed? [Edge Case, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK007 - Is "note event" defined with its exact fields? [Clarity, Spec §Key Entities]
- [x] CHK008 - Is "overflow lane" defined (role, channel, program, name, content)? [Clarity, Spec §Key Entities]
- [x] CHK009 - Is the lane choice rule deterministic and stated (first lane without overlap, stated note order)? [Clarity, Spec §FR-003]
- [x] CHK010 - Are success criteria measurable as counts (0 lost, 0 added, 8 previously lost)? [Measurability, Spec §SC-001..SC-002]
- [x] CHK011 - Is the diagnostic text requirement precise (count, lane names, no "dropped")? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK012 - Do the requirements agree with Clarification Q2 (only overlap inputs change; other hashes stay)? [Consistency, Spec §Clarifications, §FR-008]
- [x] CHK013 - Do plan Assumptions (lanes after all tracks, header change, severity note) agree with the spec requirements? [Consistency, Plan §Assumptions, Spec §FR-005, FR-007]
- [x] CHK014 - Is the "no CMake change" statement of the plan prompt reconciled with test registration? [Consistency, Plan §Structure Decision]

## Error and Exit-Code Semantics

- [x] CHK015 - Is it stated that no new diagnostic code and no new CLI exit code is introduced? [Spec §FR-011, Contract §7]
- [x] CHK016 - Is the severity change of `mgl.decompile.overlap` (warning to note) and its exit-code impact stated? [Clarity, Plan §Assumptions A4]
- [x] CHK017 - Is the unchanged reporting of unrepresentable overlapping notes stated? [Edge Case, Spec §Edge Cases]

## Traceability

- [x] CHK018 - Does every acceptance scenario map to a named ctest (`mgl.r6_decompile_overlap_lossless` or `mgl.decompile`)? [Traceability, Spec §FR-012, Plan §Design 6]
- [x] CHK019 - Is the evidence file for the named tests specified (location under `.autonomy/evidence/MG-665/`, log sha256)? [Traceability, Plan §Constitution Check]
- [x] CHK020 - Are the X8 fixture sources identified by path and hash? [Traceability, Plan §Assumptions A6]
- [x] CHK021 - Is the version-note rule for changed existing expected outputs stated? [Traceability, Spec §SC-003]

## Constraints

- [x] CHK022 - Is the Qt-free core constraint stated for the change and the new test program? [Constraint, Spec §FR-011, Plan §Constitution Check]
- [x] CHK023 - Is the offline, zero-connection, 0 USD constraint stated? [Constraint, Spec §FR-013, Clarifications Q3]
- [x] CHK024 - Is it stated that recorded model output is used only as test input with no credentials or provider data in evidence? [Privacy, Spec §Assumptions]
- [x] CHK025 - Are out-of-scope items (transaction overlap drop, MIDI export channel overlaps) explicitly bounded? [Scope, Spec §Assumptions, Plan §Known issues]

## Notes

- Requirement-quality items only; generated unticked; reviewed in step 4.1.
