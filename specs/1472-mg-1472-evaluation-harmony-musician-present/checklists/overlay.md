# Requirements Quality Checklist: harmony overlay (MG-1472)

**Purpose**: Unit tests for the requirements of the overlay, the choice, the marks, the spelling explanation, the
tooltip and the passage states.
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met. Reviewed by the build-slot agent under
the lead's brief ("review every item, tick only what is met, fix the spec for the rest").

## Requirement Completeness

- [x] CHK001 Is it stated that making the overlay leaves the chord track unchanged? [Spec §FR-001, §SC-001]
- [x] CHK002 Is the scope of one choice (only chords starting in that bar) defined? [Spec §FR-002, §Clarifications]
- [x] CHK003 Are the refusal cases of a choice named (outside the overlay, no analysed chord)? [Spec §FR-002, §Edge Cases]
- [x] CHK004 Are both provenance marks and their assignment rules defined, including guessed chord-track chords? [Spec §FR-003, US2]
- [x] CHK005 Are the passage states and their fields (label, first bar, count) all listed? [Spec §FR-006]

## Requirement Clarity

- [x] CHK006 Are the two spelling rules defined precisely enough to compute each spelling? [Spec §Clarifications, §FR-004]
- [x] CHK007 Is the tie-break between the rules stated, including the double-accidental exception? [Spec §Clarifications, §Edge Cases]
- [x] CHK008 Is "no chord data" defined separately from "unanalysed"? [Spec §Clarifications]
- [x] CHK009 Is the key used per bar defined when the song changes key? [Spec §Clarifications]

## Requirement Consistency

- [x] CHK010 Is the mark of a chosen analysed chord consistent between US2 and the choice rule (inferred)? [Spec §US2, §Clarifications]
- [x] CHK011 Does the tooltip requirement avoid adding counts or claims beyond the card, as AC-5 asks? [Spec §FR-005, §US4]

## Acceptance Criteria Quality

- [x] CHK012 Are SC-001..SC-005 countable on planted inputs? [Spec §Success Criteria]
- [x] CHK013 Is "word for word" measurable (character equality)? [Spec §SC-004]

## Edge Case Coverage

- [x] CHK014 Are a song without authored chords and a chord without a roman numeral covered? [Spec §Edge Cases]
- [x] CHK015 Is the behaviour defined when the registry has no card for the tooltip's metric? [Gap → Spec §Edge Cases]
- [x] CHK016 Are drum parts excluded from the analysis explicitly? [Spec §Edge Cases]

## Dependencies & Assumptions

- [x] CHK017 Is the dependence on the existing one-triad-per-bar analysis stated, with no new analysis? [Spec §Assumptions]
- [x] CHK018 Is the carried MG-1470 AC-2 exclusion stated? [Spec §Assumptions]

## Notes

- CHK015 failed on first review; the spec now says the tooltip is empty when the registry has no such metric, never
  invented text. Re-reviewed: met.
