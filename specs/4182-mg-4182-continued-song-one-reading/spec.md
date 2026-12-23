# Feature Specification: A continued song is joined without a person when only one way of joining reads as a song (MG-4182)

**Feature Branch**: `feat/mg-4182-one-reading`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-4182 continued-song-one-reading (predecessor MG-3912). On 2026-12-22, 77 of 87 continued songs (Claude
Code continued the reply past the output limit; the arm has `allow_continuation`) were held, because a seam inside a line
is never joined without a person (MG-3912 FR-013). Research's ruling of 2026-12-22, about 19:10: yes, with the conditions
below (its test: 240 of 240 known cuts right; 96 songs of the day: 81 only as sent, 7 only with a break, 7 both, 1 neither).
The rule chooses between two readings; it does not show that nothing is missing. Lead, 2026-12-22: the bar rule counts the
bars a drum grid covers.

## Clarifications

### Session 2026-12-22

- Q: What does the held message say when the readings cannot decide? → A: Both outcomes (exports or not; same or different MIDI) and the seam's line with the seam marked; the cell stays `factory.seam_unresolved` and `factory accept-join` still works (FR-003).
- Q: Does a taken song's state change? → A: No; it is replied like any joined song, and only `factory status` lists it in the group "joined inside a line" (FR-006).
- Q: What if the seam lies outside the chart part (prose before SONG or after the fence)? → A: Both readings give the same MIDI, so it is taken as sent (FR-003).
- Q: Must the whole joined text still pass the chart read of MG-3912 FR-030 after a reading is taken? → A: Yes; the runner's later checks are unchanged (FR-002).
- Q: What counts as trailing spaces for the reading with a break? → A: Spaces and tabs at the end of the left text (FR-001).

### Research's ruling of 2026-12-22 (after the damage test, relayed by the lead)

- Joins inside a line may go live, marked "joined inside a line" with 60 characters on each side (FR-005, FR-006).
- Digits directly on both sides of the cut hold the cell; this replaces "taken if allowed, marked number at the seam" (FR-004, AC-3).
- MG-4199: a last reply that begins with the very first line of the whole reply and holds the whole song (a SONG line, ending
  with END OF SONG) is taken alone as rule `restart`, before repeated lines are looked for; without END OF SONG it is held.
- A CHART line above SONG (only blank and comment lines between) belongs to the chart part that is exported (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A continued song with one possible reading is finished by itself (Priority: P1)

A person runs a factory batch with allow_continuation. A song comes back in two pieces that meet inside a line. The factory
builds the two readings of the seam: as sent, and with one line break. When only one of them reads as a song and turns
into MIDI, the factory takes that one, files the song as replied and names the reading in the record. No person is needed
and nothing is sent again.

**Why this priority**: without it most continued songs wait for `factory accept-join`, which no unattended run gets.

**Independent Test**: made-up songs cut inside a line, as two pieces of a continued answer, through the factory join.

**Acceptance Scenarios**:

1. **Given** a made-up song cut inside a line where only the joined reading exports, **When** the join runs, **Then** the
   song is replied with the reading "as sent", the reason, 60 characters on each side and "joined inside a line".
2. **Given** a song whose second piece starts a new line but the line break was lost, so only the reading with a break
   exports, **When** the join runs, **Then** it is replied with the reading "with a break".
3. **Given** both readings export to the same MIDI bytes, **Then** the song is taken as sent.
4. **Given** both readings export to different MIDI, or neither exports, **Then** the cell is held as today
   (`factory.seam_unresolved`), with both outcomes named.
5. **Given** the run has no dialect (unknown), **Then** nothing is read and the cell is held as today.

### User Story 2 - The person sees which songs were joined this way (Priority: P2)

`factory status` counts the songs joined inside a line as their own group, so a person can listen to them first. Their
records carry the seam, the reading and its reason; the raw replies stay beside them.

**Independent Test**: a run folder with one such song; status names the group and its count.

**Acceptance Scenarios**:

1. **Given** a run with one song joined inside a line, **When** `factory status` runs, **Then** it names "joined inside a
   line: 1".

### Edge Cases

- A number cut in two (a digit on both sides of the seam): held, whatever the readings give (research's ruling of 2026-12-22).
- More than two pieces: each seam inside a line is decided alone, with the earlier seams as decided and the later ones as
  sent; at the end the whole text must export, else the cell is held.
- A reading that exports but fails the bar rule, the repeat rule (FR-028 of MG-3912) or the drum-line rule (FR-029) is not
  clean.
- Drum grid patterns: the bars a grid covers (1 to k) count as present for the bar rule, so "BAR 4" after a grid of 4 bars
  is no gap; a real gap beyond the grid (for example BAR 7 at the seam after a grid of 4 bars in a pattern of 8 bars), a
  repeated bar and a step back among the BAR lines are still found.
- Songs already filed and their records are not changed; this applies to new joins only.
- BAR lines are judged only at a seam: a BAR number that goes back or repeats elsewhere in the song is the model's own
  writing, not a seam fault. A BAR line on the seam makes the next BAR line judged too, so a BAR written twice across the
  cut is held. Note lines before a pattern's first BAR line count as bar 1.
- A cut between the CHART line and the SONG line is a seam, not a new start, only when the earlier replies hold a CHART line
  and no SONG line; otherwise a last reply that holds the whole song is taken alone as before (rule `last_alone`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: At a seam inside a line in a continued answer the factory MUST build two readings: as sent (the two texts
  joined exactly) and with a break (the left text without trailing spaces, one line break, the right text).
- **FR-002**: A reading is clean when the chart part of the whole text (from its `SONG ` line up to the first code fence)
  turns into MIDI as `midi-export` does for the run's dialect (no reader error, MIDI not empty), and the joined text passes
  the bar rule, FR-028 and FR-029 of MG-3912. With dialect unknown nothing is read.
- **FR-003**: Exactly one clean reading MUST be taken. Both clean with the same MIDI bytes: as sent. Both clean with different
  MIDI, or none clean: the cell MUST be held as today, the message naming both outcomes.
- **FR-004**: A seam with a digit directly on both sides MUST hold the cell (research's ruling of 2026-12-22, replacing the mark "number at the seam").
- **FR-005**: With more than two pieces each seam inside a line MUST be decided alone (earlier seams as decided, later ones as
  sent), and the whole joined text MUST be clean at the end, else the cell is held.
- **FR-006**: The record MUST name for each such seam the reading (`as_sent` or `with_break`), the reason, 60 characters on
  each side and "joined inside a line"; `factory status` MUST count these songs as their own group.
- **FR-007**: The bar rule MUST count the bars a drum grid covers in a pattern as present (see Edge Cases).
- **FR-008**: Every raw reply MUST stay stored, nothing is sent again, and songs already filed stay as they are.
- **FR-009**: A damage test MUST cut whole made-up songs and remove or repeat 1 to 40 characters at the seam, and report the
  rate taken with a wrong MIDI by kind; a cut without damage MUST never be taken with a wrong MIDI. Above about 10 per cent
  for any kind, research is told before the rule goes live.

### Key Entities

- **Reading**: one way of joining a seam inside a line: as sent or with a break; clean or not; its MIDI bytes.
- **Seam record**: kind "inside_line", reading, reason, 60 characters on each side.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the replay of 2026-12-22's continued songs, the songs held for a seam inside a line fall from 77 of 87 to
  the few whose readings are both clean and differ, or neither clean (research expects about 7 and 1 of its 96).
- **SC-002**: In the damage test no cut without damage is taken with a wrong MIDI, and the rate for each kind of damage is
  reported.
- **SC-003**: No raw reply is lost and no request is sent again in any case.

## Assumptions

- Research's "clean" is export to MIDI; the factory uses the same reading and export path as `midi-export`.
- Mixed runs try funk, then industrial.
- Tests use made-up charts only; no text from real streams or real songs is committed (FR-009, SC-002).
- Earlier records are never rewritten; the rule applies to joins made by this build.
- The acceptance is the ledger row continued-song-one-reading in C:/GIT/MidiGenesis-tmp/alloc-4167.tsv, AC-1 to AC-6
  (AC-1 planted: the first reading taken when both are clean and differ).
