# Requirements Quality Checklist: MG-467 Role catalog view

**Purpose**: Reviewer-owned unit tests for the MG-467 requirements (status distinction, honesty, read-only, access)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the code is
done. Generated unchecked; left for the lead. Defaults (autonomous run): depth standard, audience reviewer.

## Requirement Completeness

- [x] CHK001 - Are all four acceptance statuses (available, assigned, skipped, completed) defined with exact derivation rules from stored task states? [Completeness, Spec §FR-004, User Story 2]
- [x] CHK002 - Is the meaning of "runnable" defined by reference to existing dispatch tables rather than provider configuration? [Completeness, Spec §Clarifications, §FR-002]
- [x] CHK003 - Are the contract fields to show (title, stage, responsibilities, outputs, inputs, limits) enumerated? [Completeness, Spec §FR-001]
- [x] CHK004 - Are both durable sources (orchestration sessions and the composer session record) and the "no session" source specified? [Completeness, Spec §FR-007]
- [x] CHK005 - Is the mapping of composer-session status words onto the statuses fully listed, including unknown words? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK006 - Is "contract only" distinguished from "available" with an unambiguous condition? [Clarity, Spec §FR-003]
- [x] CHK007 - Is the precedence between completed and skipped defined when a role has succeeded and cancelled tasks? [Clarity, Spec §Clarifications, Edge Cases]
- [x] CHK008 - Is the treatment of failed, interrupted and uncertain tasks stated explicitly? [Clarity, Spec §Edge Cases]
- [x] CHK009 - Is the default source (newest durable session) defined precisely? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK010 - Are status names used identically in user stories, requirements and success criteria? [Consistency]
- [x] CHK011 - Is the read-only statement consistent with the refresh triggers (no write on refresh)? [Consistency, Spec §FR-008, §FR-011]

## Acceptance Criteria Quality

- [x] CHK012 - Can SC-002 ("symbol unique to that status") be measured objectively? [Measurability, Spec §SC-002]
- [x] CHK013 - Does SC-003 name every record family whose unchanged state proves zero writes? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are failure scenarios (unreadable session, legacy song without workspace) specified with visible outcomes? [Coverage, Spec §FR-012, Edge Cases]
- [x] CHK015 - Are tasks with roles outside the 20 built-in roles addressed? [Coverage, Spec §FR-006]
- [x] CHK016 - Is the read-only second-instance case addressed? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK017 - Are keyboard access and accessible names required for every control and status? [Accessibility, Spec §FR-009, §SC-004]
- [x] CHK018 - Is "never colour alone" required, with theme token colours for light, dark and high contrast? [Accessibility, Spec §FR-005, §FR-010]
- [x] CHK019 - Is the absence of network, provider contact and work start stated as a requirement? [Security, Spec §FR-008]
- [x] CHK020 - Is privacy addressed (no prompt text, credentials or paths shown)? [Privacy, Gap]
- [x] CHK021 - Is prohibition of percentages and estimates stated? [Honesty, Spec §FR-005]

## Dependencies and Assumptions

- [x] CHK022 - Are dependencies on MG-218, MG-358, MG-212, MG-361, MG-359/360 and MG-330 documented? [Dependency, Spec §Dependency]
- [x] CHK023 - Is the decision not to dock the panel into the shell recorded as an assumption with an owner? [Assumption, Spec §Assumptions]
- [x] CHK024 - Is regression preservation of the existing 20 role contracts and the MG-444 overlay stated? [Regression, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; reads stored records only; panels undocked pending MG-481 integration
