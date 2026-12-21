# Feature Specification: Album motif rule

**Feature Branch**: `feat/g-engines-3`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2599, a rule-8 addition to MG-629 (album layer).

## Clarifications

### Session 2026-12-20 (reversible defaults, no question asked)

- Q: Which part is built here? → A: the energy inputs of AC-5, the uncovered rule of AC-2 (every song states an album motif) with the motif count
  of the draft test ac04, and a check for the arc on compiled songs (draft test ac03).
- Q: Where is the rule shown? → A: only when asked for, in the existing album check. Without the request the output is
  the same as before.
- Q: Does the rule change the arc result? → A: no. The arc and the motif rule are reported side by side.
- Q: How many motifs must a bible hold? → A: 2 or 3, as in the production strategy. An album without any motif gets
  `not_applicable`.
- Q: Is a model called for the album bible? → A: no. That part is a proposed split.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which song leaves the album motifs out (Priority: P1)

A producer checks an album and sees, per song, whether it states at least one motif of the album bible.

**Why this priority**: it is the part of MG-629 that no feature covers.

**Independent Test**: `backlog.r8_326.ac04`.

**Acceptance Scenarios**:

1. **Given** an album of four songs that all state a motif, **When** the rule is checked, **Then** it passes and names
   the motifs per song.
2. **Given** the same album with one song that states no motif, **When** the rule is checked, **Then** it fails and
   names that song.
3. **Given** a song without a version, **When** the rule is checked, **Then** the song is `not_measured`, and the rule
   is not a pass.
4. **Given** a bible with one or four motifs, **When** the rule is checked, **Then** the motif count fails.

### User Story 2 - Check the arc on the real songs (Priority: P2)

A producer wants the album arc judged from the compiled songs, because the declared energy is only a plan.

**Independent Test**: `backlog.r8_326.ac03`.

**Acceptance Scenarios**:

1. **Given** songs whose declared energies keep the arc, **When** the opener's notes are made quiet and few, **Then**
   the arc on the compiled songs fails while the arc on the declared energies still passes.

### Edge Cases

- No motif in the bible: `not_applicable`.
- One song fails and another has no version: the rule fails.
- A very short motif can match by chance. The rule does not judge that; the motif map of MG-703 gives the chance rate.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST report per song `pass`, `fail` or `not_measured`, with the names of the stated motifs.
- **FR-002**: A song passes when it states at least one bible motif in any form the album metrics search for.
- **FR-003**: The rule MUST be `fail` when a measured song fails or the bible does not hold 2 or 3 motifs,
  `not_applicable` when the bible holds none, `not_measured` when only songs without a version are open, else `pass`.
- **FR-004**: The album check MUST show the rule when it is asked for, and MUST give unchanged output otherwise.
- **FR-005**: The arc check MUST use the measured energy, density and tempo of songs that have a version (behaviour of
  MG-629, checked here).
- **FR-007**: The album energy MUST be the mean of the readings that exist: plan energy, note density divided by 32 (at
  most 1) and mean velocity divided by 127. Without velocity this is the mean of the pilot's two readings.
- **FR-006**: The rule MUST NOT be called a quality score, and MUST work without a network connection.

### Key Entities

- **Motif rule**: outcome, motif count, and one entry per song with its outcome and motifs.

## Success Criteria *(mandatory)*

- **SC-001**: The fixture album passes with 4 of 4 songs; five planted albums each give the outcome of FR-003.
- **SC-002**: The planted quiet opener is noticed on the compiled songs and not on the declared energies.
- **SC-003**: The album check without the request gives the same bytes as before.

- **SC-004**: For each fixture song the two-reading and the three-reading energy equal the values computed by hand.

## The two-input energy (AC-5)

The album pilot (docs/lab/ep-pilot/REPORT.md) had two readings, plan energy and notes per second, and compared each on
its own; it had no combined value. MG-629 added the mean velocity and the combined value. Both are now stated in FR-007
and checked by `backlog.mg_2599.ac05_energy_inputs`.

## Parts already covered

| Part of the acceptance | Covered by |
|---|---|
| AC-1 user metre kept | MG-1279, `core.studio_song_accept_plan_value` (the brief's metre wins over the plan's) |
| AC-1 `ENERGY a TO b` changes notes | MG-637, `core.mgl_directives` |
| AC-3, AC-4 cross-track motifs, curves, metrics command | MG-630, `core.album_metrics` and the `album metrics` command in `workspace.album_cli` |
| AC-3 export into a fresh folder | MG-629, `workspace.album_cli` (exact folder content; a folder inside the project is refused) |

## Proposed split (ids are allocated by the lead)

1. **Album bible call** (AC-1, second part). Acceptance: "One announced and approved call returns an album bible that
   the album schema accepts; a second model's opinion is stored beside it and changes nothing; a refused, invalid or
   cancelled reply leaves the album unchanged; tests use a mock provider." Test `backlog.r8_326.ac02`. A real call
   needs the owner's approval.
2. **Album slot fields** (AC-6; no existing test checks these fields). Acceptance: "Each album slot can state brightness, metre, form template, length, album
   motif and transform; each stated field is checked on the song and reported as pass, fail or not measured; an album
   without these fields is stored and read back byte for byte." Test `backlog.mg_<id>.ac01_album_slot_fields`.

## Assumptions

- The motif search of the album metrics (MG-630) is reused; MG-629 and MG-630 are not changed.
