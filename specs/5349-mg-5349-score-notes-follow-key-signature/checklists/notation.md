# Notation Checklist: Score notes follow the key signature

**Purpose**: Are the requirements for the note names of the score complete, clear and consistent?
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: This list belongs to the reviewer. `[x]` means that the reviewer finds the requirement well written, not that the work is done.

## Requirement Completeness

- [x] CHK001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the name of a note inside the signature and of a note outside it specified? [Completeness, Spec FR-001, FR-002]
- [x] CHK002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are chord symbols covered, with and without a text that names their root? [Completeness, Spec FR-004]
- [x] CHK003 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it specified what must stay the same in the score and in the MIDI files? [Completeness, Spec FR-005 to FR-007]

## Requirement Clarity

- [x] CHK004 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is "key signature in force" defined for songs with key changes? [Clarity, Spec Key Entities]
- [x] CHK005 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the reason for sharps instead of flats stated, and that both are right in theory? [Clarity, Spec "Which side is wrong"]
- [x] CHK006 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the octave of E# specified without doubt? [Clarity, Spec Edge Cases, FR-006]

## Requirement Consistency

- [x] CHK007 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Do the rules agree with those of MG-4194 (signature), MG-2246 (chord text) and MG-1529 (notation check)? [Consistency, Spec FR-004, FR-005, FR-008]
- [x] CHK008 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Does the rule for held notes agree with story 2, which asks for no spelling mistake? [Consistency, Spec FR-003, US2]

## Acceptance Criteria Quality

- [x] CHK009 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Can each success criterion be counted? [Measurability, Spec SC-001 to SC-003]
- [x] CHK010 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is there a planted fault that shows that the comparison can fail? [Measurability, Spec US2]

## Coverage

- [x] CHK011 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are key changes, held notes, drum parts and modal or symmetric scales covered? [Coverage, Spec Edge Cases, US2]
- [x] CHK012 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is every place where names stay different (screens, prompts, score.abc, score.ly) named as out of scope? [Coverage, Spec Assumptions]
- [x] CHK013 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are the scales that follow the signature, and those that don't, listed exactly, with the reason and what comes later? [Clarity, Spec The scales]

## Notes

- Boxes are ticked only from a written report of an independent reader (TICK-RULE.md).
