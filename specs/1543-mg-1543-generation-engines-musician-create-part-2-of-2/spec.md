# Feature Specification: Seed notes, verse theme reuse and an independent bass line

**Feature Branch**: `platform/macos-arm64` (macOS music lane; spec folder `specs/1543-mg-1543-generation-engines-musician-create-part-2-of-2`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1543 (generation engines, musician: create, part 2 of 2; source CAP-0181; nearest MG-819, MG-1111,
MG-648, MG-716, MG-003). MG-1538 (CAP-0180 AC-4, seed sensitivity) is merged into AC-1 here.
- AC-1: for every pitched engine, two different seeds give different notes, or the studio says the engine is
  seed-independent. Test `backlog.cap_0181.ac01_engine_seed_sensitivity_reported` [fail: the engine ignores the seed and
  no seed-independence note is shown].
- AC-2 (AC-3 merged into it): with theme reuse on, verse 2 restates verse 1's melody, re-fitted to the chords under each
  verse 2 note. Test `backlog.cap_0181.ac02_verse_theme_restated_and_refit` [fail: verse 2 is generated fresh, or verse 1
  notes are copied verbatim over different chords].
- AC-4: an independent bass line and the plain root line have the same rhythm and differ only in pitch, including
  anticipations. Test `backlog.cap_0181.ac04_independent_bass_differs_in_pitch_only` [fail: the independent line changes
  the rhythm or equals the root line].
Lane rules (lead, 2026-12-12 15:15 EST): code only in src/generators, src/arrange, src/composer, src/theory and their
tests; tests written and compiled, not run.

## Amendment 2026-12-12 (lead 19:43 EST)

- **AC-2 wording, as built:** with theme reuse on, verse 2 restates verse 1's melody with the same rhythm. Every
  **strong-beat** note is re-fitted to the chord sounding under it in verse 2 (the MG-621 snap). Off-beat notes keep
  verse 1's pitches. Reason: off-beat notes are the passing and neighbour tones that carry the theme's shape;
  re-fitting them too would turn the restatement into an arpeggio of the new chords and lose the theme. A verse 2 over
  the same chords is therefore identical to verse 1; over different chords the strong beats move (test part 6 drives
  the step on chords that really differ: catalogue fixture bars 1-4 i/VI against bars 5-8 III/VII).
- **Reachable:** `midigenesis generate --reuse-theme`, `--independent-bass` (opt-in `ComposeRequest::independentBass`:
  each Bass section passes through `bassint::independentBassLine`), the seed note in `midigenesis catalog <id>`
  (`seed_note=`) and MCP `generator.describe` (`seed_note`). A package (project) request stores `reuseTheme` and
  `independentBass` when on, so it rebuilds the same song. All off by default. Theme reuse in MGL is left out: MGL plans
  state their themes with THEME statements, and a song-level switch there would need grammar (lead decision).

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions, owner rule 2026-12-04).

- Q: What is a pitched engine, and how is seed independence decided? → A: A registered strategy with at least one role other than Drums and Percussion. Its seed note comes from the declared MG-253 seed policy first (independent or limited, with the declared reason), else from the MG-1262 measurement on the catalogue fixture (seeds 1 and 2). An engine that refuses the fixture gets "seed effect unknown" (not measured), never a silent pass.
- Q: Where does "the studio says" it? → A: The core gives one plain sentence per engine (`seedIndependenceNote`); showing it in the generator browser and `studio describe` is the GUI and CLI lanes' part (requested). The core sentence is empty only for an engine measured seed-sensitive with an open policy.
- Q: What is "verse 2" and "re-fitted"? → A: Any later section with the same section type (and the same number of bars) as an earlier one, for the song's theme track (its lead). Its notes are the earlier section's final notes moved to the new section's start; every strong-beat note that is not a tone of the chord now under it moves to the nearest chord tone within a fourth inside the register (the MG-621 snap). Rhythm, velocities and every other note stay.
- Q: Is theme reuse on by default? → A: No. `reuseTheme` is off by default and the existing route is unchanged byte for byte.
- Q: What is an anticipation and which chord does it follow? → A: A root-line note that starts before a chord change and still sounds at the change; it belongs to the chord after the change. The independent line gives it a tone of that chord.
- Q: How does the independent line choose pitches? → A: Deterministically: the first note under each chord (an anticipation counts as the first note of its chord) takes the root pitch class nearest the previous note; every other note takes the nearest non-root chord tone (the root if the chord has no other tone in the register), stepping away from the previous pitch when the root line repeats. If every pitch still equals the root line, the first non-first note takes the chord's fifth (or third). Rhythm (starts, durations) and velocities are copied.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know whether the seed matters (Priority: P1)

**Acceptance Scenarios**:

1. **Given** every built-in pitched engine, **When** its seed note is made, **Then** it is either measured seed-sensitive
   (empty note) or the note says "seed-independent" (declared or measured) or "seed effect unknown".
2. **Given** a planted engine that ignores the seed with an open policy, **Then** its note says it is seed-independent
   (measured), so the fail case cannot pass silently.

### User Story 2 - Verse 2 restates verse 1 over its own chords (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a song with verse, chorus, verse over chords that differ between the verses and `reuseTheme` on, **Then**
   the lead's second verse has verse 1's lead rhythm (starts shifted by the section offset, same durations).
2. **Given** the same, **Then** every strong-beat lead note of verse 2 is a tone of the chord under it (or has none
   within a fourth inside the register), and at least one pitch differs from verse 1 where the chords differ.
3. **Given** `reuseTheme` off, **Then** the song equals today's output for the same request.

### User Story 3 - An independent bass over the same rhythm (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a root line with one anticipation per bar, **When** the independent line is made, **Then** starts and
   durations equal the root line's note for note.
2. **Given** the same, **Then** at least one pitch differs, and each anticipation's pitch is a tone of the following
   chord.
3. **Given** a one-note-per-chord root line, **Then** the line still differs from it in at least one pitch.

### Edge Cases

- An empty root line gives an empty line. A note outside every chord keeps its pitch.
- A song with no repeated section type: `reuseTheme` changes nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `seedIndependenceNote(registry, info)` MUST return: declared policy independent → "seed-independent
  (declared): <reason>"; otherwise from the measurement: refused → "seed effect unknown (the engine refuses the
  catalogue fixture)"; same notes → "seed-independent (measured: seeds 1 and 2 give the same notes on the catalogue
  fixture)"; different notes → empty for an open policy, "seed-limited (declared): <reason>" for a limited one. A
  limited policy's reason is appended to the unknown and same-notes texts, so a limited engine that ignores the seed on
  the fixture is still said to be seed-independent there.
- **FR-002**: A predicate MUST tell pitched engines apart (a role other than Drums and Percussion).
- **FR-003**: `ComposeRequest::reuseTheme` (default false) MUST make each later section of an earlier section's type
  and length restate that section's final theme-track notes, shifted, with the MG-621 strong-beat re-fit, and add a
  report note per restated section.
- **FR-004**: With `reuseTheme` false the compose route MUST be byte-identical to today's.
- **FR-005**: `independentBassLine(rootLine, input)` MUST copy starts, durations and velocities, choose pitches by the
  Clarifications rule, give anticipations a tone of the following chord, and differ from the root line in at least one
  pitch when the line has a note that is not the first under its chord, or a chord with a tone other than the root.
- **FR-006**: Deterministic; Qt-free core; existing engines and fixtures unchanged.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of pitched engines get a sensitive result or a non-empty note.
- **SC-002**: Verse 2 rhythm equals verse 1 rhythm; 0 unreachable-free strong-beat off-chord notes in verse 2.
- **SC-003**: Independent line rhythm equals the root line in 100% of notes; at least one pitch differs.

## Assumptions

- Showing the seed note (GUI generator browser, `studio describe`) and a theme-reuse switch in the studio, MGL or MCP
  are outside this lane and are requested.
- Tests are written and compiled, not run (owner direction 2026-12-12).

## Dependencies

- MG-253 seed policy, MG-1262 seed sensitivity, MG-621 chord snap, the song engine (`src/generators/song.cpp`), MG-234
  bass interaction (`src/generators/textures/bass_interaction.cpp`).
