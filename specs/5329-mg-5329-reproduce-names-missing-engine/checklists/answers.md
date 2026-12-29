# Checklist: the answers of `reproduce`

**Purpose**: are the requirements for the answers complete, clear and consistent?
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

A box is ticked by an independent reader: it says that the requirement is written well enough, not that the code is done.

## Completeness

- [ ] CHK001 Is an answer given for every reason that makes a file "not deterministic": AI, mock, no request, missing engine, no name? [Spec FR-001..FR-005]
- [ ] CHK002 Is it said what comes when several reasons hold? [Spec Clarifications, FR-002]
- [ ] CHK003 Is it said what comes when the mark is set and no reason can be found? [Spec Edge Cases]

## Clarity

- [ ] CHK004 Are the new sentences given word for word? [Spec FR-001, FR-005; contract]
- [ ] CHK005 Is it clear that the running program's catalogue decides, not the one of the export? [Spec Clarifications, FR-001, FR-004]
- [ ] CHK006 Are the limits for long, many and multi-line names given as numbers? [Spec FR-005]

## Consistency

- [ ] CHK007 Do spec, contract and data model name the same order? [Spec Clarifications; contract; data-model]
- [ ] CHK008 Is the sentence true for parts made by a tool of the program? [Spec Clarifications]

## Acceptance and scope

- [ ] CHK009 Can each success criterion be read from a test log, with no run that puts the old fault back? [Spec SC-001..SC-004]
- [ ] CHK010 Is it said what must not change: exit codes, first words, exported file, notes? [Spec FR-006]
- [ ] CHK011 Is the change of the command guide a requirement? [Spec FR-007]

## Notes

- Boxes stay open until an independent reader has judged each item (tick rule, 2026-12-26).
