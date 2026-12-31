# Feature Specification: Every validation warning says where in the song it is

**Feature Branch**: `spec/chart-language-n`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4024 (split from MG-1405, its AC-6): every warning of `mgl validate` gives the bar, the tick and the MGL source line. A construct
that has none of them says so. Test `mgl.validate.warning_bar_tick_line`; planted: a warning gives only a JSON path.

## Clarifications

### Session 2026-12-25

No person was asked: this was an unattended run. Each answer is the recommended default and can be changed.

- Q: Which bar does a warning on a whole track give? → A: The first bar where the track plays, marked as "whole track".
- Q: Is "whole song" enough for a warning on the title, or must it give bar 1? → A: "Whole song" with the line. Bar 1 would be a guess.
- Q: Do JSON plans get a line in the JSON text? → A: No. They keep the JSON path and say that there is no MGL line.
- Q: Where does the place stand? → A: After the message in the printed line, and in new fields of the JSON answer. The message text itself stays, because it also goes to an AI.
- Q: Are errors covered too? → A: They get the place where it is known; the promise is for warnings, as in the ledger.

### Session 2026-12-25, after research's reading

- Q: A message names bar 7, but its construct is a track that starts in bar 1. Which bar stands in the place? → A: Bar 7. The check that writes the message knows the bar and hands it over. Working it out from the construct is only for messages that name no bar.
- Q: A JSON plan with a warning on the title lacks a bar and a line. Is one reason enough? → A: No. There is one reason for the bar and one for the line.
- Q: Which ways of checking are covered? → A: All that list warnings of a plan: `mgl validate` alone, with `--brief`, with `--lint`, with `--json` and with both, and the MCP tools `mgl.validate`, `mgl.lint` and `mgl.format`.
- Q: Does each warning code of the program get a test case? → A: No, only those that these ways can give. The others stand in a list, each with its reason, for example "only when a MIDI file is turned into a plan".

### Session 2026-12-25, after the second reading

- Q: Some messages count the bars of a theme or of a harmony, not of the song. Whose bar stands in the place? → A: Always the song's: the bar where the
  named bar of the theme or harmony first sounds. The place also says whose bar the message means. (The lead asked for this. The message text itself
  stays, because it also goes to an AI, so it's said in the place.)
- Q: The closing line of a cut list has no line, also for a text plan. Which reason? → A: "The list was cut" is a reason for the line too.
- Q: Which messages count as warnings? → A: Those that a run gives as a warning. The program's list of codes names a usual severity, and some codes are given
  with another one.
- Q: Which bar does a warning give that compares the length of the song with a brief? → A: None: "whole song", with its line of today, that of the first section.
  No person was asked.

### Session 2026-12-25, after the re-read

- Q: Which fields does a place have? → A: Those of the chart checks (ruling 301): `lane` (here the track), `section`, `section_bar`, `song_bar`, `places`; and `tick`.
  No field is called just `bar`.
- Q: The lint names a theme note once, though it clashes in several places. What is the number? → A: All places. The check goes on counting after the first and
  hands over both. (Research.)
- Q: Does an AI in the studio get answers of `mgl.validate`? → A: Not settled. T001 finds out. If it does, it sees the new fields in the tool's
  answer; the repair text stays as it is either way.

## Background (facts at 59a1d5d98b, and by run on the read-only build of fc642405e1)

- For a plan written as MGL text, most warnings already begin with line and column: `w.mgl: 9:7 "LEAD": warning
  mgl.sem.density_mode_unused: …`.
- The same plan as JSON gives only the JSON path: `w.json: /tracks/0/params/density_mode: warning …`.
- With `--json`, each entry has path, line and column (0 when unknown). **No warning, in either form, has a bar or a tick of its own.** Some
  messages name a bar in their text, each in its own way.
- So the ledger's words "a warning gives only a JSON path" are true for JSON plans and for the few messages without a place. For text
  plans the line is there and bar and tick are missing.
- The same check is used by the command line, by the MCP tool `mgl.validate`, by the studio's editor and by the repair text that is sent to
  an AI.

**Words used.** *Bar*: the number a listener counts from the start of the song, after sections are laid out, first bar 1. *Tick*: the MIDI
time from the start of the song, first tick 0, in the ticks per quarter of the plan. *Place*: bar, tick and source line together.

## Border to MG-4575

| | MG-4024 (this) | MG-4575 |
|---|---|---|
| Language | MGL plans | MGChart charts |
| Command | `mgl validate` | `chart lint`, `midi-export` |
| Gives | bar, tick, line | section and bar, song bar, lane, line |
| Reader | a composer who searches a plan, and programs that read `--json` | a composer who searches a chart |

Neither changes the messages of the other. No code is shared, because the two checks have separate message types. The fields of
a place have the same names in both (ruling 301).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - I jump from a warning to the bar (Priority: P1)

A composer gets a warning and wants to hear the bar.

**Why this priority**: it is the feature.

**Independent Test**: a small plan with sections A (4 bars), B (4 bars) and one warning in each kind of construct.

**Acceptance Scenarios**:

1. **Given** a warning on a construct inside section B, **When** the plan is validated, **Then** the warning gives bar 5, tick 7680 (4/4,
   480 ticks per quarter) and the line.
2. **Given** a warning on a track that first plays in section B, **Then** it gives bar 5 and says that it holds for the whole track.
3. **Given** a warning on a harmony that two sections play, **Then** it gives the first place and 2 places.
4. **Given** a message that names bar 7 of a track that starts in bar 1, **Then** the place is bar 7.
5. **Given** the same warning on a theme that sounds in bars 3 and 6, **Then** it says bar 3 and 2 places.
6. **Given** a message on "bar 3" of a theme that first sounds from song bar 5 on, **Then** the place is song bar 7, and it says that the message means
   bar 3 of that theme.
7. **Given** a message on bar 4 of a harmony, **Then** the place is the song bar where that bar of the harmony first sounds, and says so.
8. **Given** a theme note that clashes with the chord in bars 3 and 6, **Then** there is one message, as today, and it says bar 3 and 2 places.
9. **Given** a plan whose length doesn't fit the brief, **Then** the line is today's, that of the first section.

### User Story 2 - Nothing is guessed (Priority: P1)

**Why this priority**: a wrong bar is worse than none.

**Independent Test**: one warning on the title, one on a theme that no track plays.

**Acceptance Scenarios**:

1. **Given** a warning on the title or on another thing of the whole song, **Then** it says "whole song" and gives its line, but no bar.
2. **Given** a warning on a construct that never sounds, **Then** it says that it is not played, and gives its line.
3. **Given** a plan in JSON, **Then** the warning gives bar and tick, the JSON path, and says that there is no MGL line.
   A warning on its title gives two reasons: whole song, and no MGL line.
4. **Given** a plan whose form cannot be laid out because of an error, **Then** warnings keep their line and say that the bar is not
   known because the plan has errors.

### User Story 3 - Programs read the place (Priority: P2)

**Why this priority**: the studio and assistants can then jump to the bar.

**Independent Test**: `mgl validate --json` and the MCP tool for the same plan.

**Acceptance Scenarios**:

1. **Given** `--json`, **Then** every warning has the place as fields, the same from the command line and from the MCP tool, also with
   `--lint` and `--brief`.
2. **Given** a program that knows only the fields of today, **Then** it finds them unchanged. The published answer forms of the MCP tools
   name the new object, so that a strict reader accepts it.
3. **Given** the repair text for an AI, **Then** it is the same bytes as before.

### Edge Cases

- A pickup before bar 1: the place is bar 0, as elsewhere in the product; the tick counts from the start of the song, so the pickup starts
  at tick 0 and bar 1 at the tick after it. For a pickup, `section` and `section_bar` are missing.
- Metre changes: bars and ticks follow them.
- More than 100 messages: the list is cut as today; the closing line gives the reason "list was cut", for the bar and for the line, for text and JSON plans.
- A message on one note or one bar inside a construct: the tick is that of the note or bar that the message names, not the start of the construct.
- A named bar of a theme that is never reached, because each section cuts the theme before: "never played".
- A construct used at many places (a pattern, a theme): first place and number.
- Errors and notes: they get the place when it is known. This spec promises it for warnings only.
- A plan of `--lint`: lint findings are warnings too and follow the same rule.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every warning of a plan check MUST give the bar and the tick of the first place in the song where its construct holds. This
  covers `mgl validate` alone and with `--brief`, `--lint`, `--json` and both, and the MCP tools `mgl.validate`, `mgl.lint` and `mgl.format`. It
  doesn't cover the studio's windows or the `studio` commands of `midigenesis_ws` (see Assumptions).
- **FR-009**: When a message names a bar of the song, the place MUST be that bar. When it names a bar of a theme or a
  harmony, the place MUST be the song bar in which that bar first sounds, and it MUST name the theme or harmony and its bar. A message that counts the bars of a harmony which never sound gets
  "never played".
- **FR-002**: Every warning of a text plan MUST give the source line and column, except the closing line of a cut list.
- **FR-003**: Where a bar and tick don't exist, the warning MUST say why: whole song, never played, plan has errors, or list was cut. Where
  the line doesn't exist, it MUST say so as a second, separate reason: plan is JSON, or list was cut.
- **FR-004**: A construct with several places MUST give the first and the number of places, also when the message itself is
  given only once for all of them.
- **FR-005**: The JSON answer MUST carry the place in new fields, named as in the chart checks: `lane`, `section`, `section_bar`, `song_bar`, `places`, beside `tick`. The fields of today MUST stay as they are. The command line and the MCP tool
  MUST give the same.
- **FR-006**: The repair text that is sent to an AI after a failed plan MUST stay byte for byte the same.
- **FR-007**: Exit code, number, order, codes and severities of messages MUST NOT change. No note changes, so no version of the language is
  needed.
- **FR-008**: A check MUST fail when a warning code of the program is neither tested with a place or a reason nor in the list of codes that a
  plan check can't give as a warning. It MUST also fail when a run gives a warning whose code is in neither, whatever severity the program's list
  states for it. A line for a code that the program doesn't have yet MUST NOT make it fail.

### Key Entities

- **Place**: track, section with its bar, song bar, tick, number of places, the bar that the message names and whose it is, a reason when bar and tick are missing, and a reason when
  the line is missing.

## Acceptance points and planted faults

Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.

| Point | Test turns red when this fault is planted |
|---|---|
| AC-1 bar and tick, FR-001 | a warning gives only a JSON path (the ledger's fault) |
| AC-1 bar and tick, FR-001 | the bar is counted inside the section (section B gives bar 1) |
| AC-1 line, FR-002 | one warning is made without its token's line |
| AC-1 "says so", FR-003 | a theme that is not played gives bar 1 |
| FR-009 | a message on bar 7 gives bar 1, the start of its track |
| FR-009 | bar 3 of a theme is given as song bar 3 |
| FR-009 | a message on a harmony's bar doesn't say whose bar it is |
| FR-003 | the closing line of a cut text plan gives line 0 and no reason |
| FR-008 | a code that the list calls an error is given as a warning, without a line in either table |
| FR-003 | a JSON plan's title warning gives one reason only |
| FR-004 | the number of places is always 1; the last place is given in place of the first |
| FR-004 | a theme note that clashes twice says 1 place |
| FR-005 | the brief's warning loses its line of today |
| FR-001 | a warning of `--brief` or `--lint --json` has no place |
| FR-005 | the MCP tool leaves the place out |
| FR-005 | the published form of `mgl.lint` doesn't know the new object |
| FR-006 | the place is written into the message text |
| FR-007 | a warning is dropped or its order changes |
| FR-008 | a new warning code is added without a case and without a line in the list |

## Golden songs

None changes. The feature adds words to messages and writes no notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the warning codes that a plan check can give have a case that shows a place or a reason; today 0 have a bar and a tick.
  Each other warning code stands in the list with a reason.
- **SC-002**: In the example plan, all given bars are the bars in which the exported song shows the construct.
- **SC-003**: Repair texts for the kept plans are the same bytes as before.

## Visible wording for the owner

Decision 494, rule 3 (owner, 2026-12-31): these texts are not about money, keys, consent, privacy, deleting or a send, so they go in directly. They are on the
owner's list, and the owner can still object.

1. After a warning: `(bar 5, tick 7680)`
2. After a warning with several places: `(first at bar 5, tick 7680; 3 places)`
3. For a track: `(whole track, from bar 5, tick 7680)`
4. `(whole song, no bar)`
5. `(never played, no bar)`
6. `(no MGL line: the plan is JSON)`
7. `(bar not known: the plan has errors)`
8. For the closing line of a cut list: `(no bar and no line: the list was cut)`
9. When the message means a bar of a theme: `(song bar 7, tick 11520; the message means bar 3 of theme main)`; of a harmony: `(song bar 6, tick 9600; the
   message means bar 2 of harmony main)`

## Assumptions

- Bars count from 1 and ticks from 0, as in the other commands.
- The place stands after the message, so that lines still begin with file and line and editors can jump to them.
- MG-4560 and MG-4569 bring new warnings. Their lines stand in the tables from the start, and a line without a code does no harm, so the order of
  joining doesn't matter, except unheard harmony: MG-4569 adds its row to the first table in the same change. They are: unheard harmony (a plan check gives it), a note that can't be kept in its register and a lost chord tone (only a full
  build), an anchor that is left out (only with a base song). When the first of them is in the program, its case is tested.
- The studio's editor, and the studio's window for composing with an AI, show the messages of the same check, but no place: they print each message in the
  short form, as today. Showing the place there isn't part of this feature. The same holds for `midigenesis_ws studio mgl validate`
  and the other `studio` commands that check a plan: they give the line and the JSON path, no bar. The same holds for `mgl fix-preview`.
- MG-4837 brings `lint.harmony.cadence_not_realised`. It has a row in the first table. When a harmony has several cadences, each message has the bar
  of its own cadence, not the first one of the harmony.
- `mgl compile` isn't a plan check; its extra messages about the finished notes aren't covered.
- MG-1405, the predecessor, has passed. MG-4024 does not depend on MG-4586.
- Nobody was asked; the choices are the recommended, reversible defaults.
