# Checklist: the answers of `reproduce`

**Purpose**: are the requirements for the answers complete, clear and consistent?
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

A box is ticked by an independent reader: it says that the requirement is written well enough, not that the code is done.

## Completeness

- [x] CHK001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is an answer given for every reason that makes a file "not deterministic": AI, mock, no request, missing engine, no name? [Spec FR-001..FR-005]
- [x] CHK002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it said what comes when several reasons hold? [Spec Clarifications, FR-002]
- [x] CHK003 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it said what comes when the mark is set and no reason can be found? [Spec Edge Cases]

## Clarity

- [x] CHK004 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are the new sentences given word for word? [Spec FR-001, FR-005; contract]
- [x] CHK005 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it clear that the running program's catalogue decides, not the one of the export? [Spec Clarifications, FR-001, FR-004]
- [x] CHK006 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are the limits for long, many and multi-line names given as numbers? [Spec FR-005]

## Consistency

- [x] CHK007 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Do spec, contract and data model name the same order? [Spec Clarifications; contract; data-model]
- [x] CHK008 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the sentence true for parts made by a tool of the program? [Spec Clarifications]

## Acceptance and scope

- [x] CHK009 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Can each success criterion be read from a test log, with no run that puts the old fault back? [Spec SC-001..SC-004]
- [x] CHK010 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it said what must not change: exit codes, first words, exported file, notes? [Spec FR-006]
- [x] CHK011 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is the change of the command guide a requirement? [Spec FR-007]

## Notes

- Boxes stay open until an independent reader has judged each item (tick rule, 2026-12-26).
