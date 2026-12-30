# Notation Checklist: Score notes follow the key signature

**Purpose**: Are the requirements for the note names of the score complete, clear and consistent?
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: This list belongs to the reviewer. `[x]` means that the reviewer finds the requirement well written, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Is the name of a note inside the signature and of a note outside it specified? [Completeness, Spec FR-001, FR-002]
- [ ] CHK002 Are chord symbols covered, with and without a text that names their root? [Completeness, Spec FR-004]
- [ ] CHK003 Is it specified what must stay the same in the score and in the MIDI files? [Completeness, Spec FR-005 to FR-007]

## Requirement Clarity

- [ ] CHK004 Is "key signature in force" defined for songs with key changes? [Clarity, Spec Key Entities]
- [ ] CHK005 Is the reason for sharps instead of flats stated, and that both are right in theory? [Clarity, Spec "Which side is wrong"]
- [ ] CHK006 Is the octave of E# specified without doubt? [Clarity, Spec Edge Cases, FR-006]

## Requirement Consistency

- [ ] CHK007 Do the rules agree with those of MG-4194 (signature), MG-2246 (chord text) and MG-1529 (notation check)? [Consistency, Spec FR-004, FR-005, FR-008]
- [ ] CHK008 Does the rule for held notes agree with story 2, which asks for no spelling mistake? [Consistency, Spec FR-003, US2]

## Acceptance Criteria Quality

- [ ] CHK009 Can each success criterion be counted? [Measurability, Spec SC-001 to SC-003]
- [ ] CHK010 Is there a planted fault that shows that the comparison can fail? [Measurability, Spec US2]

## Coverage

- [ ] CHK011 Are key changes, held notes, drum parts and modal or symmetric scales covered? [Coverage, Spec Edge Cases, US2]
- [ ] CHK012 Is every place where names stay different (screens, prompts, score.abc, score.ly) named as out of scope? [Coverage, Spec Assumptions]
- [ ] CHK013 Are the scales that follow the signature, and those that don't, listed exactly, with the reason and what comes later? [Clarity, Spec The scales]

## Notes

- Boxes are ticked only from a written report of an independent reader (TICK-RULE.md).
