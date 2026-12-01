# Guide Accuracy Checklist: MG-575 AI composer guide

**Purpose**: Unit tests for the requirements of the AI composer guide (completeness, clarity, consistency, coverage)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads this state but never changes the markers.

## Requirement Completeness

- [x] CHK001 - Are all four provider kinds (offline, local server, Claude, approved server on another computer) required in the local-versus-cloud comparison? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the comparison aspects (destination, consent, money, receiver retention, failure, saved data) each named as required columns? [Completeness, Spec §FR-001, SC-002]
- [x] CHK003 - Does the spec require every moment from assignment through reopen in the saved-semantics table, with a minimum count? [Completeness, Spec §FR-007, SC-003]
- [x] CHK004 - Are the error states the guide must explain enumerated by exact code? [Completeness, Spec §Error states]
- [x] CHK005 - Are offline-only roles (revision, reviewer, coordinator) required to be stated? [Completeness, Spec §Edge Cases]
- [x] CHK006 - Is the requirement to describe curated per-role tools (limit, classes, propose-only effect) explicit? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK007 - Is "clear difference between local and cloud" made objective through the table structure rather than prose? [Clarity, Spec §FR-001]
- [x] CHK008 - Is "actual saved semantics" defined as the durable records written, not intended behaviour? [Clarity, Spec §FR-007]
- [x] CHK009 - Are the accepted forms of a test reference unambiguous? [Clarity, Spec §FR-014]
- [x] CHK010 - Is the distinction between the legacy composer panel and the durable song session defined? [Clarity, Spec §FR-013]

## Requirement Consistency

- [x] CHK011 - Are consent statements consistent with the existing provider operations guide (loopback exemption default, opt-in requirement for local)? [Consistency, Spec §FR-005, FR-012]
- [x] CHK012 - Do the cost requirements agree that unknown prices are never zero across FR-006 and User Story 1? [Consistency, Spec §FR-006]
- [x] CHK013 - Are the mode descriptions consistent with the Round 3 rule that autonomous work stays on a draft until promotion? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [x] CHK014 - Are SC-001..SC-005 objectively measurable by the checker or by counting table rows? [Measurability, Spec §SC-001..SC-005]
- [x] CHK015 - Is the minimum number of seeded defect classes in the negative self-test specified? [Measurability, Spec §SC-004]

## Scenario Coverage

- [x] CHK016 - Are recovery scenarios (lost answer, pause, interrupted tool loop) all covered by requirements? [Coverage, Spec §FR-008]
- [x] CHK017 - Are human-control scenarios (only the person resolves pauses, unknown outcomes and promotions) covered? [Coverage, Spec §FR-002, FR-008]
- [x] CHK018 - Is the "no automatic network on reopen" scenario required to be stated? [Coverage, Spec §User Story 3]
- [x] CHK019 - Are lock and stale-revision invariants for agent output (candidate does not change the song until approved) required? [Coverage, Spec §User Story 3]

## Edge Case Coverage

- [x] CHK020 - Are the no-workspace-project, mock provider, consent revoked, budget exhausted and unknown-price cases addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK021 - Are privacy constraints on the guide text (no blanket promises, no e-mail, profile paths or keys) specified? [Non-Functional, Spec §FR-011]
- [x] CHK022 - Is keyboard access for the described controls addressed, or explicitly delegated to the controls' own features? [Gap, Accessibility]
- [x] CHK023 - Are checker runtime and offline constraints quantified? [Non-Functional, Spec §NFR-002]

## Dependencies & Assumptions

- [x] CHK024 - Is the divergence from the unrecorded predecessor chain (MG-571..MG-574) documented with its consequence? [Dependency, Spec §Divergence note]
- [x] CHK025 - Is the assumption that MG-572..MG-574 paths may not exist at merge time handled by a rule? [Assumption, Spec §FR-012]
- [x] CHK026 - Is the evidence basis for real-run statements limited to recorded evidence with limits? [Assumption, Spec §FR-009]

## Notes

- Generated 2026-12-01 at standard depth for reviewer use. All items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; owner-pending human checks labelled; divergences recorded in each feature's evidence
