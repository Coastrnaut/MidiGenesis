# Feature Specification: Graded album timbre consistency (MG-2667, extends MG-695)

**Feature Branch**: `feat/r7-g144-album` (slot 1)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2667, rule-8 addition to the passed MG-695 (album checks: palette, signature, arc
baseline and order profiles). Residual: AC-1 report palette distance and a false positive rate on unrelated tracks (a
threshold alone is insufficient); AC-8/AC-9 no graded timbre-consistency metric is computed, only the declared-palette
violation check."

The words used here: the **palette** is the album bible's list of instrument programs (General MIDI program numbers);
a **pitched part** is a song track that is not drums or percussion and holds notes; a **program family** is one of the
16 General MIDI groups of eight programs (program number divided by 8); a **song version** is the stored song an album
track points to.

## Clarifications

### Session 2026-12-22

- Q: What status does the reading carry when the palette is declared but no track has a song version? → A:
  `not_measured`, with every track listed under not measured and the summary values null; `measured` only when at
  least one track has a pitched part to read.
- Q: Should the false positive rate be part of the command output? → A: No; the command has no ground truth for
  "unrelated" tracks, so the rate is computed and asserted on planted inputs in the core test only.
- Q: Which song version of a track is read? → A: The one the album revision points to (the same versions `album check`
  reads), never a newer branch head.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A graded timbre reading per track and album (Priority: P1)

A person who declared a palette asks how closely each song's instruments keep to it. The new read-only command reports,
per album track with a song version, its pitched parts' programs, the share in the palette (`exact`), the share in a
palette family (`family`) and `distance` = 1 - exact; and for the album the mean exact, the mean family, the lowest and
highest track exact and the tracks not measured. It is a descriptor, never a quality judgement, and it never changes the
album check outcome.

**Why this priority**: AC-8/AC-9 (no graded metric) and the palette distance of AC-1.

**Independent Test**: core test `core.album_timbre_consistency` on planted songs with known programs.

**Acceptance Scenarios**:

1. **Given** a palette {0, 32, 48} and a track whose three pitched parts use 0, 32 and 48, **When** it is measured,
   **Then** exact 1.0, family 1.0, distance 0.0.
2. **Given** the same palette and a track with four pitched parts, one using program 81 (family 10, not in the palette),
   **When** it is measured, **Then** exact 0.75 (exactly 1 - 1/4), family 0.75, distance 0.25.
3. **Given** a part using program 1 (family 0, like palette program 0) instead of 0, **When** it is measured, **Then**
   exact drops by 1/parts and family stays 1.0.
4. **Given** an album of three measured tracks and one without a song version, **When** it is measured, **Then** the
   summary means use the three measured tracks only and the fourth is listed under not measured.

---

### User Story 2 - False positive rate on unrelated in-palette tracks (Priority: P1)

A reviewer checks that the palette check does not flag tracks that keep to the palette though they are otherwise
unrelated (different keys, tempos, notes). On a planted set of unrelated in-palette tracks, the existing palette check
flags none and every track's exact is 1.0, so the false positive rate (flagged tracks / in-palette tracks) is 0.

**Why this priority**: AC-1's false positive rate; a threshold alone does not show it.

**Independent Test**: part of `core.album_timbre_consistency`: the rate is computed and asserted 0 over 5 planted
unrelated tracks; and the planted out-of-palette track is flagged (the check is not blind).

**Acceptance Scenarios**:

1. **Given** five unrelated planted songs whose pitched parts use only palette programs, **When** the palette check and
   the timbre reading run, **Then** 0 of 5 tracks are flagged and all five exact values are 1.0.
2. **Given** one more track with a planted off-palette part, **When** they run, **Then** that track (only) is flagged and
   its exact is below 1.0.

---

### User Story 3 - The command (Priority: P2)

`midigenesis_ws studio album timbre --json` reports the reading for the album head (or `--album TOKEN`). Without an
album it refuses with the album commands' usual code; with an empty palette the status is `not_applicable` and no share
is computed.

**Why this priority**: makes the reading usable from the studio, MCP and scripts.

**Independent Test**: CTest `cli.album_timbre` on a fixture album without song versions and with an empty palette.

**Acceptance Scenarios**:

1. **Given** a project without an album, **When** the command runs, **Then** exit 7 `ws.album.none`.
2. **Given** an album with a palette but no song versions, **When** the command runs, **Then** status `not_measured`,
   every track is listed not measured, the summary values are null and the exit is 0.
3. **Given** an album with an empty palette, **When** the command runs, **Then** status `not_applicable` with a reason.
4. **Given** the same project, **When** the command runs twice, **Then** the outputs are byte-identical.

### Edge Cases

- A track whose song has no pitched part with notes: measured with 0 parts; exact, family and distance are null (not 0,
  not 1) and it is excluded from the means.
- A palette listing the same program twice: counted once.
- Drums on channel 10 with a program number: never counted (not a pitched part), as in the MG-695 palette check.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST compute per album track with a song version: the sorted unique programs of its pitched
  parts with notes, the number of such parts, `exact`, `family` and `distance` as defined above, each rounded to no
  more than 6 decimals in output.
- **FR-002**: The system MUST compute the album summary: mean exact, mean family, min and max track exact over tracks
  with at least one pitched part, the number measured and the list of tracks not measured.
- **FR-003**: With an empty palette the reading MUST be `not_applicable` with a reason and no shares; with a palette
  and no track read it MUST be `not_measured`; otherwise `measured`.
- **FR-004**: The reading MUST be labelled a descriptor, never a quality judgement, and MUST NOT change the outcome or
  bytes of `studio album check`, the MG-695 checks or the autonomous album records.
- **FR-005**: `midigenesis_ws studio album timbre [--album TOKEN] --json` MUST be read-only, offline, deterministic and
  documented in the command catalogue; the Qt-free host refuses it like the other album commands.
- **FR-006**: The core test MUST assert the scenarios of stories 1 and 2, including the false positive rate 0 of 5 and
  the planted off-palette detection.

### Key Entities

- **Track timbre reading**: track id, measured, parts, programs, exact, family, distance.
- **Album timbre summary**: status, reason, palette programs, palette families, measured count, means, min, max, not
  measured tracks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A planted off-palette part among four lowers exact from 1.0 to exactly 0.75.
- **SC-002**: The false positive rate on 5 unrelated in-palette tracks is 0 of 5.
- **SC-003**: 100% of MG-695 tests and `album check` outputs are unchanged.
- **SC-004**: Two runs of the command give byte-identical output.

## Assumptions

- Proposed split (not built here): AC-2 (note-based signatures compared separately from declared inter-song relations),
  AC-3 (within/cross distributions with a matched project-family denominator and defined interpretation), AC-4..AC-7
  (re-assertions of the MG-695 suites: exact 90th percentile, named suites and thresholds, no-profile combinations).
- General MIDI families (8 programs each) are the family grouping; no timbre model or audio is used.
- The command adds a new album-only source file; it does not change the shared studio files of other slots.
