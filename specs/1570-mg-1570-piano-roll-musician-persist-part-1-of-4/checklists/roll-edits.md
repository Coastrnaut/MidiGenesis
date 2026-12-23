# Requirements Quality Checklist: MG-1570 roll edits

**Purpose**: Check that copy timing, duplicates, Ctrl-drag and the scale fold are defined and testable.
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement-quality item met. It says nothing about implementation. `/speckit-implement` reads these markers but never changes them.

## Exact ticks across meters

- [ ] CHK001 Is "exact tick offset" defined (from the phrase's first note, and the phrase's offset in its bar)? [Clarity, Spec §FR-001]
- [ ] CHK002 Does the scenario name concrete off-grid offsets and a concrete meter change? [Measurability, Spec §US1 scenario 1]
- [ ] CHK003 Is it stated that the existing code may already meet AC-2 and how that is settled? [Assumption, Spec §What is there, Research R1]

## Duplicate count and placement

- [ ] CHK004 Are the count limits and the refusal outside them specified? [Completeness, Spec §FR-002, Edge Cases]
- [ ] CHK005 Is the placement of each copy (bar and offset in bar) specified for a multi-bar phrase? [Clarity, Spec §US2 scenario 1]

## Ctrl-drag versus Ctrl-click

- [ ] CHK006 Is the threshold that separates a copy-drag from a Ctrl click named? [Clarity, Spec §Clarifications, FR-003]
- [ ] CHK007 Is the change to when a Ctrl click toggles a selected note named as a behaviour change? [Consistency, Plan §Design 2]
- [ ] CHK008 Are cancel (Escape) and a Ctrl press on an unselected note covered? [Coverage, Contract]

## One undo

- [ ] CHK009 Is it stated that several copies and a drag copy are each one undo step, and the originals stay? [Completeness, Spec §FR-002, FR-003]

## Fold rows and snap

- [ ] CHK010 Are the shown rows defined for a song with key changes and for borrowed notes? [Clarity, Spec §Clarifications, FR-004]
- [ ] CHK011 Is the snap direction for a pitch between two scale pitches defined? [Clarity, Spec §US3 scenario 2]
- [ ] CHK012 Are the no-key case and the drum-view precedence specified? [Edge Case, Spec §Edge Cases]

## View-only rule

- [ ] CHK013 Is it stated that fold and snap change no stored note, and where the settings are kept? [Completeness, Spec §FR-006]

## Plants and user's way

- [ ] CHK014 Does each of the three ledger tests have a named plant and the scenario it must fail? [Measurability, Spec §US1-US3]
- [ ] CHK015 Do the tests go through the roll as the musician uses it (menu, keys, drag)? [Coverage, Plan §Testing]
- [ ] CHK016 Are the existing tests that must stay unchanged named? [Completeness, Spec §SC-002]

## Notes

- Items stay open for the reviewer.
