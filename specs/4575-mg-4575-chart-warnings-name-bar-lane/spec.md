# Feature Specification: Chart warnings name the bar and the lane

**Feature Branch**: `spec/chart-language-n`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4575 (Music; T4: four warnings). AC-1: each of the four warnings names bar and lane.

## Clarifications

### Session 2026-12-25

No person was asked: this was an unattended run. Each answer is the recommended default and can be changed.

- Q: Which four warnings? → A: The four that Music named: a control that is never played; a bend that falls back while its note rings; a mute that silences more than it seems to; a silence over 2 seconds.
- Q: Do the three new ones make a check fail? → A: No. Exit codes, strict mode and the count of unplayed controls stay. They may be meant.
- Q: Is the text of the old warning changed? → A: No. The place is printed in front of it, because the text is also stored and sent on by other commands.
- Q: A pattern is used in many places. One line for each? → A: One line with the first place and the number of places.
- Q: What does "lane" mean for a silence? → A: Every lane is silent; the warning says so and names the lane that plays next.

### Session 2026-12-25, after Music's answer and the second reading

- Q: How long must the second bend be that the message suggests? → A: Until 0.3 of a sixteenth before the written end of the note, and never past the end of the pattern (ruling 323). So the length is worked out for
  each note: 3.7 for a note that ends at step 17 when the bend goes on from step 13. (Research measured that 3.5 lets go a little early there.)
- Q: Does a chart with 3.5 get a warning? → A: No. (Music, through the lead.) The pitch falls back a quarter of a step before the note ends, which
  is less than half a step.
- Q: Which lanes does `mute KIT` take unseen? → A: The rule that `over` has already: notes whose own pattern isn't a KIT pattern. No list of drum lanes.
  (Lead.)
- Q: What about bends in `CHART 4`? → A: They hold there. MG-4501 states and tests that this warning is silent; `CHART 4` doesn't exist when this is
  built. (Lead.)
- Q: May the new warnings be stored or stop a strict run? → A: Neither. (Lead.)
- Q: Where in the output do they stand? → A: After the last possible refusal, because review scripts pass on only the first 360 characters. (Lead.)
- Q: Is a silence before the first note named? → A: Yes, from song bar 1 on: the judge holds a song for it. (Research.)
- Q: Which end of the note does the suggestion use? → A: The one after swing and `late=`, before the lane's small random shift; the 0.3 is of a sixteenth, and the result is given in
  the steps of the pattern (`unit=`). (Research, ruling 323.)
- Q: Which fields does a place have? → A: The same in all four checks (ruling 301): `lane`, `section`, `section_bar`, `song_bar`, `places`.
- Q: Which bars does a silence name? → A: The first to the last bar that it touches. MG-4577 uses the same rule. No person was asked.

## Background (facts at 59a1d5d98b, and by run on the read-only build of fc642405e1)

- `chart lint` prints one kind of warning: a control that is never played. It names the line and the pattern, not the bar and lane of the song.
- `midi-export` prints the same, and a remark "no notes start in bar 2 3 (fine if meant)" for each section. That names the section's bars, no lane.
- A bend to -2 with a note that rings on gives no message at all. The note jumps back up.
- `2 mute KIT` also silences the lane PERC. A chart with a shaker on PERC loses 8 notes, and nothing says so.
- Notes in bars 1 and 4 only: a silence of 4 seconds at tempo 120. The judge of finished songs holds such a song; the check of the chart says
  only "no notes start in bar 2 3", and only in `midi-export`.

**Words used.** *Lane*: one instrument line of a chart, such as LEAD or KICK. *Place*: lane, section with its bar, and the bar of the song, both
counted from 1. *Rings*: the note still sounds. *Step*: a sixteenth; the steps of a
pattern with `unit=` are called pattern steps. All steps that a message names are pattern steps.

## Border to other features

| Feature | Theirs | Here |
|---|---|---|
| MG-4024 | warnings of MGL plans: bar, tick, line | warnings of MGChart charts: section, bar, lane, line |
| MG-4501 | what a bend does in `CHART 4`; a bend whose notes were taken away | a bend that falls back while its own note rings, in `CHART 1` to `3` |
| MG-4577 | words of the judge of finished songs | words of the check before that; one shared rule for silence |

A bend gets one warning at most. If its notes were taken away, it is MG-4501's.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - I find the bar of a dead control (Priority: P1)

**Why this priority**: the warning exists, and its reader has to search.

**Independent Test**: a chart in which LEAD's pattern has a `BEND` line after its notes, used in two sections.

**Acceptance Scenarios**:

1. **Given** that chart, **When** it is checked, **Then** the warning begins with "LEAD, pattern used at section "V" bar 1 (song bar 1), 4 places" and goes on with
   today's text.
2. **Given** a pattern that no section uses, **Then** the place says "not used in any section", and gives the lane.
3. **Given** a control above its notes, or right after a `BAR` line, **Then** no warning, as today.

### User Story 2 - I hear about a bend that falls back (Priority: P1)

**Why this priority**: it is heard as a wrong note, and nothing shows it.

**Independent Test**: LEAD plays A4 for 16 steps with `BEND 9 0 > -2 4`.

**Acceptance Scenarios**:

1. **Given** that chart as `CHART 3`, **Then** a warning names LEAD, section, bar and line, says that the bend to -2 falls back to 0 at step
   13, that A4 rings to step 17, and how to write a held bend.
2. **Given** a second `BEND 13 -2 > -2 3.7`, the one that the warning suggests, or one with 3.5, or a `DIP` that starts where the bend ends, **Then** no warning.
3. **Given** a bend that ends at 0, or a note that ends or a next note that starts less than half a step after the pitch
   has fallen back, **Then** no warning.
4. **Given** A4 for 8 steps with `BEND 5 0 > 1 2`, **Then** the warning suggests `BEND 7 1 > 1 1.7`; with it added, there is no warning.
5. **Given** strong swing on an off-beat note, or `late=50` on a note that ends inside its pattern, **Then** the suggested length is that much longer. **Given** scenario 1 with `late=50`, **Then** it's
   `BEND 13 -2 > -2 4`, which ends with the pattern. With the bend added there is no warning.
6. **Given** a pattern with `unit=2`, `unit=4`, or `unit=6` in 6/8, **Then** the suggestion counts in the pattern's own steps, and with it added there is no warning.
7. **Given** a first bend that ends exactly at the bar line of a pattern of two bars, **Then** the suggestion names the bar: `BEND 2:1 ...` in `CHART 3`,
   "after a line BAR 2: BEND 1 ..." before it.
8. **Given** a note that rings so far past the end of its pattern that a bend up to this end would still fall back half a step or more before the note ends, **Then** the warning suggests no bend and says
   what to do: "No bend in this pattern can hold it. End the note with the pattern, or make the pattern longer."

### User Story 3 - I see what a mute takes with it (Priority: P1)

**Why this priority**: notes vanish.

**Independent Test**: KIT and PERC play in two bars; bar 2 has `mute KIT`.

**Acceptance Scenarios**:

1. **Given** that chart in the funk dialect, **Then** a warning names section, bar and line and says that `mute KIT` also silences PERC, 8 notes.
2. **Given** `mute KIT PERC` or `mute ALL`, **Then** no warning.
3. **Given** a mute in whose steps PERC has no note, **Then** no warning.
4. **Given** a conga that is written in the KIT pattern itself, **Then** it isn't named. **Given** a conga with a pattern of its own, **Then** it is.
5. **Given** several `mute` lines, **Then** each names only what it took itself.

### User Story 4 - I see a long silence before I render (Priority: P2)

**Why this priority**: the judge holds such a song later, after a render.

**Independent Test**: LEAD plays in bars 1 and 4 of 4 at tempo 120.

**Acceptance Scenarios**:

1. **Given** that chart, **Then** a warning says that all lanes are silent in song bars 2 to 3, for 4.0 seconds, that LEAD plays next, and what
   makes the silence planned.
2. **Given** a comment line that says stop, rest, break, gap, hole or silence, and a silence of at most 4 seconds, **Then** no warning.
3. **Given** a silence of 2 seconds or less, one after the last note, or one with a note still ringing, **Then** no warning.
4. **Given** any chart, **Then** the check warns of a silence exactly when the judge would hold the exported song for it.
5. **Given** a silence that begins and ends inside song bar 9 of a slow song, **Then** it names song bar 9.
6. **Given** a first note after more than 2 seconds, **Then** the silence is named from song bar 1 on.

### Edge Cases

- A section that is played more than once by name: each playing counts as a place.
- **What counts as a place.** For a control and a bend: each use of its pattern in a section that is played. For a mute: each playing of its section. A
  silence is one place; two silences are two warnings.
- The place in front of a dead control is where its *pattern* is used, because the control never sounds. Today's text goes on to name the bar inside
  the pattern; the word "pattern used at" keeps the two apart.
- All five warnings of unplayed controls get a place: before or after the notes, a ramp past the end, a loudness that isn't carried, a loudness on a rest,
  and an ignored short mark.
- A next note of the lane starts before the bent note ends: the suggested bend lasts until 0.3 of a sixteenth before that note.
- The suggested length has at most two decimals, rounded down.
- A chord under a mute: its notes are counted, not the hit.
- A silence that touches a bar for 12 ticks or less doesn't name that bar.
- A pickup or a change of metre: song bars are counted as the export counts them.
- A pattern of two bars with the fault in its second bar: the place gives the bar where the fault is heard.
- A chord under the bend: the longest-ringing note is named.
- A lane with TAKE notes: they count for the silence. A mute doesn't take them, so they aren't in its number.
- Several mutes on the same bar: a note is counted for the first mute that takes it.
- A chart that can't be read: the error comes alone, as today.
- More than 6 lanes silenced by one mute: all are named.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the four warnings MUST give lane, section, bar in the section, and bar of the song of the first place, and the number of
  places when there are more. A warning that comes from one line of the chart MUST also give the line.
- **FR-002**: The text of today's warning on unplayed controls MUST stay byte for byte; the place MUST stand in front of it.
- **FR-003**: A bend MUST be named when the lane's pitch falls back to 0 from another value while a note under the bend still rings for half a
  step or more after that moment, and no other pitch control takes over. (The fall comes a quarter of a step after the bend's last step.)
- **FR-004**: A mute MUST be named when it takes notes from a lane that the line does not name and whose own pattern isn't a pattern of the group that is
  muted: the rule that `over` has for KIT. The warning MUST give each such lane with its number of notes.
- **FR-005**: A silence of all lanes MUST be named by the same rule as the judge's: over 2 seconds, unless a comment line plans it and it is at
  most 4 seconds. A silence before the first note counts from the start of the song. The warning MUST name the first to the last song bar that the silence touches, its length, and the lane that plays next.
- **FR-006**: `chart lint` and `midi-export` MUST print the same warnings. The JSON answer of `chart lint` MUST carry the new ones, with the place as
  fields, in a list of its own; its fields of today MUST keep their meaning.
- **FR-007**: Exit codes, strict mode, the count of unplayed controls and the texts for an AI MUST stay as they are. No chart is refused for a new
  warning.
- **FR-009**: The warning on a bend MUST suggest a second bend that starts where the first ends and lasts until 0.3 of a sixteenth before the end of the
  note after swing and `late=`, before the random shift, but at the latest to the end of the pattern. It MUST be given in the pattern's own steps and name the bar when that isn't the bar of the first bend. A
  chart with that bend MUST give no warning. If the note rings half a step or more past the return even then, the warning MUST suggest no bend and MUST
  end with the next step: end the note with the pattern, or make the pattern longer.
- **FR-010**: The three new warnings MUST NOT be part of the check of a chart that is stored, of a song's record, of the judge's counts, or of anything that a
  strict run reads.
- **FR-011**: The export MUST print the new warnings after its last possible refusal. The number in its summary line stays the one of today.
- **FR-008**: No note and no byte of an exported song may change.

### Key Entities

- **Chart place**: `lane`, `section`, `section_bar`, `song_bar`, `places`; the line stands beside it. The same in MG-4576, MG-4577 and MG-4024.

## Acceptance points and planted faults

| Point | Test turns red when this fault is planted |
|---|---|
| AC-1, control, FR-001 | only the pattern is named, as today |
| AC-1, control, FR-001 | the bar of the section is given as the bar of the song (second section) |
| AC-1, control, FR-001 | a pass of a `loop` that would start after the use is counted as a place |
| AC-1, bend, FR-003 | a bend that is held by a second `BEND` is named |
| AC-1, bend, FR-003 | a bend that ends in mid-note is not named |
| AC-1, mute, FR-004 | the 8 PERC notes aren't mentioned |
| AC-1, mute, FR-004 | `mute KIT PERC` still warns |
| AC-1, silence, FR-005 | the silence is measured from note starts, so that a ringing note is taken for silence |
| AC-1, silence, FR-005 | the check's limit is 3 seconds and the judge's 2 |
| FR-002 | the place is written into the stored text |
| FR-004 | a conga in the KIT pattern is named |
| FR-005 | the silence names the bar of the next note (bar 4) too |
| FR-009 | the suggested length is the same for a note of 16 and of 8 steps |
| FR-009 | the written end is used under `late=50`, so the repaired chart warns again |
| FR-009 | the suggestion counts sixteenths in a pattern with `unit=2` |
| FR-009 | the 0.3 is taken of a pattern step, so the repaired chart with `unit=4` warns again |
| FR-009 | the suggested bend runs past the end of the pattern |
| FR-009 | without a bend that can hold the note, the text has no next step |
| FR-009 | a bend that ends on the bar line is answered with `BEND 17` |
| FR-005 | a silence before the first note is passed over |
| FR-004 | a muted chord of three notes counts as one |
| FR-010 | the mute warning is in the stored check or in the song's record |
| FR-010 | an older record, proved again, differs |
| FR-011 | the new warnings stand before the reason of a refusal |
| FR-008 | the suggested bend is written into the song |
| FR-006 | `midi-export` lacks the mute warning |
| FR-007 | a new warning makes `--strict-warnings` refuse the chart |

## Golden songs

None changes. The feature writes words, no notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the four examples, 4 of 4 warnings name lane and bar; today 0 of 4 do, and 2 of 4 cases give no message at all.
- **SC-002**: In a set of at least 12 made-up charts on the edges of the four rules, no false and no missing warning.
- **SC-003**: For every chart of that set, the check and the judge agree on silence.
- **SC-005**: For notes of different length, late, swung and in another step size, each chart repaired as the warning says gives 0 warnings.
- **SC-004**: All exported songs of the test charts have the same bytes as before.

## Visible wording for the owner (not approved)

1. In front of an unplayed control: `LEAD, pattern used at section "V" bar 1 (song bar 1), 4 places: ...`
2. `LEAD, section "A" bar 1 (song bar 1), line 8: the bend to -2 falls back to 0 at step 13, but A4 rings to step 17. To hold it, add BEND 13 -2 > -2 3.7`
   (All steps in the message are the pattern's own steps, as in the `BEND` line. Start, value and length are worked out for each note; when no bend inside the pattern can hold the note, the last sentence is: `No bend in this pattern can hold it. End the note with the pattern, or make the pattern longer.`)
3. `section "A" bar 2 (song bar 2), line 16: mute KIT also silences PERC (8 notes). To keep them, name the drum lanes in place of KIT`
4. `song bars 2 to 3, section "A": all lanes are silent for 4.0 seconds; LEAD plays next. A silence over 2 seconds is held later, unless a # line says stop, rest, break, gap, hole or silence and it is 4 seconds at most`
5. `not used in any section`

## Assumptions

- Charts keep their meaning; the feature needs no new chart version and doesn't wait for MG-4586.
- MG-4576 may join first. Then it has made the place and the list of warnings already, and this feature uses them. MG-4577 joins after both.
- For the word order: place first, as Music asked. MG-4024 puts it last, because MGL messages already begin with file and line.
- Two more warnings that Music saw (a drum row shorter than its bar; a swell to a low level) aren't in the ledger's four. They're proposed as a
  follow-up with an id of their own.
- The warning on a drum row that stops inside a bar (MG-4253) keeps its text without a place; it gets the same fields under an id of its own
  (ruling 384).
