# Stage History Requirements Quality Checklist: MG-476

**Purpose**: Reviewer audit of the MG-476 requirements (completed stages, checkpoint and decision times, reopen identity, no recomputed history, regression, network, privacy, keyboard access, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked; `/speckit-implement` reads them but never changes the markers.

## Requirement Completeness

- [x] CHK001 - Are all stage statuses (completed, current, skipped, not reached) and their sources defined? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK002 - Are all timeline entry kinds enumerated, including unknown session record kinds? [Completeness, Spec §FR-002, §Clarifications]
- [x] CHK003 - Is the scope of checkpoints (branch and creation time) defined? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK004 - Is "completed" defined only by a recorded stage change (never task states)? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is ordering of equal times specified? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the time format fixed (UTC, recorded values only)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 - Are stage names and order consistent with MG-359 durable stages? [Consistency, Spec §FR-001]
- [x] CHK008 - Are decision entries consistent with MG-367..369 decision records? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [x] CHK009 - Can "reopen shows same records" be verified byte for byte? [Measurability, Spec §SC-002]
- [x] CHK010 - Can "no recomputed imaginary history" be verified (no entry without a record, no completion from task states)? [Measurability, Spec §SC-003, §US3]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are jumps (skipped stages) and moving back covered? [Coverage, Spec §Edge Cases, §Clarifications]
- [x] CHK012 - Are malformed events, read-only workspaces and unknown sessions covered? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Is a session without any stage change covered? [Coverage, Spec §US3]

## Non-Functional Requirements

- [x] CHK014 - Are "stores nothing", "no network" and "no Qt in core" stated? [Spec §NFR-001]
- [x] CHK015 - Is the performance target quantified? [Clarity, Spec §NFR-002]
- [x] CHK016 - Are keyboard access, spoken names and status words required? [Coverage, Spec §FR-006]
- [x] CHK017 - Is it stated that no transcript or brief text is shown (only stored event fields)? [Privacy, Gap]

## Dependencies, Invariants and Evidence

- [x] CHK018 - Is it stated that the history never changes stages, decisions or checkpoints? [Spec §NFR-001]
- [x] CHK019 - Are prior regressions identified (sessions, guided decisions, checkpoints, pause/resume)? [Dependency, Plan §Testing]
- [x] CHK020 - Is the MG-470 seam documented? [Dependency, Plan §Divergence note]
- [x] CHK021 - Is the expected evidence identified (red phase, targeted runs)? [Traceability, Plan §Testing]

## Notes

- 21 items, all unchecked for the lead's review. CHK017 is an open gap for the reviewer: the spec states records only, without an explicit "no brief text" sentence.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; in-memory reopen only (SQLite reopen not exercised); session runner does not yet record critic reports automatically; MG-476 CHK017 closed by FR-007
