# Failures Checklist: A song that can't be entered in the index ends the run and is named

**Purpose**: Are the requirements for a failed index row, the kept files and the messages complete, clear and testable?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an independent reader; `[x]` means that the requirement is written well enough, not that it is built.

## Completeness

- [ ] CHK001 Is the end of the run defined for each program: result, exit code and message? [Completeness, Spec FR-001, FR-004]
- [ ] CHK002 Is every new text written down with the case it belongs to? [Completeness, contracts/messages.md]
- [ ] CHK003 Are both ways named in which an evidence run keeps a song? [Completeness, Spec FR-002]

## Clarity

- [ ] CHK004 Is it clear how a song is named in a message, also when several files belong to it? [Clarity, Spec Key Entities, Clarifications]
- [ ] CHK005 Is it clear what stays on the disk after a failure: the song file, a cut-off row, the count? [Clarity, Spec FR-005, FR-007, Edge Cases]
- [ ] CHK006 Is "in one step" defined by what happens when the folder exists and when it can't be made? [Clarity, Spec FR-006]

## Consistency

- [ ] CHK007 Do spec, data model and contract agree on reasons, codes and names? [Consistency]
- [ ] CHK008 Is the border to MG-2110 (folder of `mg_evidence run`) and MG-3154 stated the same way everywhere? [Consistency, Assumptions]

## Coverage

- [ ] CHK009 Are the failures of the copy, of the opening, of the writing and of the folder each addressed? [Coverage, Edge Cases]
- [ ] CHK010 Is it required that private paths stay out of messages and records? [Coverage, Edge Cases, research.md R3]
- [ ] CHK011 Is the case without a failure covered, so that nothing else changes? [Coverage, Spec FR-008]

## Measurability

- [ ] CHK012 Can each success criterion be decided from files, exit codes and messages? [Measurability, SC-001 to SC-004]

## Notes

- Boxes are ticked one at a time from a written report of the independent reader, named with its sha256 (tick rule).
