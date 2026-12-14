# Lane Capacity Checklist: Empty lanes and 32-lane layouts

**Purpose**: Unit tests for the requirements of MG-3581 (capacity, empty-lane round trip)
**Created**: 2026-12-14
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met. Reviewed by the feature agent against spec.md, plan.md and contracts/lanes-layout-import.md before analyze.

## Requirement Completeness

- [x] CHK001 Is each stage of the round trip (save, reopen, export, import) given its own requirement? [Completeness, Spec §FR-001..FR-003]
- [x] CHK002 Are the refusal codes and the song's state after a refusal specified for the layout? [Completeness, Spec §FR-005, Contract]
- [x] CHK003 Are the instrument, channel and role of a kept empty lane fully specified, including the drum case? [Completeness, Spec §Clarifications] (fixed in review: the channel-10 rule was in the plan only; added to the spec)

## Requirement Clarity

- [x] CHK004 Is "empty lane" defined (no notes and no controllers) and is a lone tick-0 program change placed on the right side of it? [Clarity, Spec §Key Entities, Contract]
- [x] CHK005 Is "32" tied to the layout and not to the song, with the reader's 256 tracks named? [Clarity, Spec §Clarifications]
- [x] CHK006 Is the instrument range stated with both its stored (0..127) and shown (1..128) form? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK007 Do FR-003 and FR-004 agree that the option is off by default and changes nothing when off? [Consistency]
- [x] CHK008 Are channel statements consistent with MG-3582 (starting value in the song, real channels at export)? [Consistency, Spec §Clarifications, §Assumptions]

## Acceptance Criteria Quality

- [x] CHK009 Are SC-001..SC-003 countable (27 of 27, 0 changed, accepted/refused)? [Measurability]
- [x] CHK010 Does every user story have Given/When/Then and an independent test? [Acceptance Criteria]

## Scenario and Edge Case Coverage

- [x] CHK011 Are conductor track, unnamed empty track, multi-channel file track, format 0 and a zero-lane layout covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Are the non-limits (validation, lock text, role contracts) given testable scenarios? [Coverage, Spec §US3, §FR-006]

## Dependencies and Assumptions

- [x] CHK013 Is the GUI's existing row iteration stated as read, with no change? [Assumption, Spec §Assumptions]
- [x] CHK014 Is the dependency on MG-3580 and the hand-over to MG-3582 named? [Dependency]
