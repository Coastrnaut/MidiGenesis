# Candidate Browser Requirements Quality Checklist: MG-497

**Purpose**: Reviewer-owned unit tests for the requirements of MG-497 (reopen exactness, filter accuracy, invariants,
privacy, keyboard access, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked.

## Requirement Completeness

- [x] CHK001 - Are all row fields required for display enumerated, including mock flag and change counts? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the set of candidates in scope (all sessions, any status, free-standing) stated unambiguously? [Completeness, Spec §FR-001]
- [x] CHK003 - Are all five filter dimensions defined with their value sources? [Completeness, Spec §FR-004, §FR-005]
- [x] CHK004 - Is the empty-song state specified with its exact message? [Completeness, Spec Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is the status derivation rule (decision precedence over stale) unambiguous? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK006 - Is the section labelling rule (exact bar match, whole song, bars a-b, unknown section) defined precisely? [Clarity, Clarifications]
- [x] CHK007 - Is "provider" defined as the recorded provider profile, distinct from the mock flag? [Clarity, Spec Assumptions]
- [x] CHK008 - Is the deterministic row order specified with every tie-breaker? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK009 - Is the status vocabulary consistent with the approval inbox (MG-454) and mode decisions? [Consistency, Spec §FR-003]
- [x] CHK010 - Are the filter values offered consistent with the row values they match (same strings)? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK011 - Is "reopen returns exact candidates" measurable as field-by-field equality including order? [Measurability, Spec §SC-003, §FR-008]
- [x] CHK012 - Is "filters accurate" measurable against an independent oracle for every offered value and combinations? [Measurability, Spec §SC-002]
- [x] CHK013 - Is the zero-writes guarantee measurable (events, blobs, revisions, attempts)? [Measurability, Spec §SC-004, §FR-007]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are failure requirements defined for damaged records versus unreadable sessions? [Coverage, Spec Edge Cases]
- [x] CHK015 - Are lineage children and variant candidates addressed? [Coverage, Spec Edge Cases]
- [x] CHK016 - Is the no-match filter outcome specified? [Coverage, Spec US2 scenario 3]

## Non-Functional Requirements

- [x] CHK017 - Is the listing performance target quantified with a size and a time bound? [Clarity, Spec §NFR-002]
- [x] CHK018 - Are keyboard and accessible-name requirements specified for every control, with status readable without colour? [Coverage, Spec §FR-009, §FR-010]
- [x] CHK019 - Is it stated that no provider is contacted and no transcript or prompt text is read? [Coverage, Spec §FR-007]
- [x] CHK020 - Is the Qt-free core constraint stated? [Completeness, Spec §NFR-001]

## Dependencies and Assumptions

- [x] CHK021 - Are dependencies on MG-359, MG-363, MG-367..369 and MG-454 named, with data ownership kept in those stores? [Dependency, Spec header]
- [x] CHK022 - Is the assumption that candidates are enumerable from append-only events documented? [Assumption]
- [x] CHK023 - Are the evidence expectations (red log, targeted tests, core-only build) traceable from plan to spec? [Traceability, Plan]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead (23 items).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; playback evidence labelled logical, actual render or mock; nothing listened to; panels undocked and A/B controller not yet wired to the main transport (MG-511 journey)
