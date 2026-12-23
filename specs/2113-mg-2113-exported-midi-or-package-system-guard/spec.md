# Feature Specification: Export reproducibility and fidelity guards (MG-2113)

**Feature Branch**: `feat/spec-ahead-9`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2113 (CAP-0498, actor system, artifact exported MIDI or package), five acceptance criteria:

- AC-1: the same plan and seed exported on Windows, Linux and macOS give a Standard MIDI File with the same sha256, checked by
  a cross-platform golden hash. Test `backlog.cap_0498.ac01_smf_hash_cross_platform_golden`.
- AC-2: the MusicXML check reports every measure whose duration does not match the time signature in force at that measure,
  including after a metre change. Test `backlog.cap_0498.ac02_musicxml_measure_duration_check`.
- AC-3: a note held across a section boundary keeps its full length in the export, so the count of clipped notes falls. Test
  `backlog.cap_0498.ac03_hold_note_across_section_boundary`.
- AC-4: studio export (including `--format archive`) embeds no build or wall-clock date, so the same input gives
  byte-identical files on any machine and run. Test `backlog.cap_0498.ac04_deterministic_export_no_wall_clock`.
- AC-5: two exports of the same full bundle have the same sorted list of relative paths and sha256, sound files included; a
  file left out of the comparison is named. The ledger text of AC-5 is cut off after "is named" and gives no test name; this
  spec uses `backlog.cap_0498.ac05_bundle_listing_identical` until the lead confirms the name.

Context found in the code (2026-12-22):

- The cross-platform note table of MG-3786 already hashes the SMF bytes of three MGL songs; nothing yet hashes the files the
  export commands write.
- The MusicXML structure check only checks element order.
- The MGL compiler shortens every engine note that crosses its section's end (`mgl.compile.clipped`).
- The studio archive export takes the current time and a random number for the archive's id, and its export manifest says
  `"reproducible": false`.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run, no owner question).

- Q: Which export routes does the golden table cover? → A: `studio export --format mid`, the production MIDI folder's full-song
  file (`studio export --format production`), and `midigenesis generate --out` for two presets; three plans or presets, two seeds each.
- Q: How does a plan ask for held notes? → A: a new song-level MGL statement `HOLD ACROSS SECTIONS` (absent = today).
- Q: Does a measure finding stop an export? → A: No; it is reported with the other score structure issues, as today's structure
  check is.
- Q: Where do the archive's times come from? → A: the time of the newest revision recorded in the exported workspace (the project's
  creation time when no revision has one); the archive id is derived from the archive's content list.
- Q: Does a content-derived archive id change how archives open? → A: No; opening reads the id only to show it, and two archives of
  the same version may share it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The same file on every system (Priority: P1)

A person who exports a song on Windows and a collaborator who exports the same song on Linux or macOS get the same MIDI file
byte for byte.

**Independent Test**: a golden table of sha256 values for the files the export routes write, checked on all three systems.

**Acceptance Scenarios**:

1. **Given** the golden table, **When** the export routes run on Windows, Linux or macOS, **Then** every sha256 matches.
2. **Given** a route whose output changes on purpose, **When** the table is regenerated, **Then** it goes into a new table version
   with the reason, never edited in place.

### User Story 2 - Measures that add up (Priority: P2)

The score check names every measure whose length does not fit the time signature in force there, so a score with a metre change
is checked against the right metre.

**Independent Test**: a score with 4/4 then 3/4 measures, one deliberately wrong after the change, gives exactly one finding.

**Acceptance Scenarios**:

1. **Given** a score where measure 5 (after a change to 3/4) holds four beats, **When** checked, **Then** the check names measure 5,
   its length and the 3/4 it needs.
2. **Given** every score the exporter writes from the test songs, **When** checked, **Then** there are no findings.

### User Story 3 - Held notes stay held (Priority: P2)

A musical plan can ask for notes that ring past their section's end to keep their full length, instead of being cut at the
boundary.

**Independent Test**: a plan with a long note in the last bar of a section; with the hold asked for, the note keeps its length and
the clipped count falls; without it, the output is as today.

**Acceptance Scenarios**:

1. **Given** a plan that asks to hold notes across sections, **When** compiled, **Then** a note that crosses the boundary keeps its
   length (unless the same pitch starts again on that track first, where it ends there), and the clipped count is lower than without
   the request.
2. **Given** a stored plan without the request, **When** compiled, **Then** the result is byte-identical to today.

### User Story 4 - Exports that do not depend on the clock (Priority: P1)

Exporting the same version twice, on any machine, gives the same bytes in every format, the portable archive included.

**Independent Test**: export each studio format twice with a different clock and a different random source; compare bytes.

**Acceptance Scenarios**:

1. **Given** a project version, **When** it is exported twice in each studio format with the clock moved between the runs, **Then**
   every file is byte-identical, and the manifest says `"reproducible": true` for every format.
2. **Given** a wall-clock date or a build date planted in one export, **When** compared, **Then** the comparison fails and names the
   file.

### User Story 5 - Whole bundles that compare (Priority: P2)

Two exports of the same full bundle, sound files included, list the same relative paths with the same sha256 values, and any file
the comparison leaves out is named with its reason.

**Independent Test**: export the bundle twice and compare the listings.

**Acceptance Scenarios**:

1. **Given** two exports of the same full bundle, **When** their listings are compared, **Then** they are equal, sound files
   included.
2. **Given** a file the comparison leaves out, **When** compared, **Then** the result names it and why.

### Edge Cases

- A pickup measure marked as implicit in the score is not reported as short.
- A measure with several voices is measured by its longest voice.
- A held note at the end of the song is still cut at the song's end.
- A held note meeting a locked note of the same pitch ends where that note starts.
- An archive of a workspace with no recorded revision time takes the project's creation time.
- A bundle without sound (sound off) lists no sound files and says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A golden table MUST hold the sha256 of the MIDI files written by the song export routes for fixed plans and seeds,
  and the check MUST pass unchanged on Windows, Linux and macOS.
- **FR-002**: The score check MUST report every measure whose length (its longest voice) differs from the time signature in force
  at that measure, naming the part, measure number, length and expected length; pickup measures marked implicit are exempt.
- **FR-003**: A plan MUST be able to ask for notes to be held across section boundaries; without the request, compilation MUST be
  byte-identical to today. With it, a crossing note MUST keep its length unless the same pitch starts again on its track first or
  the song ends, and the compile notes MUST give separate counts of held and clipped notes.
- **FR-004**: Studio exports in every format, the archive included, MUST be byte-identical for the same version regardless of the
  clock and random source, and MUST NOT contain a build date or wall-clock date; times inside an archive MUST come from the
  project's recorded history.
- **FR-005**: A bundle listing MUST give every file's relative path and sha256 in sorted order, sound files included; a comparison
  of two listings MUST say equal or name each differing, missing or left-out file with a reason.
- **FR-006**: Stored projects and songs MUST replay unchanged; no stored field changes meaning.
- **FR-007**: No test MUST call a provider or spend.

### Key Entities

- **Golden hash table**: versioned table of (route, plan, seed) → sha256.
- **Measure finding**: part, measure, length, expected length, time signature.
- **Bundle listing**: sorted (relative path, sha256) pairs plus the left-out files and their reasons.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of golden rows match on each of the three systems' CI runs.
- **SC-002**: In the metre-change fixture, exactly the 1 planted measure is reported; on the exporter's own scores of the test
  songs, 0 findings.
- **SC-003**: In the hold fixture, the clipped count with the hold request is lower than without it, and the held note's length
  equals its written length.
- **SC-004**: 2 exports per studio format with different clocks give 0 differing bytes.
- **SC-005**: 2 bundle exports give equal listings with at least one sound file in each; a planted extra file is named.

## Assumptions

- AC-1 builds on the MG-3786 cross-platform note table; the new table covers the export routes, not the generators again.
- The archive's id becomes a content-derived value when exported from the studio; the workspace command's archive export is
  outside this item's acceptance and keeps its behaviour.
- The size of the five parts (over 3 hours in total) calls for splits; see the plan.
