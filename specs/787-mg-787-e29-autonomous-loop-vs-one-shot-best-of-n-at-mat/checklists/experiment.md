# Experiment Requirements Checklist: E29 (MG-787)

**Purpose**: Requirement-quality review (experiment + recorded domain sets) before tasks; merge gate
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about the code.

## Completeness

- [ ] CHK001 Does every user story carry Given/When/Then acceptance scenarios, negative cases included? [Completeness, Spec §US1-US3]
- [ ] CHK002 Are all five arms (L, O, S, R, G) and the 24-evaluation stop-rule traces specified with their budget? [Completeness, Spec §FR-002]
- [ ] CHK003 Are the output files of the run (result and its three tables plus the traces) named? [Completeness, Spec §FR-009]
- [ ] CHK004 Is the evidence log of the feature's own test runs (command, exit code, log sha256, revision) named? [Gap]

## Clarity

- [ ] CHK005 Is "note-level check" defined by the check ids it covers? [Clarity, Spec §FR-003]
- [ ] CHK006 Is the seed-sensitivity census k defined precisely enough to compute (unit, comparison, threshold)? [Clarity, Spec §FR-004]
- [ ] CHK007 Is "restored by round 2" defined in evaluations? [Clarity, Spec §FR-007, Plan §Design 8]
- [ ] CHK008 Is the stop-rule "iteration" unit defined? [Clarity, Plan §Assumptions]

## Consistency

- [ ] CHK009 Do the Clarifications (budget 12/24, merged secondaries, no model arm, offline, research rulings) agree with the FRs and the plan? [Consistency]
- [ ] CHK010 Are the commands named in the spec (FR-001) the same as those the plan uses? [Consistency, Plan §Design 2]

## Preregistration fidelity

- [ ] CHK011 Do spec and plan cite entry E29 with its sha256 and copy (not restate) its primary metric, analysis plan, stopping, exclusion and seed fields? [Traceability, Plan §Registered analysis]
- [ ] CHK012 Are weight (contrast), claim family (C06-R1), moves (C06-R1), methods, fallback and the support predicate cited from the entry? [Traceability, Plan §Registered analysis]
- [ ] CHK013 Is every intended difference from the entry recorded as a deviation rather than a plan edit? [Consistency, Plan §Assumptions]

## Outcome taxonomy

- [ ] CHK014 Are support, null, contrary, not_estimable and not_run each defined with their disposition (not_run a blocker)? [Completeness, Spec §FR-005]
- [ ] CHK015 Is the raw p recorded for every outcome, with Holm deferred to the evidence pack? [Clarity, Spec §FR-005]
- [ ] CHK016 Is the registered run tied to the evidence build and a clean tree, and the pre-build run marked never of record? [Completeness, Spec §US4, FR-010, FR-011]

## Exclusions, seeds, diagnostics

- [ ] CHK017 Are exclusions limited to pre-declared technical failures, counted and listed? [Completeness, Spec §US2 AS4]
- [ ] CHK018 Are seeds and pinning referenced (seed family, fixture manifest hash, entry hash)? [Traceability, Plan §Registered analysis]
- [ ] CHK019 Are metrics stated as diagnostics, with no listening, quality or participant wording? [Clarity, Spec §US1]

## Recorded data

- [ ] CHK020 Are recorded-plan sources, their hash check and model/date labels specified, with missing cells never synthesised? [Completeness, Spec §US3]
- [ ] CHK021 Are intention-to-treat and per-protocol counts of the recorded-plan stratum kept separate? [Gap, Spec §US3]

## Constraints and traceability

- [ ] CHK022 Are offline, zero-outbound, 0 USD and no-credentials constraints stated? [Completeness, Spec §Clarifications, SC-003]
- [ ] CHK023 Does every acceptance item map to a named test (research.r6_e29, research.r6_e29_dry_run) and an evidence file? [Traceability, Spec §SC-004]
- [ ] CHK024 Are the research rulings (seam ids out of the guard report, census k < 5, by_construction L = R) each a testable requirement? [Measurability, Spec §FR-004, FR-006, FR-007]

## Notes

- Reviewed in S4.1; fixes go to spec/plan, then items are ticked.
