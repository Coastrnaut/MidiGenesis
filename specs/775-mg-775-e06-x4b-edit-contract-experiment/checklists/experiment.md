# Experiment and Recorded-Data Requirements Checklist: E06 X4b edit-contract experiment

**Purpose**: Unit tests for the E06 requirements (experiment + recorded domain sets)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Is the frozen entry (id and entry sha256) named so the run can be refused on a mismatch? [Completeness, Spec §Input, §FR-001]
- [ ] CHK002 - Are the units, sample sizes per condition and per principal stated? [Completeness, Spec §FR-004]
- [ ] CHK003 - Is the primary metric defined with numerator and denominator? [Completeness, Spec §FR-006, §FR-007]
- [ ] CHK004 - Are all registered secondaries (locks off, per principal, disjoint check, lost changes, semantic flags, stale refusals, RT-C07-2) listed? [Completeness, Spec §FR-008]
- [ ] CHK005 - Are the evidence files of the run of record named (result.md, manifest, attempts.jsonl, cases.json, cases-result.json)? [Completeness, Spec §Divergence note, §FR-010]

## Requirement Clarity

- [ ] CHK006 - Are "locked note", "adjacent", "disjoint" and "overlapping" defined by measurable tick and track rules? [Clarity, Spec §FR-005]
- [ ] CHK007 - Is "refused by the lock or scope check" defined by a closed list of error codes? [Clarity, Spec §Clarifications, §FR-006]
- [ ] CHK008 - Is a "pair" defined, including which principal it counts for? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Is the statistical test fully stated (one-sided direction, null rate, alpha, interval method, MDE)? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK010 - Do the outcome rules (FR-009) agree with the entry's support predicate and falsifier and with the clarified falsifier mapping? [Consistency, Spec §FR-009, §Clarifications]
- [ ] CHK011 - Do the condition sizes in FR-004 add up to the pair count in SC-001? [Consistency, Spec §FR-004, §SC-001]
- [ ] CHK012 - Is the stale-base refusal treated the same way in the edge cases, FR-006 and the secondaries? [Consistency, Spec §Edge Cases, §FR-006, §FR-008]

## Acceptance Criteria Quality

- [ ] CHK013 - Does every user story have Given/When/Then scenarios with an expected outcome word? [Acceptance Criteria, Spec §User Stories]
- [ ] CHK014 - Are the success criteria measurable (counts, 100% of planted cases, named test)? [Measurability, Spec §SC-001..004]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are technical failures (crash, timeout) and their effect on the primary defined? [Coverage, Spec §Edge Cases]
- [ ] CHK016 - Is the case where no suitable note exists for a case covered with a frozen fallback? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is a tampered case set (cases.json differs from the generator) covered? [Edge Case, Spec §Edge Cases, §FR-009]
- [ ] CHK018 - Is a build lacking the needed commands covered with a defined outcome? [Coverage, Spec §US1 scenario 3]

## Recorded Data, Privacy and Offline Rules

- [ ] CHK019 - Is it stated that no provider is contacted, no network is used and 0 USD is spent? [Non-Functional, Spec §FR-011, §SC-003, §Clarifications]
- [ ] CHK020 - Is it stated whether LLM evidence or a mock arm is used, and that no mock is reported as a model result? [Recorded, Spec §Clarifications]
- [ ] CHK021 - Is the provenance of the input songs (LLM-written R6-004 plans) stated? [Recorded, Spec §Assumptions]
- [ ] CHK022 - Are the person's launch grants for the MCP host and the absence of automatic semantic approval stated? [Assumption, Spec §Assumptions, §Clarifications]
- [ ] CHK023 - Is it stated that the dry runs are never of record and that pass needs the evidence-build run after MG-769? [Dependency, Spec §Divergence note]
- [ ] CHK024 - Is it stated that every exclusion is counted and listed in the attempt log and none is based on a metric value? [Completeness, Spec §Edge Cases, §FR-001]

## Notes

- Review each item against spec.md, plan.md and contracts/ before /speckit-analyze.
