# Experiment Requirements Checklist: E32 near-duplicate guard calibration (MG-792)

**Purpose**: Requirements-quality review (build + experiment + recorded domain sets) before tasks and implement
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Does every user story carry Given/When/Then acceptance scenarios, including negative cases (null, contrary, refusal, technical exclusion)? [Completeness, Spec §User Stories]
- [x] CHK002 - Are all four reportable outcome classes (support, null, contrary, not_estimable) and the not_run refusal each defined with a decidable rule? [Completeness, Spec §FR-007, §FR-002]
- [x] CHK003 - Are the required studio steps of the run (route) listed completely, each with the requirement the catalog must show? [Completeness, Plan §Studio route]
- [x] CHK004 - Are the counts of the design (24 songs, 2 folds of 12, 10 positives per song by 5 types, 100 reuse negatives per fold) stated? [Completeness, Spec §FR-003]
- [x] CHK005 - Are the secondaries of the entry (false-flag Wilson, per-type recall, comparison detectors with McNemar, part 2 Wilcoxon/HL, RT-C18-1 AUC) all required? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK006 - Is "the threshold" that calibration moves defined unambiguously given the guard's several per-representation thresholds? [Clarity, Spec §Clarifications Q3, §FR-004]
- [x] CHK007 - Is the pair score used for calibration defined from named fields of the guard report? [Clarity, Plan §Registered analysis, data-model]
- [x] CHK008 - Is the tie rule at the threshold stated? [Clarity, Spec §Edge Cases]
- [x] CHK009 - Are "intended-reuse pair" and "unrelated pair" defined so a reviewer can tell them apart? [Clarity, Spec §Key Entities, Plan §Assumptions]
- [x] CHK010 - Is the test set of the primary (24 cross-fit test songs, each under the other fold's threshold) unambiguous? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK011 - Do FR-004/FR-007 agree with Clarifications Q3/Q4 (scale factor k; contrary rule)? [Consistency]
- [x] CHK012 - Does the support rule in the spec match the entry's support predicate, with Holm deferred to R6-090 stated? [Consistency, Spec §FR-007, Plan §Registered analysis]
- [x] CHK013 - Do plan Assumptions agree with the spec (folds = E04 folds, offline provider, seeds family 20261203)? [Consistency]

## Preregistration Fidelity

- [x] CHK014 - Does the spec and plan cite the entry id E32 and its sha256? [Traceability, Spec §Input, Plan §Registered analysis]
- [x] CHK015 - Are Primary metric, Analysis plan, Stopping rule, Exclusion rules and Seeds and pinning copied unchanged into plan `Registered analysis`? [Fidelity, Plan §Registered analysis]
- [x] CHK016 - Is it stated that intended differences go to deviations.md and never into a plan edit? [Fidelity, Spec §FR-011]
- [x] CHK017 - Is the fallback (sign test) and when it replaces the primary specified? [Fidelity, Spec §FR-005]
- [x] CHK018 - Is it stated that only raw p is recorded and adjustment happens once in R6-090? [Fidelity, Spec §FR-005]
- [x] CHK019 - Is the threshold freeze before reading the test fold required in a testable way? [Fidelity, Spec §US1 scenario 4, §FR-004]

## Error and Exit Semantics

- [x] CHK020 - Are technical-failure classes (crash with exit code, timeout, refusal of a single call) defined with their exclusion handling and no metric-based exclusion? [Spec §FR-008, Contract]
- [x] CHK021 - Is it stated that verdicts go in result.outcome and that no new exit code is introduced (runner R6-061 classes)? [Spec §FR-012, Contract]

## Traceability

- [x] CHK022 - Does every acceptance item map to the named test `research.r6_e32` and an evidence file (result.md for the run of record)? [Traceability, Spec §SC-004, §SC-005]
- [x] CHK023 - Is the evidence location of the run of record and of development runs named? [Traceability, Plan §Technical Context]

## Constraints, Offline and Recorded Data

- [x] CHK024 - Are offline-only, zero outbound connections and 0 USD stated? [Constraint, Spec §Clarifications Q2, §FR-001]
- [x] CHK025 - Is it stated that LLM evidence comes only from recorded data labelled with model and date and that the mock arm is a pipeline check only? [Recorded, Spec §Clarifications Q2]
- [x] CHK026 - Are the Qt-free core / no src change boundary and the `python -I` rule stated? [Constraint, Plan §Constitution Check]
- [x] CHK027 - Are privacy rules for run outputs stated (no credentials, no absolute home paths in evidence)? [Constraint, Spec §FR-013]
- [x] CHK028 - Is the pre-build boundary (no run of record before MG-768 and MG-769) stated with what development runs may use? [Dependency, Spec §FR-010]

## Edge Cases and Dependencies

- [x] CHK029 - Are edge cases for unmeasured pairs, refused plants, songs with no positives, empty calibration classes and related-by-construction pairs specified? [Coverage, Spec §Edge Cases]
- [x] CHK030 - Are the route gaps on today's main and their owner (outside this feature) documented as Known issues? [Dependency, Plan §Known issues]

## Review (S4.1, 2026-12-06)

- Pass 1: CHK016, CHK021 and CHK027 failed (no deviations rule, no exit/verdict rule, no privacy rule); CHK007 failed (data model read containments for the whole comparison, the guard reads resemblance). Fixed by spec FR-011..FR-013 and the data-model ratio definition; pass 2: 30/30 met.
