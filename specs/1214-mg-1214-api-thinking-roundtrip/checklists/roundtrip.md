# Requirements Quality Checklist: thinking round trip (MG-1214)

**Purpose**: Unit tests for the requirements of protocol fidelity, byte identity, streaming parity and privacy
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all block types that must be preserved named, and is the treatment of other block types stated? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK002 - Are all loop paths that append an assistant turn (tool_use, pause_turn, end_turn, final turn) covered by a requirement? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the behaviour for refusal and parse-failure answers defined for the preserved blocks? [Completeness, Edge Cases, data-model]
- [ ] CHK004 - Is the behaviour of journal-replayed answers stated? [Completeness, Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "unchanged" defined precisely enough to test (which fields, compared how)? [Clarity, Spec §FR-001, §FR-004]
- [ ] CHK006 - Is the consistency condition between a turn and its preserved blocks defined without undefined terms? [Clarity, Spec §FR-004]
- [ ] CHK007 - Is the fallback order for an inconsistent turn stated exactly? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK008 - Do FR-002 and FR-006 (no preserved blocks, byte identity) agree with the Assumptions about local providers and old fixtures? [Consistency]
- [ ] CHK009 - Do the Clarifications (transcript keeps blocks in memory, hashes unchanged) agree with FR-008? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [ ] CHK010 - Is each success criterion stated as a count or percentage that a test can measure? [Measurability, Spec §SC-001..004]
- [ ] CHK011 - Does every user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are empty-display thinking, thinking without text, and decorator-changed turns addressed? [Edge Case, Spec Edge Cases]
- [ ] CHK013 - Is the size bound for streamed thinking defined with its failure code? [Edge Case, Spec §FR-009]

## Non-Functional (privacy)

- [ ] CHK014 - Are all places where thinking must not appear listed (logs, notes, failures, records, hashes, screen, files)? [Coverage, Spec §FR-008, Clarifications]
- [ ] CHK015 - Is the privacy-layer interaction (aliases in thinking) stated as an assumption? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
