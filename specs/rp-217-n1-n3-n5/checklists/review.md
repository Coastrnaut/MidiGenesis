# Review Checklist: N1, N3, N5 (RP-217)

**Purpose**: Unit tests for the requirements text (outcome-blindness, pre-registration before the run, no pooling, failure accounting)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are marked (fixed).

## Requirement Completeness

- [x] CHK001 Is the file that fixes the pre-registered material named, with who commits it and that its sha is cited by the report? [Completeness, Spec §FR-001]
- [x] CHK002 Is every element the ledger acceptance requires before the run listed as a fixed item (not a rule left for later)? [Completeness, Spec §FR-002, §Clarifications]
- [x] CHK003 Are the runner and the binary for the later run specified (scoped brief, copied released binary, sha256)? [Gap, Spec §Assumptions] (fixed)
- [x] CHK004 Is the rule for changes after the fixing commit stated (dated deviation note, original text kept)? [Gap, Spec §FR change rule] (fixed)

## Requirement Clarity

- [x] CHK005 Is "before the run" defined measurably (commit sha earlier than the first run log line)? [Clarity, Spec §SC-001]
- [x] CHK006 Is T6 defined so the start condition is unambiguous? [Clarity, Spec §Assumptions, §Clarifications]

## Outcome-blindness and Safety

- [x] CHK007 Are the forbidden reads (run folders, cells file, MidiGenesis-out, lane-log result fields, rulings-2026-12-10.md, holdout) listed? [Coverage, Spec §FR outcome-blind]
- [x] CHK008 Are 0 USD, no provider call, and no build, gate or slot binary stated? [Coverage, Spec §FR run conditions]
- [x] CHK009 Is a "no quality claim" limit stated for the report? [Coverage, Spec §FR no quality claim]

## Failure Accounting

- [x] CHK010 Are technical failures (crash, timeout) required to be counted and listed rather than dropped? [Coverage, Spec §Edge Cases] (fixed where missing)
- [x] CHK011 Is every unit required to land in exactly one report row (no silent drops)? [Measurability, Spec §SC]

## Feature-specific

- [x] CHK012 Is the source of each of N1, N3, N5 named by doc and line? [Traceability, Spec §Input, §SC-001]
- [x] CHK013 Is the N1 stage rule fixed before any song is read? [Clarity, Spec §FR-003, §Clarifications]
- [x] CHK014 Is zero provider calls for N3 stated and measurable, with no re-send of diverged requests? [Measurability, Spec §FR-004, §SC-004]
- [x] CHK015 Is the N5 acceptance field rule stated (status and repairs; the field accepted not used)? [Clarity, Spec §US1 AS4, §FR-005]
- [x] CHK016 Is each number required to carry its stratum label? [Consistency, Spec §FR-010]

## Notes

- 16/16 ticked after spec fixes: runner/binary assumption, post-commit change rule (deviation note), technical-failure
  edge case where missing; RP-215 change rule allows adding scope rows by rule before the run.
