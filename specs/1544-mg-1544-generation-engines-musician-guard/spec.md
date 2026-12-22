# Feature Specification: Pad and bass degeneracy guard

**Feature Branch**: `platform/macos-arm64` (macOS music lane; spec folder `specs/1544-mg-1544-generation-engines-musician-guard`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1544 (generation engines, musician: guard; source CAP-0182).
- AC-1: stopping a slow generator preview, or changing strategy while it runs, discards the late result so it is never
  shown. Test `backlog.cap_0182.ac01_cancelled_preview_result_dropped`. **Outside this lane** (the preview runs in the
  GUI generator browser); requested.
- AC-2: pad and bass engines never output one pitch repeated for more than 4 bars, or a line with fewer than 2 distinct
  pitches over 8 bars, unless the plan asks for a pedal. Test `backlog.cap_0182.ac02_pad_bass_degeneracy_guard` [fail: an
  engine outputs one held pitch for a whole section with no pedal request].
Lane rules (lead, 2026-12-12 15:15 EST): code only in src/generators, src/arrange, src/composer, src/theory and their
tests; tests written and compiled, not run.

## Amendment 2026-12-12 (lead 21:23 EST: the 20:48 default is taken back)

- **On for new songs, off for saved ones** since [amendment 005](amendments/005-on-for-new-songs.md) (owner decision of 2026-12-21).
  MCP `generator.run` and its run tools write into a song and keep `guard_pad_bass`, default false. No stored song or package changes.
- **Sustained engines** are marked in the registry (`StrategyInfo::sustained`: `ambient_texture`, `drone_fifths`,
  `bass_pedal`, `hp_pedal_point`, `bi_pedal_to_walking`), and the guard checks the engine that really played the
  section (after a fallback, or the coordinated bass), not the requested id.
- **A pad is judged by its whole chord:** a held note is not stuck while other pitches sound with it for at least 3/4
  of its span, and an 8-bar window counts every pitch sounding in it.
- **An intended one-note part** survives: `--one-note-riff ROLE[,ROLE]` (stored as `oneNoteRiff`), MCP
  `one_note_riff`.
- **Every repair is named:** `generate` prints `pad_bass_repair: section=... track=... bars=A-B engine=... reasons=...`;
  MCP returns `pad_bass_repairs` ([{bar, pitch, reason}]).
- **Every route has the guard** since [amendment 004](amendments/004-every-route.md) (2026-12-21): the window's compose, engine
  tracks in MGL plans (so MCP `generator.apply`), the AI song path, `song-from-source`, pipeline, regenerate and recipes. Each can
  switch it on, stores the setting with the song and names every repair. Amendment 005 says for which songs it is on.
- AC-1 (cancelled preview) belongs to the window lane; the lead gives it to a Windows agent.

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions, owner rule 2026-12-04).

- Q: What counts as "one pitch repeated for more than 4 bars"? → A: A run of consecutive notes (in start order) with the same pitch, or one note, whose span from the first start to the last end is longer than 4 bars.
- Q: What counts as "fewer than 2 distinct pitches over 8 bars"? → A: An 8-bar window (starting at any bar of the section) holding at least two note starts, all with the same pitch.
- Q: What is a pedal request? → A: The role's engine is a pedal or drone engine (its id contains "pedal" or "drone"); such lines are left alone.
- Q: Does the guard change songs by default? → A: No. It is a detector plus a repair, applied by the song engine only when `ComposeRequest::guardPadBass` is on (default off), so every existing song and fixture stays byte-identical. Turning it on by default is a lead decision (posted). Answered by the owner on 2026-12-21: on for new songs only (amendment 005); the library default stays off.
- Q: How is a degenerate line repaired? → A: Notes longer than 2 bars are split at 2-bar steps into notes of the same pitch; then, in start order, a note that would continue a same-pitch run already 2 bars long takes another tone of the chord at its start (nearest, inside the register), or a scale step when the chord offers none. Starts, durations, velocities and the note count after splitting are kept.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No stuck pad or bass (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a planted bass line holding one pitch for a whole 8-bar section, **When** the detector reads it, **Then** it
   reports both findings (run longer than 4 bars, 8-bar window with one pitch).
2. **Given** that line, **When** it is repaired, **Then** the detector reports nothing, every note is inside the
   register, the repaired notes cover the same time, and no pitch run is longer than 4 bars.
3. **Given** a line with pitch changes every bar, **Then** the detector reports nothing and the repair changes nothing.
4. **Given** a song whose bass role uses a non-pedal engine over a one-chord section, with `guardPadBass` on, **Then**
   the bass and pad tracks have no finding in any section; with it off the song equals the plain request's.
5. **Given** a pedal engine (`bass_pedal`), **Then** the song engine leaves its line alone even with the guard on.

### Edge Cases

- An empty line: no finding, nothing changed. A window with a single note start is not a finding (one note is not a line).
- No chord at a note: a scale step is used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A detector MUST return findings `pad_bass.long_run` (span > 4 bars) and `pad_bass.single_pitch_window`
  (8-bar window, >= 2 starts, 1 pitch) with the bar where each starts.
- **FR-002**: A repair MUST remove every finding of FR-001 for lines whose register holds at least two chord tones or
  scale steps, keeping starts, durations (after splitting) and velocities.
- **FR-003**: `ComposeRequest::guardPadBass` (default false) MUST apply the repair to Pad and Bass tracks per section,
  skipping pedal and drone engines, and report each repaired section.
- **FR-004**: With the flag off the route MUST be byte-identical.
- **FR-005**: Deterministic; Qt-free core.
- **FR-006**: Every route that makes notes MUST meet R-001 to R-005 of [amendment 004](amendments/004-every-route.md).

## Success Criteria *(mandatory)*

- **SC-001**: 0 findings after repair on the planted line and in the guarded song.
- **SC-002**: 0 changes to non-degenerate lines.
- **SC-003**: On each of the 7 routes an engine that writes a stuck line gives at least 1 finding with the guard off and 0 with it on.

## Assumptions

- AC-1 (preview cancellation) belongs to the GUI lane; requested with its test name.
- Tests are written and compiled, not run (owner direction 2026-12-12).

## Dependencies

- Song engine (`src/generators/song.cpp`, `include/midigenesis/generators/song.h`).
