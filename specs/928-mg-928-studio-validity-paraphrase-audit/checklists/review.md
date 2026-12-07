# Review Checklist: MG-928 paraphrase-audit, plan-fields, theory key --batch

**Purpose**: Requirements-quality review before analyze (completeness, clarity, consistency, equivalence evidence, I2, privacy, exit codes)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfies the item; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are the per-paraphrase and per-brief audit problems enumerated with their Python source functions? [Completeness, Spec §FR-001]
- [x] CHK002 Is the set sha256 rule (which files, line format, LF normalisation) stated? [Completeness, Spec §FR-002]
- [x] CHK003 Are all seven plan fields and their extraction sources defined? [Completeness, Spec §FR-004, Data model]
- [x] CHK004 Are the four target-check values and when each applies defined? [Completeness, Spec §US2]
- [x] CHK005 Is the batch input list shape (ids, files relative to the list, optional acceptable keys, size limits) specified? [Completeness, Spec §Key Entities, Edge Cases]
- [x] CHK006 Is the acceptable-hit rule specified, including the empty acceptable set and entries without one? [Completeness, Spec §US3, Data model]

## Requirement Clarity

- [x] CHK007 Is "explicit mentions" defined by named token families rather than left vague? [Clarity, Spec §FR-003]
- [x] CHK008 Are the `same` rules per field (exact, pitch class and mode, within one bar, catalog id) explicit? [Clarity, Spec §US2]
- [x] CHK009 Is it clear which plan is "original" and which "paraphrase" in the field blocks? [Clarity, Data model]
- [x] CHK010 Is tempo rounding of fractional plan tempos specified? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK011 Do the Clarifications (audit not regeneration, base-name lookup, outcome with exit 0, in-process single calls, targets with text) agree with the FRs and the contract? [Consistency, Spec §Clarifications, contracts]
- [x] CHK012 Are outcome values consistent between spec, data model and contract (clean|problems, agree|differ, scored)? [Consistency]
- [x] CHK013 Is the unchanged behaviour of `theory key` without `--batch` stated consistently in spec and contract? [Consistency, Spec §Edge Cases, contracts]

## Acceptance Criteria Quality

- [x] CHK014 Are success criteria countable (240 rows, 5 planted cases, all tested pairs and passages)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK015 Is the named CTest regex given exactly as the plan's acceptance? [Measurability, Spec §SC-005]

## Equivalence Evidence

- [x] CHK016 Is the equivalence log named with its input classes (D, P) and per-case old/new verdicts? [Traceability, Spec §FR-010]
- [x] CHK017 Are the Python functions that serve as the reference named for each command? [Traceability, Spec §Input, research R4]
- [x] CHK018 Is the reference for batch rows (the single call) named? [Traceability, Spec §US3]

## Scope, I2 and Safety

- [x] CHK019 Is it stated that the reference key finder stays in theory_reference/ and is not called? [Coverage, Spec §FR-006]
- [x] CHK020 Is the refusal of `as` specified with its code, exit and timing (before any input)? [Coverage, Spec §US3, FR-006]
- [x] CHK021 Is it stated that registered inputs, the theory test split and the holdout are never used? [Coverage, Spec §FR-009]
- [x] CHK022 Are results required to hold no absolute paths, clock or host, with files named by base name or id? [Privacy, Spec §FR-008]
- [x] CHK023 Are generation of paraphrases and the E42/E52 aggregation explicitly out of scope? [Scope, Spec §Assumptions]

## Exit Codes and Edge Cases

- [x] CHK024 Does every command have its exit-code table (0, 2, 3, 4) with diagnostic code families? [Completeness, contracts]
- [x] CHK025 Are missing, unreadable and non-JSON inputs covered for each command? [Edge Case, Spec §Edge Cases]
- [x] CHK026 Is a failing single input inside a batch defined (row error, batch continues, exit 0)? [Exception Flow, Spec §US3, Clarifications]

## Notes

- `/speckit-implement` reads these markers and does not change them.
