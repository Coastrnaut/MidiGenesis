# Feature Specification: MG-295 MIDI production enhancements

**Feature Branch**: `worktree-agent-a806927c512af0e77` (spec directory `295-mg-295-midi-production-enhancements`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-295 MIDI production enhancements: Add articulation mapping, controller lanes, per-track export, stem metadata and DAW import checklist. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Independent MIDI parser and actual DAW import if available. Use existing MidiGenesis code and preserve historical gates. Work in core export (src/export, src/midi; Qt-free) plus CLI flags; minimal GUI. Independent verification parser is a Python SMF reader written from the SMF spec. Actual DAW import (owner has Ableton Live 12 Standard) is pending human validation, never claimed passed. Research sources start at S150."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults chosen under the owner's standing instruction, not owner approvals.
No owner approval is relied on or implied; the real DAW import remains a human validation.

- Q: What exactly do the built-in articulation profiles write? → A: `none` writes nothing (default). `keyswitch-basic` maps normal/staccato/legato/accent/tenuto/marcato to keyswitch pitches 24/25/26/27/28/29 (C1..F1 with middle C = 60 = C4; Ableton Live displays these one octave lower, C0..F0), velocity 100, lead `max(1, ppq/16)` ticks before the note, length equal to the lead (the keyswitch ends exactly when the note starts). `cc-basic` writes controller 20 (undefined in the MIDI 1.0 controller table) with values 0/20/40/60/80/100 at the note start tick, ordered before the note. A mapping is emitted before the first mapped note of a track and then only when the articulation of the next note (by start, then pitch) differs. Notes sharing a start tick form a chord whose articulation is that of its lowest note (mixed articulations in a chord are counted as `mixed_chords`). A keyswitch occupies [max(0, t - lead, end of the previous keyswitch on the same pitch), t); when that start was moved it is counted as clamped; a note at tick 0 gets its keyswitch at [0, length) and is counted as clamped. User map files use `{"format":"mg.articulation_map","version":1,"id":...,"lead_ticks":...,"length_ticks":...,"velocity":...,"articulations":{"staccato":{"mode":"keyswitch","pitch":25},...}}`; unspecified articulations are "none".
- Q: What does a controller-lanes file look like and what are its limits? → A: `{"format":"mg.controller_lanes","version":1,"lanes":[{"track":<1-based index or exact unique name>,"target":"cc:<n>"|"pitch_bend"|"channel_pressure","interpolation":"step"|"linear","resolution_ticks":<n, default ppq/8>,"replace":false,"points":[{"tick":<n>}|{"bar":<1-based>},"value":<v>]}]}`. Points must be strictly increasing in time. Values: controllers and pressure 0..127, pitch bend -8192..8191. Refused controllers: 0, 32 (bank select), 6, 38, 96..101 (data entry, increment/decrement, NRPN/RPN), 120..127 (channel mode). Linear interpolation emits one value per resolution step from each point to the next, rounding half away from zero, always ending exactly on the last point; consecutive equal values are dropped. Limits: lanes/map file at most 1 MiB, at most 64 lanes, at most 200,000 rendered events in total. A lane and a `cc-basic` articulation on the same controller of the same track is a conflict error.
- Q: What is the folder layout and naming, and how is atomicity guaranteed? → A: `<dir>/<name>/` containing `<name>.mid` (full song), `stems/NN-<safe track name>.mid` (NN = 1-based position in the composition's track order, two digits), `stems.json` (format `mg.stems`, version 1) and `daw_import_checklist.md`. Tracks with no notes and no controller events get no stem and are listed as excluded (`empty`); with `exclude-muted`, muted tracks are excluded (`muted`). Files are first written to `<dir>/<name>.partial-<clock token>` and the folder is renamed into place; an existing destination is refused (`production.exists`), never overwritten.
- Q: How are the independent parser and the actual DAW import demonstrated? → A: An independent standard-library Python reader (`tests/oracles/smf_reader_independent.py`), written from the SMF 1.0 specification without importing or copying the product's reader or any other repository parser, parses every file of a reference export and checks every `stems.json` value, keyswitch placement and lane values against its own derivation (zero mismatches); a negative self-test feeds it corrupt files. The actual DAW import is human-only: sample exports are written to a user-local folder outside the repository (`%USERPROFILE%\Documents\MidiGenesis\MG-295-daw-samples`), the owner imports them into Ableton Live 12 Standard following `docs/production/daw-import-checklist.md`, and the evidence record `daw-import-record.json` stays `pending_human_validation` until the owner records the observed result.
- Q: Does the export touch locks, the project or the network? → A: No. Lanes and maps are applied to an in-memory copy at export time; the project file, locks and fixtures are unchanged, so lock invariants are trivially preserved and no approval flow is needed. The core export opens no network connections and uses no GUI framework; the studio action uses the defaults (`none` profile, no lanes, all non-empty tracks).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Per-track MIDI export with stem metadata (Priority: P1)

A producer has a finished MidiGenesis piece and wants to continue in a DAW. They export a "production MIDI"
folder: one full-song MIDI file, one MIDI file per track (each carrying the same tempo map, meter, key and
section markers so every file lines up at bar 1 when dropped into a DAW), and a metadata file that lists every
stem with its name, role, channel, General MIDI program, note count, pitch range, first and last event time,
duration and a content fingerprint. Nothing in the project is changed by the export.

**Why this priority**: Per-track files with consistent timing are the minimum a DAW user needs; the other stories
build on this folder.

**Independent Test**: export a generated piece; an independent MIDI reader (not the product's own) opens every
file, finds the declared tracks, tempo, meter and notes, and every metadata value (counts, ranges, fingerprints)
matches what the reader derives from the files.

**Acceptance Scenarios**:

1. **Given** a composition with N non-empty tracks, **When** the user exports production MIDI, **Then** the folder holds one full-song file, N per-track files, the metadata file and the import checklist, with deterministic names.
2. **Given** the same composition and options twice, **When** exported twice, **Then** every file is byte-identical.
3. **Given** the default options (no articulation mapping, no controller lanes), **When** exported, **Then** the full-song file is byte-identical to the existing MIDI export of the same composition (historical behaviour preserved).
4. **Given** a muted track and the "exclude muted" option, **When** exported, **Then** that track has no stem file and the metadata records it as excluded with the reason.
5. **Given** an unwritable or invalid destination, **When** exported, **Then** the export fails with a specific error and leaves no partial folder.

---

### User Story 2 - Articulation mapping to keyswitches or controllers (Priority: P1)

Notes in MidiGenesis carry an articulation (normal, staccato, legato, accent, tenuto, marcato). Sample libraries
in a DAW select articulations with keyswitch notes or controller values. The user chooses an articulation map
(built-in profile or their own file) and the export writes the matching keyswitch notes (shortly before the note
that needs them, only when the articulation changes) or controller values, so a library in the DAW plays the
intended articulation.

**Why this priority**: The articulation data already exists in the score but is lost in plain MIDI export.

**Independent Test**: export a fixture whose notes switch articulations with the keyswitch profile; the independent
reader finds exactly one keyswitch before each articulation change, at the documented pitch and lead time, and no
keyswitch otherwise; with the controller profile it finds the documented controller and value instead.

**Acceptance Scenarios**:

1. **Given** the "none" profile (default), **When** exported, **Then** no keyswitch or articulation controller is written.
2. **Given** a keyswitch profile and notes A(staccato) B(staccato) C(legato), **When** exported, **Then** keyswitches are written before A and before C only.
3. **Given** a map whose keyswitch pitch is also used by a musical note on that track, **When** exported, **Then** the export is refused with a collision error naming track and pitch.
4. **Given** a malformed map (unknown articulation, pitch outside 0..127, unknown mode, bad version), **When** loaded, **Then** it is refused with a specific error and nothing is written.
5. **Given** a drum track on the General MIDI percussion channel, **When** exported with any profile, **Then** articulation mapping is not applied to it and the metadata says so.

---

### User Story 3 - Controller lanes (Priority: P2)

The user adds automation lanes (for example expression, modulation or pitch bend) to chosen tracks from a lanes
file: points with a value, step or linear interpolation, and a resolution. The export renders each lane into
controller events on that track's channel, clamped to the legal range, without duplicate consecutive values.

**Why this priority**: Expressive lanes make DAW playback usable without hand-drawing automation, but the export
is useful without them.

**Independent Test**: export with a lanes fixture (a linear CC11 ramp and a stepped pitch-bend lane); the
independent reader recovers the exact event times and values that an independent calculation of the documented
interpolation predicts.

**Acceptance Scenarios**:

1. **Given** a linear lane from value 0 to 127 over one bar at a resolution of 1/8 beat, **When** exported, **Then** the reader finds the predicted controller values at the predicted ticks, ending exactly on 127.
2. **Given** a lane targeting a reserved controller (channel mode messages, bank select, RPN/NRPN and data entry), **When** loaded, **Then** it is refused with a specific error.
3. **Given** a lane for a track that does not exist, points out of order or out of range, **When** loaded, **Then** it is refused with a specific error naming the lane.
4. **Given** a track that already has controller events for the same target inside the lane's time range, **When** exported, **Then** the export is refused with a conflict error unless the lane says it replaces existing events.

---

### User Story 4 - DAW import checklist (Priority: P2)

Each production export contains a short checklist with the concrete values a person should see after importing
into a DAW (tempo, meter, bar count, track names and order, note counts, keyswitch pitches, controller lanes). A
repository document explains how to import the folder into Ableton Live 12 and other DAWs and how to record the
result. The real DAW import is a separate human validation and is recorded as pending until the owner performs it.

**Why this priority**: The acceptance asks for an actual DAW import if available; the owner has Ableton Live 12
Standard, so the product must make that check precise and repeatable, while never claiming it passed.

**Independent Test**: the generated checklist's values equal the metadata values and the independent reader's
values; the evidence records the DAW import as pending human validation.

**Acceptance Scenarios**:

1. **Given** an export, **When** the checklist is generated, **Then** every expected value in it matches the metadata file.
2. **Given** no human DAW result has been recorded, **When** evidence is reviewed, **Then** the DAW import is shown as pending, never as passed.

---

### User Story 5 - Command line and studio access (Priority: P3)

The command line offers a production MIDI export with flags for the articulation profile or file, the lanes file,
excluding muted tracks and the output name. The studio offers one menu action that exports production MIDI with
the default options to a chosen folder and reports the result.

**Independent Test**: CLI run against a generated project produces the folder; bad flags give usage errors; the
studio action has an accessible name.

## Edge Cases

- Empty composition or one with only empty tracks: export refused with a specific error.
- Duplicate or empty track names: stem file names stay unique and safe (index prefix, sanitized name).
- Note at tick 0 that needs a keyswitch: keyswitch is placed at tick 0 (cannot precede the start) and the metadata counts it as clamped.
- Keyswitch lead time longer than the gap to a previous note: keyswitch is shortened so it still precedes the note; overlapping keyswitch notes on the same pitch are never produced.
- Chord with mixed articulations: the lowest note decides; the metadata counts mixed chords.
- Existing destination folder: refused, never overwritten.
- Lane interpolation producing the same value repeatedly: duplicates are dropped.
- Pitch-bend lane values outside -8192..8191, controller values outside 0..127: refused at load time.
- Very large lanes (resolution 1 tick over many bars): bounded by a documented event limit; exceeding it is refused.
- Lanes or maps file too large or not JSON: refused with a parse error.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The export MUST write a full-song MIDI file, one MIDI file per exported track and a metadata file into a new folder, atomically (no partial folder on failure).
- **FR-002**: Each per-track file MUST contain the same conductor information as the full-song file (tempo changes, meters, key signatures, section markers, title) and exactly one track.
- **FR-003**: With default options the full-song file MUST be byte-identical to the existing MIDI export; existing MIDI fixture hashes MUST NOT change.
- **FR-004**: Exports MUST be deterministic (byte-identical files for identical input and options).
- **FR-005**: Articulation maps MUST support the modes "none", "keyswitch" (pitch, velocity, length, lead time) and "controller" (controller number, value) per articulation, with built-in profiles `none`, `keyswitch-basic` and `cc-basic`, and user files in a versioned format.
- **FR-006**: Keyswitches MUST be emitted only at articulation changes (and before the first mapped note), never on the percussion channel, and refused when they collide with musical notes on the same track.
- **FR-007**: Controller lanes MUST support controller, pitch-bend and channel-pressure targets, step and linear interpolation, a resolution, and an optional "replace" flag; reserved controllers MUST be refused.
- **FR-008**: Lane and map inputs MUST be validated with specific error codes before any file is written; size and event-count limits MUST apply.
- **FR-009**: The metadata MUST list for each stem: file name, fingerprint (SHA-256), size, track index, name, role, channel, program and General MIDI program name, note count, pitch range, first and last event tick, duration in seconds, keyswitch count, controller lanes applied, and exclusion status; plus song-level ppq, tempo map, meters, bars, duration and the options used.
- **FR-010**: The export MUST write a DAW import checklist whose expected values are generated from the metadata.
- **FR-011**: The project/composition MUST NOT be modified by the export (lanes and maps are export-time only).
- **FR-012**: The command line MUST expose the export with flags for profile/map file, lanes file, exclude-muted and name; invalid flags MUST exit with a usage error.
- **FR-013**: The studio MUST offer a single, accessibly named action to export production MIDI with defaults.
- **FR-014**: Verification MUST use an independent MIDI reader written from the published file format, not the product's reader.
- **FR-015**: The real DAW import MUST be recorded as a separate human validation, pending until performed; it MUST never be reported as passed by automation.
- **FR-016**: The export MUST make no network connections and the core part MUST not depend on the GUI framework.

### Key Entities

- **Articulation map**: id, version, per-articulation mapping (mode and parameters), keyswitch lead and length.
- **Controller lane**: target track, target (controller number / pitch bend / channel pressure), points (tick, value), interpolation, resolution, replace flag.
- **Production export**: folder with full-song file, stem files, metadata, checklist; options used.
- **Stem metadata**: per-stem facts and song-level timing facts, fingerprints.
- **DAW import record**: human-recorded result per DAW (pending until performed).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the reference export, the independent reader reproduces 100% of metadata values (note counts, pitch ranges, tick ranges, fingerprints, track names) with zero mismatches.
- **SC-002**: Keyswitch placement and controller lane values match the independent prediction with zero mismatches on the fixtures.
- **SC-003**: 100% of the documented invalid-input cases are refused with their specific error and write nothing.
- **SC-004**: Two consecutive exports are byte-identical; the default full-song file equals the existing export byte for byte.
- **SC-005**: All pre-existing MIDI fixture hashes are unchanged.
- **SC-006**: The DAW import checklist lists every value a person needs to check, and the DAW result stays "pending human validation" until the owner records it.

## Non-goals

- No audio stem rendering (audio export stays with MG-100/MG-294); "stems" here are MIDI stems.
- No vendor-specific articulation sets of commercial libraries; only generic, documented profiles and user files.
- No automatic DAW control, project file (.als) generation or plugin hosting.
- No change to the score model or the existing MIDI writer's output.
- No MIDI 2.0 / UMP output.

## Assumptions

- Ableton Live 12 Standard is the owner's DAW; any DAW that reads Standard MIDI Files format 1 is in scope of the checklist.
- Keyswitch pitch names follow the convention middle C = 60 = C4; the checklist also gives the number because DAWs differ (Ableton labels 60 as C3).
- Default keyswitch timing: lead and length `max(1, ppq/16)` ticks (a 64th note), see Clarifications.
- Dependency MG-294 is merged; the export reuses existing MIDI writing, safe file names and atomic writes.
