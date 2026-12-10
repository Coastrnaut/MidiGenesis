# Feature Specification: Section clips in the production MIDI pack

**Feature Branch**: `round8/mg-1037-1041-smf` (group G9; spec folder `specs/1040-mg-1040-section-clips-export-pack`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1040 (Round 8, handle F11-4, group G9, wave 2). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F12-AC02 (round8-master-plan.md section 6).
Predecessor MG-1039 (shared-file order S16: MG-1039, then this feature, then MG-1091 and MG-1077). Planning note
F11 open question 4 (default: cut at the clip end and report).

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended reversible default.

- Q: Are pickups (notes starting before the clip and sounding into it) ever written into the clip? → A: No; they are
  only listed in the clip's `pickups`, because writing them at local 0 would fabricate an attack the song does not have.
- Q: How are clip names turned into folder names? → A: With the same safe-name rule the stem files use; the name must
  be non-empty after cleaning and unique after cleaning (a clash is `production.clip_range` duplicate name).
- Q: Which controllers are made explicit at the clip edges? → A: Only sustain (CC64): the value in force at the start is
  written at local 0 when it is down (non-zero), and a pedal still down at the end gets value 0 at local `length - 1`;
  other controllers keep only their events inside the region (their state at the start is listed in the report as
  `controller_state`, not written).
- Q: Which stems.json versions does the independent production oracle accept after this feature? → A: 1, 2 and 3; it
  checks `clips` only for version 3, and its existing failure texts for versions 1 and 2 stay unchanged.
- Q: Which events at exactly the clip end belong to the clip? → A: None except the end-of-track and cut note-offs;
  the region is half-open [start, end), as the oracle's region rule (MG-1037).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Export an 8-bar section as loopable clips (Priority: P1)

A producer selects bars 9-16 (an 8-bar chorus) and exports it. The pack gains one clip file per track for that
region, starting at the region's first beat, exactly 8 bars long, so it loops cleanly in a DAW session view.

**Why this priority**: R8F12-AC02; producers build arrangements from section loops.

**Independent Test**: Export the fixture with a clip of bars 9-16; an independent reader checks each clip file's
length, its local note ticks and its conductor against hand-written boundary events.

**Acceptance Scenarios**:

1. **Given** a 4/4 song at 480 ticks per quarter and a clip of bars 9-16, **When** exported, **Then** each clip file
   has its notes at local ticks (absolute tick minus 15360), ends (end-of-track) at local tick 15360 (8 bars), and
   `stems.json` lists the clip with name, start bar 9, bars 8, absolute start tick 15360, end tick 30720 and its files.
2. **Given** a sustained note starting at bar 16 beat 3 (absolute 29760) with length 1920, **When** exported, **Then**
   the clip holds it from local 14400 to 15360 (cut at the clip end; note-off at the end, never after), and the clip's
   report lists the tail: track, pitch, original end 31680, cut end 30720.
3. **Given** a pickup note starting at bar 8 beat 4 (absolute 14880) and lasting into bar 9, **When** exported,
   **Then** the clip does not contain it (no fabricated note at local 0), and the clip report lists it as a pickup:
   track, pitch, start 14880, end.
4. **Given** the clip files, **When** each is read, **Then** every note-on has a matching note-off inside the file
   (no stuck note) and no event lies at or after the clip length except the end-of-track.

---

### User Story 2 - Invalid ranges are refused (Priority: P1)

A clip that starts before bar 1, has zero bars, ends after the song, or names an unknown section is refused with a
clear message and nothing is written.

**Why this priority**: R8F12-AC02 negative.

**Independent Test**: Request each invalid range; the export fails with `production.clip_range`, the destination
does not exist and no staging folder remains.

**Acceptance Scenarios**:

1. **Given** start bar 0, bars 0, a negative bar count, or a range ending after the song's last bar, **When** exported,
   **Then** the result is `production.clip_range` naming the clip and the reason, and nothing is written.
2. **Given** two clips with the same name, **When** exported, **Then** the result is `production.clip_range`
   (duplicate name), nothing written.

---

### User Story 3 - Clips keep the song's timebase (Priority: P2)

A clip of a song with tempo or meter changes carries the tempo and meter in force at its first beat and every change
inside it, at local ticks.

**Why this priority**: clips must play at the right speed and bar grid in the host.

**Independent Test**: Export a clip that starts after a tempo change and contains a meter change; the clip
conductor has the tempo in force at local 0 and the meter change at its local tick.

**Acceptance Scenarios**:

1. **Given** tempo 90 from bar 3 and a clip of bars 5-6 with a meter change to 3/4 at bar 6, **When** exported,
   **Then** the clip conductor has tempo 90 (666667 microseconds) and the current meter at local 0 and 3/4 at the local
   tick of bar 6.

### Edge Cases

- A note exactly ending at the clip start is not a pickup (it does not cross).
- A note starting exactly at the clip end belongs to the next region and is not in the clip.
- A note starting inside and ending exactly at the clip end is not cut and not reported.
- A track with no notes in the clip still gets a clip file only if it has notes or controls in the region; otherwise
  it is listed with `empty` and no file.
- Controller events inside the region are kept at local ticks; sustain at the edges follows FR-005.
- Exporting without clips gives exactly today's files and `stems.json` content except the version number and an
  empty `clips` array.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The production export MUST accept an optional list of clips, each with a unique name, a start bar
  (1-based) and a bar count, or a section label that resolves to its start bar and bars.
- **FR-002**: For each clip and each exported track with notes or controls in the region, the pack MUST write
  `clips/<clip name>/NN-<track>.mid` with the song conductor reduced to the region (state at the start at local 0,
  changes inside at local ticks) and the track's events at local ticks.
- **FR-003**: Crossing-note policy: a note starting inside the region and ending after it MUST be cut at the clip end
  and reported as a tail; a note starting before the region and ending inside it MUST be excluded and reported as a
  pickup; no note may be created, moved or lengthened.
- **FR-004**: Every clip file MUST end at the clip length (end-of-track at local `end - start`) and MUST have no
  note-on without a note-off and no event after the clip length.
- **FR-005**: A sustain pedal (CC64) held across the clip start or end MUST be made explicit (value at local 0 when
  down, value 0 at local `length - 1` when still down) and reported; other controllers keep only their in-region events
  and their state at the start is reported (Clarifications).
- **FR-006**: `stems.json` MUST become version 3 with a `clips` array: per clip name, folder, start bar, bars, start
  tick, end tick, length ticks, files (track index, file), empty tracks, pickups (track, pitch, start, end), tails
  (track, pitch, start, end, cut end), sustain edges (track, edge, tick) and controller state at the start (track,
  controller, value).
- **FR-007**: An invalid range (start bar below 1, bar count below 1, end after the song's last bar, unknown section
  label, duplicate name) MUST be refused with `production.clip_range` before anything is written.
- **FR-008**: Without clips, the song file and the stems MUST stay byte-identical to today; `stems.json` differs only in
  `version` 3 and an empty `clips` array.
- **FR-009**: The independent production oracle MUST accept version 3 and check every clip file (length, local ticks,
  no stuck note, conductor) against the song file; hand-written boundary expectations and planted wrong values (a
  tail not cut, a fabricated pickup note, a wrong clip length) MUST be checked.
- **FR-010**: The DAW import checklist MUST list each clip with its bars and length and the crossing-note policy.

### Key Entities

- **Clip request**: name, start bar, bars (or section label).
- **Clip record (stems.json)**: name, start_bar, bars, start_tick, end_tick, length_ticks, files, pickups, tails.
- **Boundary report entry**: kind (pickup, tail, sustain), track, pitch or controller, ticks.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of clip files have the exact clip length and 0 stuck notes.
- **SC-002**: 100% of crossing notes are either cut and reported (tails) or excluded and reported (pickups); 0
  fabricated notes.
- **SC-003**: 100% of invalid ranges are refused with nothing written.
- **SC-004**: Without clips, 0 song or stem bytes change.

## Assumptions

- Clips are requested through the production export options (library and tests); exposing them in the CLI
  (`midi-export --clip`) and the Studio export dialog is follow-up work for the export UI features (F22/F23), noted as
  an open question with that default.
- The production folder is the producer pack (planning note open question 2); the bundle gets no clips.
- Cut-and-report is the default policy (open question 4); a "carry full length" option is not offered now.
