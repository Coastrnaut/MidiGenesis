# Checklist: the count behind the ids of a pinned run

**Purpose**: are the requirements for the count complete, clear and consistent?
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

A box is ticked by an independent reader: it says that the requirement is written well enough, not that the code is done.

- [x] CHK001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is "pinned run" explained, and which commands it means? [Clarity, Spec Background]
- [x] CHK002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it said which events count, and to what precision of time? [Clarity, Spec FR-001]
- [x] CHK003 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it said that there is no new limit? [Completeness, Spec Clarifications]
- [x] CHK004 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it required that the ids of smaller songs stay the same? [Completeness, Spec FR-002, US2]
- [x] CHK005 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Is it said what happens when the events cannot be read? [Edge Case, Spec FR-003, Edge Cases]
- [x] CHK006 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Can each success criterion be read from a test log, with no run that puts the old fault back? [Measurability, Spec SC-001..SC-004]
- [x] CHK007 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are the other places with a limit named and left out of scope? [Scope, Spec Clarifications, research.md D3]
- [x] CHK008 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are offline use, privacy, spend and made-up test data stated? [Spec Assumptions]

## Notes

- Boxes stay open until an independent reader has judged each item (tick rule, 2026-12-26).
