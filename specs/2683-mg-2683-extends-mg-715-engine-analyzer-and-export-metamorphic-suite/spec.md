# Feature Specification: Whole-song key metamorphic suite with guitar range (MG-2683)

**Feature Branch**: `feat/g-engines-6`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-2683, extends the passed MG-715 (engine, analyzer and export metamorphic suite). AC-1: transposing a
guitar voicing stays inside the guitar range on a guitar track. AC-2: engine equivariance is tested per engine; an entire
composed song in both keys needs a paired fixture. AC-3: a subset of engine invariance checks cannot close the whole verdict
matrix.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Which guitar range is checked, the fixed range of the voicing engines or the range of each guitar instrument? → A: The fixed guitar range [40, 76] of the MG-884 exemptions, for every track whose role is Guitar.
- Q: Are the songs composed with humanization on? → A: Yes, with every default of the song engine; only the key differs inside a pair.
- Q: May a pair's key B use another scale than key A? → A: No. A pair moves the tonic only; the scale is the same, so exact equivariance is the expected result.
- Q: Is a pair with a whole song longer than the preset form needed? → A: No. The preset form is the whole song; the paired fixture fixes the preset, seed and both keys.

## What already exists (MG-715, MG-884)

- `core.r6_mt_engines` runs every catalog engine alone on one fixture input in two moved keys (+3, -5) and records a verdict
  per engine. The guitar voicing engines (`ii_guitar_voicing`, `ii_picked_guitar`, `ii_strummed_guitar`) are declared
  exemptions whose bound keeps every note inside [40, 76] and on chord tones of the moved chord.
- Nothing composes a whole song in two keys and compares the songs. The engine table does not cover what the song engine adds
  around the engines (form, sections, energy rests, groove, humanization, instrument ranges, the arrangement steps).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A whole song in two keys (Priority: P1)

A maintainer changes the song engine. They want to know at once whether a song composed in one key and the same song
(same genre preset, seed, form and options) composed in another key still agree track for track: the same notes, every
pitch moved by the key distance, or, where a track may not move exactly, a stated reason and bound that holds.

**Why this priority**: the per-engine table cannot see what the song engine does between and after the engines.

**Independent Test**: run the whole-song suite on its committed pairs; every pitched track of every pair has a verdict, and
the run fails on any verdict that differs from the committed table.

**Acceptance Scenarios**:

1. **Given** a committed pair (preset, seed, key A, key B), **When** the suite composes both songs, **Then** for every
   pitched track it records `holds` when every note of the key B song is the key A note with the pitch moved by the key
   distance (same start, duration, velocity and order), else `fails` with the first differing note.
2. **Given** a drum or percussion track, **When** the pair is compared, **Then** its notes must be identical in both songs
   (drums do not move with the key), recorded as their own relation.
3. **Given** a `fails` verdict on a track, **When** the table is audited, **Then** it passes only when that track's row carries
   a declared song exemption whose bound holds on that pair; otherwise the run fails with "unexplained".
4. **Given** the committed verdict table, **When** a recomputed verdict differs, **Then** the run fails and names the row.

### User Story 2 - Guitar stays in the guitar range in both keys (Priority: P1)

A musician transposes a song with a guitar part. The guitar voicing must stay playable: every guitar note in both keys lies
inside the guitar range.

**Why this priority**: the ledger names it as the first ask (AC-1).

**Independent Test**: every pair includes a preset with a guitar track; the guitar range relation is recorded for both songs.

**Acceptance Scenarios**:

1. **Given** a pair whose preset has a guitar track, **When** both songs are composed, **Then** every note of the guitar track
   in key A and in key B lies inside the guitar range [40, 76], recorded as relation `guitar_range_both_keys`.
2. **Given** a planted guitar note at 77 or 39 in the key B song, **When** the relation is checked, **Then** it is refused.

### User Story 3 - The matrix is whole (Priority: P2)

**Why this priority**: AC-3, so the suite cannot quietly skip a track or a pair.

**Acceptance Scenarios**:

1. **Given** the committed pairs, **When** the suite runs, **Then** the number of verdict rows equals the number of tracks of
   all pairs times the relations that apply to them, and a missing or extra row fails the run.
2. **Given** planted faults (a pitch moved by the wrong amount, a moved onset, a drum note moved with the key, a guitar note
   outside the range, a missing track row, an exemption on a holding track), **When** the self-tests run, **Then** each is
   refused.

### Edge Cases

- A key B note that would leave MIDI 0..127 when moved: the pair's track records the case as inapplicable, never clamped.
- A track present in one song and absent in the other: a failure naming the track.
- A track whose instrument range folds notes by an octave in one key: a `fails` that needs a declared exemption with an
  octave bound; no silent pass.
- The pair file names an unknown preset or an invalid key: the suite fails with that error, nothing is recorded.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A committed paired-fixture file lists at least four pairs; each pair names a preset, a seed, key A and key B
  (tonic and scale, same scale in both keys) and the key distance; at least two pairs have a guitar track, at least one
  pair moves up and one moves down.
- **FR-002**: The suite composes both songs of each pair with the existing song engine and its defaults, changing only the
  key; it never changes generated songs or existing goldens.
- **FR-003**: Per pitched track it records `song_transpose_equivariant` (exact moved notes); per drum or percussion track
  `drums_fixed_across_keys`; per guitar track `guitar_range_both_keys`.
- **FR-004**: A failing `song_transpose_equivariant` row passes the audit only with a declared song exemption (track role
  and engine, reason, bound) whose bound holds; a stale exemption (the row holds) and an unknown exemption fail.
- **FR-005**: The verdicts are compared with a committed verdict table in the MG-715 schema; `--write` rewrites it.
- **FR-006**: Planted faults of User Story 3 scenario 2 are refused on every run (not in `--write`).
- **FR-007**: The suite runs as the CTest test `core.r6_mt_song`, Qt-free and offline, under a minute.

### Key Entities

- **Song pair**: preset, seed, key A, key B, key distance.
- **Verdict row**: pair id and track name as the component, relation, cases, verdict, counterexample, optional exemption.
- **Song exemption**: role, engine, reason, bound kind and range.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of the pitched and drum tracks of every committed pair have a verdict row; the row count is checked.
- **SC-002**: Every guitar track of every pair stays inside [40, 76] in both keys.
- **SC-003**: All six planted faults are refused.
- **SC-004**: The existing metamorphic tests and goldens are unchanged (byte-identical files).

## Assumptions

- The guitar range is the one of the MG-884 exemptions, [40, 76] (standard tuning, the instrument range the voicing engines
  use).
- Pairs use presets of the existing song engine; fixtures are synthetic requests, no songs from outside.
- Humanization is part of the song as composed by default and stays on; if its random draws depend on pitch, the track gets a
  declared exemption, not a changed engine.
