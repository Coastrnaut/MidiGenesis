# Human Control and Durability Checklist: MG-367 Guided mode

**Purpose**: Unit tests for the requirements of guided mode: approval gate, actor permissions, atomic decisions, no network, regressions of MG-357/MG-359/MG-363.
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is complete. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all task moves that count as "starting work" enumerated for the plan gate? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is the identity of "the plan" an approval refers to (digest of the canonical task graph) specified? [Completeness, Spec §FR-001]
- [x] CHK003 - Are the outcomes of all three patch choices (version written or not, task state after) specified? [Completeness, Spec §FR-004]
- [x] CHK004 - Are all fields of a stored decision listed, including the result version for approvals? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "canonical change" defined as a new version of the session's target branch? [Clarity, Spec §FR-007]
- [x] CHK006 - Is it unambiguous which plan decision counts when several exist (newest for the current digest)? [Clarity, Spec §FR-002]
- [x] CHK007 - Is "the person" distinguished from agent and system actors with the same labels as MG-357? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK008 - Are the patch choices consistent with the MG-357 approve, reject and revise moves and their actors? [Consistency, Spec §FR-004]
- [x] CHK009 - Is the closed-session refusal consistent with MG-359 (`orch.session.closed`) while allowing decisions on paused or interrupted sessions? [Consistency, Spec Edge Cases]
- [x] CHK010 - Is the approval path consistent with MG-363 (compare-and-commit against the record's base token; candidates never on main)? [Consistency, Spec Assumptions]

## Acceptance Criteria Quality

- [x] CHK011 - Is "no canonical change without approval" stated as a countable outcome (exactly one version for one approval)? [Measurability, Spec §SC-001]
- [x] CHK012 - Is "save decisions" measurable as identical listing after reopen? [Measurability, Spec §SC-003]

## Scenario Coverage

- [x] CHK013 - Are stale-base approvals (person edited the target after the candidate was made) covered? [Coverage, Spec US2 scenario 3]
- [x] CHK014 - Is the crash between the person's commit and the decision record addressed with an idempotent repeat? [Recovery, Spec Edge Cases]
- [x] CHK015 - Is a failed store write during a decision covered (nothing visible)? [Exception Flow, Spec US3 scenario 2]
- [x] CHK016 - Are summarized results (no musical change) explicitly exempt from patch decisions? [Coverage, Spec Edge Cases]

## Edge Case Coverage

- [x] CHK017 - Are candidates of other sessions, tasks in the wrong state and corrupted candidates covered? [Edge Case, Spec Edge Cases]
- [x] CHK018 - Is a plan changed after approval covered? [Edge Case, Spec Edge Cases]
- [x] CHK019 - Are read-only workspaces covered? [Edge Case, Spec Edge Cases]

## Non-Functional Requirements

- [x] CHK020 - Is it required that the guided controls never send, queue or retry provider work? [Security, Spec §FR-009]
- [x] CHK021 - Is the privacy content of decisions bounded (ids, hashes, labels, the person's rationale only)? [Privacy, Gap]
- [x] CHK022 - Is behavior parity between the in-memory and SQLite stores required? [Durability, Spec §FR-008]

## Dependencies & Assumptions

- [x] CHK023 - Is the dependency on MG-362..MG-366 being on main documented? [Dependency, Spec header]
- [x] CHK024 - Is the absence of a GUI in this feature stated as an assumption with its follow-up phase? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; person-only approvals bound to plan digests, protected main, bounded autonomous runs, safe pause and stop_token cancellation cross-checked against tests.
