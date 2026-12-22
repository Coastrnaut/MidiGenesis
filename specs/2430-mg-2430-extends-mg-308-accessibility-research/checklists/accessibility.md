# Accessibility Requirements Checklist: MG-2430 AI changes announced on the accessibility tree

**Purpose**: Review the quality of the MG-2430 requirements (announcement wording, scope of AI changes, refusals and
manual edits, focus and window rules, privacy, planted variant, honesty of the evidence) before implementation.
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Are all five parts of the applied message (role, what changed, author, version, "Undo reverts it") listed as required? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the content of the "not applied" message (reason code and short reason) specified? [Completeness, Spec §FR-004]
- [x] CHK003 - Is the wording for a version that is not known defined? [Gap, Spec §FR-002]
- [x] CHK004 - Is the author label for a scripted mock provider defined, so a mock is never presented as a real model? [Gap, Spec §FR-002]

## Requirement Clarity

- [x] CHK005 - Is "AI change" defined by the recorded author of the proposal (provider model or offline engines) rather than by the route? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "what it changed" defined precisely (track names, three-name limit, bar range counted from 1, "song settings")? [Clarity, Spec §FR-007]
- [x] CHK007 - Is "polite" tied to the existing alert levels of the alert centre? [Clarity, Spec §FR-001, §Clarifications]

## Requirement Consistency

- [x] CHK008 - Is keeping the "changes wait for your approval" message (FR-010) consistent with "exactly one" announcement in SC-001 (counts of AI-change announcements only)? [Consistency, Spec §SC-001, §FR-010]
- [x] CHK009 - Do the repeat rules in Edge Cases agree with the Clarifications answer on repeated texts? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001..SC-005 stated as counts that a test can read from recorded events? [Measurability, Spec §SC-001..005]
- [x] CHK011 - Is the planted variant defined as the MG-308 passed wiring, and is catching it a counted outcome? [Measurability, Spec §FR-008, §SC-005]

## Scenario Coverage

- [x] CHK012 - Are the applied, refused and manual-edit scenarios each given acceptance scenarios? [Coverage, Spec §US1]
- [x] CHK013 - Is the case with no accessibility client active covered? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Are person-authored proposals (approved through the composer) excluded explicitly? [Coverage, Spec §FR-005]

## Non-Functional Requirements

- [x] CHK015 - Are focus and window rules (no focus move, no window) stated as requirements with a measurable outcome? [Non-Functional, Spec §FR-003, §SC-002]
- [x] CHK016 - Does the spec forbid prompt text, responses, keys, tokens and paths in the message? [Privacy, Spec §FR-006]
- [x] CHK017 - Is it stated that the evidence is automated offscreen evidence and that screen reader walkthroughs stay with the owner? [Honesty, Spec §Assumptions]
- [x] CHK018 - Is "no provider call" stated, with the offline engines as the only source in the tests? [Constraint, Spec §FR-009]

## Notes

- `/speckit-implement` reads this file and never changes its markers.
