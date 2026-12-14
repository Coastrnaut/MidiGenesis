# Feature Specification: MG Chart reader (.mgchart)

**Feature Branch**: `feat/mg-3570-3574-chart-parity`

**Created**: 2026-12-13

**Status**: Draft

**Input**: User description: "MG-3570 MG Chart reader (.mgchart). A Qt-free reader beside MGL (not replacing it) for MG Chart, the line-based song text Claude wrote for the 400 industrial metal and funk songs of the command-line album pipeline. Both dialects (industrial 26 lanes with the older PART lines, funk 27 lanes). Source spans, pattern definitions and occurrences, stable event IDs, located diagnostics matching what the pipeline builder accepts, including the funk builder's lenient cases (DECISIONS items 12 and 14). Reads only; no AI call; never reads a reference MIDI. Name MG Chart, extension .mgchart."

## Context

The album pipeline (outside this repository, in the private results repository and `C:/GIT/MidiGenesis-tmp`) turned
400 Claude replies into MIDI files with two small builders, one per genre. The text format those replies use is
named **MG Chart** (owner decision, 2026-12-13): one statement per line (header, `PAT` patterns, `SECTION` sections,
`END OF SONG`). Its grammar is documented in the pipeline's `FORMAT.md` files; its exact meaning is whatever the
builder of that genre does. Proof A of the Codex steering entry (steer/codex 03fe6f938) asks MidiGenesis to read
this text itself, with no AI call, as the first step of rebuilding every delivered MIDI exactly. This feature is
the reader only; expansion to notes is MG-3571, the canonical MIDI and parity tool MG-3572, the Studio project
MG-3573 and the 400-song run MG-3574.

## Clarifications

### Session 2026-12-13

- Q: How are columns of a source span counted? → A: In bytes of the UTF-8 line, from 1, with an exclusive end; a span also names its line from 1 (recommended: byte columns survive a save that keeps untouched bytes, which MG-3573 needs).
- Q: Does this feature also write chart text back? → A: No; writing (occurrence-local edits that keep untouched text) belongs to MG-3573. The reader only keeps the spans that make it possible.
- Q: What does the reader do with a chart whose dialect the caller names wrongly? → A: It reads with the named dialect and reports what that builder would report; it never guesses or switches the dialect.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read an industrial chart (Priority: P1)

A maintainer hands MidiGenesis the effective source of industrial song 035 (26-lane form). MidiGenesis reads it,
names the song, tempo, metre, key, every pattern with its lane and source line, every section with its bars and
every pattern occurrence, and lists the same problem lines the industrial builder reports.

**Why this priority**: every later step (expansion, parity, Studio project) starts from this reading.

**Independent Test**: read the committed fixture `tests/fixtures/chart/industrial-035.mgchart` and compare the
pattern count, section count, occurrence count and diagnostic lines with the fixture's expected reading.

**Acceptance Scenarios**:

1. **Given** the industrial 035 source, **When** it is read with the industrial dialect, **Then** every `PAT` line
   becomes one pattern definition with its name, lane, line number and column span, and every section line naming
   patterns becomes one occurrence per named pattern, in source order.
2. **Given** a line the industrial builder cannot read, **When** it is read, **Then** the reader reports it with its
   line number, the builder's wording and the first 90 characters of the line, and leaves the line out.
3. **Given** a chart in the older form with `PART` lines, **When** it is read with the industrial dialect, **Then**
   each own part name is put on a lane by the builder's rule (fixed old codes, then the closest free lane by
   program or pan) and a note diagnostic names the chosen lane.

---

### User Story 2 - Read a funk chart, including the lenient cases (Priority: P1)

A maintainer hands MidiGenesis funk song 002. MidiGenesis reads `SWING` in the header and in sections, `swing=` and
`late=` on patterns, the `h` loudness letter, the funk drum names, and the three lenient readings the funk builder
accepts since its pilot: bracketed chords inside `N` (`11:0.4:[E3 A3 C#4]:56`), a mark written after an `M` length
(`A4 4\`), and `O` in drum rows.

**Why this priority**: half of the corpus is funk; songs 002 and 037 depend on the lenient readings.

**Independent Test**: read `tests/fixtures/chart/funk-002.mgchart` and a small chart holding each lenient reading;
each reads with no diagnostic, while the industrial dialect still refuses `O` in a drum row.

**Acceptance Scenarios**:

1. **Given** `N 11:0.4:[E3 A3 C#4]:56` in a funk pattern, **When** read, **Then** one event with three pitches is kept.
2. **Given** `M A4 4\` in a funk pattern, **When** read, **Then** the note carries the fall mark and length 4.
3. **Given** `kick O...` in a funk pattern, **When** read, **Then** one kick at loudness 106 is kept; **Given** the
   same row in the industrial dialect, **Then** the line is refused with the builder's wording.
4. **Given** a `PART` line in a funk chart, **When** read, **Then** it is refused ("PART lines are not used here").

---

### User Story 3 - Stable identities for later edits (Priority: P2)

A later feature (MG-3573) edits one occurrence of one pattern. It needs to name the pattern definition, the
occurrence and each written event without depending on memory addresses or reading order accidents.

**Why this priority**: occurrence-local edits and undo depend on it, but parity does not.

**Independent Test**: read the same text twice and in two processes; every pattern, occurrence and event ID is
equal. Insert a comment line above a pattern: IDs keep their pattern and occurrence names and change only in the
recorded line numbers.

**Acceptance Scenarios**:

1. **Given** a chart, **When** read twice, **Then** the IDs and spans are identical.
2. **Given** a pattern event, **Then** its ID names the pattern and the event's ordinal inside that pattern.
3. **Given** an occurrence, **Then** its ID names the section ordinal, the line's ordinal inside the section and the
   pattern's position on that line.

### Edge Cases

- No `END OF SONG` line: reported as "no END OF SONG line: the text may be cut off"; everything read so far is kept.
- Text after `END OF SONG` is ignored; Markdown fences (```` ``` ````) and comments (`#`, `//`, `;`, `# `) are skipped.
- A pattern copy `PAT b = a` (with or without naming the lane again), `CLEAR`, `DROP`, `BARS` and `BAR`.
- Repeats `( ... )xN` nested, brackets without a count counting once, at most 64 repeats.
- A line whose length is not whole bars: the builder's note diagnostic, and the next line still starts on a bar.
- An unknown drum, lane, option or pattern name: refused with the builder's wording, the line left out.
- Section lines with several patterns separated by commas, but not the comma inside `skip=4,8`.
- Invalid UTF-8 bytes: read as replacement characters, as the builders do.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The reader MUST accept MG Chart text in two dialects, `industrial` (26 lanes, `PART` lines allowed)
  and `funk` (27 lanes, `SWING`, `swing=`, `late=`, `h`, the funk drum names, `PART` refused), chosen by the caller.
- **FR-002**: The reader MUST accept exactly the statements the reference builder of that dialect accepts and refuse
  exactly the ones it refuses, with the same diagnostic wording and the same line number; a refused line is left out
  and reading continues.
- **FR-003**: The funk dialect MUST accept the three lenient readings of the funk builder (bracketed chords in `N`, a
  mark after an `M` length, `O` in drum rows at 106); the industrial dialect MUST NOT accept `O` in drum rows.
- **FR-004**: The reader MUST keep, for every statement, its line number and column span in the original text, and
  for every pattern its definition line and lane, its bars, its written events and controls (bend, dip, swell, CC,
  pump).
- **FR-005**: The reader MUST keep every pattern occurrence in every section (bars, step range, flags `over`, `loop`,
  `once`, options `up`, `vel`, `fade`, `from`, `skip`), every derived lane, mute, section tempo, section metre and
  section swing, and every header `LAYER`, in source order.
- **FR-006**: The reader MUST give every pattern, occurrence and written event a stable ID that depends only on the
  text, as described in User Story 3.
- **FR-007**: The reader MUST be pure: no file, network, process, provider or AI access; it never reads a MIDI file.
- **FR-008**: The reader MUST be part of the Qt-free core, beside MGL, without changing MGL's reading of MGL text.
- **FR-009**: Diagnostics MUST be located (line from 1, byte column span from 1 with exclusive end) and keep the builder's message text, so a reader of the
  list sees the same lines the pipeline reported.
- **FR-010**: The format MUST be called "MG Chart" and its files `.mgchart` in names, diagnostics and documentation.

- **FR-011**: Writing chart text is out of scope here (MG-3573).

### Key Entities

- **Chart document**: dialect, title, tempo, metre, seed, key scale, sounds, layers, patterns, sections, diagnostics,
  whether `END OF SONG` was seen.
- **Pattern definition**: name, lane, kind (drums, guitar, notes, anvil), metre, unit, loudness offset, note length,
  swing, late, bars, events, controls, pump, definition line and span.
- **Written event**: ID, bar inside the pattern, step, length, pitches, loudness, voice, marks, source line and span.
- **Section and occurrence**: section name, bars, metres, tempo changes, swing, occurrences (ID, pattern, bars,
  steps, flags, options, line), derived lanes, mutes.
- **Diagnostic**: line, column span, message, and the first 90 characters of the line.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For all 400 effective sources of the corpus (MG-3574), the reader's diagnostic lines equal the
  pipeline builder's problem lines that come from reading (same count, same line numbers, same wording).
- **SC-002**: The two committed fixtures (industrial 035, funk 002) read with the expected counts of patterns,
  sections and occurrences.
- **SC-003**: Reading the same text twice gives identical IDs and spans (100% equal).
- **SC-004**: The reader makes zero AI, provider, network or MIDI-file accesses (checked by the core's Qt-free and
  network-free guards).

## Assumptions

- The reference builders are the pipeline's current copies (industrial song-tools `build_song.py` of 2026-12-13 02:34,
  funk `tools/build_song.py` with DECISIONS items 12 and 14). A check on 2026-12-13 rebuilt all 400 delivered MIDIs
  byte for byte with them, so no older builder version is needed.
- The dialect is chosen by the caller (the corpus manifest names the genre); it is not guessed from the text.
- Tests are written and compiled now and run only in the one full run at 1,000 features (BUILD-1000 rules).
- The corpus itself stays in the private results repository; only the two fixtures are committed.
