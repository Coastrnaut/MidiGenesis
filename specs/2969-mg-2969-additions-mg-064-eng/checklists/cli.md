# CLI Output and Project Storage Checklist: MG-2969

**Purpose**: Requirements-quality review of the generate conflict lines and project prompt metadata
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement text satisfies the item, not that code is done.

## Requirement Completeness

- [x] CHK001 - Is every conflict kind that can produce a line listed with its exact text? [Completeness, Contract generate-conflict-lines.md]
- [x] CHK002 - Is the storage of each metadata entry (promptKey, promptTempo, promptConflicts) specified with when it is written and its exact value? [Completeness, Spec §FR-003, data-model.md]
- [x] CHK003 - Is the position of the conflict lines in the output defined relative to existing announcement lines? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 - Is the join rule for several conflicts in promptConflicts unambiguous (separator, trailing line feed)? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "byte-identical" scoped to named artefacts (MIDI file, announcement lines) and run conditions (repeat, with and without --project)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK006 - Are the override cases (--key, --tempo) consistent between Edge Cases, FR-002 and the contract? [Consistency]
- [x] CHK007 - Do the user-story acceptance scenarios use the same line formats as the contract? [Consistency, Spec §US1]

## Acceptance Criteria Quality

- [x] CHK008 - Are success criteria countable (scenarios passed, distinct hashes) and tied to named tests? [Measurability, Spec §SC-001..SC-004]
- [x] CHK009 - Is a planted fault defined that the new tests must catch? [Acceptance Criteria, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are the no-prompt, no-key and several-tempi cases covered by requirements? [Coverage, Spec §Edge Cases]
- [x] CHK011 - Is the no-regression rule for conflict-free prompts stated, including stored projects and goldens? [Coverage, Spec §FR-006]

## Non-Functional, Dependencies and Assumptions

- [x] CHK012 - Is the offline, no-provider constraint stated? [Non-Functional, Spec §FR-007]
- [x] CHK013 - Is the out-of-scope boundary with accompaniment key changes and other surfaces documented? [Assumption, Spec §Assumptions, §Clarifications]
- [x] CHK014 - Is the dependency on the unchanged MG-064 conflict texts recorded? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
