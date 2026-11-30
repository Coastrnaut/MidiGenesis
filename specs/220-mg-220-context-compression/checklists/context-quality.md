# Context Compression Requirements Quality Checklist: MG-220

**Purpose**: Reviewer-owned unit tests for the MG-220 requirements (bounded size, lock/reference id preservation, role needs, exact retrieval, minimisation)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [x] CHK001 - Are all lock and reference identifiers that must survive enumerated? [Completeness, Spec §US2, §FR-003]
- [x] CHK002 - Are the summary parts (anchors, tracks, motifs, features, locks, constraints, retrieval hint) listed? [Completeness, Spec §FR-002]
- [x] CHK003 - Are all error codes (bad options, budget too small, bad query) specified with their triggers? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK004 - Is the order of detail levels and of dropped optional classes unambiguous? [Clarity, Clarifications]
- [x] CHK005 - Is "size" defined exactly (bytes of the canonical compact text) and the token estimate labelled? [Clarity, Clarifications]
- [x] CHK006 - Are the bar feature fields and the run-merging rule defined? [Clarity, Clarifications]
- [x] CHK007 - Is each role's needs list explicit? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 - Is "never truncate identifiers" consistent with the byte bound (refusal instead of truncation)? [Consistency, Spec §FR-001, §FR-003]
- [x] CHK009 - Are the always-kept classes consistent with what may be dropped? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK010 - Can SC-002 (all identifiers present) be verified by independent recount? [Measurability, Spec §SC-002]
- [x] CHK011 - Can SC-003 (role needs at the coarsest level) be checked against oracles from the score? [Measurability, Spec §SC-003]

## Scenario Coverage

- [x] CHK012 - Are empty scores, focus windows and very long compositions covered? [Coverage, Spec §Edge Cases, §US1]
- [x] CHK013 - Are missing ids and over-limit retrievals covered? [Coverage, Spec §US3]

## Non-Functional Requirements

- [x] CHK014 - Are minimisation rules (no title, no paths, no secrets, cut and redacted values) specified? [Security, Spec §FR-006, §Edge Cases]
- [x] CHK015 - Is determinism required for the summary text? [Non-functional, Spec §FR-001]

## Dependencies & Assumptions

- [x] CHK016 - Is the four-bytes-per-token estimate documented as an assumption with sources (S071, S074)? [Assumption, Research]
- [x] CHK017 - Is the non-goal (no automatic wiring into every role prompt) stated? [Scope, Assumptions]

## Notes

- `/speckit-implement` reads this checklist but never toggles its markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; byte budgets, lock-id retention and refusal rule cross-checked.
