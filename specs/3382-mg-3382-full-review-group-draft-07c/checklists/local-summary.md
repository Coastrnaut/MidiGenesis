# Local Summary Requirements Checklist: MG-3382

**Purpose**: Review the requirements for the combined-mode local match summary before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/local-summary.md)

`[x]` means a reviewer judged the requirement text sound; it says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 Are all summary fields named with their meaning in one place, and do the spec, data model and contract list the same fields? [Consistency, Spec §FR-002, §FR-003, data-model.md] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): the contract listed only status, statement and notes_changed and did not point to the data model; it now says "Fields: data-model.md" with the names; open for a second look -> wrong, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv row 102): repaired with its sentence; open until a reader has seen the repair (reader tick01, 2026-12-24: right)
- [x] CHK002 Is the "global value" of a reference defined precisely (which rows, which number, what when there are none)? [Clarity, Spec §FR-002, Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-002 (largest overlap of its match rows) and spec.md:22-23 (none: 0 with a note)
- [x] CHK003 Is "maximum run" defined, including the tie rule when two passages have the same number of equal notes? [Gap, Spec §FR-003] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 (spec.md:120) and the tie rule spec.md:106-107
- [x] CHK004 Are beats of the maximum run defined in whose time (song or reference), given that a tempo-scaled copy has different beats in the two songs? [Gap, Spec §FR-003, US1 scenario 3] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 (spec.md:120): counted in the reference
- [x] CHK005 Is the order of the summaries and of the listed places stated? [Completeness, Spec §FR-001, §FR-003] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-001 (spec.md:115) and FR-003 (spec.md:120)

## Requirement Clarity

- [x] CHK006 Is the status rule complete for all four combinations and stated with ">=" or ">" exactly? [Clarity, contract] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-002 (spec.md:116) with '>=' and four cases
- [x] CHK007 Is the statement line specified for each status, not only for `local_under_global`? [Gap, Spec §FR-004] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 (spec.md:128) gives all four lines
- [x] CHK008 Is the threshold the report's threshold (the caller's option) or always 0.35? [Clarity, Assumptions] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-002 (spec.md:116): the report's value and status

## Cap counting

- [x] CHK009 Is it clear that `places` and `total_equal_notes` count passages before the 64-entry cap, while `places_listed` follows the cap, and is the cap shared across references stated? [Clarity, Spec §FR-003, Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 (spec.md:120), spec.md:19-21
- [x] CHK010 Does the spec say whether `places` counts passages after the one-per-place rule (MG-3806) or before it? [Gap, Spec §FR-003] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 (spec.md:120): after the one-per-place rule

## Unchanged outputs

- [x] CHK011 Are the outputs that must stay byte-identical named (modes top and all_voice, the bundle's originality_screen.json, the tool score.screen in those modes) and is the combined-mode golden change named? [Completeness, Spec §FR-006, SC-004] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-006 (spec.md:135), SC-004 (spec.md:157)
- [x] CHK012 Does the spec state that the combined-mode outcome and its `outcome_rule` are unchanged? [Consistency, Spec §FR-005] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-005 (spec.md:134)

## Fixtures and planted fault

- [x] CHK013 Are the fixtures described precisely enough to build (note values, separators, reference lengths, global value under the threshold for R1 and R2)? [Measurability, Spec §US2, Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): US2 (spec.md:88-92); I checked the numbers: about 0.05 (R1) and 0.18 (R2), both under 0.35
- [x] CHK014 Is the planted fault stated with the observable that catches it? [Measurability, Spec §US2] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): US2 (spec.md:93-94)
- [x] CHK015 Are the cases for `global_and_local`, `global_only` and `no_local_match` given fixtures or acceptance scenarios? [Coverage, Edge Cases] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): US1/AC4 to AC6, SC-005 (spec.md:154)
- [x] CHK016 Is the tempo-changed copy defined (factor, which notes, still at least 8 beats in the reference)? [Clarity, Spec §US1 scenario 3, SC-003] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): US1/AC3 (factor 0.8, reference keeps 8 beats)

## Non-functional

- [x] CHK017 Are read-only, offline, deterministic (byte-identical rerun) and the no-merit statement stated? [Completeness, Spec §FR-007] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-007 (spec.md:141)
- [x] CHK018 Is each of the six source asks traced to a scenario or criterion? [Traceability, Spec AC table] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): table spec.md:44-51, six rows

## Notes

- Boxes stay open for an independent reader; the author's review notes follow the review commit.

## Author review (2026-12-22, boxes left open for the reader)

- CHK001: spec FR-002/FR-003, data-model.md and the contract list the same fields.
- CHK002: FR-002 (largest overlap of the reference's match rows); no rows: Clarifications (0, "no top-line rows").
- CHK003: tie rule added to Edge Cases.
- CHK004: beats counted in the reference (FR-003, US1 scenario 3).
- CHK005: FR-001 (source order), FR-003 (order of `spans.entries`).
- CHK006: the status rule is now in FR-002 with ">=".
- CHK007: FR-004 gives the line of every status.
- CHK008: FR-002: the report's threshold value and status.
- CHK009, CHK010: FR-003 (after one-per-place, before the cap; the cap shared by all references).
- CHK011: FR-006 names the outputs; no combined-mode golden exists on main (searched tests for `mg-3806/1`).
- CHK012: FR-005.
- CHK013: US2 Independent Test (320-note references, pairwise different passages, separators).
- CHK014: US2 names the fault and the assertion.
- CHK015: US1 scenarios 4-6, SC-005.
- CHK016: US1 scenario 3 (factor 0.8 on onsets and durations).
- CHK017: FR-007. CHK018: the AC table.
