# Feature Specification: A drum row that stops in the middle of a bar is filled with rests and named (MG-4253)

**Feature Branch**: `feat/mg-4253-drum-row-fill`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-4253: "A drum row that stops in the middle of a bar is filled with rests and named." `midi-export` refuses a whole
song when one drum row is longer than a bar but doesn't fill whole bars. Research (2026-12-22, build 1996e5c352) found this in 14 of
100 older industrial songs. In 13 of them only rests were missing. In one, a row of 33 steps, the writer had probably miscounted.
Filled with rests, all 14 were exported.

## Clarifications

### Session 2026-12-22

No person was asked. Each answer is the careful and reversible default, or the lead's ruling where named.

- Q: Is a row that is one step short of whole bars pointed out as a possible miscount too? → A: No. A missing dot at the end is the
  common harmless case; only one step too many moves the hits after it (FR-004).
- Q: Does a filled row hold the song in the factory? → A: No. Research's 14 songs were all right after filling. A person decides with the
  warning in view (FR-008).
- Q: May joining several replies accept such a row? → A: No, the lead's ruling: joins are as strict as before (FR-012).
- Q: Which rule applies when an archived song is proved again? → A: The one its record names, the lead's ruling. The record of a chart with
  a filled row names the new version of the check's rules; every other record keeps the version it always had (FR-006, FR-013).
- Q: May a rebuild of a stored song fill such a row? → A: The lead's ruling: only for a song from one reply, with the warning in full. For
  several replies, or when the record doesn't say, the strict reading stays (FR-016).
- Q: Are songs that were held before this feature released by themselves? → A: No. A person posts the stored reply again; nothing is
  sent (FR-013, FR-015).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One short drum row doesn't cost the whole song (Priority: P1)

A person has paid for a song. In one pattern the snare row has 36 steps, and a bar has 16. Today the export stops at that row and writes
no MIDI. A row of 12 steps is accepted, though, and its missing steps are rests. From now on the longer row is treated the same way: the
missing steps are rests, the MIDI is written, and the person is told which line was filled.

**Why this priority**: a finished, paid song is lost because of a few missing dots.

**Independent Test**: export a made-up song with a 36-step row and the same song with that row filled with dots, and compare the MIDI
files.

**Acceptance Scenarios**:

1. **Given** a 4/4 song with a snare row of 36 steps, **When** it is exported, **Then** the MIDI has the same bytes as the export of the
   song with the row filled with dots to 48 steps, and the output has a warning with its code, the line, 36 steps and a bar of 16.
2. **Given** a 7/8 song with a row of 46 steps, **When** it is exported, **Then** the same holds with a bar of 14 and 56 steps.
3. **Given** either song in the funk or in the industrial dialect, and with or without a version line at the top, **When** it is
   exported, **Then** the outcome is the same.
4. **Given** a song without such a row, **When** it is exported, **Then** its MIDI and its messages are what they were before.

---

### User Story 2 - A possible miscount is pointed out (Priority: P1)

A row of 33 steps is one step longer than two bars. The writer may have counted wrong, so that the hits sit in the wrong places. The song
is exported all the same, but the person should look at this row before the others.

**Why this priority**: without the hint a wrong rhythm would pass as a harmless filling.

**Independent Test**: export a made-up song with a 33-step row and read the warning.

**Acceptance Scenarios**:

1. **Given** a 4/4 song with a row of 33 steps, **When** it is exported, **Then** the warning also says "1 step over", and the MIDI is that
   of the row filled with dots to 48 steps.
2. **Given** a row of 36 steps, **When** the song is exported, **Then** the warning doesn't say "1 step over".

---

### User Story 3 - The warning stays with the song (Priority: P2)

The person who looks at the song later did not see the output of the export. The warning is therefore kept in the song's record, stands in
the index of the delivered songs, and is shown in the studio's song list and notes.

**Why this priority**: nobody can check a filled row that nobody knows about.

**Independent Test**: take a made-up reply through `factory post` and `factory deliver`, and look at the record, the index and the studio's
song page.

**Acceptance Scenarios**:

1. **Given** a reply with a 36-step row, **When** it is posted, **Then** the song isn't held for this row, and its record lists the
   warning with code, line, steps and bar length.
2. **Given** that song, **When** it is delivered with an index, **Then** the note in its index row says how many drum rows were filled and
   names the first.
3. **Given** that song, **When** the studio's song page is opened, **Then** the song's row says how many drum rows were filled, and
   selecting the song shows each warning.
4. **Given** that song, **When** its stored reply is compared with the reply that came in, **Then** they are equal byte for byte.
5. **Given** a person who exports with `--strict-warnings`, **When** the song has such a row, **Then** the export is refused and nothing is
   written.
6. **Given** a chart with a 20-step kick row, **When** `kick-lock` locks its bass to the kick, **Then** the written song has the same bytes
   as that of the chart with the row filled with dots, and the output has the same warning as the export's.
7. **Given** a chart with a 36-step row, **When** it is read or changed by one of the other commands of FR-006, **Then** each of them names
   the row once, and names nothing for the chart with the row filled with dots.
8. **Given** a song that an AI writes from one sentence, with a 20-step row, **When** the answer arrives, **Then** the song is kept
   without a repair request, and the window lists the warning beside the brief comparison, before the person decides.

---

### User Story 4 - What was decided before stays decided (Priority: P1)

Two older rules used the refusal as evidence. A song that came in several replies is joined only when nothing suggests lost text, and a
drum row that stops mid-bar at such a place suggests exactly that. An archived song that is proved again must get the verdict it was
archived with.

**Why this priority**: otherwise a row damaged by joining would be filled with silence and pass as finished, and old records would seem
wrong.

**Independent Test**: run the join cases with such a row and prove an archived song with such a row again, and compare with the results of
a build from before the change.

**Acceptance Scenarios**:

1. **Given** two replies whose joined text has a drum row that stops mid-bar, **When** they are joined, **Then** the song is held with the
   same reason, word for word, as before this feature.
2. **Given** a cut inside a line, with two possible readings of which one has such a row, **When** the readings are compared, **Then** the
   decision is the same as before this feature.
3. **Given** a song that was archived as held because of such a row, **When** it is proved again, **Then** the verdict is the archived one
   and the proof reports no difference.
4. **Given** a song posted after this feature with a filled row, **When** it is proved again, **Then** the proof reports no difference
   either.

5. **Given** a song from one reply with a filled row, **When** a person rebuilds its MIDI from the stored chart, **Then** the MIDI is
   written and the warning names line, steps, pattern and sections.
6. **Given** a song from several replies, or a record that doesn't say how many there were, **When** a person rebuilds such a chart,
   **Then** it is refused as before this feature, the message says which of the two it is, and nothing is written.

### Edge Cases

- The row ends in rests: 33 steps of which the last is a rest. The pattern still gets the length of the filled row (3 bars), so that it
  repeats at the same places.
- The pattern's steps are finer than sixteenths, for example half of them: the bar length in the warning is counted in the pattern's own
  steps (32), and the filled row has the length of whole bars of those steps. Today such a row could count one bar less when its extra
  steps are rests; the filled row decides.
- A step size that was rounded when written, such as 1.3333 or 0.333: a bar that comes to within a twentieth of a step of a whole number
  of steps has that number (12 and 48 here). A row of 24 steps at 1.3333 has whole bars: it is not filled, and there is no warning.
- A step size that doesn't divide a bar, such as 0.75: the text gives the bar length with its fraction and says "filled with rests" without
  a number.
- Several rows of one song: each row gets its own warning.
- A row longer than 64 bars is still refused, as is a row with a wrong letter.
- G, M, S and A lines that don't fill whole bars are still refused; only drum rows have a filling that is always silence.
- A reply that breaks off has no end line and is still held for that reason.
- `--legacy-reader`: the row is a warning there too and is no longer counted among the tolerated errors.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A drum row that is longer than one bar and doesn't fill whole bars MUST be read as if dots followed it to the end of its
  last bar. The length of a bar comes from the pattern's own metre and step size.
- **FR-002**: The MIDI of a song with such a row MUST be equal, byte for byte, to the MIDI of the same song with the row filled with dots.
- **FR-003**: Each such row MUST give one warning with the code `chart.count.bar_steps`. Its text MUST name the line, the steps found, the
  steps of a bar, the number of rests added and the bars reached.
- **FR-004**: When the row has exactly one step more than whole bars, the text MUST also say "1 step over" and that this may be a miscount.
- **FR-005**: The rule MUST be the same in the funk and the industrial dialect and in every chart version.
- **FR-006**: Every place that refuses a chart only for its errors MUST accept such a row, and MUST name it (FR-017). These are all of them:
  - `midi-export`, `kick-lock`, `chart lint`, `chart check --identity`, `chart-extract`, `chart-write`, `chart-morph`, `chart-replace`,
    `target`, `suggest` (also its batches);
  - `studio chart check`, `studio chart patch`;
  - the tools for AI clients that check, export, extract, write, morph, patch or compare a chart;
  - the format preview (`studio chart format` and its tool for AI clients) and the refresh of a chart from its score: they list the row among
    their findings;
  - the song factory, for a song from one reply (FR-012 has the rule for several, FR-016 the rule for rebuilds);
  - the song that an AI writes from one sentence (FR-018).

  A check MUST name its rules by a new version when, and only when, the chart has a row that was refused before and is accepted
  now.
- **FR-007**: `midi-export --strict-warnings` MUST refuse such a song and write nothing, as for every other warning.
- **FR-008**: `factory post` MUST NOT hold a song for such a row. It MUST list each warning in the attempt's record and in the song's event
  log and print it. A record of a song without such a row MUST keep its bytes.
- **FR-009**: `factory deliver` MUST add to the note of the index row how many drum rows were filled, with line, steps and bar length of
  the first. Other songs' notes MUST stay as they are.
- **FR-010**: The studio's song page MUST say in the song's row how many drum rows were filled and MUST list each warning when the song is
  selected, whatever the song's state.
- **FR-011**: The reply MUST be stored exactly as it came in. The filling happens only while reading.
- **FR-012**: Joining several replies MUST be as strict as before: the outcome and the reason of every join MUST be the same as before this
  feature. A song from several replies that has such a row is also held when it is posted, as before, and so are its later attempts and
  every attempt of the kind `join`.
- **FR-013**: Proving an archived song again MUST use the reading rule its record was made with, so that a song archived before this
  feature keeps its verdict and a later one keeps its own.
- **FR-014**: The chart reference and the command reference MUST describe the filling, the warning and where it is shown.
- **FR-015**: No step of this feature contacts a model or provider, and nothing is sent again.
- **FR-016**: `factory rebuild` and the studio's rebuild MUST accept such a row only in a song from one reply. The warning MUST be printed
  (in the studio: shown in the status and kept in the notes field), MUST name the pattern and the sections where the row is heard, and
  MUST be kept in the rebuild's event. For a song from several replies, and when the record doesn't say how many replies there were, the
  rebuild MUST be refused as before and the message MUST give that reason. A record says "one reply" when its first attempt was posted
  with a filled row; older records didn't mark songs from several replies, so they don't say it.
- **FR-017**: A command MUST print the warning of FR-003 on the error output, as `midi-export` does; a command that reads two charts MUST also
  say which one it means. The JSON results of the AI clients' tools and of `chart-extract`, `chart-write`, `chart-morph`,
  `chart-replace`, `chart check --identity` and `studio chart patch` MUST list the warnings. The exit code, the score and the verdict MUST NOT depend on the
  warning. Without such a row, output and result MUST keep their bytes.
- **FR-018**: A repair by an AI is asked for only when a chart has errors. Such a row is no longer an error, so it MUST NOT cause a repair
  request, and a chart that has only such rows has nothing to repair. The sentence window MUST list the warning of each filled row of the
  song that would be kept.
- **FR-019**: The library function that saves a whole edited chart text over a kept chart song (`commitChartEdit`; no window or command calls it
  today) MUST go on refusing a text that brings a new such row, and nothing is saved; a song that has the row already takes other changes.
  `studio chart patch` (FR-006) and an applied AI edit take the row and name it. (Changed 2026-12-30: the first wording also kept the refusal for an AI's edit of a section, an AI's global
  change and an AI's new song in the AI panel. MG-4260 replaced that: there only errors refuse, and the new row is named before Apply.) `chart analyze`, which never refused a chart for its errors, counts the row among its
  findings, as before. A parent chart that only gives a new part its key, chords and length
  (`--fit-parent`) is neither written nor shown, so nothing is said about its rows.

### Key Entities

- **Filled drum row**: a line of the chart with the steps found, the steps of a bar, the rests added and the bars reached.
- **Remark of an attempt**: code, line and text of a warning that doesn't hold the song; kept in the record of the attempt.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Of made-up songs in both dialects with one such row (36 and 33 steps in 4/4, 46 in 7/8), all are exported (before: none),
  each with MIDI equal to that of the filled row.
- **SC-002**: For each of them the person finds the line and the two step counts in four places: the output, the record, the index and the
  studio.
- **SC-003**: Songs without such a row give the same MIDI as before, byte for byte, and neither their messages nor their records name a
  filled row: no warning is counted or printed, and the song's record has no remark. (Reworded 2027-01-01 to what the tests compare: the
  MIDI with hashes of the build before the feature, the messages and the record with the made-up song that has no such row. Messages and
  records were never compared as a whole with that older build.) The one exception is a row
  that was refused only because its step size was rounded (see Edge Cases): it is now read as whole bars.
- **SC-004**: All join cases and all proofs of archived songs give the results they gave before.
- **SC-005**: Each command and tool of FR-006 names the row of a made-up chart, and none of them names a row that was filled with dots.

### Coverage of the ledger acceptance

AC-1 by US1 (FR-001 to FR-003), AC-2 by US2 (FR-004), AC-3 by US3 and FR-007 to FR-010, AC-4 by US1 scenarios 3 and 4 and FR-005, AC-5 by
US3 scenario 4 and FR-011. The lead's added point, that joins stay as strict as before and archived songs keep their verdict, is US4 (FR-012, FR-013). The later ruling on rebuilds is US4
scenarios 5 and 6 (FR-016). The other commands that accept such a chart are US3 scenarios 6 to 8 (FR-006, FR-017, FR-018).

## Assumptions

- Research's 14 songs are not used here. The tests use made-up songs.
- The code of the warning is the code of today's error, because both name the same finding. Only its severity changes.
- The other text format of the studio, the song sheet read by the import, already accepts such a row with a remark and isn't changed.
- `target` counted such a row as a reading error, which failed the song. It is scored now, with the warning. Verdicts that were written
  down before stay as they are.
- An archived delivery whose record names no rule version is proved with the rule from before this feature.
