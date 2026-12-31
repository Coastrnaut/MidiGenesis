# Lint JSON Requirements Checklist: The lint's JSON answer says ok false for a plan that is refused

**Purpose**: quality of the requirements about the JSON answer, for the independent reader
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written; it says nothing about the code. The reader ticks, not the writer.

## Completeness and clarity

- [x] CHK001 Is it defined when `ok` is false, for errors of the lint rules, of the plan check and of `--brief`? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 Is "already a finding" defined by code, line and column? [Clarity, Spec §FR-002]
- [x] CHK003 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are the fields that must not change named one by one? [Completeness, Spec §FR-003]

## Consistency

- [x] CHK004 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Does the spec agree with MG-1258 FR-005 and with MG-4121 on what the lint answers? [Consistency, Spec §FR-004]
- [x] CHK005 Is the changed evidence of MG-750 (two committed answers) named, with the fields that change? [Consistency, Spec §Assumptions]

## Coverage and measurability

- [x] CHK006 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Are a plan that can't be read, too many errors and an error without a line covered? [Coverage, Spec §Edge Cases]
- [x] CHK007 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Can each success criterion be counted? [Measurability, Spec §SC-001 to SC-003]
- [x] CHK008 Is it stated that nothing is sent or stored? [Non-functional, Spec §Assumptions]
