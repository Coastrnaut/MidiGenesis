# Requirements Quality Checklist: import refusal messages (MG-3460)

**Purpose**: Unit tests for the requirements of MG-3460
**Created**: 2026-12-18
**Ownership**: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Does the spec state what the message holds for a refused MIDI file (file name, reader code, reader text, song unchanged)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the returned refusal code for each case named? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK003 - Are the unchanged import paths listed so the change is bounded? [Completeness, Spec §FR-005, Edge Cases]

## Requirement Clarity

- [ ] CHK004 - Is "not MIDI at all" defined by a testable rule? [Clarity, Assumptions]
- [ ] CHK005 - Is it stated which of the two reader errors (strict or lenient) is shown? [Clarity, Assumptions]

## Requirement Consistency

- [ ] CHK006 - Is the ledger example (a track that ends too early) consistent with the damaged-file question that opens such files? [Consistency, Edge Cases]
- [ ] CHK007 - Do the clarifications agree with FR-002 and FR-003 on the codes? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK008 - Are SC-001..SC-003 countable (2 refused fixtures, 1 non-MIDI fixture, 0 song changes)? [Measurability, Spec §SC]

## Non-Functional (Privacy)

- [ ] CHK009 - Does the spec keep the folder of the file out of the message? [Privacy, Edge Cases]

## Dependencies & Assumptions

- [ ] CHK010 - Is it stated that no score, metric or chart number changes? [Assumption]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
