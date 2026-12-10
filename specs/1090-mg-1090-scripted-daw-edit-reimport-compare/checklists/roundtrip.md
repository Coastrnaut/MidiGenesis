# Roundtrip Requirements Quality Checklist: Scripted DAW edit and reimport compare

**Purpose**: Unit tests for the requirements of the edit delta check and the owner host roundtrip step
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is done.

## Requirement Completeness

- [ ] CHK001 - Are the delta check's outputs and exit codes specified for agree, difference, bad input and usage? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the edit description's full syntax (fields, amount units, "none") specified? [Completeness, Spec §FR-002, Clarifications]
- [ ] CHK003 - Are the owner record's fields listed? [Completeness, Spec §FR-007]
- [ ] CHK004 - Are the compared parts beyond notes (markers, track names) named? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is the note order that defines "note INDEX" specified exactly? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is the deterministic host edit specified (which note, which change, the pitch 127 case)? [Clarity, Spec §FR-006, Clarifications]
- [ ] CHK007 - Is the tick rule for host positions (ticks per quarter, tolerance) stated? [Clarity, Clarifications]
- [ ] CHK008 - Is "expected edit not found" defined as a distinct difference line? [Clarity, Spec US1 scenario 3]

## Requirement Consistency

- [ ] CHK009 - Is the edit description syntax the same in the spec, clarifications, plan and contract? [Consistency]
- [ ] CHK010 - Do the planted cases agree between spec FR-008, SC-002 and the data model (5 cases)? [Consistency, Spec §FR-008, §SC-002]
- [ ] CHK011 - Is the program home consistent between the clarifications, plan structure and complexity tracking? [Consistency, plan.md]

## Acceptance Criteria Quality

- [ ] CHK012 - Is each success criterion measurable (counts, states, time)? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK013 - Does each planted case name its expected line? [Acceptance Criteria, data-model.md]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Is the after-versus-reimport (no-change) comparison covered with a negative? [Coverage, Spec US2]
- [ ] CHK015 - Are host re-sorting, duplicate notes and host normalization addressed? [Edge Case, Spec Edge Cases]
- [ ] CHK016 - Are invalid edits (unknown track, index out of range, out of MIDI range, end not after start) addressed? [Edge Case, Spec §FR-002]

## Host-claim Boundaries and Part A/Part B Separation

- [ ] CHK017 - Do requirements forbid recording a MidiGenesis or custom-written file as a host export? [Claims, Spec §FR-007]
- [ ] CHK018 - Do requirements keep host evidence "not run" and forbid tested-in-REAPER/Live wording? [Claims, Spec §FR-009]
- [ ] CHK019 - Is the SKIPPED behaviour without a host specified (no start, no download, exit code)? [Coverage, Spec §FR-006, US3]
- [ ] CHK020 - Is it stated which part is implemented now and which stays an open owner step? [Scope, Clarifications, plan.md]
- [ ] CHK021 - Are the host step's run restrictions stated (no gate, CI or paid-window runs, no user project)? [Constraints, Spec §FR-006]

## Dependencies and Assumptions

- [ ] CHK022 - Is the dependency on the MG-1088 report schema 2 stated? [Dependency, Spec Assumptions]
- [ ] CHK023 - Is the REAPER-install assumption and the Ableton exclusion stated? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
