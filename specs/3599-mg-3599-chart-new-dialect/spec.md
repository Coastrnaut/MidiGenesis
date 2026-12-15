# Feature Specification: declared chords in a new MG Chart dialect version (design v2 F4)

**Feature Branch**: `feat/mg-3599-f4-spec`
**Created**: 2026-12-15
**Status**: Draft (spec only; nothing is built until the lead schedules it)
**Ledger**: MG-3599, "Design v2 F4 new chart dialect" (backlog, plan.md MG-3599). Not yet bound; the lead binds it.
**Input**: PM design v2 (STEER.md on steer/codex, 2026-12-14): "optional CHORDS per section, with the check that bass and
sequencer land on chord tones on strong beats, as a new dialect version; the 400 songs' dialect stays frozen for parity";
v2 changes: "F4 (declared CHORDS) stays, but drops below F2 and F3"; Codex and PM: "CHORDS optional in a new version.
Chord fit is an observation; there is no harmony gate" (the product faults were range 29, unknown instrument 9, syntax 3).
Owner decision 99 approved F1-F8 in the v2 order, F4 last.

## Terms

- **MG Chart**: the line-based song text (industrial or funk dialect) the reader, expansion and studio use (MG-3570..3574).
- **Dialect version**: the edition of a dialect's grammar. Every chart written so far, including the 400 delivered songs,
  is **version 1**. This feature adds **version 2** of both dialects. A version-2 chart says so in its first lines; a
  chart that says nothing is version 1.
- **Declared chord**: a chord the chart writes on a `CHORDS` line inside a section, for a range of that section's bars,
  for example `CHORDS 1-4 Em` or `CHORDS 5-8 D/F#`. It is the writer's statement, not a guess from the notes.
- **Chord tone**: a note whose pitch class (the note name, ignoring the octave) is one of the declared chord's notes.
- **Strong beat**: the first beat of a bar, and also the middle of the bar when the bar has four beats. This is the rule
  the product's existing harmony metrics already use.
- **Bass lanes**: the lanes the fit observation reads. Industrial: `BASS`, `SUB`, `SEQ` (the sequenced synth bass, the
  "sequencer" of the design). Funk: `BASS`, `SYNB`.
- **Chord fit**: for one section and one bass lane, the number of notes starting on a strong beat under a declared chord,
  and how many of them are chord tones. It is an observation (severity note), never an error and never a gate.
- **Byte-identical**: the same bytes, compared with a SHA-256 hash or a byte comparison.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Declare the harmony of a section (Priority: P1)

A composer (a person or an AI through MCP) writes a version-2 chart with `CHORDS` lines in its sections, so the harmony
is stated in the chart instead of being guessed later.

**Why this priority**: design v2 lesson 3, "harmony needs declaring in the chart". Without it nothing else in this
feature has input.

**Independent Test**: read and expand a version-2 copy of each committed fixture with chords added; the chords are read
with their bars and the notes are unchanged.

**Acceptance Scenarios**:

1. **Given** a chart that declares version 2 and a section with `CHORDS 1-4 Em` and `CHORDS 5-8 C`, **When** it is
   checked, **Then** it is accepted (no new errors), and the song's chord list holds Em for bars 1-4 and C for bars 5-8
   of that section.
2. **Given** a section with no `CHORDS` line in a version-2 chart, **When** it is checked, **Then** that is allowed:
   chords are optional, and the section simply has no declared chord.
3. **Given** a `CHORDS` line with an unreadable chord name, bars outside the section, or two lines covering the same bar,
   **When** it is checked, **Then** one located error is reported at that line with a stable code (see FR-006), and the
   chart is not accepted.
4. **Given** a version-2 chart, **When** it is expanded, **Then** the notes, controls, tempo, metre and the MIDI file are
   byte-identical to the same chart with its `CHORDS` lines and its version line removed, read as version 1.

### User Story 2 - See whether the bass lands on the chords (Priority: P1)

The composer checks the chart and sees, per section and bass lane, how many strong-beat notes land on chord tones, with
the notes that do not, as observations it may act on or ignore.

**Why this priority**: it is the check the design asks for, and it must be an observation, not a gate.

**Independent Test**: a planted version-2 chart with known bass notes against known chords gives the expected counts and
located notes.

**Acceptance Scenarios**:

1. **Given** a section declaring `CHORDS 1-2 C` whose `BASS` lane plays C on beat 1 of bar 1 and F sharp on beat 1 of
   bar 2, **When** it is checked, **Then** there is one chord-fit note for that section and lane saying 2 strong-beat
   notes, 1 on a chord tone, naming the F sharp's bar and step, with severity note.
2. **Given** any number of chord-fit notes, **When** the verdict is computed, **Then** it is the same as without them:
   notes never change acceptance.
3. **Given** a section without declared chords, or a bass lane with no strong-beat note under a chord, **When** it is
   checked, **Then** no chord-fit note is reported for it (nothing to observe), and the summary counts it as not
   observed rather than as a fit.

### User Story 3 - The delivered songs stay exactly as they are (Priority: P1)

An engineer reruns the existing chart tests and corpus runs after the change and gets the same bytes as before for every
version-1 chart.

**Why this priority**: the 400 delivered songs are the parity record (design v2: "the 400 songs' dialect stays frozen
for parity"). Any change to version 1 would void the earlier evidence.

**Independent Test**: the regression set of FR-014 passes unchanged, with no golden or hash file edited.

**Acceptance Scenarios**:

1. **Given** the committed fixtures and the existing chart tests, **When** they run after the change, **Then** every one
   passes with no edit to its expected bytes, hashes or golden files.
2. **Given** a version-1 chart that contains a `CHORDS` line or a version line by mistake, **When** it is read, **Then**
   it is read exactly as today (the same problems with the same wording, codes and spans).
3. **Given** the 400-song corpus, **When** the F1 check, F5 format, F6 analysis and F8 refresh corpus runs are repeated
   as development runs, **Then** their per-song tables are identical to the recorded runs apart from timing columns.

### User Story 4 - Chords travel through the other chart tools (Priority: P2)

The composer uses the existing tools on a version-2 chart: analysis (F6), format preview (F5), score-to-chart refresh
(F8), block patch (F3) and the repair loop (F2), and the declared chords are kept, compared or reported, never lost.

**Why this priority**: the tools exist; they must not drop or silently change declared chords.

**Independent Test**: one version-2 fixture through each tool, with the expected outcome of FR-009..FR-013.

**Acceptance Scenarios**:

1. **Given** a version-2 chart with declared chords, **When** it is analysed (F6), **Then** the chord-based metrics are
   measured from the declared chords instead of `unknown`, and the output says the chords were declared.
2. **Given** a version-2 chart, **When** the format preview (F5) runs, **Then** the version line and every `CHORDS` line
   keep their bytes, and the expansion-equality proof also compares the declared chords.
3. **Given** a version-2 song whose chord list was changed in the studio, **When** it is refreshed to chart text (F8),
   **Then** the refresh refuses and names the first chord that differs; with the chords unchanged it keeps every byte.
4. **Given** a SECTION patch (F3) that changes a `CHORDS` line, **When** it is staged, **Then** the chord change is
   listed as an effect and is in scope only when its bars lie inside the patch's time range; otherwise the patch is
   refused as out of scope.

### Edge Cases

- A version line after the first PAT or SECTION: read exactly as today (an error at that line); the chart stays
  version 1.
- An unknown version (`CHART 3`, `CHART two`): an error naming the versions this build reads; nothing is guessed.
- A slash chord (`D/F#`): the bass note F sharp is a chord tone.
- A chord covering a bar where the metre changes: the strong-beat rule is applied per bar with that bar's metre.
- Notes with a looseness offset: a note within half a sixteenth (plus the lane's looseness, at most 3 ticks) of a strong
  beat counts as on it, so the seed does not change the observation; a pattern's `late=` offset is at most half a step.
- A drum lane named in a fit request, or a lane that does not exist in the dialect: not observed (only the bass lanes of
  the dialect are read).
- Very many chord-fit notes: each section and lane gives at most one note, with at most 8 located misses listed and the
  full count given.
- An MCP or studio caller asking for version 2 behaviour on a version-1 chart: nothing changes; the version comes only
  from the chart text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A chart declares version 2 with one song-header line `CHART 2` before its first PAT or SECTION line. A
  chart without that line is version 1. The dialect name (industrial or funk) is still given by the caller as today.
- **FR-002**: Version 1 of both dialects is frozen: the reader, codes, expansion, timing rules (`mgchart-timing/1`),
  check, format, refresh, patch, analysis and corpus outputs for version-1 text keep their current bytes, including for
  text that contains `CHORDS` lines or a `CHART` line after its first PAT or SECTION. None of the 400 delivered songs
  and none of the committed fixtures contains a `CHART` or `CHORDS` line.
- **FR-003**: In a version-2 chart, a SECTION may hold any number of `CHORDS <bars> <chord>` lines, one chord each,
  where `<bars>` uses the section's existing bar-range form and `<chord>` is a chord name the product's chord reader
  accepts (for example `C`, `Em`, `G7`, `F#m7b5`, `D/F#`).
- **FR-004**: `CHORDS` lines make no notes and change no timing: a version-2 chart's notes, controls, tempo and metre map
  and its MIDI file are byte-identical to the same text without its version and `CHORDS` lines read as version 1.
- **FR-005**: In a version-2 song, the declared chords become the song's chord list (one entry per CHORDS line, marked
  declared, not estimated). Bars without a declared chord have no chord.
- **FR-006**: CHORDS and version problems are located errors with stable codes in the existing F1 form (code, severity,
  phase, line and column span): `chart.version.unknown` (a `CHART` line before the first PAT or SECTION that does not say 2), `chart.chords.symbol` (unreadable
  chord name), `chart.chords.bars` (bars outside the section or unreadable), `chart.chords.overlap` (a bar covered twice).
- **FR-007**: The F1 check of a version-2 chart adds one chord-fit observation per section and bass lane that has at
  least one strong-beat note under a declared chord: code `chart.check.chord_fit`, severity note, phase check, the
  section, the lane, the strong-beat note count, the chord-tone count and up to 8 located misses (bar, step, pitch,
  chord). Notes never change the verdict.
- **FR-008**: The check summary of a version-2 chart reports, per section, whether chords were declared and how many bass
  lanes were observed. Version-1 output carries none of these new fields.
- **FR-009** (F6 analysis): for a version-2 chart with declared chords, the analysis uses the declared chord list, so
  chord-based metrics are measured, and the output marks the chord source as declared; without declared chords they stay
  `unknown`. The analysis still never infers a chord map.
- **FR-010** (F5 format preview): no format rule changes a version line or a `CHORDS` line; the expansion-equality proof
  also requires an equal chord list.
- **FR-011** (F8 refresh): a version-2 refresh keeps the version and `CHORDS` lines' bytes when the score's chord list
  equals the declared one, and otherwise refuses naming the first differing chord (code `chart.refresh.chords`). The
  minimum stage of F8 has no canonical export, so none is added here.
- **FR-012** (F3 patch): a SECTION patch may change `CHORDS` lines; each chord change is listed as an effect and is in
  scope only inside the patch's time range. The version line is outside every block and is never patched.
- **FR-013** (F2 repair loop): chord-fit notes are never sent for repair; the FR-006 errors are, like any other error.
- **FR-014**: The regression set stays byte-identical, with no expected file edited: the fixtures
  `tests/fixtures/chart/industrial-035.mgchart`, `funk-002.mgchart` and `expected.tsv`, the chart texts in
  `tests/fixtures/ai_verbs/` and `tests/fixtures/proof_d/cases/*/case.json`, and the results of the tests
  `core.chart_reader`, `core.chart_expand`, `core.chart_parity`, `core.chart_project`, `core.chart_corpus`,
  `core.chart_check`, `mcp.chart_check`, `core.chart_format`, `mcp.chart_format_preview`, `cli.studio.chart_format`,
  `core.chart_patch`, `core.chart_repair`, `core.chart_repair_loop`, `mcp.chart_patch`, `cli.studio.chart_patch`,
  `core.chart_trace`, `core.chart_refresh`, `mcp.chart_from_score`, `cli.studio.chart_from_score`,
  `mgl.chart_analysis`, `cli.studio.chart_analyze` and `mgl.chart_analysis_planted_corpus`.
- **FR-015**: No new studio command and no new MCP tool. The existing chart commands and tools accept version-2 text;
  their schemas gain only optional fields that appear for version 2.
- **FR-016**: Everything stays Qt-free, offline and read-only where it is read-only today; no provider is called.

### Key Entities

- **Dialect version**: 1 or 2, read from the chart text; stored with the song beside the dialect name only when it is 2.
- **Declared chord**: section, first and last bar (and step when given), chord name, its pitch classes and bass note,
  source line.
- **Chord-fit observation**: section, lane, strong-beat notes, chord-tone notes, located misses (bar, step, pitch,
  chord), severity note.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the FR-014 regression set passes with zero edits to expected bytes, hashes or golden files.
- **SC-002**: For both committed fixtures, a version-2 copy with chords on every section expands to a MIDI file whose
  SHA-256 equals the fixture's recorded hash in `expected.tsv`.
- **SC-003**: A planted version-2 chart with 10 known strong-beat bass notes, 7 of them chord tones, reports exactly
  10 and 7, lists the 3 misses with their bars and steps, and stays accepted.
- **SC-004**: Each FR-006 error is found at its planted line with its code, in 5 planted charts per dialect, with no
  other new finding.
- **SC-005**: The 400-song F1, F5, F6 and F8 corpus development runs, repeated after the change, give per-song tables
  byte-identical to the recorded runs (C:/GIT/MidiGenesis-tmp/f1-corpus, f5-corpus, f6-corpus and f8-corpus), apart
  from timing columns (milliseconds).
- **SC-006**: A version-2 fixture goes through F6, F5, F8, F3 and F2 with the outcome of User Story 4, 5 of 5.

## Assumptions

- The version is declared in the text, not by a new dialect name, so callers keep `--dialect industrial|funk` and the
  corpus manifests need no change (lead default, reversible).
- One chord per `CHORDS` line keeps the line simple to read and to locate errors on (lead default).
- The chord reader is the product's existing chord-symbol reader; chords it cannot read are errors, not guesses.
- The strong-beat rule is the existing one of the harmony metrics; "sequencer" in the design means the industrial `SEQ`
  lane; funk has no sequencer lane, so its bass lanes are `BASS` and `SYNB`.
- Out of scope: harmony gates, chord suggestions, generating chords, chord tracks in the MIDI file, changing any
  version-1 behaviour, and chord fit for lanes other than the bass lanes (a later id may widen it).

## Dependencies

- Reader and expansion (MG-3570, MG-3571), the chart project (MG-3573), the corpus manifests (MG-3574).
- F1 check (MG-3593) codes and form; F5 format preview (MG-3594); F8 traces and refresh (MG-3595); F3 patch and F2 repair
  loop (MG-3596, MG-3597); F6 analysis (MG-3598). F2 and F3 changed the reader most recently, so the build starts from a
  main that contains them.
- The product's chord-symbol reader and the harmony metrics' strong-beat rule.
