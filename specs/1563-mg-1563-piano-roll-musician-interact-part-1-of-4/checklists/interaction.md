# Requirements Quality Checklist: MG-1563 interaction

**Purpose**: Check that the proposal keys, the ghost activation and the key audition are defined, bounded and testable.
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement-quality item met. It says nothing about implementation. `/speckit-implement` reads these markers but never changes them.

## Keys and conflicts

- [ ] CHK001 Are both proposal keys named, with the reason the obvious keys were not used? [Clarity, Spec §Clarifications]
- [ ] CHK002 Is the behaviour of each key with no waiting proposal specified, including its status line? [Edge Case, Spec §US1 scenario 3, Contract]
- [ ] CHK003 Is it stated where the keys must work (roll focus) and where they are shown (tooltips, key reference)? [Completeness, Spec §Clarifications]
- [ ] CHK004 Is the "proposal bar" reading marked as ours, with what another reading would change? [Assumption, Spec §Assumptions]

## Activation rules

- [ ] CHK005 Are the conditions for activation (plain left double-click, visible, editable, non-active track) all stated? [Completeness, Spec §FR-002]
- [ ] CHK006 Are the locked and hidden cases given with their exact status lines? [Clarity, Contract]
- [ ] CHK007 Is the draw-mode first click on a ghost note specified so that a double-click leaves no note? [Edge Case, Spec §Clarifications]
- [ ] CHK008 Is "the song revision does not change" stated as a measurable check alongside the note count? [Measurability, Spec §US2 scenario 1]

## Audio claims and stop paths

- [ ] CHK009 Is "within one audio buffer" defined against a test sink rather than a speaker, and the speaker check named as owner-pending? [Measurability, Spec §Clarifications]
- [ ] CHK010 Are "while a render is pending" and "while the song plays" both covered by a scenario? [Coverage, Spec §US3]
- [ ] CHK011 Are all existing stop paths (release, focus loss, Escape, hide, deactivation, destruction, 4-second cap) required to stop the new voice? [Completeness, Spec §FR-003, Plan §Design 3]
- [ ] CHK012 Is the warm-up sound before a pitch is cached addressed, or named as an open point for the lead? [Gap, Research R4]
- [ ] CHK013 Is the behaviour defined when the song stops while a key is held? [Edge Case, Spec §Edge Cases]

## Plants and the user's way

- [ ] CHK014 Does each of the three tests have a planted fault named with the scenario it must fail? [Measurability, Spec §SC-001]
- [ ] CHK015 Does each test go through the user's way (main window, roll, keyboard strip) rather than an internal call only? [Coverage, Spec §FR-004]
- [ ] CHK016 Are the existing tests that must stay unchanged listed by file? [Completeness, Spec §SC-002]

## Scope

- [ ] CHK017 Is the part A / part B split stated with sizes against the 3-hour rule? [Assumption, Spec §Assumptions]

## Notes

- Items stay open for the reviewer.
