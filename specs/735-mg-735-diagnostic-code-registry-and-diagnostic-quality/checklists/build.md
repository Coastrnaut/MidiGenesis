# Build Requirements Quality Checklist: Diagnostic code registry and diagnostic-quality census

**Purpose**: Requirement-quality review (build domain set) before tasks; audience: the feature agent and the lead at merge; depth: merge gate
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Completeness

- [x] CHK001 - Does every user story carry Given/When/Then scenarios including at least one negative case? [Completeness, Spec §User Stories]
- [x] CHK002 - Are the registry fields (code, stage, severity, template, hint flag, production or rule, seed or note) all required by a functional requirement? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the list of stages the registry may use stated? [Completeness, Spec §FR-001]
- [x] CHK004 - Are the exclusions of the source scan (prefixes, non-diagnostic keys) named with a reason? [Completeness, Spec §FR-003, Edge Cases]
- [x] CHK005 - Are both seed sources (MG-726 invalid mode and hand-written seeds) and how their spans are defined specified? [Completeness, Spec §FR-004, Plan §Design]
- [x] CHK006 - Is the handling of codes that no seed reaches (unreachable note, dead code, unreached list) specified? [Completeness, Spec §FR-006]

## Clarity

- [x] CHK007 - Is the Q2 tolerance ("one token before or after", "prefix") defined precisely enough to compute? [Clarity, Spec §FR-005, Plan §Design]
- [x] CHK008 - Is the Q3 test defined mechanically (substring of the offending text) without judgement? [Clarity, Spec §FR-005]
- [x] CHK009 - Is "seeded at least 25 times" defined as reached instances of the code, with the shortfall rule? [Clarity, Spec §FR-004, Edge Cases]
- [x] CHK010 - Are the interval method and confidence level (Wilson, 95%) stated? [Clarity, Spec §FR-006]
- [x] CHK011 - Is "malformed seed" (no span) defined and its scoring consequence stated? [Clarity, Spec §User Story 2]

## Consistency

- [x] CHK012 - Do the Clarifications (Q3 mechanical, Q2 tolerance, warnings separate, no new hints, offline) agree with FR-005, FR-006 and FR-009? [Consistency, Spec §Clarifications]
- [x] CHK013 - Do the plan Assumptions (seeds in a C++ table, C++ scan instead of Python) conflict with any spec requirement? [Consistency, Plan §Assumptions]
- [x] CHK014 - Is the MG-726 note (tempo range reported as `mgl.sem.range`) reflected consistently? [Consistency, Spec §Edge Cases]

## Error and exit-code semantics

- [x] CHK015 - Does the spec state that no new exit code and no change to existing codes, messages or hints is introduced? [Spec §FR-009]
- [x] CHK016 - Are the test pass and failure outputs (OK line, FAIL lines) defined? [Contract]

## Traceability

- [x] CHK017 - Does every acceptance item map to one of the three named tests? [Traceability, Spec §User Stories]
- [x] CHK018 - Are the evidence files (registry JSON, census table) named with paths and regeneration commands? [Traceability, Contract]

## Constraints

- [x] CHK019 - Is the Qt-free core boundary stated for the registry and census? [Constraints, Spec §FR-009, Plan]
- [x] CHK020 - Are offline operation and 0 USD stated? [Constraints, Spec §FR-009]
- [x] CHK021 - Is it stated that no credentials or private data enter the generated files (seeds are hand-written MGL only)? [Constraints, Gap]
- [x] CHK022 - Is determinism of the census and the generated files required? [Constraints, Spec §FR-008]
