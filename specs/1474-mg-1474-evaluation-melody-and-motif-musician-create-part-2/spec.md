# Feature Specification: Song-level theme stream for MGL compile

**Feature Branch**: `feat/g015-evaluation`

**Created**: 2026-12-19

**Status**: Draft

**Input**: MG-1474 (ledger AC-2): "All sections draw on one song-level theme stream, so the basic idea recurs across
sections, and the output reports the phrase structure of each section." Test `mgl.compile.song_level_theme_stream`
[fail: each section seeds its own theme stream, so no idea recurs]. Split part 2 of CAP-0150 (artifact: MGL compile,
song-level theme); actor: musician.

## Clarifications

### Session 2026-12-19

Autonomous run: each answer is a documented, reversible lead default (no owner question needed).

- Q: Which tracks share the song-level stream? → A: Tracks whose arrangement role is lead; every other role keeps its per-section stream.
- Q: Does the option combine with chord following (MG-1539), engine families (MG-897) and boundary-aware mode (MG-760)? → A: Yes, independently: it changes only the key of the lead cell's main random stream; those steps run as before on the result.
- Q: Where does the phrase-structure report appear? → A: In the compile result (for core callers) and, on the CLI, as one stderr line per entry; the MIDI file is unchanged by the report.
- Q: Does the option change recompiles over a base with locked notes (`--base`)? → A: No; locked notes are merged exactly as before.
- Q: What phrase unit is used in a section of an odd number of bars? → A: Two-bar phrases from the section start; the last phrase is the remaining bar.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One basic idea across the song (Priority: P1)

A musician writes an MGL plan whose lead track is written by an engine in every section (intro, verse, chorus, verse).
Today each section's lead is drawn from its own random stream, so the opening idea of the verse never comes back in the
chorus. The musician compiles the plan with the song-level theme option and the lead's basic idea (its opening phrase)
recurs, exactly or varied, at the start of the other sections.

**Why this priority**: a song whose melody starts from a new idea in every section has no theme to remember.

**Independent Test**: compile one fixture plan twice with the same seed, once per section and once with the song-level
theme option, and count the sections whose opening lead phrase repeats the song's first lead phrase.

**Acceptance Scenarios**:

1. **Given** a plan with one engine-written lead track over three or more sections, **When** it is compiled with the
   song-level theme option, **Then** every lead section draws from one stream for that track and the first phrase of at
   least two later sections carries the same phrase letter as the song's first phrase (A or A').
2. **Given** the same plan compiled without the option, **When** the output is compared with the output before this
   feature, **Then** it is byte-identical (notes, metadata and diagnostics).
3. **Given** the same plan, seed and option, **When** compiled twice, **Then** both outputs are identical.

---

### User Story 2 - See the phrase structure of each section (Priority: P1)

With the option on, the compile output lists, for every section of every engine-written lead track, the phrase labels
of that section in order (for example `verse: A A' B A`), so the musician can see where the theme recurs.

**Why this priority**: the AC asks the output to report the phrase structure; without it the recurrence is invisible.

**Independent Test**: compile the fixture with the option and read the phrase-structure report.

**Acceptance Scenarios**:

1. **Given** the option, **When** a plan is compiled, **Then** the report has one entry per lead section (track, section,
   labels), in section order, and the labels follow the labelling rule in FR-005.
2. **Given** the option is off, **When** a plan is compiled, **Then** no phrase-structure report is produced.

---

### User Story 3 - Reproduce a song made with the option (Priority: P2)

The option is recorded in the compiled song's metadata, so reproducing the stored song replays it with the same streams.

**Acceptance Scenarios**:

1. **Given** a song compiled with the option, **When** its metadata is read, **Then** it names the song-level theme stream;
   **When** it is replayed, **Then** the replay uses the same option and gives the same notes.

### Edge Cases

- A track that is not a lead-role track, or a lead cell written by THEME or PHRASE material, is never changed.
- A lead section shorter than one phrase unit is one phrase.
- A lead section with no notes is still reported; each of its phrases is labelled `-` (never left out).
- A section that repeats by name (verse twice) draws the same song-level stream as every other lead section.
- The option together with the position cell seed keys (MG-1271): the song-level key is per track index, so renaming the
  track keeps its notes as well.
- Fallback engines (MG-636) still apply per section; the fallback draws from the same song-level stream.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: MGL compile MUST offer an opt-in song-level theme stream option; with it off (the default) every compiled
  output MUST be byte-identical to the output before this feature.
- **FR-002**: With the option on, every engine cell of a lead-role track MUST draw its random stream from one key per
  track for the whole song (`mgl/<track>/song_theme`, or `mgl/t<index>/song_theme` with position keys) instead of the
  per-section key; the per-cell variation, tension and tension-shape substreams keep their per-section keys.
- **FR-003**: Non-lead tracks and THEME/PHRASE cells MUST be unchanged by the option.
- **FR-004**: With the option on, the compile output MUST include a phrase-structure report: one entry per lead section
  (track name, section name, section index, phrase labels in order).
- **FR-005**: Phrase labelling rule: a section is cut into phrases of two bars from its start (the last phrase may be
  shorter). A phrase is described by its onsets relative to the phrase start and the successive pitch intervals of
  its highest pitch per onset. Phrases are
  compared in song order with the earlier distinct phrases of the same track: the same onsets and intervals as an earlier
  phrase take its letter; the same onsets, or at least half of the intervals equal position by position (over the shorter
  sequence, at least one interval), take its letter with a prime (A'); otherwise the phrase gets the next new letter (A, B,
  C, … then A2, B2 …). An empty phrase is labelled `-`.
- **FR-006**: `midigenesis mgl compile` MUST expose the option as `--song-theme` and print the phrase-structure report on
  standard error, one line per entry: `phrase structure: <track> <section>: <labels>`.
- **FR-007**: The compiled song's metadata MUST record `mgl.theme_stream = song` when the option is on (and nothing when
  off), and reproduce MUST read it and replay with the option.
- **FR-008**: The compile stays deterministic: same plan, seed and options give the same notes and report.
- **FR-009**: The feature MUST NOT change the CHART scoring, its lock rules or the definition of any metric; it adds no
  network access and keeps mg_core free of Qt.

### Key Entities

- **Song-level theme stream**: the one random stream a lead track's engine cells share for the whole song.
- **Phrase-structure entry**: track, section, section index and the ordered phrase labels of that section.

## Success Criteria *(mandatory)*

- **SC-001**: On the test fixture (a lead engine over four sections), with the option on, at least two sections after the
  first open with the song's first phrase letter (A or A'); with the option off, that count is lower.
- **SC-002**: With the option off, the fixture's compiled MIDI bytes equal those of the same compile before the feature
  (checked against the same compile with the option field left at its default).
- **SC-003**: With the option on, the report has exactly one entry per lead section of the fixture.
- **SC-004**: Two compiles with the option and the same seed give identical notes and reports.

## Assumptions

- "Lead-role track" means a track whose arrangement role is lead, the same rule the boundary-aware mode (MG-760) uses.
- Two bars is the phrase unit (the common basic-idea length in the existing phrase architecture engines); it is fixed here,
  not a setting.
- Whether the idea recurs depends on the engine: engines that build their line from a motif drawn first recur strongly;
  the fixture uses such an engine. The report shows the recurrence for any engine and never claims more than it measures.
- Studio GUI and MCP surfaces are out of scope; the CLI flag and the reproduce path are in scope.
