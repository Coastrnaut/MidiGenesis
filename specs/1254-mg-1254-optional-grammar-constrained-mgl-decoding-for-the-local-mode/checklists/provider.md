# Provider Request and No-Silent-Switch Checklist: Optional grammar-constrained MGL decoding

**Purpose**: Requirements-quality review of the request change, default-off and announcement rules (reviewer pass)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean code is done.
Reviewed autonomously by the group G-D agent (lead decision under the owner's standing rule).

## Requirement Completeness

- [x] CHK001 - Is the default state of the option stated? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all three record states defined with the fields each carries? [Completeness, Spec §FR-005]
- [x] CHK003 - Is the exact grammar sent (source, id, format, hash) specified? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK004 - Is behaviour for cloud and offline routes stated? [Coverage, Spec §Edge Cases]
- [x] CHK005 - Is the case of a request already carrying a grammar addressed? [Edge Case, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK006 - Is "request bytes equal current goldens" made measurable (digest and existing body goldens)? [Clarity, Spec §FR-003, §SC-002]
- [x] CHK007 - Is the announcement text given verbatim? [Clarity, Spec §User Story 3]
- [x] CHK008 - Is "backend supports it" defined as an advertised capability, not a guess? [Clarity, Spec §Key Entities]

## Requirement Consistency

- [x] CHK009 - Do FR-004 (no switch) and the Clarifications (continue unconstrained after announcing) agree? [Consistency]
- [x] CHK010 - Is FR-007 (support only when the person states it, local server only) consistent with the evidence being mock only? [Consistency, Spec §Clarifications]
- [x] CHK011 - Does the digest rule (FR-006) keep every historical digest unchanged when no grammar is attached? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK012 - Does each ledger acceptance (AC-1..AC-3) map to a success criterion with a count? [Measurability, Spec §SC-001..SC-003]
- [x] CHK013 - Is "0 provider switches" stated as a measurable outcome? [Measurability, Spec §SC-003]

## Non-Functional / Privacy

- [x] CHK014 - Is it stated that the record does not hold the grammar text? [Completeness, Spec §FR-005]
- [x] CHK015 - Is the Qt-free, network-free constraint and mock-only testing stated? [Constraint, Spec §FR-008]
- [x] CHK016 - Is the rule that a mock never counts as a real model reflected? [Assumption, Spec §Edge Cases]

## Dependencies & Assumptions

- [x] CHK017 - Is the dependency on the MG-724 grammar export named? [Dependency, Spec §Input]
- [x] CHK018 - Is the real-server grammar format (GBNF) defined, and is it stated that no real server was contacted? [Assumption, Spec §Assumptions]
- [x] CHK019 - Is the person-facing control defined, with its default and its refusal? [Scope, Spec §FR-009, §FR-010]

## Notes

- One fix applied during review: CHK004 (offline route) and CHK016 (mock never real) were added to Edge Cases.
