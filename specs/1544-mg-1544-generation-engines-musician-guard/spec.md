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

## Amendment 2026-12-12 (lead decision 20:48 EST, reversible)

- AC-2 default: `midigenesis generate` turns the guard on by default; `--no-guard-pad-bass` switches it off
  (`--guard-pad-bass` is still accepted and names the default; both together are refused). A package or project without
  the `guardPadBass` key stays off, so every stored song rebuilds byte for byte; a new package stores the key whenever
  the guard is on.
- AC-2 for the AI: MCP `generator.run` and the run tools built on it apply the same guard to Pad and Bass roles (never
  to pedal or drone engines, never to shaped notes), on by default, `guard_pad_bass: false` switches it off; the
  provenance names `pad_bass_guard: "repaired"` only when the line changed.
- Kept off (the request default stays off, so their outputs do not change): `midigenesis batch`, `studio bench`, the
  AI song path (`src/ai/ai.cpp`), the Qt library, and the evolution lab and comparative benchmark.
- No golden is edited here: the final run lists the goldens that differ, and each must name a repair in its report.
- AC-1 (cancelled preview) belongs to the window lane; the lead gives it to a Windows agent.

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions, owner rule 2026-12-04).

- Q: What counts as "one pitch repeated for more than 4 bars"? → A: A run of consecutive notes (in start order) with the same pitch, or one note, whose span from the first start to the last end is longer than 4 bars.
- Q: What counts as "fewer than 2 distinct pitches over 8 bars"? → A: An 8-bar window (starting at any bar of the section) holding at least two note starts, all with the same pitch.
- Q: What is a pedal request? → A: The role's engine is a pedal or drone engine (its id contains "pedal" or "drone"); such lines are left alone.
- Q: Does the guard change songs by default? → A: No. It is a detector plus a repair, applied by the song engine only when `ComposeRequest::guardPadBass` is on (default off), so every existing song and fixture stays byte-identical. Turning it on by default is a lead decision (posted).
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

## Success Criteria *(mandatory)*

- **SC-001**: 0 findings after repair on the planted line and in the guarded song.
- **SC-002**: 0 changes to non-degenerate lines.

## Assumptions

- AC-1 (preview cancellation) belongs to the GUI lane; requested with its test name.
- Tests are written and compiled, not run (owner direction 2026-12-12).

## Dependencies

- Song engine (`src/generators/song.cpp`, `include/midigenesis/generators/song.h`).
