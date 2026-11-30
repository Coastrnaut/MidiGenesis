# Release Gate Requirements Quality Checklist: MG-291 Quality release gate

**Purpose**: Reviewer-owned audit of the requirements for the automatic and owner gates, the report and the honesty rules
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer (lead) judged the requirements-quality criterion satisfied; it does not mean
implementation is complete. Generated unchecked; `/speckit-implement` reads but never changes these markers.

## Requirement Completeness

- [ ] CHK001 - Does the spec enumerate every automatic criterion with the evidence that decides it? [Completeness, Spec §FR-001, Plan criteria table]
- [ ] CHK002 - Does the spec enumerate every owner-blocked criterion with the evidence it waits for and how to unblock it? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are the minimum listening requirements (raters, pairs, scales, test, reliability threshold) fully specified before data exist? [Completeness, Spec §FR-008, Clarifications]
- [ ] CHK004 - Are the minimum usability requirements (participants, tasks, success rule, consent, data handling) fully specified? [Completeness, Spec §FR-008, Clarifications]
- [ ] CHK005 - Is the list of unresolved limitations required to include the open research backlog items? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK006 - Is "all tests green" defined precisely, including configuration-restricted and skipped tests? [Clarity, Clarifications]
- [ ] CHK007 - Are the three verdicts (technical gate, release status, good-music claim) defined with unambiguous rules? [Clarity, Spec §FR-004]
- [ ] CHK008 - Is the difference between "blocked" and "owner review" defined, and is "pass" excluded for owner criteria in every case? [Clarity, Spec §FR-003, §FR-007]
- [ ] CHK009 - Is "forbidden wording" specified without the spec itself containing the terms (owner list, fragments)? [Clarity, Spec §FR-006, Assumptions]
- [ ] CHK010 - Are the project-default thresholds (reliability 0.667, usability 4 of 5) marked as defaults the owner can change rather than standards? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK011 - Are the listening thresholds consistent with the frozen preregistration v1 and the v2 draft (scales, pairs, Holm family)? [Consistency, Clarifications]
- [ ] CHK012 - Is the catalog target list (strategies, metrics, role profiles) consistent with the project's active-scope targets? [Consistency, Spec §FR-001]
- [ ] CHK013 - Is the freshness rule (recorded run covers every registered test) consistent with tests that are added by later features? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK014 - Are the tamper cases required by SC-003 listed individually so the negative suite can be counted? [Measurability, Spec §SC-003, §FR-007]
- [ ] CHK015 - Can SC-004 (0 tracked files with forbidden wording) be measured without the measuring tool containing the terms? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Are behaviours defined when git is unavailable, when binary files are encountered and when the local key file exists? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is the case "owner evidence file appears" specified so automation cannot promote it to pass? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 - Is the case "target not yet met because a later feature is pending" specified as a visible failure rather than an exemption? [Coverage, Spec §Edge Cases]

## Non-Functional, Offline, Security and Provenance

- [ ] CHK019 - Are network use, sealed-holdout access and key-file access explicitly prohibited for the gate? [Security, Spec §FR-009]
- [ ] CHK020 - Are the secret patterns and credential file names specified, including the allowance for fake fixtures? [Security, research.md D3]
- [ ] CHK021 - Is the gate's handling of personal data from usability sessions specified (nothing personal committed)? [Privacy, Clarifications]
- [ ] CHK022 - Are lock invariants and transactional-change rules shown to be outside this gate or covered by mapped tests? [Gap]
- [ ] CHK023 - Are licence constraints (MIT preserved, no copied material) covered by a criterion or explicitly out of scope? [Gap]
- [ ] CHK024 - Are the sources behind "no automatic criterion stands in for listening" (S033, S041, S042) cited where the rule is stated? [Traceability, research.md]

## Dependencies and Assumptions

- [ ] CHK025 - Is the dependency on a full Release test run (time, machine) documented so the report's age and base revision are visible? [Dependency, Spec §Assumptions]
- [ ] CHK026 - Is the assumption that the probe's counts equal the shipped catalogue documented? [Assumption, Clarifications]

## Notes

- Defaults (autonomous run): depth Standard (release gate); audience lead reviewer; focus honesty of verdicts and freshness of evidence.
