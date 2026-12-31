# Copy Requirements Checklist: Copy, paste and duplicate keep a note's release velocity

**Purpose**: Unit tests for the requirements: every way to copy, export, undo, locks, content without the value, MG-3556
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means an independent reader found the requirement's quality criterion met, not that code
is done. The builder ticks nothing here.

## Requirement Completeness

- [x] CHK001 Is every way to copy named: duplicate, paste in three modes, cut and paste, another song, section duplicate? [Completeness, Spec §US1, §FR-001..FR-003]
- [x] CHK002 Are saving and MIDI export of the copies required? [Completeness, Spec §FR-004]
- [x] CHK003 Is undo required for each edit, with a measurable result? [Completeness, Spec §FR-007, §SC-003]
- [x] CHK004 Is it stated that a locked track still refuses the edit, and with which code? [Completeness, Spec §US3]

## Requirement Clarity

- [x] CHK005 Is "cut" defined, given that there is no cut command? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "copied content without the value" defined, given that copied notes are never stored? [Clarity, Spec §Key Entities, research.md D3]
- [x] CHK007 Is the boundary between a copied note and a really new note clear? [Clarity, Spec §Clarifications, §Edge Cases]

## Requirement Consistency

- [x] CHK008 Is the contradiction inside MG-3556 named, with the ruling that settles it and the place of the correction? [Conflict, Spec §Background, §FR-009]
- [x] CHK009 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Do the spec, the data model and the contract agree on the allowed values and the refusal code? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK010 Can each success criterion be read from a stored song or an exported file, without a judgement of sound? [Measurability, Spec §SC-001..SC-003]
- [x] CHK011 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it required that the checks fail on the code before the repair, and is section duplicate rightly left out there? [Measurability, Spec §SC-004, §FR-003]

## Edge Case Coverage

- [x] CHK012 Are a mixed group (some notes with a value, some without) and a copy of a copy addressed? [Coverage, Spec §Edge Cases]
- [x] CHK013 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is a wrong value in an edit addressed? [Edge Case, Spec §Clarifications, §FR-006]

## Non-Functional Requirements

- [x] CHK014 Is it stated that songs without release velocities keep their stored form and MIDI bytes, and that no golden song changes? [Spec §FR-008]
- [x] CHK015 Are offline use, privacy, the private mark, spend and made-up test songs stated? [Spec §Assumptions]
- [x] CHK016 Is it stated that no user-visible text changes? [Spec §Clarifications]

## Notes

- The builder's own reading, 2026-12-29, item by item: CHK001-CHK016 and all sixteen items of requirements.md read as met; nothing
  is known to be unmet. This is not a tick: an independent reader judges each item (tick rule of 2026-12-26).
