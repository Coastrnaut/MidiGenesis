# Record Checklist: Album stage command

**Purpose**: Test the quality of the requirements for the record, its help and the holdout rule
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is it stated which album revision is described when none is named? [Completeness, Spec FR-001]
- [x] CHK002 Are all results of a join's key relation listed, with the case for each? [Completeness, Spec FR-004, Edge Cases]
- [x] CHK003 Is it stated what happens to records of the first version? [Completeness, Spec FR-006]
- [x] CHK004 Are all paths that the holdout rule covers named? [Completeness, Spec FR-009, Clarifications]

## Requirement Clarity

- [x] CHK005 Is "hook" defined so that two people would list the same hooks? [Clarity, Spec Key Entities, Clarifications]
- [x] CHK006 Is it defined which keys decide a key relation when a song changes key? [Clarity, Spec FR-004]
- [x] CHK007 Is "every field" of the help tied to a real record, in both directions? [Clarity, Spec FR-008]
- [x] CHK008 Is it clear which changes of a song keep a fingerprint? [Clarity, Spec FR-003]

## Requirement Consistency

- [x] CHK009 Do the scenario, the edge case and the requirement agree on `free`? [Consistency, Spec US1, FR-004]
- [x] CHK010 Is the exit code of each refusal the same in the contract and for the other commands with that refusal? [Consistency, contract]

## Scenario and Edge Case Coverage

- [x] CHK011 Are a missing song version, no album, an existing output file and a trial run covered? [Edge Case, Spec Edge Cases]
- [x] CHK012 Is it stated that a refusal happens before anything is opened? [Coverage, Spec FR-009]

## Acceptance and Scope

- [x] CHK013 Is a planted fault named for the help and for the holdout rule? [Acceptance, Spec SC-001, SC-002]
- [x] CHK014 Is it ruled out that the record is read as a judgement of quality? [Scope, Spec FR-010]
- [x] CHK015 Is the comparison of hooks against a threshold named as out of scope? [Scope, Assumptions]

## Notes

- Reviewed 2026-12-21 against spec.md, plan.md and contracts/album-stage-command.md. CHK010 failed at first: the contract named the
  corpus commands' internal code. It now names the refusal that the studio commands already use, exit 7, and the item passed.
