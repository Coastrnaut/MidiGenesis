# Privacy Checklist: Numbers of the music are no phone number (MG-5049)

**Purpose**: Are the requirements clear about what is no longer flagged and what still is?
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: a ticked box means that a reviewer finds the requirement well written. The boxes are left for an outside reader.

## What is no longer flagged

- [ ] CHK001 Is it clear which runs of digits stop counting as contact details? [Clarity, Spec §FR-001]
- [ ] CHK002 Is a "group" defined, so that "60 62 64" has only one reading? [Clarity, Spec §FR-001, data-model]
- [ ] CHK003 Is the loss (a phone number written in single digits) named and accepted with a reason? [Assumption, Spec §Clarifications]

## What stays flagged

- [ ] CHK004 Are all exceptions listed: plus sign, bracket, dash, dot, five or more pairs that start with 0, exactly four pairs? [Completeness, Spec §FR-002]
- [ ] CHK005 Do the requirements say that every other rule of the earlier check stays? [Consistency, Spec §FR-003]
- [ ] CHK006 Is the case of one large group among small ones defined? [Coverage, Spec §Edge Cases]

## Limits and evidence

- [ ] CHK007 Is the limit for MIDI notes above 99 stated? [Coverage, Spec §Edge Cases]
- [ ] CHK008 Are the outcomes countable, with one fault that must be caught? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK009 Is the use of invented numbers only required? [Completeness, Spec §FR-004]
