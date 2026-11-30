# Task Analysis Requirements Checklist: MG-303 Task analysis

**Purpose**: Reviewer-owned "unit tests for English" of the MG-303 requirements.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the lead reviewer judged the requirement-quality criterion satisfied, not that work is
done. Items are generated unchecked; `/speckit-implement` reads, never edits, markers.

## Requirement Completeness

- [x] CHK001 - Are all six journeys named with a goal and preconditions? [Completeness, Spec §FR-001]
- [x] CHK002 - Are both user levels (novice, experienced) defined with distinguishing assumptions? [Completeness, Spec §Assumptions]
- [x] CHK003 - Are the required fields of a step and a failure point fully enumerated? [Completeness, Spec §FR-002, §FR-004]
- [x] CHK004 - Is the treatment of journeys that cannot be completed today specified? [Edge Case, Spec §Edge Cases]
- [x] CHK005 - Are out-of-studio events (crash, restart) excluded from step counts explicitly? [Clarity, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK006 - Is "primary action" defined precisely enough to count consistently? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the diagram-to-table correspondence rule unambiguous (node ids, context nodes)? [Clarity, Spec §FR-003]
- [x] CHK008 - Is the source of truth for references (committed vs live inventory) stated? [Clarity, Spec §Clarifications]

## Consistency and traceability

- [x] CHK009 - Are the Round 3 targets quoted consistently with AutoCreator section 7? [Consistency, Spec §FR-006]
- [x] CHK010 - Does each failure point trace to at least one Round 3 feature id? [Traceability, Spec §FR-004]
- [x] CHK011 - Is the relationship to MG-302 drift (stale references fail) documented? [Dependency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-004 objectively checkable by the checker without human judgement? [Measurability, Spec §SC]
- [x] CHK013 - Does the negative test requirement name each defect class to be caught? [Acceptance Criteria, Spec §FR-007]

## Scenario coverage (human control, durability, privacy, network, keyboard)

- [x] CHK014 - Do the journeys cover failure points involving loss of unsaved work and recovery choices? [Coverage, Spec §US2]
- [x] CHK015 - Do the journeys cover provider consent and offline paths where the current UI asks for consent? [Coverage, Gap]
- [x] CHK016 - Are keyboard-only paths represented in the experienced plans? [Coverage, Spec §Assumptions]
- [x] CHK017 - Is it stated that the feature makes no UI, lock, revision or network change? [Assumption, Spec §Non-goals]

## Evidence honesty

- [x] CHK018 - Is the analysis labelled as an analyst walkthrough with no participants and no timings? [Evidence, Spec §FR-008]

## Notes

- Generated for lead review; all items intentionally unchecked.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; inventory/task-analysis outputs cross-checked against their drift and reference checkers and the real MainWindow.
