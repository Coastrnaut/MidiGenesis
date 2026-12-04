# Research Rigor Checklist: RP-145 Red team C08

**Purpose**: Unit tests for the requirements of the red-team review (blindness, preregistration, screening, verification, audit fairness)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned; `[x]` means the reviewer judged the requirement quality satisfied, not that work is done. `/speckit-implement` reads checklist state but does not modify markers.

## Blindness

- [x] CHK001 - Are the blind inputs enumerated exactly, including which C08.json fields may be read? [Completeness, Spec §Blind inputs]
- [x] CHK002 - Is the point at which the blind phase ends (all queries run and screened) defined unambiguously? [Clarity, Spec §FR-001]
- [x] CHK003 - Does the spec say how hints inside the revised reason texts (named sources) are treated in the blind phase? [Gap] -- Clarification added: revised-text hints are known-item lookups only, outside blind base rate

## Preregistration

- [x] CHK004 - Does each reason have at least 8 queries recorded before searching? [Completeness, Spec §FR-002]
- [x] CHK005 - Are failure, null-result, replication, limitation, survey and neutral query types each identified? [Coverage, Spec §Preregistered queries]
- [x] CHK006 - Are the sources and page depth per query specified? [Clarity, Spec §Preregistered queries] -- Sources line + Clarification on OpenAlex 429 deviation (Crossref 20 rows + DataCite)

## Screening

- [x] CHK007 - Is the screening unit (work per reason vs hit per query) defined? [Clarity, Spec §Clarifications]
- [x] CHK008 - Are stance categories defined against a fixed reference text? [Consistency, Spec §Clarifications] -- Assumption aligned with Clarification (original text; revised-only support = mixed)
- [x] CHK009 - Is the shortfall case (fewer than 15 hits) specified? [Edge Case, Spec §Edge Cases]
- [x] CHK010 - Is the base-rate computation (which stances count) defined? [Measurability, Spec §Clarifications]

## Verification

- [x] CHK011 - Are all identity, cache, locator, method/sample/result and directness fields required for each included work? [Completeness, Spec §FR-005]
- [x] CHK012 - Is the directness convention for music claims stated? [Clarity, Spec §Assumptions]
- [x] CHK013 - Is the treatment of works without OA full text specified? [Edge Case, Spec §Clarifications]
- [x] CHK014 - Is the quote-length limit stated as a measurable rule? [Measurability, Spec §FR-009] -- FR-009: fewer than 15 whitespace-separated tokens

## Audit fairness

- [x] CHK015 - Are the audit dimensions (missed contrary, cherry-picking, overstated, directness, base rate) all required per reason? [Completeness, Spec §FR-007]
- [x] CHK016 - Are verdict categories defined with the scope or text each one requires? [Clarity, Spec §User Story 2] -- Clarification added: stands/narrow/concede/drop defined
- [x] CHK017 - Is concurrent editing of lit/C08.json handled (HEAD plus working copy, read only)? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Does the spec require reporting supporting evidence found, not only opposing? [Consistency, Spec §User Story 1] -- FR-010 added

## Safety and scope

- [x] CHK019 - Are the writable paths enumerated and git writes excluded? [Completeness, Spec §FR-008]
- [x] CHK020 - Are forbidden sources and key-handling rules stated? [Coverage, Spec §Assumptions, §FR-009] -- Assumptions + FR-009 (bearer header only)

## Notes

- Reviewed 2026-12-03 (checklist pass): all items met; spec/plan fixes noted inline.
