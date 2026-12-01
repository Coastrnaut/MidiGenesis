# Guide Requirements Quality Checklist: MG-573 User quickstart

**Purpose**: Reviewer audit of the MG-573 requirements (native screenshots, current names, offline path, keyboard, errors)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; generated unchecked.

## Requirement Completeness

- [x] CHK001 Are all four parts (first song, editing, proposal, export) required in a fixed order? [Completeness, Spec §FR-001]
- [x] CHK002 Is the required evidence for each part (cited registered tests) specified? [Completeness, Spec §FR-005]
- [x] CHK003 Is the replacement of the obsolete studio part of the tutorial specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK004 Is "current native screenshot" defined by source, file name and format? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK005 Is "obsolete menu name" defined against a named reference (command map)? [Clarity, Spec §FR-002]
- [x] CHK006 Is the offline-only statement explicit about never contacting a provider? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK007 Are the save-state descriptions consistent with the workspace format guide (versions vs file save)? [Consistency, Clarifications]
- [x] CHK008 Is the proposal path consistent with the AI composer guide's scope boundary (no provider topics)? [Consistency, Spec §Non-goals]

## Acceptance Criteria Quality

- [x] CHK009 Are SC-001..SC-004 measurable by the guide check? [Measurability, Spec §SC-001..SC-004]
- [x] CHK010 Is the 25-step limit testable from the guide's numbered steps? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK011 Are error states covered: save failure, read-only song, no audio output? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the behaviour for a screen with no capture specified (pending placeholder, never a drawing)? [Edge Case, Spec §FR-004]
- [x] CHK013 Is rejection or leaving a proposal (not only approval) addressed? [Coverage, Spec §US3]

## Non-Functional Requirements

- [x] CHK014 Are keyboard paths required for every step (keys appear in the keyboard map)? [Coverage, Spec §FR-003]
- [x] CHK015 Is the classic shell's exclusion stated so readers of the older layout are not misled? [Assumption, Spec §Assumptions]

## Dependencies and Assumptions

- [x] CHK016 Is the dependency on the MG-302 capture batch and its fallback documented? [Dependency, Spec §Assumptions]
- [x] CHK017 Is the divergence from MG-571 recorded? [Dependency, Spec §Sequencing divergence]

## Notes

- 17 items, all unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; owner-pending human checks labelled; divergences recorded in each feature's evidence
