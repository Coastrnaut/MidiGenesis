# Feature Specification: An empty BAR line written twice at a cut counts once (MG-4208)

**Feature Branch**: `feat/mg-4208-4209-bar-rule`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-4208 (research, 2026-12-22; predecessor MG-4182). When a continued reply is joined, the bar rule of
MG-4182 holds a song when a `BAR` line at the seam repeats the bar before it ("repeats a bar or goes back"). In w2063:001
the first piece ends with `BAR` and the second begins with `3`, so the joined text reads `BAR 3`, and the next line writes
`BAR 3` again; the first `BAR 3` has no note line under it. Research exported the song with and without the doubled line:
the same MIDI, byte for byte. It was the only held song of the 87 continued songs of 2026-12-22 that had a reading
(research's check of build-proto-1996e5c352). The sibling MG-4209 changes the same bar rule.

**One rule with MG-4250 (lead and agent acd7d6cb6add149d6, 2026-12-22 night)**: MG-4250 (feat/mg-4250-complete-joins,
8e8624e272) already lets the same `BAR` line stand twice at the cut, in the one bar rule of
specs/4250-mg-4250-complete-joined-songs-are-not-held (its FR-013 and contracts/bar-rule.md). Where the two specs
differed, the stricter answer was taken, and that rule is the one this feature uses: both lines carry only the number (and
a comment), only blank and comment lines stand between them, exactly n - 1 bars stand before the first, every later `BAR`
line of the part passes, and the part has all its bars. What MG-4208 adds on top is the seam's mark (FR-002), the damage
table compared with MG-4182's (FR-006) and the replay (SC-001, SC-002); FR-001 and FR-003 are met by MG-4250's code.

## Clarifications

### Session 2026-12-22

- Q: Against which bar is the second `BAR` line checked once the empty one counts once? → A: Against the bar before the
  empty line, as if the empty line were not there: `BAR 2` ... `BAR 3` (empty) `BAR 3` is taken, while `BAR 1` ...
  `BAR 3` (empty) `BAR 3` is still held, with MG-4250's words "stands twice at the seam, after 1 bar" (FR-001, Edge Cases).
- Q: Does a song taken this way get a group of its own in `factory status`? → A: No; it stays in the group of its seam's
  kind (for example "joined inside a line"); only the seam's reason names the empty `BAR` line (FR-002).
- Q: Must the two `BAR` lines be in the same pattern? → A: Yes; a `PAT`, `SECTION` or `END` line between them ends the
  pattern, and the existing checks apply (FR-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A bar line written twice with nothing under the first is not held (Priority: P1)

A person runs a factory batch with continuation on. A reply comes back in pieces, and at the cut the model writes the same
`BAR` line twice, the first with nothing under it. The factory counts the two lines as one bar, takes the song and marks the
join, so no person has to accept it by hand.

**Why this priority**: it is the case that held w2063:001; the doubled empty line changes nothing in the MIDI.

**Independent Test**: a made-up song, whose part has all its bars (FR-001), is cut so that `BAR 3` stands alone at the seam
and `BAR 3` follows with its notes; the join is taken, marked, and its MIDI equals the MIDI of the same song with the empty line taken out.

**Acceptance Scenarios**:

1. **Given** a joined song whose part has all its bars (FR-001) and whose seam leaves `BAR 3` with no note line under it,
   directly followed by `BAR 3` with note lines, **When** the factory joins the pieces, **Then** the song is taken and the seam record names the empty `BAR`
   line that was counted once (AC-1).
2. **Given** the same cut but blank lines stand between the two `BAR 3` lines, **When** joined, **Then** it is taken and
   marked as in 1.
3. **Given** a joined song with `BAR 3` at the seam, note lines under it, then `BAR 3` again with note lines, **When**
   joined, **Then** it stays held as today with "repeats a bar or goes back" (AC-2).

### User Story 2 - The rule makes no more wrong songs (Priority: P1)

The damage test of MG-4182 (whole made-up songs cut with 1 to 40 characters removed or repeated at the seam) is run with
the new rule. Its counts of songs taken with a wrong MIDI stay the same or fall (AC-3).

**Independent Test**: the damage test's table before and after the change, row by row.

**Acceptance Scenarios**:

1. **Given** the damage test's counts with MG-4182's rule, **When** it is run with this rule, **Then** no "wrong" count
   rises.
2. **Given** the planted fault "every repeated `BAR` is taken", **When** the tests run, **Then** at least one test fails.

### Edge Cases

- The empty `BAR` line and the repeat lie away from any seam: the bar rule does not judge them (MG-4182), so nothing changes.
- The first `BAR` line has only a comment line (`#`) under it: a comment is not a note line, so it counts as empty.
- The first `BAR` line has an overlay line (for example `SWELL` or `CC`) under it but no note line: it is not empty; it
  stays held, because the overlay would be lost or doubled.
- `BAR 1` ... then at the seam `BAR 3` (empty) and `BAR 3` with notes: bar 2 may be missing, so it stays held with
  "BAR 3 of PAT … stands twice at the seam, after 1 bar" (MG-4250).
- The second line is a different bar (`BAR 3` then `BAR 2`, or `BAR 3` then `BAR 5`): the existing checks apply unchanged.
- Three `BAR 3` lines in a row, the first two empty: held ("repeats a bar or goes back"); a line may stand twice, not
  three times (MG-4250, the stricter answer).
- An empty `BAR` line followed by `PAT`, `SECTION` or `END`: not a repeat; the existing "last bar may be missing" check applies.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Where the bar rule judges a `BAR` line (at a seam, and the `BAR` line right after a `BAR` line on a seam), a
  `BAR` line with the same number as the `BAR` line before it in the same pattern is not a problem when that earlier line
  had no line under it other than blank and comment lines, no `PAT`, `SECTION` or `END` line stands between them, and the
  further conditions of MG-4250 FR-013 hold: neither line has anything but its number and a comment, and the part has all its
  bars. Otherwise the song is held. The second line is then checked against the bar before the empty line, as if the empty line were not there.
- **FR-002**: A song taken under FR-001 is taken as a join is taken today, and the seam's record gives the reason: the
  line number of the empty `BAR` line and that it was counted once. The song stays in the `factory status` group of its
  seam's kind; no new group is added.
- **FR-003**: A repeated `BAR` line where the earlier one has any other line under it (note, drum, overlay or setting line)
  is still held with "repeats a bar or goes back".
- **FR-004**: The joined text is not edited: the empty `BAR` line stays in the text that is exported and filed.
- **FR-005**: All other checks of the bar rule, the readings of MG-4182 and the runner's later checks are unchanged.
- **FR-006**: The damage test of MG-4182 reports its table with this rule; no "wrong" count may rise.

### Key Entities

- **Empty BAR line**: a `BAR n` line inside a pattern with only blank or `#` comment lines before the next `BAR` line.
- **Seam record**: the seam's rule and reason in the song's join record (MG-3912, MG-4182); it gains the reason of FR-002.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: w2063:001, replayed outside the repository from its raw replies, is taken and marked; its MIDI equals the
  MIDI research made without the doubled line.
- **SC-002**: The replay of the 87 continued songs of 2026-12-22 (plus w391:001 and w740:001) takes no song that MG-4182
  held for a reason other than this one, and every song taken before is taken with the same MIDI.
- **SC-003**: The damage test's "wrong" counts are each no higher than with MG-4182's rule.
- **SC-004**: The planted fault "every repeated `BAR` taken" makes at least one test fail.

## Assumptions

- "Note line" means any line that is not blank, not a comment and not a `BAR` line; this is stricter than notes only, so
  an overlay under the first line keeps the song held (FR-003).
- The song's MIDI is the same with or without an empty `BAR` line, because a `BAR` line only sets where the next lines go;
  the replay proves it for w2063:001 (SC-001).
- Raw replies stay, nothing is sent again, and songs already filed stay as they are (MG-4182 FR-007).
- Fixtures in the repository are made up; real streams are only read in the replay outside the repository. No live
  provider is run.
