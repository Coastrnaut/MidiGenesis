# Policy Control Requirements Checklist: MG-458 Milestone settings

**Purpose**: Reviewer audit of requirement quality for explicit permission boundaries, milestones before the run and
future-only policy changes (standard depth, lead review before gating).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; generated unchecked.

## Requirement Completeness

- [x] CHK001 - Are the permission statements required for every mode enumerated (approval, write location, limits, locks, main protection, consent, no silent fallback)? [Completeness, Spec §FR-002]
- [x] CHK002 - Are all fields of a policy version (mode, milestones, limits, acceptance, statements, kept tasks, actor, time) specified? [Completeness, Spec §FR-005, Data model]
- [x] CHK003 - Is the implicit policy of a session without any applied version defined? [Completeness, Spec §Clarifications]
- [x] CHK004 - Is the suggested stage split defined precisely enough to be reproducible? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK005 - Is "future tasks only" defined by task states at the change, not by wall-clock time? [Clarity, Spec §FR-006]
- [x] CHK006 - Is "starts again" (new start of a kept task) defined unambiguously? [Clarity, Spec §US3, Data model]
- [x] CHK007 - Is it clear which decisions follow the task's effective policy (staging) and which do not (approval, promotion)? [Clarity, Spec §FR-007, Clarifications]

## Requirement Consistency

- [x] CHK008 - Are the main-branch rule (guided only) and the autonomous/collaborative draft requirement consistent with MG-359 behavior? [Consistency, Spec §FR-003]
- [x] CHK009 - Is "milestones before the run" consistent with MG-368's rule that milestones change only before any task moved? [Consistency, Spec §FR-004]
- [x] CHK010 - Do autonomy limit ranges in the edge cases match the MG-369 limits? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK011 - Can SC-002 (1 kept task held, 1 later task staged) be measured from stored records alone? [Measurability, Spec §SC-002]
- [x] CHK012 - Is SC-003 (no requests, moves or versions) verifiable by counting records before and after? [Measurability, Spec §SC-003]

## Scenario Coverage

- [x] CHK013 - Is the partial-failure path (milestones refused after a mode change) specified, including what history remains? [Coverage, Exception Flow, Spec §Edge Cases]
- [x] CHK014 - Are identical re-applications addressed (nothing new stored, stated to the person)? [Coverage, Spec §Edge Cases]
- [x] CHK015 - Are read-only and closed-session behaviors specified for both viewing and changing? [Coverage, Spec §FR-008]

## Non-Functional Requirements

- [x] CHK016 - Are keyboard and screen-reader requirements given for every control, with text (not color) for statements? [Accessibility, Spec §FR-010]
- [x] CHK017 - Is "no provider request, task move or song version from applying a policy" stated as a requirement? [Coverage, Spec §FR-009]
- [x] CHK018 - Is the person-only rule stated for every change path (apply, milestones)? [Security, Spec §FR-008]

## Dependencies & Assumptions

- [x] CHK019 - Is the dependency on MG-459 for the autonomous start documented, so limits stored here are clearly not yet a start? [Assumption, Spec §Assumptions]
- [x] CHK020 - Is the reuse of MG-367..369 rules (not reimplementation) stated? [Dependency, Spec §Design basis]

## Notes

- Items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted mocks and offline engine only; widgets undocked pending MG-466 placement
