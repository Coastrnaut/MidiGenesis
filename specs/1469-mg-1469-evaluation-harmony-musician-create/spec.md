# Feature Specification: MG-1469 A chord track written under a given melody

**Feature**: `1469-mg-1469-evaluation-harmony-musician-create` · **Created**: 2026-12-13 · **Updated**: 2026-12-21 · **Status**: Implemented; test runs wait for a build
**Input**: ledger AC-1 of MG-1469 (source CAP-0146); lead's sorted list of 2026-12-12 21:17 EST, group 5.

## User Scenarios & Testing

### User Story 1 (Priority: P1)

As a songwriter with a written melody I want the program to write chords under it that fit the melody, not a fixed loop.

1. **Given** a melody track, **When** `midigenesis harmonize SONG --melody lead --out OUT` runs, **Then** a chord track is added and the song's chords are replaced over the melody's bars, so that at least 80% of the melody's strong-beat notes are chord tones of the chord sounding there, and the progression is not one fixed loop (AC-1).
2. **Given** two different melodies, **Then** their progressions differ; **given** the same melody twice, the chords are the same.

### Edge Cases

- A bar whose strong-beat notes no single chord of the grammar holds (80% rule) is split in two halves when the bar splits evenly; `--no-split` keeps one chord per bar.
- Notes outside the key cannot be chord tones of the diatonic vocabulary and count against the share; the share is printed.
- Key changes are not followed: the song's key is used (a proposed follow-up).
- Refusals: unknown or empty melody track, a track name already taken, locked chords, unknown grammar or scale (exit 5).

## Background

Everything of this feature existed before 2026-12-21 (command, chord search, chord track, tests). Added then: the test reads the
share from the notes of the chord track instead of trusting the printed figure, and a fixed I-IV-V loop under the same melody must fail.

## Requirements

- **FR-001**: Strong beat = the bar's first tick or, in a bar with an even numerator, its exact middle.
- **FR-002**: Chords come from the vocabulary of the chosen harmonic grammar (pop by default), chosen by a best path scoring strong-beat chord tones (10), other chord tones (1), the grammar's transition weights (-4 when not allowed), -3 for a repeated chord, +1 for the opening and +3 for the final chord. Deterministic, no random draws.
- **FR-003**: The chord track (role Chords, default name Harmony, a free channel other than 10) plays block chords in 48..67, one note per pitch class.
- **FR-004**: The command prints the strong-beat share, the number of distinct chords and the progression.

## Success Criteria

- **SC-001**: `core.harmony.harmonize_melody` and `cli.harmonize` pass in the owner's final test run.
- **SC-002**: No existing output changes (a new command and new functions only).

## Proposed follow-ups (not part of this feature)

- "Given a melody and an open session, when the tool `melody.harmonize` is called with the melody track, then it proposes the same chords and chord track as `midigenesis harmonize` and changes nothing until the proposal is accepted."
- "Given a song whose key changes at bar N, when `midigenesis harmonize` runs over it, then the chords from bar N on come from the vocabulary of the new key."

## Clarifications

### Session 2026-12-13

- Q: Where does the AI reach it? → A: not yet through MCP: a new tool changes the tool counts and several generated catalogs that Windows regenerates; asked of the lead (macos.md) whether to add `melody.harmonize`.
- Q: Which grammar? → A: pop by default; `--grammar` picks any of the six built-in grammars.
