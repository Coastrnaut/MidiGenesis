# Report Requirements Quality Checklist: MG-3018

**Purpose**: Requirements quality for the changed-bar rules, the provenance fields (author, accept state), the old route
and planted rejection
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement text adequate, not that code is done. `/speckit-implement` reads
checklist state but does not change markers.

## Changed-bar rules

- [ ] CHK001 - Are "role change", "author", "accept state" and "changed bar" defined? [Clarity, Spec §Input terms]
- [ ] CHK002 - Is the bar rule stated for each edit kind (add, remove, modify, move)? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the bar numbering base (1) and the meter source stated? [Clarity, Spec §FR-002, US1-4]
- [ ] CHK004 - Is a note spanning a bar line assigned to one bar only? [Edge Case, Spec §Edge Cases]
- [ ] CHK005 - Are ordering and duplicate rules for bars and tracks stated? [Clarity, Spec §FR-001]
- [ ] CHK006 - Is the track of a modified or removed note defined? [Clarity, Spec §FR-009, Clarifications]
- [ ] CHK007 - Is the per-role union of bars specified? [Completeness, Spec §FR-003]
- [ ] CHK008 - Is the role order (first appearance) and change order stated? [Clarity, Spec §FR-001, Edge Cases]

## Provenance fields

- [ ] CHK009 - Are the four accept states named and an unknown one refused? [Completeness, Spec §US2-3, FR-004]
- [ ] CHK010 - Are the author kinds (model, offline, mock, person) covered by a scenario? [Coverage, Spec §US2-1]
- [ ] CHK011 - Is it stated that author and accept state belong to each change, not the role? [Clarity, Spec §Clarifications]

## Old route and errors

- [ ] CHK012 - Is a missing or empty author and a missing accept state shown as `not_recorded`, never refused? [Completeness, Spec §FR-004, SC-002]
- [ ] CHK013 - Is an unknown note id refused with a named error naming role and id? [Exception Flow, Spec §FR-005]
- [ ] CHK014 - Is an empty change's report defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is an added note on an unknown track's handling decided? [Edge Case, Spec §Clarifications]

## Output, planted faults, scope

- [ ] CHK016 - Are the JSON schema literal and the exact text line format stated? [Completeness, Spec §FR-006]
- [ ] CHK017 - Are the three planted wrong reports named and printed as caught? [Measurability, Spec §US3, FR-008]
- [ ] CHK018 - Is "read only" made measurable (base song byte-identical)? [Measurability, Spec §SC-004]
- [ ] CHK019 - Is the source of the changes (input, not the store) and the GUI split stated? [Scope, Spec §Assumptions, research R1]
- [ ] CHK020 - Is the patch shape tied to an existing named shape? [Dependency, Spec §Input terms, research R3]
