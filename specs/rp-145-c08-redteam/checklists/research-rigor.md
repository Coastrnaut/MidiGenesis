# Research Rigor Checklist: RP-145 Red team C08

**Purpose**: Unit tests for the requirements of the red-team review (blindness, preregistration, screening, verification, audit fairness)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned; `[x]` means the reviewer judged the requirement quality satisfied, not that work is done. `/speckit-implement` reads checklist state but does not modify markers.

## Blindness

- [ ] CHK001 - Are the blind inputs enumerated exactly, including which C08.json fields may be read? [Completeness, Spec §Blind inputs]
- [ ] CHK002 - Is the point at which the blind phase ends (all queries run and screened) defined unambiguously? [Clarity, Spec §FR-001]
- [ ] CHK003 - Does the spec say how hints inside the revised reason texts (named sources) are treated in the blind phase? [Gap]

## Preregistration

- [ ] CHK004 - Does each reason have at least 8 queries recorded before searching? [Completeness, Spec §FR-002]
- [ ] CHK005 - Are failure, null-result, replication, limitation, survey and neutral query types each identified? [Coverage, Spec §Preregistered queries]
- [ ] CHK006 - Are the sources and page depth per query specified? [Clarity, Spec §Preregistered queries]

## Screening

- [ ] CHK007 - Is the screening unit (work per reason vs hit per query) defined? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Are stance categories defined against a fixed reference text? [Consistency, Spec §Clarifications]
- [ ] CHK009 - Is the shortfall case (fewer than 15 hits) specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Is the base-rate computation (which stances count) defined? [Measurability, Spec §Clarifications]

## Verification

- [ ] CHK011 - Are all identity, cache, locator, method/sample/result and directness fields required for each included work? [Completeness, Spec §FR-005]
- [ ] CHK012 - Is the directness convention for music claims stated? [Clarity, Spec §Assumptions]
- [ ] CHK013 - Is the treatment of works without OA full text specified? [Edge Case, Spec §Clarifications]
- [ ] CHK014 - Is the quote-length limit stated as a measurable rule? [Measurability, Spec §FR-009]

## Audit fairness

- [ ] CHK015 - Are the audit dimensions (missed contrary, cherry-picking, overstated, directness, base rate) all required per reason? [Completeness, Spec §FR-007]
- [ ] CHK016 - Are verdict categories defined with the scope or text each one requires? [Clarity, Spec §User Story 2]
- [ ] CHK017 - Is concurrent editing of lit/C08.json handled (HEAD plus working copy, read only)? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 - Does the spec require reporting supporting evidence found, not only opposing? [Consistency, Spec §User Story 1]

## Safety and scope

- [ ] CHK019 - Are the writable paths enumerated and git writes excluded? [Completeness, Spec §FR-008]
- [ ] CHK020 - Are forbidden sources and key-handling rules stated? [Coverage, Spec §Assumptions, §FR-009]

## Notes

- Items are left unchecked for the reviewer.
