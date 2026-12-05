# Build Requirements Quality Checklist: Frozen theory definitions spec and constructed labelled fixtures

**Purpose**: Unit tests for the requirements of MG-725 (domain set: build) before tasks and implementation
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), contracts in docs/lab/engineering/rounds/round6/contracts/
**Audience / depth**: autonomous feature agent and the lead at merge; merge gate; scope this feature (out of scope per P2)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation done.

## Requirement Completeness

- [x] CHK001 Does every user story have Given/When/Then acceptance scenarios, including the negative cases of the failure line (changed definitions, label disagreeing with construction, rule without hard negatives)? [Completeness, Spec §US1-US3]
- [x] CHK002 Are all nine rules and the key procedure named identically in the spec, the plan and the definitions contract? [Completeness, Spec §FR-001]
- [x] CHK003 Is a hard-negative case defined for every one of the nine rules, not only the seven named near misses? [Completeness, Spec §FR-007, Contract theory-fixtures §7]
- [x] CHK004 Are the 4,320 key passages broken down by class, key, length and variant so the count is derivable? [Completeness, Spec §FR-008]
- [x] CHK005 Are the contents of the manifest (definitions hash, seeds, counts, file and group hashes) fully specified? [Completeness, Spec §FR-012]
- [x] CHK006 Is the required content of a label (construction parameters, expected findings, expected-absent rules, rejected draws) specified field by field? [Completeness, Spec §FR-009, Contract theory-fixtures §5]
- [x] CHK007 Are the contradiction cases specified with their number, how the other key is chosen and what their label states? [Completeness, Spec §US3]

## Requirement Clarity

- [x] CHK008 Is "frozen" defined operationally (hash recorded before any fixture; check fails on change; a different definition needs a new file and MG id)? [Clarity, Spec §FR-005]
- [x] CHK009 Is "hard negative" defined (near miss that is no finding under the frozen definitions) and distinguished from a clean control? [Clarity, Spec §US2]
- [x] CHK010 Is "exhaustive check" (the definitions applied to the note list, exactly the planted set) defined precisely enough to decide pass or reject? [Clarity, Spec §FR-010]
- [x] CHK011 Are "development split" and "test split" defined by seed ranges with a stated rule? [Clarity, Spec §FR-007, Contract theory-fixtures §11]
- [x] CHK012 Are "where expressible" for MGL and the label's behaviour when MGL is absent defined? [Clarity, Spec §FR-011]
- [x] CHK013 Is each label's location expressed in one unambiguous convention (bar, beat, tick formula, PPQ)? [Clarity, Contract theory-definitions §2]
- [x] CHK014 Are the conventions the sources do not fix (rests, crossing persistence, step size, ties, fixture profiles) marked as conventions? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK015 Do the Clarifications (labels from construction, exhaustive rejection, formats, offline) agree with the FRs without contradiction? [Consistency, Spec §Clarifications]
- [x] CHK016 Do the lead decisions D1-D7 agree with the hard-negative list (one-onset crossing stays a negative; contrary fifths negatives under parallel-only)? [Consistency, Spec §Assumptions, Contract theory-definitions §13-14]
- [x] CHK017 Do the plan's counts (240 per polarity per rule in test; 4,320; 576) satisfy the spec's minima? [Consistency, Plan §Technical Context, Spec §SC-003/SC-004]
- [x] CHK018 Is the decision not to commit the test split (D8) consistent with "manifest hashes match" and "regenerates both splits"? [Consistency, Plan §Assumptions A3]

## Acceptance Criteria Quality

- [x] CHK019 Is every success criterion measurable with a stated threshold or exact count? [Measurability, Spec §SC-001..SC-008]
- [x] CHK020 Can "no passage is derived from an existing piece" be verified from stated properties (parameters only, generic templates, label field)? [Measurability, Spec §SC-007]

## Error and Exit-code Semantics

- [x] CHK021 Are the failure outputs of the governance checks specified (what each failure names: file, passage, rule) and their pass lines? [Coverage, Contract theory-fixtures §13]
- [x] CHK022 Is it stated that the feature adds no studio CLI exit code or diagnostic code (verdicts stay in test output)? [Gap, Plan]

## Traceability

- [x] CHK023 Does every acceptance item of the ledger map to a named test (`governance.r6_theory_definitions_frozen`, `governance.r6_theory_fixtures_manifest`, `core.r6_theory_fixtures_load`) and an evidence file under `.autonomy/evidence/MG-725/`? [Traceability, Spec §SC-008]
- [x] CHK024 Are the evidence logs to be written named (command, exit code, log sha256, revision)? [Traceability, Gap]

## Constraints

- [x] CHK025 Are the Qt-free core, offline default (no provider, 0 USD), `python -I` standard library only and Python-only-in-scripts/experiments constraints stated? [Constraints, Spec §FR-014, Plan §Constraints]
- [x] CHK026 Is it stated that no credential, personal path or user data appears in fixtures or evidence? [Constraints, Gap]
- [x] CHK027 Are the source gaps (Albrecht-Shanahan values unverified, "temperley" naming, no SATB ranges) required to be stated rather than filled? [Constraints, Spec §FR-004]

## Edge Cases

- [x] CHK028 Are flat, pentatonic and relative-pair key inputs given labels that never invent a single key? [Edge Case, Spec §Edge Cases]
- [x] CHK029 Are reading-dependent near misses required to carry the reading under which they would be findings? [Edge Case, Spec §Edge Cases]

## Notes

- Reviewed in step 4.1 before /speckit-tasks; `/speckit-implement` reads the markers and does not modify them.
