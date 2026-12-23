# Lyric fit requirements checklist: MG-4123

**Purpose**: Unit tests for the requirements of fitting words to an existing part (command, window, storage, export,
metres), for a reviewer who did not write them
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text to meet the item; it says nothing about the code.
Boxes are left open by the author (lead ruling 2026-12-22).

## Requirement Completeness

- [x] CHK001 Is "notes unchanged" stated for every note of every part, not only the fitted part? [Completeness, Spec §FR-001, §SC-001] (right, rechecks/round3-boxes-m.md: FR-001 no note, chord, section or part setting changes; SC-001 every note of every part, one by one)
- [x] CHK002 Are the report's parts (syllables with bar and note count, share, left-out count and texts, no-marks line) all listed? [Completeness, Spec §FR-002] (right, rechecks/round3-boxes-m.md: FR-002 lists them all, with the "no stressed syllable was set" line)
- [x] CHK003 Are the window's steps (choose part, type words, Fit, Save) and what each changes stated? [Completeness, Spec §FR-003, US2] (right, rechecks/round3-boxes-m.md: FR-003 and US2 AC1-AC3, Fit changes nothing, Save makes the next version)
- [x] CHK004 Is where the words are kept named, and that MGL does not change? [Completeness, Spec §Clarifications, Assumptions] (right, rechecks/round3-boxes-m.md: Clarifications 2026-12-22 Q1, stored settings; Assumptions "no change to MGL")
- [x] CHK005 Is the lyric event's position (track, tick) and text defined? [Completeness, Spec §FR-004, Clarifications] (right, rechecks/round3-boxes-m.md: FR-004 the part's track, first note; Clarifications Q4 the syllable's own text)

## Requirement Clarity

- [x] CHK006 Is "strong beat" defined for 4/4, 3/4 and 6/8 with the eighth positions? [Clarity, Spec §FR-006] (right, rechecks/round3-boxes-m.md: FR-006 4/4 eighths 1 and 5, 3/4 eighth 1, 6/8 eighths 1 and 4; off the grid never strong)
- [x] CHK007 Is the stress share defined as a count over set syllables, and is its absence defined? [Clarity, Spec §FR-002, US1 AC4] (right, rechecks/round3-boxes-m.md: FR-002 defines N and M over set syllables; both cases without a share have their own line)
- [x] CHK008 Is "left out" defined (the syllables beyond the part's note starts, in order)? [Clarity, Spec §US1 AC2] (right, rechecks/round3-boxes-m.md: FR-002 "the syllables after the last one that gets a note start, in typed order"; US1 AC2)
- [x] CHK009 Is it clear which version a fit is stored on and what the person must give to store it? [Clarity, Spec §FR-001, Clarifications] (right, rechecks/round3-boxes-m.md: FR-001 and Clarifications Q2, a new version, `--base-revision` or `--dry-run`)

## Requirement Consistency

- [x] CHK010 Do the window and the command promise the same report text? [Consistency, Spec §FR-003, contract] (right, rechecks/round3-boxes-m.md: FR-003 "the same report text"; contract, Window)
- [x] CHK011 Is the locked-part rule (words allowed, notes protected) consistent with the lock rules of the studio? [Consistency, Spec §Edge Cases] (right, rechecks/round3-boxes-m.md: Edge Cases, words change no note, the lock protects notes)
- [x] CHK012 Is `--lyrics` on generate kept apart from this route in every section? [Consistency, Spec §Edge Cases, Input] (right, rechecks/round3-boxes-m.md: Input, Edge Cases, contract; nowhere mixed)

## Acceptance Criteria Quality

- [x] CHK013 Can "byte-identical without words" be measured with a fixed comparison? [Measurability, Spec §FR-005, §SC-003] (right, rechecks/round3-boxes-m.md: FR-005, SC-003 with the events taken out, byte for byte the export before the fit)
- [x] CHK014 Are the expected groups and shares of the 3/4 and 6/8 songs fixed in advance? [Measurability, Spec §SC-004] (right, rechecks/round3-boxes-m.md: SC-004 groups 1/1/4 with 1 of 2 in 3/4, 1/2/3 with 2 of 2 in 6/8; the reader counted both)
- [x] CHK015 Does each acceptance criterion of the ledger entry (AC-1..AC-4) map to a requirement and a success criterion? [Traceability] (right, rechecks/round3-boxes-m.md: "Traceability to the ledger acceptance", AC-1 to AC-4 each with FR and SC)

## Scenario and Edge Case Coverage

- [x] CHK016 Are refusals (unknown part, bad words, a part without notes, over 4,096 note starts) each defined with what is stored? [Coverage, Spec §Edge Cases] (right, rechecks/round3-boxes-m.md: Edge Cases, refused, nothing stored)
- [x] CHK017 Is a second fit of the same part defined? [Coverage, Spec §Edge Cases] (right, rechecks/round3-boxes-m.md: Edge Cases, first bullet, replaces the earlier words of that part)
- [x] CHK018 Is what happens to stored words when the part's notes later change defined? [Coverage, Gap] (right, rechecks/round3-boxes-m.md: Edge Cases, ticks kept, left out on export and named; FR-008; the "Gap" tag is old)
- [x] CHK019 Is the dry run defined (same report, nothing stored)? [Coverage, Spec §US1 AC3] (right, rechecks/round3-boxes-m.md: US1 AC3)

## Non-Functional

- [x] CHK020 Are offline and no-provider rules stated or inherited? [Non-Functional, Spec §Assumptions] (right, rechecks/round3-boxes-m.md: Assumptions "Offline: no provider, no network, no AI step")
- [x] CHK021 Is keyboard access to the window's controls stated? [Accessibility, Gap] (right, rechecks/round3-boxes-m.md: FR-003 visible label, Tab order; the "Gap" tag is old)

## Words that a compile or an export loses (US5, added 2026-12-23)

- [ ] CHK022 Is every way that compiles a plan over a song listed, with "asks before" or "says it after" for each, and are the ways left out named? [Completeness, Spec §FR-007, Edge Cases] (wrong in rechecks/round3-boxes-m.md: three ways to a new song were not named; wrong again in its second reading: `studio auto album` and the album loop were missing; corrected again 2026-12-23, another reader judges it)
- [x] CHK023 Is what the message must hold (part, words, where they stay) stated so that a text can be checked against it? [Measurability, Spec §FR-007, contract] (right, rechecks/round3-boxes-m.md: FR-007 part and words, the version before keeps them; the contract gives the sentences)
- [x] CHK024 Is it defined what the question says when hand edits and words are lost together? [Coverage, Spec §Edge Cases] (right, rechecks/round3-boxes-m.md: Edge Cases "names both losses in one message"; contract has the joined sentence)
- [x] CHK025 Is it stated that a song without fitted words sees no other question or message than before? [Consistency, Spec §FR-007, US5 AC4] (right, rechecks/round3-boxes-m.md: last sentence of FR-007, US5 AC4)
- [x] CHK026 Are long words, many parts, the words of a removed part and an entry that cannot be read defined? [Edge Case, Spec §Edge Cases] (right, rechecks/round3-boxes-m.md: Edge Cases, about 60 bytes, four parts, "a removed part", an unreadable entry asks nothing)
- [x] CHK027 Is "left out of the export" defined (no note of the part starts at the syllable's place), with count, text and bar per part and the limit of named syllables? [Clarity, Spec §FR-008] (right, rechecks/round3-boxes-m.md: FR-008 with count, text, bar, at most 50 per part)
- [x] CHK028 Is it stated that the message changes no byte of the exported file, and which export gives no report? [Completeness, Spec §FR-008, Edge Cases] (right, rechecks/round3-boxes-m.md: FR-008 bytes the same; Edge Cases, `studio snapshot --out` gives no report)
- [x] CHK029 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §Assumptions] (right, rechecks/round3-boxes-m.md: Assumptions "Public pages", docs/cli/README.md and docs/guides/professional.md; both change)

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
