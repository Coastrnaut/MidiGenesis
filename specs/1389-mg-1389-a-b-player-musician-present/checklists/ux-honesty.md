# UX and Honesty Requirements Checklist: MG-1389 A/B player, musician: present

**Purpose**: Unit tests for the requirements of the A/B player wording (judge disagreement tie, raw/aligned labels)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality item met, not that code is done.

## Requirement Completeness

- [ ] CHK001 - Are the judge-line wordings defined for every decision outcome (winner A, winner B, tie, escalate, invalid, provider failed, uncertain, abandoned, none)? [Completeness, Spec §FR-001, data-model.md]
- [ ] CHK002 - Is the content of a disagreement line specified (each order named with its pick, and the words "disagree")? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are the raw and aligned label texts and the changed-setting count specified for zero and non-zero counts? [Completeness, Spec §FR-005]
- [ ] CHK004 - Are the tracks only in B covered by the listing requirement? [Completeness, Spec §FR-005, US2 scenario 3]

## Requirement Clarity

- [ ] CHK005 - Is it unambiguous whether a pick names the true side or the anonymous shown label? [Clarity, Clarifications Q1]
- [ ] CHK006 - Is "another pair" defined by a comparable identifier the host supplies? [Clarity, Spec §FR-004, contract]

## Requirement Consistency

- [ ] CHK007 - Do the escalate-policy edge case and FR-002 agree that a disagreement never reads as a winner? [Consistency, Spec §Edge Cases, §FR-002]
- [ ] CHK008 - Is the placement of the labels (first lines of the existing settings text) consistent between Clarifications and the plan? [Consistency, Clarifications Q3, plan.md]

## Acceptance Criteria Quality

- [ ] CHK009 - Are the planted-fault tests named with the exact ledger test names and does each say what is skipped? [Measurability, Spec §SC-002, §SC-004, contract]
- [ ] CHK010 - Are the success criteria countable (4 of 4 decision kinds, 3 of 3 pair kinds)? [Measurability, Spec §SC-001, §SC-003]

## Non-Functional Requirements

- [ ] CHK011 - Are accessibility needs (accessible name, read-only, Tab reach, no colour-only cue) stated for the new label? [Accessibility, Spec §FR-006]
- [ ] CHK012 - Is it stated that no new control, menu item or shortcut is added, so no new Alt letter or keyboard.md row is needed? [Coverage, Spec §FR-006]
- [ ] CHK013 - Is the offline rule explicit (no provider call; decision only from the host)? [Security/Privacy, Spec §FR-008]
- [ ] CHK014 - Is the screen test required to avoid font-width dependence? [Non-Functional, research.md R4]

## Dependencies & Assumptions

- [ ] CHK015 - Are the predecessor features (MG-500, MG-631) and the "already on main" residual framing documented? [Dependency, Spec header]
- [ ] CHK016 - Is it stated that goldens and stored defaults are unchanged? [Assumption, Spec §Assumptions]

## Notes

- Reviewed by the feature agent right after generation (group rules); `/speckit-implement` reads but does not change markers.
