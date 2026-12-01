# Requirements Quality Checklist: MG-471 Provenance badges

**Purpose**: Reviewer-owned unit tests for the MG-471 requirements (honest authorship, mock/replay never a model)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the code is
done. Generated unchecked; left for the lead. Defaults (autonomous run): depth standard, audience reviewer.

## Requirement Completeness

- [x] CHK001 - Are all badge kinds enumerated, including mock, replay, unknown provider and system? [Completeness, Spec §FR-002]
- [x] CHK002 - Is each kind tied to a rule over named stored records (detail, audit rows, version author)? [Completeness, Spec §FR-001, §FR-003]
- [x] CHK003 - Is the source of model name and version defined, with the "not recorded" case? [Completeness, Spec §FR-005, Clarifications]
- [x] CHK004 - Are the places where badges appear (task cards, marker details, badge widget) listed? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "Qwen" defined without guessing from endpoints or profiles? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK006 - Is replay recognition defined by a recorded property? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the version-splitting rule specified for dated and suffixed labels? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the badge's mock wording consistent with the MG-468 card and MG-455 detail wording? [Consistency]
- [x] CHK009 - Does reusing the MG-455 provenance model avoid a second, divergent lookup? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK010 - Is "never labelled as an actual model" measurable over badge kind and text? [Measurability, Spec §SC-002]
- [x] CHK011 - Does SC-001 require comparison against stored records rather than expected strings only? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are conflicting audit rows (mock plus real, two kinds) addressed with a no-upgrade rule? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Are provider candidates without audit rows addressed? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Are agent-authored song versions addressed? [Coverage, Spec §Clarifications]
- [x] CHK015 - Is an unreadable candidate's outcome specified? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK016 - Are word + symbol + token colour and accessible text required for badges? [Accessibility, Spec §FR-006]
- [x] CHK017 - Is the absence of writes and network access stated? [Security, Spec §FR-008]
- [x] CHK018 - Is privacy addressed (no prompts, credentials, account names in badges)? [Privacy, Gap]

## Dependencies and Assumptions

- [x] CHK019 - Are dependencies on MG-455, MG-490, MG-180, MG-363, MG-468 and MG-470 documented? [Dependency, Spec §Dependency]
- [x] CHK020 - Is the additive change to the MG-455 detail recorded as a seam with its owner? [Assumption, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; reads stored records only; panels undocked pending MG-481 integration
