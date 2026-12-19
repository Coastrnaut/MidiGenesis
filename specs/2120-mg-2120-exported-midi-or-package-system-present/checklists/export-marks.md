# Export Marks Requirements Checklist: MG-2120

**Purpose**: Unit tests for the requirements of the licence mark, the loss check and the MIDI export notices
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are the formats that accept a licence, and the refusal for the others, specified with an error code and exit code? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is every place the licence is written named (SMF event type, track, tick; MusicXML element; mark text)? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK003 - Is the import behaviour for the licence specified, including several copyright events? [Completeness, Spec §FR-004, §Edge Cases]
- [ ] CHK004 - Are the notice codes, their exact texts and every place they appear specified? [Completeness, Spec §Clarifications, §FR-006]
- [ ] CHK005 - Is the place of the polymeter statement in user documentation named? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 - Are the licence length limits and empty-text handling quantified? [Clarity, Spec §Edge Cases]
- [ ] CHK007 - Is the handling of `;` in a licence inside the mark text defined? [Clarity, Spec §Edge Cases, Data model]
- [ ] CHK008 - Is "confirmed by the independent reader" defined for an overlap loss (what is compared)? [Clarity, Spec §US2]

## Requirement Consistency

- [ ] CHK009 - Is the order of the copyright event and the AI mark consistent between the clarifications, FR-002 and the contract? [Consistency]
- [ ] CHK010 - Are the paths that show notices (midi-export, studio mid, studio production) consistent across the spec and contract? [Consistency, Spec §FR-006, Contract]

## Acceptance Criteria Quality

- [ ] CHK011 - Does each AC map to a named test with a planted or negative case? [Measurability, Spec §SC-001..004]
- [ ] CHK012 - Is byte-identity without the option stated as a checkable criterion? [Measurability, Spec §FR-008, §SC-004]

## Scenario Coverage

- [ ] CHK013 - Is the licence without the AI mark (song with no model-written version) covered? [Coverage, Spec §US1 scenario 3]
- [ ] CHK014 - Is the package path (several MIDI files and the score) covered? [Coverage, Spec §Clarifications]

## Claims, Privacy and Dependencies

- [ ] CHK015 - Is it stated that no DAW is run and no tested-DAW claim is made? [Claims, Spec §Assumptions]
- [ ] CHK016 - Is it stated that the product never chooses or suggests a licence? [Assumption, Spec §Assumptions]
- [ ] CHK017 - Are the MG-1225 mark rules (opt-in, no mark without a model-written version) left unchanged? [Consistency, Spec §US1 scenario 3]
- [ ] CHK018 - Are the predecessor features and the independent reader named? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the checklist state; it does not change the markers.
