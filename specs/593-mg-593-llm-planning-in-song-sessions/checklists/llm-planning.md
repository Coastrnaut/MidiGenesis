# LLM Planning Requirements Checklist: MG-593

**Purpose**: Reviewer-owned unit tests for the requirements of LLM planning in song sessions (provenance, refusal reasons, visible fallback, durability, human control, privacy, network, regression).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion satisfied; it does not mean the implementation is done. Generated unchecked (Depth: standard; audience: lead reviewer).

## Requirement Completeness

- [x] CHK001 - Are all provenance fields that must be recorded enumerated, including the unknown-usage case? [Completeness, Spec §FR-008]
- [x] CHK002 - Are the outcome states of a plan attempt (proposed, refused, provider failed, offline fallback, uncertain, adopted) all defined? [Completeness, Spec §Key Entities]
- [x] CHK003 - Is the write-ahead rule (record before send; nothing sent when recording fails) stated for both the first and the repair request? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the effects of approval (plan saved, adoption, session, plan approval, ready tasks) listed exhaustively? [Completeness, Spec §FR-009]
- [x] CHK005 - Is the list of reason codes for refusals specified or referenced? [Gap, Spec §FR-006]

## Requirement Clarity

- [x] CHK006 - Is "at most one repair turn" unambiguous about counting (two sends per attempt maximum)? [Clarity, Spec §FR-005]
- [x] CHK007 - Is "shown" in the fallback announcement defined as observable by the presentation layer? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the split between model-decided and person-owned plan fields explicit? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is "minimized" request content bounded to the brief and the MGL reference? [Clarity, Spec §FR-001]

## Requirement Consistency

- [x] CHK010 - Are the repair rules consistent with the MG-173 rule that failures are never repaired? [Consistency, Spec §FR-005]
- [x] CHK011 - Is person-only approval consistent with MG-452 (only the person saves or starts a plan) and MG-367 (agents never decide)? [Consistency, Spec §FR-009]
- [x] CHK012 - Is the no-automatic-resend rule consistent with the MG-341 uncertain-request handling? [Consistency, Spec §User Story 5]

## Acceptance Criteria Quality

- [x] CHK013 - Can SC-002 (0 invalid plans become proposals) be measured over a defined matrix of invalid replies? [Measurability, Spec §SC-002]
- [x] CHK014 - Is SC-005's "tasks equal the plan preview" defined against a concrete oracle? [Measurability, Spec §SC-005]

## Scenario Coverage

- [x] CHK015 - Are recovery requirements defined for a crash between a request and its result? [Coverage, Recovery, Spec §User Story 5]
- [x] CHK016 - Are requirements defined for an edited plan approval versus an unchanged approval? [Coverage, Spec §User Story 3]
- [x] CHK017 - Are read-only workspace requirements stated for asking, offline planning and approving? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Is a second adoption attempt addressed? [Coverage, Spec §FR-010]

## Edge Case Coverage

- [x] CHK019 - Are oversize, fenced, prose-wrapped and empty replies addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK020 - Are section count and bar limits referenced to the plan editor's bounds? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK021 - Is zero network in automated tests and the mock labelling requirement stated? [Non-functional, Spec §NFR-002]
- [x] CHK022 - Are storage bounds (payload size, reason count and length) quantified? [Non-functional, Spec §FR-014]
- [x] CHK023 - Is the privacy rule (no raw replies, no credentials) stated? [Privacy, Spec §NFR-004]
- [x] CHK024 - Are keyboard and screen-reader requirements explicitly delegated to the presenting feature (MG-592/MG-590), since this feature has no UI? [Accessibility, Gap]
- [x] CHK025 - Are lock and revision invariants addressed (the plan start uses the branch head; no score change before approval)? [Consistency, Gap]

## Dependencies & Assumptions

- [x] CHK026 - Is the dependency on the studio's provider supplier and the MG-590 seam documented with what happens before they land? [Dependency, Spec §Assumptions]
- [x] CHK027 - Is the sequencing divergence (built before MG-592) recorded? [Traceability, Spec §Sequencing note]
- [x] CHK028 - Are regression expectations for MG-452, MG-359, MG-367 and the composer session stated? [Regression, Spec §FR-013]

## Notes

- `/speckit-implement` reads checklist state but does not change markers. Gaps CHK024/CHK025 are addressed in the spec edge cases and plan (no UI in this feature; the session takes the branch head as base, MG-359).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted mocks only; real provider checks in MG-607; owner-pending human checks labelled
