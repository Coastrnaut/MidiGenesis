# Feature Specification: When two hits of one drum meet at one place, the louder one stays

**Feature Branch**: `feat/mg-4221-louder-hit` (the spec came from `feat/mg-4221-louder-hit-stays` 77916136e4)

**Created**: 2026-12-23

**Status**: Draft. Research ruled on 2026-12-23 (see Clarifications), so the earlier blocker is gone.

**Input**: Ledger MG-4221 (research, 2026-12-22): "soundingGroups in src/mgl/chart_smf.cpp sorts by start after the small
random timing shift and keeps the later hit, so a soft hit can replace a loud one: 26 snare hits in 10 of 520 finished
songs. Repeated by research on build 1996e5c352, 2026-12-22 (docs/lab/research-review-audit/song-faults-all.md on
research/paper)". Acceptance: AC-1 under a new chart version or setting, two hits of the same drum on the same written
step leave the louder one, in either order of the lines and for any SEED [planted: today's rule]; AC-2 every existing
chart keeps its MIDI bytes without that setting; AC-3 chart check remarks each step where a softer hit replaced a
louder one, for existing charts too, with the lines of both hits; AC-4 song sheets and frozen hashes stay as they are;
the new setting is used only when Music asks for it.

## Clarifications

### Session 2026-12-23

Nobody was asked. The first four answers are research's ruling (docs/lab/research-review-audit/mg4221-ruling.md on
research/paper, 3c17bc53e8); the fifth holds the documented defaults, which can be changed later.

- Q: How severe is the remark on existing charts? → A: A note, never a warning or an error. `accepted`, the counts of errors
  and warnings, the exit codes, `midi-export: warnings=` and `--strict-warnings` stay as they are for every existing chart.
  The check's rules get new versions; stored check results are not rewritten. The CHART reading never reads the remark.
- Q: What names the new behaviour? → A: A header line of its own in the chart, `HITS louder`. It is no new chart version, no
  build option and no command option. It changes one thing and works in every chart version. It goes into no song sheet
  before the owner has approved a new text.
- Q: When do two hits meet? → A: When they strike the same drum of the same drum lane and their place is the same after swing
  and `late=`, but before the random timing shift. Two rows with different `late=` are a wanted flam and both sound. Only
  drum lanes; melody lanes stay as they are. `N` lines are ordinary pattern hits here.
- Q: Who stays? → A: The loudest, with its own length. At equal loudness one stays by a fixed rule that does not depend on
  SEED. A note of a TAKE always stays, also when the other hit is louder; the pattern hit gives way and the remark names both.
- Q: Which defaults fill the rest? → A: (1) Loudness is the written loudness, after `vel=` and `fade=` and before the small
  random spread, so SEED never decides. (2) At equal loudness the hit placed first in the section's order stays. (3) A place
  is a tick, rounded down and never before the song's start, as the program places notes. (4) `HITS` is read only before the
  first `PAT` or `SECTION`, as `CHART` is; any other word than `louder` is an error. (5) The remark appears in the chart
  check's result; `midi-export` prints nothing new. (6) One remark per pair of lines and drum, listing every step. (7) The
  remark does not name `HITS louder`, since no text may ask for that line yet.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The louder hit stays when the chart asks for it (Priority: P1)

A writer has two rows that strike the same drum at the same place, one loud and one soft (for example a snare accent row
and a ghost-note row). With the header line `HITS louder`, the song keeps the loud hit, whatever the order of the rows and
whatever the SEED's small timing shift.

**Why this priority**: the reported fault: an accent the writer asked for is lost to a ghost note in 26 snare hits of
10 finished songs.

**Independent Test**: one made-up chart with a loud and a soft snare at one place, built for 20 SEEDs and both row orders
with the line; each MIDI holds the loud hit there, once.

**Acceptance Scenarios**:

1. **Given** a made-up chart with a loud (120) and a soft (40) snare at the same place and the line `HITS louder`, **When** it
   is built for 20 SEEDs, **Then** every MIDI sounds that place once, with the loud hit's loudness (120 within the small spread).
2. **Given** the same chart with the two rows in the other order, **When** it is built, **Then** the loud hit stays too.
3. **Given** two hits of equal written loudness and different lengths, **When** the chart is built for 20 SEEDs, **Then** the same one of the two
   stays each time.
4. **Given** the soft row has `late=20`, **When** the chart is built with the line, **Then** both hits sound.
5. **Given** a soft TAKE note and a loud pattern hit at the same place, **When** the chart is built with the line for 20
   SEEDs, **Then** the TAKE note stays with its exact start, length and loudness, and the pattern hit is gone.
6. **Given** two notes of the same pitch at the same place on a bass lane, **When** the chart is built with and without the
   line, **Then** the MIDI is the same.
7. **Given** `HITS softer`, **When** the chart is checked, **Then** it is refused with an error that names `louder` (FR-001).
8. **Given** a reply in several parts whose first part has `HITS louder` above `SONG`, **When** the parts are joined, **Then** the line
   is in the joined chart (FR-010).

---

### User Story 2 - Existing charts and records stay as they are (Priority: P1)

Every chart without the line gives the same MIDI bytes as the program before this feature, so recorded hashes, song sheets
and frozen records stay valid, and no metric that reads a chart changes for it.

**Why this priority**: every recorded MIDI hash and the locked CHART reading depend on the notes the program writes.

**Independent Test**: every chart fixture and the made-up meeting charts, built without the line, give the MIDI hashes that
the program before this feature wrote.

**Acceptance Scenarios**:

1. **Given** any existing chart, **When** it is built, **Then** its MIDI bytes equal those of the program before this feature.
2. **Given** any existing chart, **When** it is checked, **Then** `accepted` and the counts of errors and warnings are as before.
3. **Given** a song record made under any older version of the check's rules, **When** it is proved again, **Then** it is
   proved by its own version without a difference.
4. **Given** the song sheets and the request texts, **When** this feature lands, **Then** they are unchanged.

---

### User Story 3 - The check names where a soft hit replaced a loud one (Priority: P2)

A person who reads a chart's check sees each step where a softer hit stayed and a louder one was lost, with the lines of
both hits, also for charts written before this feature.

**Why this priority**: the loss is silent today; the remark helps with all existing charts, but changes no song.

**Independent Test**: the check of the made-up chart without the line, for a SEED where the soft hit stays, lists the step
and both lines; the number of steps equals the number of loud hits missing in the MIDI of the same SEED.

**Acceptance Scenarios**:

1. **Given** the made-up chart without the line and a SEED where the soft hit stays, **When** the chart is checked, **Then**
   one note names the lane, the drum, the section, bar and step, and the lines and loudness of both hits.
2. **Given** a SEED where the loud hit stays at every step, **When** it is checked, **Then** there is no such note.
3. **Given** the chart with `HITS louder` and no TAKE, **When** it is checked for any SEED, **Then** there is no such note.
4. **Given** a TAKE note that stays although the pattern hit there is louder, **When** the chart is checked, **Then** the note
   names both lines and says that a TAKE note always stays.

### Edge Cases

- More than two hits of one drum at a place: the loudest stays with the line; the remark names the line of every louder lost hit.
- A pattern repeated over bars or sections: each sounding step counts once.
- Hits pushed before the song's start by `late=` all sound at its start, so there they meet.
- Two hits in different sections at the same place (`late=` moves one over the section line) meet as any others.
- Hits of different drums at one place are never merged.
- Hits close together but not at the same place (for example `late=5`, 6 ticks apart) do not meet: today's rule stays there,
  with the line too. Then a hit can still be lost to one that follows within 9 ticks. Reported to the lead as an open point.
- `HITS` with another word, or with none: an error on that line, and no MIDI is written. The line twice counts once.
- `HITS louder` after the first `PAT` or `SECTION`: read as any unknown line there, as before this feature.
- A program from before this feature stops at the line with an error and writes no MIDI (research tried it on 1996e5c352 and
  on the locked CHART copy): such a song is "not measured" there, never misread.
- Today a chart is refused when the random shift moves a pattern hit into a TAKE note of the same drum (11 of 20 SEEDs of the
  made-up chart). Without the line that stays; with the line the pattern hit gives way first, so the chart builds for every SEED.
- The metal and impact lanes of an industrial `ANVIL` are no drum lanes and stay as they are.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The chart format MUST read the header line `HITS louder` in both dialects and in every chart version, before the
  first `PAT` or `SECTION`. Another word MUST be refused with an error that names the known one.
- **FR-002**: With the line, of the hits of one drum of one drum lane that have the same place after swing and `late=` and
  before the random shift, only the one with the highest written loudness MUST stay, with its own length, for every row order
  and SEED. At equal written loudness the hit placed first MUST stay.
- **FR-003**: With the line, a TAKE note MUST always stay as written, and every pattern hit that meets it MUST give way.
- **FR-004**: With the line, everything else MUST stay as without it: the random draws, the other notes, the melody lanes, the
  controllers, and hits that do not meet.
- **FR-005**: Without the line, every chart's MIDI bytes MUST equal those of the program before this feature.
- **FR-006**: The chart check MUST give a note (`chart.note.louder_hit_lost`) for each drum, louder lost line and staying line
  where a softer hit stayed at a place and a louder one is not in the MIDI. It MUST list each such step (section, bar, step, both
  loudness values) for the chart's own SEED, with or without the line.
- **FR-007**: The note MUST NOT change `accepted`, the counts of errors and warnings, an exit code, `midi-export: warnings=` or
  the `--strict-warnings` result, and no metric result of an existing chart may change. On a CHART 1 chart the note stays out of
  `raw_notes` and `source_notes` of `studio chart check-corpus`, as MG-4187's do, so a recorded table keeps its bytes; its
  `marks_notes` counts it. The CHART never reads the note. The same rules hold for the planned remark on a skipped LAYER (MG-4187).
- **FR-008**: The check's rules MUST get new versions for every chart version, with and without a filled drum row. A record
  under each older version MUST be proved by that version: without this note, and with `HITS` read as the unknown line it was.
  An unknown version MUST be refused by name. Stored results MUST NOT be rewritten.
- **FR-009**: Song sheets, request texts and frozen hashes MUST NOT change, and no text of the program MUST ask for the line.
  One exception, by FR-001: the error for a wrong word on a `HITS` line names the known one ("unknown option 'softer' on the
  HITS line (known: louder)"). The repair request sends a refused chart's errors to the AI, so an AI that wrote a `HITS`
  line itself can read the word there. Nothing sent to an AI asks for `HITS louder`: no sheet, prompt or request names it,
  and an AI sees the error only after writing such a line.
- **FR-010**: Joining the parts of a reply MUST keep a `HITS louder` line, and a `CHART` line above it, that stand before `SONG`.

### Key Entities

- **Place**: the tick of a hit after swing and `late=`, before the random shift, never before the song's start.
- **Meeting hits**: two or more hits of one drum of one drum lane at one place.
- **Written loudness**: a hit's loudness after `vel=` and `fade=`, before the small random spread.
- **`HITS louder`**: the header line that asks for the new behaviour.
- **Lost louder hit**: a hit that is not in the MIDI while a softer one at its place is.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the line, 20 SEEDs times 2 row orders keep the loud hit at every step (100%); with today's rule planted the
  test fails.
- **SC-002**: With `late=20` on one row, both hits sound at every step for 20 SEEDs.
- **SC-003**: A soft TAKE note against a loud pattern hit stays unchanged for 20 SEEDs.
- **SC-004**: Without the line, 100% of the chart fixtures and of the made-up meeting charts keep the MIDI hashes written by
  the program before this feature, and `accepted`, errors and warnings are equal for every chart fixture and on the archive
  of finished songs. `check-corpus` counts for every CHART 1 fixture the notes it counted before MG-4187.
- **SC-005**: For 20 SEEDs the steps listed by the note equal the loud hits missing in the MIDI of the same SEED (0 differences).
- **SC-006**: A record under each of the 12 older and 6 new rules versions is proved again without a difference.
- **SC-007**: No song sheet, request text or frozen hash changes (byte comparison).
- **SC-008**: Every joined reply of the test whose first part has `HITS louder` and a `CHART` line above `SONG` keeps both lines in the
  joined chart (100%).

## Assumptions

- Research's count (26 snare hits in 10 of 520 songs, lost by at least 20; 125 written notes missing in all) is research's;
  the note counts any difference and so will find more.
- The archive comparison of SC-004 needs real songs. It is run outside the repository with the built program, and only counts are kept.
- "Same written step" in the ledger's AC-1 is read as research's "same place after swing and `late=`".
- The locked CHART r2 cannot read a song with the line; it is reported there as "not measured". Nobody removes the line or takes another
  program to get a value. Changing the lock is a separate decision.
- A chart refused by chance when a TAKE note meets a same-pitch note after it (research's second ruling) is MG-4301's, not this feature's.
- Base: MG-4187 at its merged tip (rules versions up to `/15`; merged here at 1d05aa6fd3); this feature reaches main only after
  MG-4187 or together with it.
