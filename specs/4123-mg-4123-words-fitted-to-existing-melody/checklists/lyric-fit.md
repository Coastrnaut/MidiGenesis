# Lyric fit requirements checklist: MG-4123

**Purpose**: Unit tests for the requirements of fitting words to an existing part (command, window, storage, export,
metres), for a reviewer who did not write them
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text to meet the item; it says nothing about the code.
Boxes are left open by the author (lead ruling 2026-12-22).

## Requirement Completeness

- [ ] CHK001 Is "notes unchanged" stated for every note of every part, not only the fitted part? [Completeness, Spec §FR-001, §SC-001]
- [ ] CHK002 Are the report's parts (syllables with bar and note count, share, left-out count and texts, no-marks line) all listed? [Completeness, Spec §FR-002]
- [ ] CHK003 Are the window's steps (choose part, type words, Fit, Save) and what each changes stated? [Completeness, Spec §FR-003, US2]
- [ ] CHK004 Is where the words are kept named, and that MGL does not change? [Completeness, Spec §Clarifications, Assumptions]
- [ ] CHK005 Is the lyric event's position (track, tick) and text defined? [Completeness, Spec §FR-004, Clarifications]

## Requirement Clarity

- [ ] CHK006 Is "strong beat" defined for 4/4, 3/4 and 6/8 with the eighth positions? [Clarity, Spec §FR-006]
- [ ] CHK007 Is the stress share defined as a count over set syllables, and is its absence defined? [Clarity, Spec §FR-002, US1 AC4]
- [ ] CHK008 Is "left out" defined (the syllables beyond the part's note starts, in order)? [Clarity, Spec §US1 AC2]
- [ ] CHK009 Is it clear which version a fit is stored on and what the person must give to store it? [Clarity, Spec §FR-001, Clarifications]

## Requirement Consistency

- [ ] CHK010 Do the window and the command promise the same report text? [Consistency, Spec §FR-003, contract]
- [ ] CHK011 Is the locked-part rule (words allowed, notes protected) consistent with the lock rules of the studio? [Consistency, Spec §Edge Cases]
- [ ] CHK012 Is `--lyrics` on generate kept apart from this route in every section? [Consistency, Spec §Edge Cases, Input]

## Acceptance Criteria Quality

- [ ] CHK013 Can "byte-identical without words" be measured with a fixed comparison? [Measurability, Spec §FR-005, §SC-003]
- [ ] CHK014 Are the expected groups and shares of the 3/4 and 6/8 songs fixed in advance? [Measurability, Spec §SC-004]
- [ ] CHK015 Does each acceptance criterion of the ledger entry (AC-1..AC-4) map to a requirement and a success criterion? [Traceability]

## Scenario and Edge Case Coverage

- [ ] CHK016 Are refusals (unknown part, bad words, a part without notes, over 4,096 note starts) each defined with what is stored? [Coverage, Spec §Edge Cases]
- [ ] CHK017 Is a second fit of the same part defined? [Coverage, Spec §Edge Cases]
- [ ] CHK018 Is what happens to stored words when the part's notes later change defined? [Coverage, Gap]
- [ ] CHK019 Is the dry run defined (same report, nothing stored)? [Coverage, Spec §US1 AC3]

## Non-Functional

- [ ] CHK020 Are offline and no-provider rules stated or inherited? [Non-Functional, Spec §Assumptions]
- [ ] CHK021 Is keyboard access to the window's controls stated? [Accessibility, Gap]

## Words that a compile or an export loses (US5, added 2026-12-23)

- [ ] CHK022 Is every way that compiles a plan over a song listed, with "asks before" or "says it after" for each, and are the ways left out named? [Completeness, Spec §FR-007, Edge Cases]
- [ ] CHK023 Is what the message must hold (part, words, where they stay) stated so that a text can be checked against it? [Measurability, Spec §FR-007, contract]
- [ ] CHK024 Is it defined what the question says when hand edits and words are lost together? [Coverage, Spec §Edge Cases]
- [ ] CHK025 Is it stated that a song without fitted words sees no other question or message than before? [Consistency, Spec §FR-007, US5 AC4]
- [ ] CHK026 Are long words, many parts, the words of a removed part and an entry that cannot be read defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK027 Is "left out of the export" defined (no note of the part starts at the syllable's place), with count, text and bar per part and the limit of named syllables? [Clarity, Spec §FR-008]
- [ ] CHK028 Is it stated that the message changes no byte of the exported file, and which export gives no report? [Completeness, Spec §FR-008, Edge Cases]
- [ ] CHK029 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
