# Feature Specification: Pack and clip placement check

**Feature Branch**: `round8/mg-1088-1090-daw` (group G20; spec folder `specs/1089-mg-1089-pack-clip-placement-check`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1089 (Round 8, handle F22-2, group G20, wave 4). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md` ("#### MG-1089": "pack and clip placement check: one origin, clip
intervals, single conductor"; files `tests/daw/`; shared files none); master plan section 3.5 row "Stems / clips"
and R8F22; acceptance R8F22-AC02, native part only (round8-master-plan.md section 6). Planning note
`round8/plan-f07-f08:docs/lab/engineering/rounds/round8/planning/F22-producer-pack-daw-qualification.md` sections 3.2
("Pack mode") and 6. Dependencies MG-1041 (bundle and pack staging) and MG-1088 (report schema 2, exact compare),
both in this branch; the pack format is stems.json version 3 with the `clips` array of MG-1040.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended reversible default.

- Q: Where does the pack check run, as a repository check or as a test program? → A: As a standalone test program
  built from `tests/daw/` (`mg_oracle_daw_pack`, an independent oracle-family program that uses only the oracle SMF
  reader and the oracle JSON reader), because the plan entry assigns only `tests/daw/` to this feature; it can move
  into a tool later without changing its output contract.
- Q: Is the song file itself expected in a pack import? → A: No. A pack import holds the stems and the clips; an item
  whose source is the song file is a `roles` DIFFER ("song file imported with the stems"), because it doubles every
  note.
- Q: Which track must a clip item be on? → A: Any track; the clip's source file identifies it. Only stem items are
  checked against stem names; clip placement is checked by position and notes.
- Q: What counts as a trim, and how small a shortening is reported? → A: Any clip item end at least one whole tick
  before the declared end (MG-1088 tick rule) is a trim; an end within the tolerance of the declared end agrees.
- Q: How are stem notes matched with song tracks? → A: Stem `index` N corresponds to the song file's N-th track after
  the conductor (track N); the stem's notes must equal that track's notes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - All stems land at one origin (Priority: P1)

An engineer qualifying the producer song pack imports every stem of a pack into one host project and needs proof that
the stems line up: each stem's item starts at the pack origin and every note of the stem sits at the same absolute
time as the same note in the song file, including silent leading bars.

**Why this priority**: R8F22-AC02 "aligned tracks": alignment correct, a shifted track detected; master plan 3.5:
"Import all stems together at same origin as a pack (existing per-file import alone insufficient)".

**Independent Test**: Run the pack check on a committed pack fixture and an agreeing pack report (passes), then on a
copy where one stem's item and notes are shifted by half a beat (fails naming the stem).

**Acceptance Scenarios**:

1. **Given** a pack (song, two stems with a silent first bar on one of them, one clip) and a pack report in which
   every stem item starts at the origin and holds exactly the song's notes for its track, **When** the pack check
   runs, **Then** `one_origin` is `agree` and exit is 0.
2. **Given** the same report with one stem's item moved by half a beat (and its notes with it), **When** the check
   runs, **Then** `one_origin` is `DIFFER` naming the stem file, the item start and the expected origin; exit 1.

---

### User Story 2 - Section clips sit at their declared start (Priority: P1)

The engineer inserts the pack's section clips at their declared absolute start and needs proof that each clip item
starts where stems.json says, holds the clip's notes at the right absolute times, and that any shortening of the item
by the host is reported rather than hidden.

**Why this priority**: master plan 3.5: "Insert section clips at declared absolute start, include nonzero placement
and local tempo context, verify actual item vs manifest interval and report trim".

**Independent Test**: The agreeing report passes `clip_intervals`; a copy with the clip item at the wrong start fails;
a copy whose clip item ends early passes with the trim reported as `info`.

**Acceptance Scenarios**:

1. **Given** a clip declared at bar 3 (nonzero start) and a report placing its item there with the clip file's notes
   shifted by that start, **When** the check runs, **Then** `clip_intervals` is `agree`.
2. **Given** the clip item placed one bar early, **When** the check runs, **Then** `clip_intervals` is `DIFFER`
   naming the clip, the item start and the declared start; exit 1.
3. **Given** the clip item ending one beat before its declared end (notes unchanged), **When** the check runs,
   **Then** `clip_trim` is `info` naming the clip and the trimmed length, and exit is 0 (host normalization recorded,
   not claimed as agreement and not counted as a defect).

---

### User Story 3 - One conductor only (Priority: P1)

When several files that each carry the same tempo and meter map are imported into one project, the host may insert
the map more than once. The engineer needs proof that the project holds the song's tempo and meter changes exactly
once.

**Why this priority**: master plan 3.5: "Prevent duplicate tempo/marker insertion when assembling stems/clips; one
authoritative conductor".

**Independent Test**: The agreeing report passes `single_conductor`; a copy with a second tempo marker at the same
position fails.

**Acceptance Scenarios**:

1. **Given** host tempo/meter markers equal to the song's change points, each once, **When** the check runs, **Then**
   `single_conductor` is `agree`.
2. **Given** one tempo marker listed twice at the same position, **When** the check runs, **Then** `single_conductor`
   is `DIFFER` naming the duplicated position; exit 1.

---

### User Story 4 - Each stem on its own named track (Priority: P2)

The engineer needs proof that every exported stem was imported exactly once and onto a track named after the stem's
name in stems.json, so roles are not swapped or lost.

**Why this priority**: master plan 3.5 "verify role assignment"; a stem silently missing or doubled would pass the
placement checks.

**Independent Test**: The agreeing report passes `roles`; copies with two stems' track names swapped, or one stem not
imported, fail.

**Acceptance Scenarios**:

1. **Given** the agreeing report, **When** the check runs, **Then** `roles` is `agree`.
2. **Given** two stems' track names swapped, **When** the check runs, **Then** `roles` is `DIFFER` naming both
   files and their track names; exit 1.
3. **Given** one stem not imported, **When** the check runs, **Then** `roles` is `DIFFER` with "stem not imported:
   <file>"; exit 1.

---

### Edge Cases

- A pack report without `schema_version` 2 or without `pack` true: the check fails with "not a schema 2 pack report".
- An item whose source file is not listed in stems.json (stems or clips): `roles` is `DIFFER` with "unknown source".
- An excluded stem (stems.json `file` null): it is not expected in the report; importing nothing for it agrees.
- A clip track listed in the clip's `empty` array has no file and is not expected.
- A stem whose first note is late (leading silence): its item still starts at the origin; a host that trims leading
  silence moves the item and fails `one_origin`.
- Clip notes: the clip file's notes (independent SMF reader) shifted by `start_tick` must equal the host notes of the
  clip item; pickups and tails are already excluded or cut in the clip file by MG-1040.
- Item end later than the declared end (host extends the item): `clip_intervals` is `DIFFER` (only shortening is a
  reported trim).
- Positions use the MG-1088 rule: host quarter notes within 1e-6 of a whole tick, otherwise off grid.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A native pack check MUST read a pack directory (stems.json version 3, the song file, `stems/*.mid`,
  `clips/<folder>/*.mid`) and one pack report (MG-1088 schema 2 plus `"pack": true` and, per item, `source`: the file's
  path relative to the pack) and print one line per check: `<check> agree|DIFFER|info[ - details]`, then a summary
  line `pack placement: checks=N differ=D info=I`; exit 0 when nothing is `DIFFER` (`info` allowed); 1 on any `DIFFER`, on a report that is not a schema 2 pack report, or
  on an unreadable or invalid input file (the message names the file); 2 on usage errors.
- **FR-002**: `one_origin`: every stem item MUST start at quarter note 0 (the pack origin), and its notes (schema 2
  `note_list`) MUST equal, as a multiset in whole ticks, the notes of song-file track N (the N-th track after the
  conductor, N = the stem's `index`) read by the independent SMF reader.
- **FR-003**: `clip_intervals`: every clip item MUST start at its clip's `start_tick` (as quarter notes) and MUST NOT
  end after `start_tick + length_ticks`; its notes MUST equal the clip file's notes shifted by `start_tick`.
- **FR-004**: `clip_trim`: a clip item ending at least one whole tick before `start_tick + length_ticks` MUST be
  reported as `info` with the
  clip name, the declared and the actual end in quarter notes; it MUST NOT count as a disagreement or as agreement.
- **FR-005**: `single_conductor`: the host tempo/time-signature markers MUST hold each tempo change of the song's
  conductor (stems.json `tempos`) and each meter change (`meters`) exactly once at its position; a duplicated or
  missing change, or a marker at a position that is no declared change, is `DIFFER`.
- **FR-006**: `roles`: every non-excluded stem file and every clip file listed in stems.json MUST appear as the source
  of exactly one item; a stem's item MUST be on a track whose name equals the stem's `name` (clip items may be on any
  track); an item with an unknown source, or with the song file as source, is `DIFFER`.
- **FR-007**: The check MUST read MIDI files only with the independent SMF reader of the file-format oracles (never the
  product reader) and MUST NOT write into the pack or the report.
- **FR-008**: Native CTest `daw.pack_placement` under `tests/daw/` MUST run without a DAW on a committed pack fixture:
  the agreeing report passes; planted negatives made at test time by exact text replacement (shifted stem, clip at
  wrong start, duplicated tempo marker, swapped stem tracks, stem not imported) each fail with the intended check; a
  trimmed clip passes with `clip_trim info`.
- **FR-009**: No real host run is part of this feature; R8F22-AC02's host part stays "not run" until an owner or
  operator pack import with a supplied REAPER. Nothing here claims host support.
- **FR-010**: No network, no provider, no reads or writes of `.autonomy/evidence`, `out/` or the frozen bin-root.

### Key Entities

- **Pack**: stems.json v3 fields used: `ppq`, `tempos[{tick, us_per_quarter}]`, `meters[{tick, numerator,
  denominator}]`, `song.file`, `stems[{index, name, file}]`, `clips[{name, start_tick, length_ticks,
  files[{track, file}]}]`.
- **Pack report**: MG-1088 schema 2 report with `pack: true`; each item has `source`, `position_qn`, `end_qn`,
  `midi.note_list`; `tempo_timesig_markers` as in schema 1.
- **Check result**: name, state (`agree`, `DIFFER`, `info`), detail lines.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The agreeing pack fixture passes all five checks (`one_origin`, `clip_intervals`, `clip_trim`,
  `single_conductor`, `roles`) with 0 disagreements.
- **SC-002**: 5 of 5 planted negatives are detected, each by its intended check, and the trimmed-clip case is reported
  as `info` with exit 0.
- **SC-003**: Every stem note and every clip note of the fixture is compared individually (no summary-only compare).
- **SC-004**: The test runs in under 60 seconds without any DAW installed.

## Assumptions

- The host pack import (REAPER: stems at the origin, clips at their declared start, one conductor) and the script
  mode that writes the pack report are owner/operator steps scheduled with MG-1090/MG-1091; the pack report format is
  fixed here so that step has a contract.
- Quarter notes are tick / ppq, independent of tempo, so placement compares in ticks.
- stems.json files written by the product (MG-1040) carry more fields than the check reads; the fixture holds a subset
  with the same field names.
