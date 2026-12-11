# Review Checklist: Context-aware regeneration (RP-216)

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

- [x] CHK012 Is the baseline arm framed as chord-aware, not context-free? [Clarity, Spec §Context, §FR-003]
- [x] CHK013 Are primary measures region joins and lock integrity, with section-seam metrics excluded as primary? [Consistency, Spec §US1 AS2, §FR-004]
- [x] CHK014 Is the exclusion of RC1 records, MIDI-lane songs and 400 USD study briefs stated and checkable? [Measurability, Spec §FR-002, §SC-003]
- [x] CHK015 Is the wait for MG-1061/1062 and the name-binding note defined? [Dependency, Spec §Edge Cases, §Clarifications]

## Notes

- 15/15 ticked after spec fixes: runner/binary assumption, post-commit change rule (deviation note), technical-failure
  edge case where missing; RP-215 change rule allows adding scope rows by rule before the run.
