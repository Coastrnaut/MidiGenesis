# Feature Specification: Normative MGChart format reference (MG-3682)

**Feature Branch**: `feat/mg-3682-format-ref`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "Normative MGChart format reference for all directives in both dialects. Research's MG-3674
oracle found 17 directive ids that the FORMAT documents never define. Deliver one normative document that defines every
directive id of the MG-3674 directive catalogue for funk and industrial and CHART 1, 2 and 3. Each entry gives syntax,
units, value ranges, effect, precedence and refusals. A test checks that the reference and the catalogue agree. Research
must be able to re-derive its MG-3674 oracle from the document alone."

## Clarifications

### Session 2026-12-18

Autonomous run: each answer below is the recommended default, recorded as a reversible lead decision.

- Q: Which diagnostic code does the reference give for a refused line: the reader's own code, or the code that
  `chart check` reports? → A: The code `chart check` reports (`mg.chart.check/1`). This is what the MG-3674 run records
  under `check`. It is the reader's code after the MG-3620 substitutions: `chart.dialect.funk_only` and
  `chart.number.plus_sign` replace the generic `chart.syntax.grid_char`, `chart.syntax.note` and `chart.syntax.number`
  on their lines.
- Q: What does "a dialect and version accepts a directive" mean? → A: `chart check` reports no error-level finding on
  that line. Warnings and notes still count as accepted.
- Q: How does the test keep the reference's precedence examples and the product in step? → A: Each example is a fenced
  block in the reference, labelled `chart example <name>`. The test holds the same chart text and checks two things:
  the reference contains that text exactly, and the built song shows the facts the entry states.
- Q: Where does the test run? → A: As a Qt-free core test in the gate's product guards (no `history` or `full` label).
  It reads the reference from the source tree, and its planted copies are written into its own build folder.
- Q: What happens where the old prompt guides or FORMAT-v2 disagree with the reader? → A: The reference states the
  reader's behaviour, and research.md lists each difference for research. The guides stay unchanged, because sheets
  pin their bytes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Research derives expected outcomes from the document alone (Priority: P1)

A researcher writes the expected outcomes for the MG-3674 fixture charts (the no-LLM conformance companion). For each
directive in a fixture chart, the researcher looks up its catalogue id in the reference. The entry gives whether the
chart's dialect and version accept the line. If the line is accepted, the entry says what notes, controller or bend
messages, tempo or metre events it produces, and where. If the line is refused, the entry names the diagnostic code and
its severity. The researcher never reads product code.

**Why this priority**: This is the reason for the feature. Research reported 17 undefined directive ids. Without them
the oracle is incomplete, or research must read C++, which breaks the companion's independence (owner decision 209).

**Independent Test**: Take a catalogue id the old guides left undefined, for example `pattern.pump`, `take.order` or
`other.unknown`. From the reference entry alone, state the accept or refuse decision for each dialect and version, and
state the produced events or the diagnostic code. Then compare with the product's run record of an MG-3674 fixture that
uses it.

**Acceptance Scenarios**:

1. **Given** the reference and any catalogue id, **When** the reader looks up the heading ``### `<id>` ``, **Then** exactly one entry
   exists, and it states syntax, dialect and version acceptance, units, ranges, effect and refusals.
2. **Given** a funk CHART 1 fixture that holds `PAT sw BASS swing=60` and an industrial CHART 1 fixture with the same line,
   **When** research reads `pattern.pat_swing`, **Then** the entry says funk accepts it at every version, and that
   industrial refuses `swing=` before CHART 3 with `chart.syntax.option` (error).
3. **Given** a section with a `TAKE KICK ...` line and a KIT pattern that plays kick in the same section, **When**
   research reads `take.take` and its precedence rule, **Then** the reference states which notes the KICK lane keeps in
   that section.
4. **Given** two `TEMPO 1 ...` lines for the same bar of one section, **When** research reads `section.tempo`, **Then**
   the reference states that both tempo events are written at the bar start in line order and the later one is in effect.

---

### User Story 2 - The reference and the reader stay in step (Priority: P1)

An engineer adds or renames a catalogue directive type. The build's tests fail until the reference has exactly one
entry for the new id and no entry for an id the catalogue no longer has.

**Why this priority**: A reference that drifts from the reader is the problem research found. The test keeps the
reference complete.

**Independent Test**: Run the reference test on the merged tree; it passes. Make a planted copy of the reference with
one entry removed, one entry duplicated and one unknown id added. The test's checker refuses each one and names the id.

**Acceptance Scenarios**:

1. **Given** the shipped reference and the catalogue, **When** the test runs, **Then** it reports that the 50 ids
   agree and passes.
2. **Given** a planted reference missing `take.empty`, **When** the check runs, **Then** it fails and names
   `take.empty` as missing.
3. **Given** a planted reference with `pattern.bend` twice, **When** the check runs, **Then** it fails and names the
   duplicate.
4. **Given** a planted reference with an entry ``### `pattern.wobble` ``, **When** the check runs, **Then** it fails and
   names the unknown id.

---

### User Story 3 - A chart writer looks up one directive (Priority: P2)

A person, or an engineer briefing a model, wants the exact meaning of one line, for example `CLEAR 2:5` or
`1-4 b over`. The reference's shared syntax section and that directive's entry answer it without the prompt guides.

**Why this priority**: This is a secondary audience. The prompt guides stay the model-facing text; the reference is the
definition they abbreviate.

**Independent Test**: Choose three lines from a shipped guide example. Each lines up with exactly one entry, and the
entry's effect matches the built MIDI of the guide's example chart.

**Acceptance Scenarios**:

1. **Given** the line `CLEAR 2:5`, **When** the writer reads `pattern.clear` and the shared section on places,
   **Then** it is clear that the line removes the events of bar 2 from step 5 to the end of the bar, and that CHART 3
   warns `chart.clear.open_end` when the check runs.

### Edge Cases

- A line that the reader refuses is skipped, and reading continues with the next line. The reference states this once,
  together with what a refused line leaves behind: for example, a refused `PAT` line still ends the earlier pattern,
  and later pattern lines then have no pattern.
- A word the grammar does not have (`other.unknown`) is refused differently depending on where it stands. Outside a
  PAT or SECTION it is `chart.syntax.outside`. In a pattern it is `chart.syntax.unknown_word`. In a section it is read
  as a place and refused with `chart.syntax.place`.
- `CHART` after the first PAT or SECTION is not a version line. It is read as any other line in that position.
- A TAKE whose notes run past the end of the section stops the build of the whole chart
  (`chart.expand.builder_stopped`), not just that line.
- Same-pitch overlaps: inside one TAKE they are refused when read. Between a TAKE note and a pattern note in a
  neighbouring section, the build stops. Between pattern notes, the writer trims the earlier note.
- Values at the ends of each range are covered: tempo 20 and 400, swing 45 and 75, late -50 and 50, PUMP 0 and 127,
  bars 1 and 64 in patterns and 200 in sections, velocity 1 and 127, and TAKE order count 1 and 128.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One normative reference document, `docs/mgl/chart.md`, MUST define the MGChart text format for both
  dialects (funk, industrial) and all chart versions (1 = no CHART line, 2, 3).
- **FR-002**: The reference MUST have exactly one entry for each directive id in the MG-3674 directive catalogue. Each
  entry is a level-3 heading whose text is the id in backticks (for example `` ### `pattern.bend` ``). No other
  level-3 heading in the document is in the form of a catalogue id.
- **FR-003**: Each entry MUST state, in this order:
  - its syntax (one or more line forms);
  - where it may stand (header, pattern, section);
  - the dialects and versions that accept it;
  - its units and value ranges;
  - its effect on the built notes, controller, bend, tempo and metre events (ticks, lanes, velocities, lengths);
  - its precedence over or interaction with other directives;
  - its refusals, with diagnostic code and severity.
- **FR-004**: A shared-syntax section MUST define once: lines and comments (`#`, a `#` after the code), blank lines,
  code-fence lines, `END OF SONG` and its absence, case rules, the lanes of each dialect (code, track, drum lane or not,
  guitar or not, looseness and loudness spread), drum names and pitches, loudness letters of drum rows and note grids per
  dialect and version, note names and octave numbering, chord shapes (`++ + t o f m M`), brackets, marks
  (`! ~ / \ '`), repeats (`x*N`) and grid repeat forms, `|` separators, rests, numbers (decimal, fraction, CHART 3
  leading `+`), places (`a-b:s-e`), and option words `key=value`.
- **FR-005**: A timing section MUST define the time base:
  - 480 ticks per quarter and 120 ticks per sixteenth step;
  - bar sizes from the metre, including the `5/8+6/8` form;
  - section and bar starts;
  - `unit=`;
  - swing, where it applies, its precedence (pattern over section over header) and its exceptions (units other than
    0.5, 1 or 2, and metres in eighths whose numerator is a multiple of 3);
  - `late=`;
  - per-lane looseness and loudness spread from the song's SEED;
  - the timing rules versions `mgchart-timing/1` (CHART 1 and 2) and `mgchart-timing/2` (CHART 3).
- **FR-006**: The reference MUST state the precedence rules:
  - the swing chain;
  - a TAKE versus every pattern, derived and layered note of its lane in its section (KIT drum notes included, for
    example `TAKE KICK` versus a KIT pattern's `kick`);
  - `preserve` edge notes;
  - `over` versus notes sounding together, with the overlap note;
  - mutes applied after derived lanes and layers (a muted source still feeds its derived lanes);
  - a LAYER skipped in a section where a pattern already places notes on its target lane;
  - repeated TEMPO lines in one bar (both written in line order, the later in effect);
  - repeated header lines (the last written wins);
  - CLEAR, DROP and BARS applied to the events written before them.
- **FR-007**: The reference MUST state how refusals work:
  - a refused line is reported with a code and severity and then skipped, and reading goes on;
  - error-level codes hold delivery, and warnings and notes never do (FORMAT-v2 item 8);
  - the stopping conditions produce no MIDI. These are a reading the reader cannot finish (`chart.fatal` in the check;
    `chart.expand.reader_stopped` when building), an unknown CHART version (`chart.version.unknown`; building
    returns `chart.expand.incompatible_reader`), a KIT pitch that is no drum (`chart.expand.unknown_drum_pitch`) and
    a build stop (`chart.expand.builder_stopped`).
  
  Diagnostic codes named in entries MUST be the codes `chart check` reports for that line. These are the reader's table
  codes after the MG-3620 substitutions, or `chart.read.other` for wordings outside the table (the TAKE refusals).
- **FR-008**: The reference MUST describe the product's current reader and expansion. This feature changes no product
  behaviour, no MIDI byte, no diagnostic code and no prompt guide or sheet byte. Where the old guides or FORMAT-v2 say
  something different, the reference states the reader's behaviour. The difference goes into the feature's research
  notes for research, and no product change is made.
- **FR-009**: A test MUST check, on every run, that the set of entry ids in the reference equals the set of catalogue
  ids, with each id exactly once. When it fails, it MUST name every missing, duplicated and unknown id. The test MUST
  also run a planted reference for each of the three failure kinds and see each one refused.
- **FR-010**: The test MUST also check that each entry's text contains the leading word of each line form the
  catalogue lists for that id (for example `BEND` for `pattern.bend`). This guards against an entry that describes a
  different directive under the right id. Ids whose form starts with a placeholder are exempt from the word check:
  `pattern.drum_row`, `section.use*`, `section.mute`, `section.derive` and `other.unknown`.
- **FR-011**: Every claim in the reference MUST be checkable against a built chart. The reference holds labelled
  example charts (`chart example <name>`) covering swing precedence, TAKE versus KIT precedence, repeated TEMPO, and the
  three placement contexts of an unknown word. The test checks that each example's text appears exactly in the
  reference. It then builds and checks the example through the product and compares the notes, events or codes with
  what the entry states.

- **FR-012**: The reference MUST read plainly. It uses everyday words, value tables and placeholder forms such as
  `<bar>-<bar>:<step>`, and no regular expressions (CLAUDE.md readability rule). Each numeric bound is inclusive and
  stated with both ends.

### Key Entities

- **Directive type**: one catalogue id (`<family>.<name>`) of the MG-3674 catalogue, with the dialects and versions in
  which the catalogue lists it.
- **Reference entry**: the section of the reference for one directive type.
- **Diagnostic**: code (`chart.<area>.<name>`), severity (error, warning, note) and phase (read, expand, check).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 50 of 50 catalogue ids have exactly one reference entry, and 0 entries name an id the catalogue lacks.
- **SC-002**: Each of the three planted references is refused, and the refusal names the exact id.
- **SC-003**: Research re-derives its MG-3674 oracle for all 50 directive types from the reference without reading
  product code. Research's report of undefined directive ids goes from 17 to 0. This is judged by research and recorded
  as a research note; it is not a test of this feature.
- **SC-004**: The precedence examples of FR-011 (at least 6 cases) give exactly the notes, events or codes the
  reference states.
- **SC-005**: Product MIDI bytes, diagnostic codes, prompt guides and sheet hashes are unchanged. The existing chart,
  factory-prompt and MG-3674 suites pass unchanged.

## Assumptions

- The MG-3674 catalogue (`src/mgl/nollm.cpp`) is the directive manifest named in the ledger acceptance. Its 50 ids are
  the reader's directive types; the reference adds no new ids.
- "Normative" means this: for chart writers and for research's oracle, the reference defines the meaning. A later
  difference between the reference and the product is a product defect or a reference error. It gets a new MG id and
  is never silently fixed (cycle-time rule 8).
- The reference lives at `docs/mgl/chart.md`, beside the MGL reference. This adds one tracked docs file, inside the
  40-file docs rule. The prompt guides in `resources/factory/guides/` are not changed, because harness and legacy
  sheets pin their bytes. The ledger scope names that folder only as a place where a pointer could go, and none is added
  (lead decision, reversible).
- The check phase's codes (`chart_check`, for example `chart.control.outside` and `chart.clear.open_end`) are named
  where a directive triggers them. Their full rule list stays with MG-3593's check rules.
- Edits through chart-extract and chart-write are out of scope, except where they define a directive's syntax
  (`TAKE ... empty`).
