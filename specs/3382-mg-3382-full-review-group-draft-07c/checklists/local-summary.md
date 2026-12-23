# Local Summary Requirements Checklist: MG-3382

**Purpose**: Review the requirements for the combined-mode local match summary before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/local-summary.md)

`[x]` means a reviewer judged the requirement text sound; it says nothing about the implementation.

## Requirement Completeness

- [ ] CHK001 Are all summary fields named with their meaning in one place, and do the spec, data model and contract list the same fields? [Consistency, Spec §FR-002, §FR-003, data-model.md]
- [ ] CHK002 Is the "global value" of a reference defined precisely (which rows, which number, what when there are none)? [Clarity, Spec §FR-002, Clarifications]
- [ ] CHK003 Is "maximum run" defined, including the tie rule when two passages have the same number of equal notes? [Gap, Spec §FR-003]
- [ ] CHK004 Are beats of the maximum run defined in whose time (song or reference), given that a tempo-scaled copy has different beats in the two songs? [Gap, Spec §FR-003, US1 scenario 3]
- [ ] CHK005 Is the order of the summaries and of the listed places stated? [Completeness, Spec §FR-001, §FR-003]

## Requirement Clarity

- [ ] CHK006 Is the status rule complete for all four combinations and stated with ">=" or ">" exactly? [Clarity, contract]
- [ ] CHK007 Is the statement line specified for each status, not only for `local_under_global`? [Gap, Spec §FR-004]
- [ ] CHK008 Is the threshold the report's threshold (the caller's option) or always 0.35? [Clarity, Assumptions]

## Cap counting

- [ ] CHK009 Is it clear that `places` and `total_equal_notes` count passages before the 64-entry cap, while `places_listed` follows the cap, and is the cap shared across references stated? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK010 Does the spec say whether `places` counts passages after the one-per-place rule (MG-3806) or before it? [Gap, Spec §FR-003]

## Unchanged outputs

- [ ] CHK011 Are the outputs that must stay byte-identical named (modes top and all_voice, the bundle's originality_screen.json, the tool score.screen in those modes) and is the combined-mode golden change named? [Completeness, Spec §FR-006, SC-004]
- [ ] CHK012 Does the spec state that the combined-mode outcome and its `outcome_rule` are unchanged? [Consistency, Spec §FR-005]

## Fixtures and planted fault

- [ ] CHK013 Are the fixtures described precisely enough to build (note values, separators, reference lengths, global value under the threshold for R1 and R2)? [Measurability, Spec §US2, Clarifications]
- [ ] CHK014 Is the planted fault stated with the observable that catches it? [Measurability, Spec §US2]
- [ ] CHK015 Are the cases for `global_and_local`, `global_only` and `no_local_match` given fixtures or acceptance scenarios? [Coverage, Edge Cases]
- [ ] CHK016 Is the tempo-changed copy defined (factor, which notes, still at least 8 beats in the reference)? [Clarity, Spec §US1 scenario 3, SC-003]

## Non-functional

- [ ] CHK017 Are read-only, offline, deterministic (byte-identical rerun) and the no-merit statement stated? [Completeness, Spec §FR-007]
- [ ] CHK018 Is each of the six source asks traced to a scenario or criterion? [Traceability, Spec AC table]

## Notes

- Boxes stay open for an independent reader; the author's review notes follow the review commit.
