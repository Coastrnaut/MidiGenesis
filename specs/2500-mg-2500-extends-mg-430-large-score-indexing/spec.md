# Feature Specification: Active-track edit latency on a huge score (MG-2500)

**Feature Branch**: `feat/spec-ahead-5` (spec directory `2500-mg-2500-extends-mg-430-large-score-indexing`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2500 (R8-227), a rule-8 test addition to the passed MG-430 large-score indexing, started under owner
decisions 311 and 323 (group R7-G062, evaluation). AC-1: measure the active-track edit latency on a huge score @
latency report.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: What is already measured, so the addition does not repeat it? → A: tests/core_standalone/large_song_path_check.cpp
  (tests/performance.cmake) times one Scene::rebuild after a one-note move on notes1m and checks the reuse count once.
  This feature adds the distribution over many edits to the benchmark's latency report and a test of that report
  block; the existing check is unchanged.
- Q: How many edits and warm-ups are measured? → A: 3 warm-ups and 20 measured active-track edits; the full rebuild
  (`Scene::build` of the edited song) 2 warm-ups and 5 measured, so a bench run adds at most a few seconds.
- Q: When does the block run? → A: Whenever the large project's `edit_latency` block runs (default run and
  `large_only`); `--params {"active_track_edit": false}` leaves it out.
- Q: Which track is active? → A: The lead track of the stress song (role Lead); the edit cycles through its notes in
  song order, pitch +1 folded at 127.
- Q: Where is the test registered? → A: In tests/performance.cmake beside large_song_path_check, as
  `backlog.r8_227.ac01`, RUN_SERIAL, timing bounds only in optimised builds.

## Background

MG-430 indexed each track of the piano-roll scene and lets a scene rebuild take over the tracks that did not change from
the previous scene. Its tests time frame preparation and hit tests on the 100,000-note stress song, and the MG-1814
benchmark times "one note edit to playable SMF bytes" on its own synthetic project. Nothing measures what a person feels
when they edit one note on the active track of a huge score: the time until the scene is ready to draw again, and whether
the six untouched tracks were reused rather than re-indexed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Edit latency on the active track (Priority: P1)

A developer runs the benchmark and reads, in its latency report, the time from one note edit on the active track of the
1,000,000-note stress song to a rebuilt scene (median, p95, max over the measured edits), the number of tracks reused
per rebuild, and the full-rebuild time for comparison.

**Why this priority**: AC-1; the only acceptance item.

**Independent Test**: on the `notes1m` stress case, 20 measured edits on the lead track each report 6 reused tracks;
the active-track p95 is printed beside the full-rebuild p95 and, in optimised builds, is smaller than it.

**Acceptance Scenarios**:

1. **Given** the `notes1m` stress case and the lead track active, **When** 20 measured single-note pitch edits (after 3 warm-ups) are each followed
   by a scene rebuild from the previous scene, **Then** every rebuild reuses 6 of 7 tracks and the report lists median,
   p95 and max in milliseconds.
2. **Given** the same edits rebuilt without a previous scene (full rebuild), **Then** 0 tracks are reused and its
   timings are reported beside the active-track ones.
3. **Given** a non-optimised build, **Then** the report says `comparable: false` and no time bound is asserted.
4. **Given** an optimised build, **Then** the active-track p95 must be below the full-rebuild p95 and below a loose
   sanity bound of 250 ms; design targets are compared in the evidence text only.

### Edge Cases

- The edit stays inside the track (pitch +1, folded at 127); no note is added or removed, so note ids stay stable.
- The drum track is never the active track in this measurement.
- The stress song is generated from its seed; no file is read.
- Stored projects and songs are not touched; the bench writes only its own report.
- If the stress case or a scene build fails, the block carries the error code and no timings, and the run lists
  `edit_latency/active_track_edit` among its failures like the other blocks.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The benchmark's latency report MUST add an `active_track_edit` block for the `notes1m` stress case:
  case name, notes, active track, edits measured, warm-ups, median/p95/max ms for the active-track rebuild and for the
  full rebuild, and reused tracks per rebuild (min and max).
- **FR-002**: The block MUST state its rule: "one note edit on the active track to a rebuilt scene; the scene takes over
  every untouched track".
- **FR-003**: A test MUST assert the reuse count (6 of 7) on every measured edit and, in optimised builds only, the
  ordering and sanity bound of US1 scenario 4.
- **FR-004**: No metric, registry row, CHART input, stored song or existing report field changes.
- **FR-006**: The block runs whenever the large project's `edit_latency` block runs; `--params
  {"active_track_edit": false}` leaves it out, and the existing blocks are unchanged either way.
- **FR-005**: Offline and deterministic content; timing values vary by host and are never compared across hosts.

### Key Entities

- **Active-track edit timing**: case, active track, edits, warm-ups, active {median, p95, max}, full {median, p95, max},
  reused {min, max}, comparable.

## Success Criteria *(mandatory)*

- **SC-001**: On the reference host, the report shows the active-track p95 and the full-rebuild p95 for 1,000,000 notes.
- **SC-002**: A planted fault that rebuilds every track on each edit makes the test fail on the reuse count.

## Assumptions

- "Latency report" is the `studio bench run` report (MG-719/MG-1814/MG-3805 `edit_latency` section).
- The test is RUN_SERIAL like the other timing checks.
- Size about 1.5 h; no split.
