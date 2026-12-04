# Profile Quality Checklist: RP-166 Gate-time and CI profile

**Purpose**: Unit tests for the requirements of a measurement study (traceability, reproducibility, honest flaky claims, testable proposals, read-only boundary)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that implementation is done.

## Requirement Completeness

- [x] CHK001 - Are all seven current gate step names enumerated so step coverage can be judged? [Completeness, Spec §US1, §SC-002]
- [x] CHK002 - Is the set of inputs that count as a "gate run" defined, separating gate manifests from ad-hoc logs? [Completeness, Spec §Clarifications, §Assumptions]
- [x] CHK003 - Are the statistics per step (count, median, latest, max) and the trend buckets specified? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK004 - Are both suites (Release and core) required in the top-30 and serial/parallel tables? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK005 - Are CI measures (conclusion counts, duration extremes, superseded cancels, failure causes) all required? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 - Is "serial cost" defined distinctly from "parallel wall time"? [Clarity, Spec §FR-004]
- [x] CHK007 - Is "superseded" defined with an observable rule? [Clarity, Spec §Assumptions]
- [x] CHK008 - Is "full suite" distinguished from a targeted `-R` run by a stated threshold? [Clarity, Spec §Edge Cases]
- [x] CHK009 - Are the units of proposal savings (minutes per gate and per day) and the gates-per-day basis stated? [Clarity, Spec §FR-009, §Clarifications]

## Honesty of flaky and causal claims

- [x] CHK010 - Are flaky tiers defined so no row is presented as confirmed flaky? [Clarity, Spec §FR-006]
- [x] CHK011 - Is the "no code change" condition for different-revision pairs operationalised? [Measurability, Spec §Clarifications]
- [x] CHK012 - Does the spec require stating measurement limits such as machine contention and incremental builds? [Coverage, Spec §FR-012]

## Traceability and Reproducibility

- [x] CHK013 - Is a source reference required for every number, with allowed source kinds listed? [Traceability, Spec §FR-008, §SC-001]
- [x] CHK014 - Is re-runnability of the numbers required and measurable? [Measurability, Spec §FR-011, §SC-004]
- [x] CHK015 - Is the input cut-off (date of the data) required so later reruns can be compared? [Traceability, Spec §FR-013]

## Acceptance Criteria Quality

- [x] CHK016 - Does each user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §US1-US4]
- [x] CHK017 - Is the minimum number of proposals and the content of each (saving, risk, acceptance criteria) measurable? [Measurability, Spec §FR-009, §SC-003]
- [x] CHK018 - Is the proposal ranking rule stated? [Clarity, Spec §US4]

## Boundary, Privacy and Edge Cases

- [x] CHK019 - Is the read-only boundary toward the shared checkout and GitHub stated, including no builds or gates? [Completeness, Spec §FR-010, §SC-005]
- [x] CHK020 - Is behaviour defined when `gh` is unavailable (no invented numbers)? [Edge Case, Spec §Edge Cases]
- [x] CHK021 - Are renamed/retired step names and resumed runs handled? [Edge Case, Spec §Edge Cases]
- [x] CHK022 - Is it stated that no credentials files are read and no provider calls are made? [Completeness, Spec §FR-010]

## Notes

- Reviewed 2026-12-03 by the research agent at the lead's request: CHK015 and CHK022 failed first; fixed by adding FR-013 (input cut-off) and the credential clause to FR-010, then all 22 items met.

- `/speckit-implement` reads checklist state but does not modify markers.
