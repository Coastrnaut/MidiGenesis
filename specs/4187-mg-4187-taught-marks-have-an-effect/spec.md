# Feature Specification: Every taught chart mark has an effect or a remark

**Feature Branch**: `feat/mg-4187-4188-chart-marks` (spec folder `specs/4187-mg-4187-taught-marks-have-an-effect`)

**Created**: 2026-12-23

**Status**: Draft

**Input**: User description: ledger row MG-4187, "Every chart mark the song instructions teach has an effect in the format they
ask for", with research R30 (docs/lab/research-review-audit/sheet-marks-audit.md on research/paper 0f0beba2be, section "Program
faults"): seven places where a written MG Chart instruction changes nothing in the MIDI while the chart check says the chart is
accepted with no finding. Wanted: a remark for each, with no note changed.

## Clarifications

### Session 2026-12-23

Nobody was asked (autonomous run); each answer is the recommended default and can be changed later.

- Q: How severe are the remarks? → A: Notes, all seven (lead's decision 1 of 23 December, after research's MG-4221 ruling: a
  new remark on existing charts is a note, never a warning or an error). `chart.velocity.not_carried` stays a warning only where
  main gives it (a later M line without `@`); the late-`@` line gets a note of its own, `chart.velocity.late_at`. For every
  existing chart the acceptance, the counts of errors and warnings, the exit codes and the `--strict-warnings` result stay as
  they are. (Replaces the first answer of this session: the five no-effect remarks were warnings.)
- Q: Do the remarks count as "unplayed authored controls" (the export summary's count and `chart lint`, MG-3742)? → A: No; they
  are notes, and that list counts warnings only (it stays as on main). (Replaces the first answer: they joined the list.)
- Q: Which rules versions change? → A: The finding list changes, so all of them (lead's decision 2 of 23 December). One table of
  twelve versions, each with its chart version, whether a drum row is filled (MG-4253) and whether MG-4187's notes are made:
  before MG-4187 `/3`, `/4`, `/6` and, with a filled row, `/7`, `/8`, `/9`; with MG-4187 `/10`, `/11`, `/12` and, with a
  filled row, `/13`, `/14`, `/15`. A record is re-proved by its own version; an id this build does not know is refused by
  name, never read as the newest. Built on MG-4253 (round2/factory-2 35f57f9111). (Replaces the first answer: `/7` to `/9`,
  which MG-4253 already uses for filled rows.)
- Q: What does the LAYER note name? → A: The LAYER's line, the section and the use that leaves it out (its pattern, line and
  bars): one use on the lane, even a short stab, leaves the layer out of the whole section (lead's decision 3: MG-4268's LAYER
  case, research's count of 700 songs, is done here; MG-4268's other four cases stay there).
- Q: Is the KIT-over remark one per KIT use or one per removed pattern? → A: One per KIT use with `over`, listing each removed
  pattern with its lane and the number of its notes removed.
- Q: Which dialect does the taught-mark comparison use? → A: Funk, the dialect of the song sheet R30 read; a mark that also exists
  in industrial charts is not compared there.
- Q: Which rules does `studio chart check-corpus` name when its rows were checked under different versions? → A: The ones
  actually used (lead's ruling of 23 December): each table row names the id its own check used, so a CHART 2 or CHART 3 row never
  shows a version-1 or a filled id. In the JSON, `rules` is that id when every row used one; a mix of plain and filled rows of one
  chart version gives that version's filled id and no new field, so such an answer keeps exactly today's bytes apart from the
  version ids (lead's answer 1: Music's scripts and research's saved reports compare such answers); only rows of several chart
  versions give `mixed` and a new list `rules_used` naming each id that occurs, in the table's order (oldest first). No script
  in the repository reads the field; the command reference's output
  schema gains `rules_used`.

## User Scenarios & Testing *(mandatory)*

The people here are the songwriter (a person or a model) who writes an MG Chart text from the song sheet, and the person who
reads the check before a song is filed. Today, seven kinds of written instruction do nothing, and nothing says so: the writer
believes the song has hand drums, softer copies or a swing that it does not have.

### User Story 1 - A KIT "over" that also silences the hand drums is named (Priority: P1)

A writer places a CONGA or PERC pattern in a section and then, lower in the same section, a KIT pattern with `over`. The KIT
`over` clears all seven funk drum lanes in its bars, the hand drums too, so the CONGA and PERC notes above it are gone. The check
names this: which line, which patterns, which lanes and how many notes are removed. Whether `over` should clear the hand drums is
an open question of the format: the remark only names what happens today.

**Why this priority**: it is the largest case (research counted 67 finished songs and about 3,850 of 42,273 hand-drum notes).

**Independent Test**: check a small made-up chart with a CONGA pattern and then a KIT pattern with `over` in one section; the
check lists the remark, the chart stays accepted, and the exported MIDI bytes are the same as before this feature.

**Acceptance Scenarios**:

1. **Given** a funk chart whose section uses a CONGA pattern and then a KIT pattern with `over` over the same bars, **When** the
   person runs `midigenesis_ws studio chart check <chart> --dialect funk --json`, **Then** the findings hold one remark that
   names the KIT use's line, the CONGA pattern, the lane CONGA and the number of its notes removed, and `accepted` is true.
2. **Given** the same chart with the KIT pattern placed first and the CONGA pattern after it, **When** it is checked, **Then**
   there is no such remark (the hand drums play).
3. **Given** a KIT `over` that replaces only another KIT pattern, **When** it is checked, **Then** there is no such remark.

---

### User Story 2 - A mark or option that does nothing is named (Priority: P2)

A writer uses a mark or option the song sheet teaches in a place where it does nothing: `!` (louder) or `'` (short) on an N
line; `len=` on a pattern that has only M lines or only drum rows; `vel=` or `len=` on a copy of a pattern that adds no lines of
its own (the copied notes keep their loudness and length); SWING in a compound metre (6/8, 9/8, 12/8), where no swing is played;
an M line whose own `@` stands later in the line, so its first notes play at 100 after an earlier `@` lower than 100. The check
names each with its line, says that it has no effect, and says what to write instead.

**Why this priority**: each is a silent instruction the writer cannot see in the check; together they cover the remaining
"silent" findings of R30 apart from LAYER.

**Independent Test**: check one small made-up chart per case; each gives its remark, stays accepted, and its MIDI bytes are
unchanged.

**Acceptance Scenarios**:

1. **Given** an N line `N 1:2:C4!:80` (or with `'`), **When** it is checked, **Then** a note names the line and says that `!`
   and `'` do nothing on N lines and that the loudness and the length are written in the N line's own fields.
2. **Given** `PAT m SYNB len=0.5` with only M lines, or `PAT d KIT len=0.5` with only drum rows, **When** it is checked, **Then**
   a note names the PAT line and says that `len=` reaches only G hits and S lines.
3. **Given** `PAT b = a vel=-8` (or `len=0.5`) with no lines of its own, **When** it is checked, **Then** a note names the copy
   and says that the copied notes keep their loudness (length), and that `vel=` in the section's use reaches them.
4. **Given** `METRE 6/8` and a SWING line (song or section), **When** it is checked, **Then** a note says that swing is not
   played in 6/8, 9/8 or 12/8.
5. **Given** a pattern with `M @60 C4 1 D4 1` followed by `M C4 1 D4 1 @60 E4 1`, **When** it is checked, **Then** the note
   `chart.velocity.late_at` lists the second line and names the earlier `@`; the warning `chart.velocity.not_carried` lists
   only lines without `@`, as on main.
6. **Given** each case's chart without the mark or option, **When** it is checked, **Then** there is no such note.
7. **Given** every chart of the test data, **When** it is checked with and without MG-4187's notes, **Then** the acceptance, the
   counts of errors and warnings, the unplayed authored controls and the `--strict-warnings` exit code are the same.
8. **Given** a song record that names an unknown rules version, **When** it is proved again, **Then** it is refused with that id.
9. **Given** a corpus with CHART 1 and CHART 3 rows, **When** check-corpus runs, **Then** each row names its own version and `rules`
   is `mixed`.

---

### User Story 3 - A LAYER skipped in a section is named (Priority: P2)

A writer adds a LAYER (a lane derived from another lane for whole sections). In a section where any pattern already plays on the
target lane, even one note, the LAYER is left out there. The check names the LAYER's line, the section and the use that keeps it
out (pattern, line, bars).

**Why this priority**: rare in finished songs (research found one section), but silent today.

**Independent Test**: a chart with a LAYER into SAX and a section that also uses a SAX pattern; the check names it, the chart stays
accepted and the MIDI is unchanged.

**Acceptance Scenarios**:

1. **Given** a LAYER into a lane and a section that uses a pattern on that lane, **When** it is checked, **Then** a note names the
   LAYER's line, the section and the use on the lane (its pattern, line and bars), and says that one use leaves the layer out
   of the whole section.
2. **Given** the same chart without that pattern, **When** it is checked, **Then** there is no such note and the LAYER plays.
3. **Given** a section that uses a pattern on the LAYER's target lane but none on its source lane, **When** it is checked,
   **Then** there is no such note.

---

### User Story 4 - Each taught mark is compared with and without it (Priority: P3)

A test holds, for each mark and option that SC-003 lists, a small chart with it and one without
it in the format the sheet asks for (no version line today). It fails when the two give the same MIDI and the check gives no
remark for the mark. The marks that work only with `CHART 3` (`'` on G and S lines, an `@` that should last) already have the
warnings `chart.mark.short_ignored` and `chart.velocity.not_carried`, so they pass by their remark until research changes the
sheet (ledger AC-2). The ten marks that SC-003 leaves out are named there with the reason.

**Why this priority**: it keeps every future mark honest, but it needs the remarks of stories 1 to 3 first.

**Independent Test**: run the comparison table; plant a reader that drops the remark for `'` on a G line without `CHART 3`, and
the test fails.

**Acceptance Scenarios**:

1. **Given** the table of taught marks, **When** the test runs, **Then** every row either changes the MIDI or has its remark.
2. **Given** the planted check without the short-mark remark, **When** the test runs, **Then** the G-line `'` row fails.

### Edge Cases

- A KIT `over` limited to steps (`4:13-16 kit over`) removes hand-drum notes only in those steps: the count is of the notes really
  removed, and no remark comes when none are.
- A KIT `over` whose own pattern plays CONGA: the CONGA notes above are still removed and named; the remark says which pattern
  removed them.
- A copy that adds lines of its own: its new lines get `vel=` and `len=`, so there is no copy remark (only copies without lines).
- `len=` on a pattern that has M lines and G lines: `len=` reaches the G hits, so there is no remark.
- SWING in 3/4, 5/4, 7/8 and 3/8+4/8 plays: no remark there.
- A CHART 3 chart: the remarks of stories 1 to 3 describe behaviour that CHART 3 keeps (research tested both), so they appear in
  CHART 3 charts too; `@` carries on in CHART 3, so story 2's `@` case is version 1 and 2 only, as `chart.velocity.not_carried` is.
- A chart that is refused for another reason: the remarks are added only where the reader read the line (as for the existing
  reader diagnostics).
- Industrial charts: there are no CONGA or PERC lanes, but a KIT `over` clears the industrial drum lanes (MACH and the
  others) in the same way, so story 1 applies to patterns of their own there too; swing is read there only in CHART 3, so the
  swing note applies to industrial CHART 3 charts only; the N-line, `len=`, copy, LAYER and `@` remarks apply to both dialects.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The chart check MUST name every KIT use with `over` that removes notes of a pattern on a lane of its own (a pattern
  whose lane is one of the drum lanes KIT covers but is not KIT itself; in funk: KICK, SNARE, HATS, CYM, TOMS, CONGA, PERC) placed
  above it in the section, in one note per KIT use: the use's line, each removed pattern with its lane, and the number of its notes
  removed. A use that removes none of them gets no note.
- **FR-002**: The chart check MUST note each N line that carries `!` or `'` on a note: both do nothing there.
- **FR-003**: The chart check MUST note a PAT with `len=` that has at least one note line and whose note lines are only M lines,
  only drum rows, N lines, A lines (industrial), or a mix of them (no G or S line): `len=` reaches only G hits and S lines;
  the other lines carry their own lengths.
- **FR-004**: The chart check MUST note a pattern copy with `vel=` or `len=` that adds no note line (M, G, S, N, industrial A or
  drum row) of its own; CLEAR and comment lines do not count as its own lines. The copied notes keep their loudness and length.
- **FR-005**: The chart check MUST note where swing is asked for and nothing it reaches can swing: a header or section SWING when
  every pattern it reaches is in 6/8, 9/8 or 12/8 (a pattern with its own `swing=` decides for itself and is not counted; a
  header SWING reaches the sections without a SWING of their own), and `swing=` on a PAT whose metre is one of them. No note for
  a swing of 50 (no swing). The note names the metres of the patterns reached.
- **FR-006**: The chart check MUST note (`chart.velocity.late_at`) an M line whose own `@` comes after its first note (a rest
  before the `@` is not a note), when the `@` of the pattern's last earlier M line with an `@` differs from 100 by 10 or more (as
  for lines without `@`). That `@` is the first one on that earlier line, as `chart.velocity.not_carried` reads it on main; the
  note names it and its line ("last @60 on line 4"). So for an earlier line `M @60 C4 8 @90 E4 8` the note names @60, and an
  earlier line `M @100 C4 8 @60 E4 8` gives no note. `chart.velocity.not_carried` stays as on main (lines without `@`).
- **FR-007**: The chart check MUST note each section where a LAYER is left out because a pattern plays on its target lane,
  naming the LAYER's line, the section and the use that leaves it out (pattern, line, bars). It gives no note when the LAYER's
  source lane plays nothing in that section, since then nothing is lost.
- **FR-012**: No remark of FR-001 to FR-007 MAY count as an unplayed authored control (export summary, `chart lint`); that list
  stays as on main.
- **FR-008**: No remark of this feature MAY change a note, a controller, the MIDI bytes or the chart's acceptance: every remark is a
  note, so for every existing chart the acceptance, the counts of errors and warnings, the exit codes and the
  `--strict-warnings` result stay as they are.
- **FR-009**: Each remark MUST have a stable code, start with "line N: ", and say what to write instead where the format has a
  way (as the existing reader diagnostics do); the check's rules versions MUST change, since the finding list changes:
  `mgchart-check/10`, `/11`, `/12` (versions 1, 2, CHART 3) and `/13`, `/14`, `/15` with a filled drum row (MG-4253).
  MG-4221, merged with this feature, adds six versions (`/16` to `/21`) that new checks name; `/10`, `/12` and `/13` in SC-008
  then read `/16`, `/18` and `/19`, and the table has eighteen rows.
- **FR-013**: The rules versions MUST be one table of twelve, each with its id, chart version, whether a drum row is filled and
  whether MG-4187's notes are made (`/3`, `/4`, `/6`, `/7`, `/8`, `/9` before it; `/10` to `/15` with it); whether a version
  fills drum rows MUST be read from that table (true for `/7` to `/9` and `/13` to `/15`, and with MG-4221 for `/19` to `/21`). `factory reprove` MUST re-prove
  a record by its own version (its reading and its notes), and MUST refuse a record whose version this build does not know,
  naming that id, never reading it as the newest; a joined reply held for a cut row re-proves as held and is not rebuilt as a
  song from one reply.
- **FR-014**: `studio chart check-corpus` MUST name the rules each row was checked under in that row, and in its JSON `rules` the
  one id every row used, or for a mix the filled id of the one chart version all rows share, or `mixed` for rows of several chart
  versions; only for rows of several chart versions MUST `rules_used` list each id that occurs, in the table's order. A corpus
  whose rows are all CHART 1 MUST keep the bytes of its table, and its JSON answer too, apart from the version ids and
  `marks_notes`. The table of a CHART 2 or CHART 3 corpus changes when a chart has one of MG-4187's notes: those notes count in
  its `raw_notes` and `source_notes`. Stored tables are not rewritten, and `raw_notes` and `source_notes` are never compared
  between tables made under different rules versions (each row names its version). On a CHART 1 chart the seven notes of MG-4187 do not count in `raw_notes` and `source_notes` (lead, 23 December),
  so a version-1 corpus keeps its table's bytes and SHA-256 (MG-4221's note is treated the same, its FR-007); they stay in the check's own findings and text, and the JSON answer
  names their sum in a field of its own, `marks_notes` (`raw`, `source`), only when there are any. When the raw reply and the
  source of a row are of different chart versions, the row names one id: the source's when only it fills a drum row, else the
  raw reply's (as checked).
- **FR-010**: A test MUST compare each mark and option that SC-003 lists with and without it, in funk charts, and fail when
  neither the MIDI nor the check's findings differ (ledger AC-1). Left out, and named in SC-003 with the reason: `\`, `~`, `/`, `unit=`,
  BEND, SWELL, CC, `up=`, `fade=` and `once`; R30 found that each does what the sheet says, and MG-4187 gives none of them a remark.
- **FR-011**: Approved plans, filed songs and their records MUST stay as they are (ledger AC-3): the remarks appear in checks run
  from now on, and nothing already stored is rewritten.

### Key Entities

- **Remark**: a check finding with a code, the severity note, a line and a message; it describes the chart and changes nothing.
- **Check rules version**: an id `mgchart-check/N` a check result and a song record carry, with its chart version, whether a
  drum row was filled and whether MG-4187's notes were made.
- **Taught mark**: a mark, option or line form the song sheet's format part teaches, with the place it belongs (lane kind, line
  kind, version).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of R30's seven silent cases, written as a small made-up chart, gives its remark, and the same chart without the
  mark gives none (14 checks).
- **SC-002**: For every chart of the tests, the exported MIDI bytes are identical before and after this feature (byte comparison
  with the base revision origin/integ/w1-batch-q 4d1ab6e34c, through its read-only drop build-proto-1996e5c352, whose chart code
  is the same), and every chart accepted before is accepted after.
- **SC-003**: The taught-mark comparison holds one row for each case of R30's format table that MG-4187 gives a remark, and for
  their neighbours: `!` and `'` on M, G, S and N lines, `X'` in a grid, `@` carried and `@` later in the line, KIT `over`,
  `len=` on S, G, M lines and drum rows, `vel=` on a pattern and on a copy, `len=`, `swing=` and `late=` on a copy, `swing=`
  and `late=` on a pattern, SWING in 4/4, 3/4 and 6/8, LAYER with and without a pattern on its lane, `mute` and SOUND. 0 rows
  have neither an effect nor a remark; the planted check without the short-mark remark fails at least 1 row. Not in the table:
  `\`, `~`, `/`, `unit=`, BEND, SWELL, CC, `up=`, `fade=` and `once`. R30 (marks-audit.md, 2026-12-22) found that each of
  them does what the sheet says, and MG-4187 gives none of them a remark, so a row would test nothing that MG-4187 changes.
  The table is written by hand: it does not notice a later change of the song sheet (the sheet is not in the repository).
- **SC-005**: Each remark's test has a planted fault it must catch: the KIT-over count that also counts KIT notes, a LAYER note
  for a played LAYER, each note made also without its mark, the late-`@` line not listed, one note turned back into a warning (a count changes), the
  table with `/7` to `/9` read as MG-4187's or `/10` to `/12` as filling a row, and records of `/10` to `/12` named `/7` to `/9`
  or `/13` to `/15`; every planted fault fails its test. SC-002 needs none: a changed byte changes the hash. SC-004 needs none: no changed code path
  writes a stored record; the diff shows it.
- **SC-006**: Every chart of the test data, read as funk and as industrial, has the same acceptance, counts of errors and
  warnings, unplayed authored controls and `--strict-warnings` result with and without MG-4187's notes (0 differences).
- **SC-007**: A song record of each of the twelve rules versions, and a joined reply held for a cut row, re-proves without a
  difference; a record naming an unknown id is refused with that id in the message.
- **SC-008**: A CHART 3 corpus alone names `/12` in each row and in `rules`, with no `rules_used`; a corpus of CHART 3 and version-1
  rows names each row's own id, `rules` `mixed` and `rules_used` with both ids; a version-1 corpus of plain and filled rows gives
  `/10` and `/13` in its rows, `rules` `/13` and no `rules_used`, and its table and JSON answer equal byte for byte those of
  build-proto-751711186f with only the ids mapped (cli.chart_check_corpus_rules); a version-1 corpus whose chart has one of the
  notes gives the same table byte for byte and `marks_notes` raw 1, source 1; the planted faults (today's summary line,
  `rules_used` added to the version-1 answer, the CHART 3 row named `/10`, the note counted in `raw_notes`, `marks_notes` left
  out) each fail.
- **SC-004**: The research run folder and the song sheet stay unchanged; no stored record changes.

## Assumptions

- The remarks describe today's behaviour; whether KIT `over` should spare the hand drums, and whether the sheet should ask for
  `CHART 3` (ledger AC-2), are research's and the format owner's choices and are not made here. AC-2 stays open for research.
  - **Wording note, 2026-12-31: AC-2 is settled** by research's ruling 262, point 2 (docs/lab/research-review-audit/rulings-2026-12-10.md on
    the branch research/paper, commit 70c400ea6f; heading "262. Network faults (MG-4369) and the marks in the song sheet (MG-4187)
    (2026-12-23 08:40 EST, research lead)"). The ledger calls it "Research's ruling (a)". Word for word: "**2. MG-4187: the sheet asks for
    `CHART 3`.** Leaving the marks out would take away a way of playing that 100 of 319 funk songs use." "**Words** for the funk sheet, as
    the first header line: `CHART 3   always the first line`." "**From when:** the first new funk plan whose text Music has decided and the
    owner has approved. Never in a plan that is already approved, and never in X3 or X4: their texts are pinned." So the choice is made; the
    sheet itself changes only with that plan, and this feature still changes no sheet. No requirement changes.
- The new remarks join the check's findings like the existing reader diagnostics (MG-3620); whether the song's record and the run's
  summary show them is MG-4188.
- "Lane of its own" for a KIT `over`: any pattern whose lane is not KIT; research measured CONGA and PERC, the rule names any such
  pattern.
- Found while implementing, for a later entry (not in R30's list): `len=` on a guitar lane's G lines changes nothing either
  (guitar hits have their own lengths; the test fixture funk-002 has five such patterns); swing is also not played on patterns
  with `unit=` other than 0.5, 1 or 2. This feature names neither.
- Tests use small made-up charts only; the research folder `MidiGenesis-tmp/research-r/runs-30` is read only and no real song name
  is used.
- Scope border: if the seven cases do not fit one feature, the LAYER case (story 3) and the late `@` case are the first to move to a
  new id, as they are the rarest.
