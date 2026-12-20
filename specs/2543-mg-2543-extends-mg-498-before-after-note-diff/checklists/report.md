# Report Contract Requirements Quality Checklist: MG-2543

**Purpose**: Unit tests for the requirements of the pipeline apply report (completeness, clarity, consistency, unchanged behaviour, edge cases)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md), [contract](../contracts/pipeline-apply-report.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all fields of a dropped addition (layer, position, pitch, side) named in the requirements? [Completeness, Spec §FR-001, §FR-003]
- [ ] CHK002 - Are all four lengths (layer end, written end, region start, region end) specified with their units/form? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the surface where the report appears (which command, which position among existing lines) specified? [Completeness, Spec §FR-004]
- [ ] CHK004 - Is the warning condition defined precisely (which counts, which values)? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK005 - Is the position form (bar.beat.tick, 1-based bar and beat) stated consistently between FR-002, FR-003 and the Clarifications? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is the pitch form (name, octave convention, MIDI number) unambiguous? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "before/after the region" defined against the same region rule the apply step uses (onset in [start, end))? [Clarity, Spec §FR-001]

## Requirement Consistency

- [ ] CHK008 - Do the contract's line formats match the FR and acceptance scenarios (counts, order, cap, warning)? [Consistency, Contract]
- [ ] CHK009 - Is the invariant added + dropped = layer notes consistent with the existing count meanings in FR-005? [Consistency, Data model]

## Acceptance Criteria Quality

- [ ] CHK010 - Can SC-001 (8 of 8 named) be measured from the report alone? [Measurability, Spec §SC-001]
- [ ] CHK011 - Is the planted revert of SC-003 concrete enough to tell a pass from a fail? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are empty layer, nothing written, notes before the region, clipping and the 32-line cap all covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is a meter change inside the region addressed for positions? [Edge Case, Spec §Edge Cases]

## Non-Functional and Unchanged Behaviour

- [ ] CHK014 - Is "byte-identical" stated for both the written song and every pre-existing line? [Completeness, Spec §FR-004, §FR-005, §SC-002]
- [ ] CHK015 - Are offline and Qt-free constraints stated? [Coverage, Spec §FR-006]
- [ ] CHK016 - Is the JSON result's status (unchanged) stated so scripts know where the new data is? [Assumption, Spec §Assumptions]

## Notes

- Reviewed by the feature agent before /speckit-analyze; fixes go to spec/plan, not to this file's wording.
