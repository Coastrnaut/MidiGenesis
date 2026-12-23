# Form Extensions Requirements Checklist: MG-2376

**Purpose**: Unit tests for the requirements of the cross-instrument theme return, the open device and the estimate label
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is the similarity rule of the theme-return item defined by reference to a single existing rule, including the shared-bar rule? [Completeness, Spec §FR-002]
- [x] CHK002 - Are all refusal cases of `theme_return` (unknown, same, later section) and their exit code stated? [Completeness, Spec §FR-004]
- [x] CHK003 - Are all refusal cases of the open device and their codes listed? [Completeness, Spec §FR-008]
- [x] CHK004 - Is what the open device writes into the plan (chord, cadence goal, harmony copy) fully specified? [Completeness, Spec §FR-006]
- [x] CHK005 - Is the exact text of the estimate label specified? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK006 - Is "rooted on the key's tonic" defined for both roman and absolute chord symbols? [Clarity, Spec §FR-005]
- [x] CHK007 - Is the tie rule for the "best pair" of tracks defined? [Clarity, Spec §Edge Cases]
- [x] CHK008 - Is "the last chord of the target section in the realised score" defined unambiguously? [Clarity, Spec §FR-007]
- [x] CHK009 - Is the key that decides "tonic" stated for a section after a modulation? [Clarity, Gap]

## Requirement Consistency

- [x] CHK010 - Do the brief routes in the user stories match the clarified JSON-only route? [Consistency, Spec §FR-001]
- [x] CHK011 - Are the device names in the unknown-device message consistent with the five devices? [Consistency, Contract]
- [x] CHK012 - Is the open device's "already open" refusal consistent with the acceptance scenario wording? [Consistency, Spec §US2]

## Acceptance Criteria Quality

- [x] CHK013 - Does every AC name a planted fault that makes its test fail? [Measurability, Spec §SC-001..003]
- [x] CHK014 - Is the song.mid assertion of AC-2 stated in terms observable in the exported file? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK015 - Is the old route (brief without `theme_return`, plan without the open device, stored projects) required to be byte-identical? [Coverage, Spec §FR-010, Edge Cases]
- [x] CHK016 - Are a section with no pitched notes, drum tracks and a shorter coda covered? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is the case of a harmony shared by several sections covered? [Edge Case, Spec §US2]

## Non-Functional, Dependencies and Rules

- [x] CHK018 - Is a performance bound stated for the pairwise comparison? [Non-Functional, Gap]
- [x] CHK019 - Are offline/no-provider/no-spend rules for tests stated? [Non-Functional, Spec §FR-012]
- [x] CHK020 - Are the registry/CHART rules (no new rows, no value change, CHART untouched) stated with the evidence that the CHART does not read these outputs? [Dependency, Spec §FR-011, Assumptions]
- [x] CHK021 - Is the predecessor (MG-214 passed) and the no-change rule for its outputs documented? [Dependency, Spec §FR-010]
