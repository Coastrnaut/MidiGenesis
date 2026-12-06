# Build Requirements Quality Checklist: Multiverse and specification-curve engine

**Purpose**: Unit tests for the requirements of MG-714 (R6-125) at the merge gate
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation work is complete. `/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [ ] CHK001 - Does every user story carry Given/When/Then acceptance scenarios, including the negative cases (fragile never labelled robust, output outside the folder refused)? [Completeness, Spec §User Stories]
- [ ] CHK002 - Are the allowed dimensions and their options listed exhaustively, including the reference dimension? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is the content of each specification row (options, effect, interval, n, raw p, significance) fully specified? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are the summary figures of the curve (same-sign share, significant share, median and range, most influential dimension) all specified? [Completeness, Spec §FR-005]
- [ ] CHK005 - Is the behaviour for a specification with no usable unit defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK006 - Is the sampling rule above 512 specifications (strata, seed, inclusion of the preregistered specification) defined? [Completeness, Spec §FR-002, Plan §A4]

## Requirement Clarity

- [ ] CHK007 - Are the label thresholds (robust >= 0.9, fragile < 0.5, mixed otherwise) stated as exact numbers? [Clarity, Spec §FR-006]
- [ ] CHK008 - Is "agrees in sign" defined, including a zero frozen estimate? [Clarity, Spec §Edge Cases, Plan §A6]
- [ ] CHK009 - Is "significant" defined with its test sidedness and threshold? [Clarity, Spec §Assumptions]
- [ ] CHK010 - Is "the entry's results folder" defined so that "writes outside" is decidable? [Clarity, Spec §FR-008]
- [ ] CHK011 - Is the "frozen primary" source (where it is read from) defined? [Clarity, Plan §A7]
- [ ] CHK012 - Is the order of the per-specification analysis steps (reference, failures, unknowns, aggregation, zeros, test, interval) defined? [Clarity, Plan §A1]

## Requirement Consistency

- [ ] CHK013 - Do the FR-001 dimensions agree with the Clarifications (Q1 and the reference answer)? [Consistency, Spec §Clarifications]
- [ ] CHK014 - Does the "no joint test / not a second primary" rule agree between FR-007, the Clarifications and User Story 2? [Consistency]
- [ ] CHK015 - Do the plan Assumptions (A1-A8) contradict no functional requirement? [Consistency, Plan §Assumptions]

## Error and Exit-Code Semantics

- [ ] CHK016 - Are all refusal cases mapped to exit 2 with nothing written, and no new exit code introduced? [Consistency, Spec §SC-004, Contract]
- [ ] CHK017 - Are verdicts (labels) carried in result fields of the curve, not in exit codes? [Clarity, Spec §FR-006, Data model]

## Acceptance Criteria Quality and Traceability

- [ ] CHK018 - Is each success criterion measurable with a count or byte comparison? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK019 - Does every acceptance scenario map to the named test governance.r6_multiverse and to an evidence file? [Traceability, Spec §FR-011, Plan §Technical Context]
- [ ] CHK020 - Are the planted tables (robust, fragile, mixed, large) named as deliverables with their expected labels? [Traceability, Plan §Project Structure]

## Constraints

- [ ] CHK021 - Is the offline rule (no provider, no network, no studio CLI run) stated as a requirement? [Constraint, Spec §FR-003, FR-010]
- [ ] CHK022 - Is the Qt-free core untouched (no product code change) stated? [Constraint, Plan §Constitution Check]
- [ ] CHK023 - Is determinism (byte-identical outputs, explicit seeds) stated? [Constraint, Spec §FR-009]
- [ ] CHK024 - Is it stated that the evidence and outputs hold no credentials or personal paths? [Constraint, Gap]
