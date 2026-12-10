# Feature Specification: DAW report schema 2 and exact comparator

**Feature Branch**: `round8/mg-1088-1090-daw` (group G20; spec folder `specs/1088-mg-1088-daw-report-schema-2-exact`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1088 (Round 8, handle F22-1, group G20, wave 4). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md` ("#### MG-1088"); master plan sections 3.5 ("Actual exact notes",
"Maps / markers / expression") and R8F22; acceptance R8F22-AC01 and R8F22-AC03, native parts only (round8-master-plan.md
section 6). Planning note `round8/plan-f07-f08:docs/lab/engineering/rounds/round8/planning/F22-producer-pack-daw-qualification.md`
sections 3.1, 3.2, 6 and 8 item 1. Dependencies MG-1020 (host scripts in `tools/daw/`) and MG-1040 (section clips),
both in this branch. Shared files S1 and S10 (`tools/daw/reaper_import_check.lua`: this feature first, then MG-1090).

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended reversible default.

- Q: Are host positions compared in the take's PPQ or in quarter notes? → A: In project quarter notes only; the take
  PPQ values are recorded for information, because REAPER may hold an imported item at a different PPQ than the
  file's division.
- Q: How are host tracks matched to file tracks for the exact compare? → A: As in the existing checks: REAPER tracks
  holding a MIDI item, in order, against file tracks that hold channel events, in order; a count mismatch is already
  `track_count` DIFFER and the exact checks then compare the common prefix.
- Q: Does the newest archived run now have to be schema 2? → A: No. The run-root version gate stays as it is
  (export version 2); the gate on export version 3 and schema 2 belongs to MG-1091. The archived MG-104 runs keep
  passing.
- Q: How are the planted negatives produced? → A: At test time, from the one committed agreeing report, by exact text
  replacements written in the test driver (each replacement must match once); no copies of near-identical reports are
  committed.
- Q: How does the script turn REAPER's raw control data into values? → A: Pitch bend = MSB x 128 + LSB - 8192;
  channel pressure value = first data byte; poly aftertouch number = key, value = second data byte; CC number = first
  data byte, value = second; program = first data byte.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every imported note is checked, not only a summary (Priority: P1)

An engineer qualifying the producer song pack on REAPER imports a song and needs proof that the host holds every note
of the file: each note's channel, pitch, velocity, start and end, including repeated identical notes. Today the REAPER
report only gives counts, pitch range and first/last positions, so one changed interior note passes unnoticed.

**Why this priority**: R8F22-AC01 (whole song: required events preserved) cannot be shown with summaries; master plan
3.5 says the current reports "are not sufficient for every interior note".

**Independent Test**: Run the comparator on a schema 2 run directory whose report agrees with its MIDI file (passes),
then on copies where one interior note's pitch, end or velocity is changed while the note count and pitch range stay
the same (each fails and names the note).

**Acceptance Scenarios**:

1. **Given** a run directory with a MIDI file and a schema 2 report listing exactly the file's notes, **When** the
   comparator runs, **Then** the check `notes_exact` is `agree`, the run has 0 unexplained disagreements and exit is 0.
2. **Given** the same report with one interior note's pitch changed (count and pitch range unchanged), **When** the
   comparator runs, **Then** `notes_exact` is `DIFFER`, the output names the missing file note and the extra host note
   (track, channel, pitch, velocity, start and end), and exit is 1.
3. **Given** one interior note's end moved by one tick, or its velocity changed by one, **When** the comparator runs,
   **Then** `notes_exact` is `DIFFER` naming that note, exit 1.
4. **Given** a file with two identical notes at the same time and a report that lists that note once and, in place
   of the second copy, a duplicate of another file note (so the count stays the same), **When** the comparator runs,
   **Then** `notes_exact` is `DIFFER` (multiset compare, a repeated note is never merged).

---

### User Story 2 - Every controller, program and bend event is checked (Priority: P1)

The same engineer needs proof that authored expression survives the import event by event: each control change,
program change, pitch bend, channel pressure and poly aftertouch with its channel, time and value.

**Why this priority**: master plan 3.5 "actual per-event CC/program/bend/channel/time where authored, not just counts";
today only CC count and first/last value are compared, so a changed interior CC or bend value passes.

**Independent Test**: The agreeing fixture passes `controls_exact`; planted copies with one interior CC value or one
bend value changed (counts unchanged) fail and name the event.

**Acceptance Scenarios**:

1. **Given** the agreeing schema 2 report, **When** the comparator runs, **Then** `controls_exact` is `agree`.
2. **Given** one interior CC value changed (same count, same first and last value), **When** the comparator runs,
   **Then** `controls_exact` is `DIFFER` naming kind, channel, number, time and value of the file event and the host
   event; exit 1.
3. **Given** one interior pitch-bend value changed, **When** the comparator runs, **Then** `controls_exact` is `DIFFER`
   naming the bend event; exit 1.

---

### User Story 3 - Odd meter and tempo changes are compared exactly (Priority: P2)

The engineer imports a file in 7/8 with a tempo change and then 4/4 and needs the host's tempo and meter map recorded
and compared (R8F22-AC03, native part).

**Why this priority**: AC03 asks for the actual map behaviour; the existing `tempo` check already compares markers,
this story proves it on an odd-meter fixture with a planted negative.

**Independent Test**: The agreeing fixture passes the `tempo` check; a planted copy with the 7/8 marker written as 4/4
fails.

**Acceptance Scenarios**:

1. **Given** the agreeing schema 2 report of the 7/8 to 4/4 fixture with a tempo change, **When** the comparator runs,
   **Then** `tempo` is `agree` and exit is 0.
2. **Given** the report's 7/8 marker changed to 4/4, **When** the comparator runs, **Then** `tempo` is `DIFFER` naming
   the meter at that position; exit 1.

---

### User Story 4 - Older reports keep their verdicts byte for byte (Priority: P1)

Archived REAPER runs (schema 1 reports from 2026-12-01, SMF export version 2) must keep the same lines and the same
stored `comparison.json` bytes, so no historical evidence changes meaning.

**Why this priority**: preserving prior records is a hard project rule; the new checks only apply to reports that
declare schema 2.

**Independent Test**: A schema 1 fixture run with a `comparison.json` written by the comparator before this feature is
re-checked after it: same bytes, exit 0.

**Acceptance Scenarios**:

1. **Given** a schema 1 report fixture and its stored `comparison.json` produced before this feature, **When** the
   comparator runs without `--write`, **Then** the recomputed record equals the stored one and exit is 0.
2. **Given** a schema 1 report, **When** the comparator runs, **Then** no `notes_exact` or `controls_exact` check
   appears in its output or record.

---

### Edge Cases

- A report declaring `schema_version` 2 but missing its note list or event list: `notes_exact` / `controls_exact` is
  `DIFFER` with "schema 2 report has no note list" (never silently treated as agreement).
- A report declaring an unknown schema version (for example 3): the run fails with "unsupported report schema 3".
- A note whose note-off never arrives in the file: the independent reader's pairing drops it as today; the host note
  then shows as extra, so the run fails rather than hiding the defect.
- Velocity-zero note-on is a note-off in the file (independent reader rule); the report never lists it as a note.
- Notes on different channels with the same pitch and time are distinct tuples.
- Positions that differ by less than the tolerance (report rounding at 6 decimals) agree; any difference of one tick or
  more never agrees at the supported divisions (up to 960 PPQ and the fixture's division).
- A host position that does not fall within the tolerance of any whole file tick (off grid) matches no file note or
  event and is listed with "off grid".
- Muted host notes: listed with `muted` true; a muted note never matches a sounding file note (SMF has no mute), so it
  is a difference.
- Text, sysex and meta events stay outside this exact compare (markers and tempo/meter keep their own checks).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The REAPER import report (the existing ReaScript, no new reporter) MUST declare `schema_version` 2 and,
  per MIDI take, add a note list: one entry per note with channel, pitch, velocity, start and end in take PPQ, start and
  end in project quarter notes (6 decimals) and muted, sorted by start, channel, pitch, end, velocity; repeated
  identical notes stay separate entries. All schema 1 fields stay as they are.
- **FR-002**: The report MUST add, per take, an event list of every channel control event: kind (`cc`, `program`,
  `pitch_bend`, `channel_pressure`, `poly_aftertouch`), channel, number (CC number or poly key, else absent), value
  (bend centred at 0, range -8192..8191), position in take PPQ and project quarter notes; sorted by position, kind,
  channel, number, value.
- **FR-003**: `mg_repo_check daw-reaper-reports` MUST, for a schema 2 report, add the checks `notes_exact` and
  `controls_exact` after the existing checks. Each compares the sorted multiset of host tuples with the multiset
  computed from the MIDI file by the independent SMF reader of the file-format oracles (never the product reader),
  track by track in the existing track order.
- **FR-004**: Positions MUST be compared in project quarter notes (take PPQ values are informational only) with
  tolerance `1e-6` (twice the 6-decimal report rounding);
  the comparator MUST refuse a file whose division makes half a tick not larger than this tolerance (division above
  500000), so one tick of difference can never agree.
- **FR-005**: Each difference MUST be listed as one line in the forms of
  [contracts/report-schema-2.md](contracts/report-schema-2.md): "<track>: file note missing in host: ch C pitch P vel
  V start Q (tick T) end Q (tick T)" or "<track>: host note not in file: ch C pitch P vel V start Q end Q" (plus
  "muted" / "off grid" when they apply), and the same for events with kind, number and value; at most 20 lines per
  check and track, then "<track>: ... and N more".
- **FR-006**: A schema 2 report with a missing note or event list MUST give `DIFFER` with a reason; an unknown
  `schema_version` (not 1 or 2) MUST fail the run with "unsupported report schema N".
- **FR-007**: Reports without `schema_version`, or with 1, MUST give exactly the same output lines and stored
  `comparison.json` bytes as before this feature.
- **FR-008**: The new checks MUST count as unexplained disagreements when they differ (state `DIFFER`); no known
  finding applies to them.
- **FR-009**: Native tests under `tests/daw/` MUST run without REAPER and without a Lua interpreter: CTest
  `daw.reaper_schema2_exact` (the agreeing fixture passes; each planted negative is detected with the expected check
  and line) and `daw.reaper_schema1_unchanged` (schema 1 fixture, stored record unchanged). Planted negatives are made
  at test time from the one committed agreeing report by exact text replacements, each required to match once.
- **FR-010**: The planted negatives MUST keep the note count and pitch range of the agreeing report: one interior
  pitch, one note end, one velocity, one duplicate note replaced by a copy of another note, one CC value, one
  pitch-bend value, one meter marker.
- **FR-011**: No real host run is part of this feature; R8F22-AC01/AC03 host parts stay "not run" until an owner or
  operator run with a supplied REAPER. Nothing in this feature claims a host pass.
- **FR-012**: The feature MUST NOT contact the network, run any provider, or read or write `.autonomy/evidence`,
  `out/`, or the frozen bin-root; fixtures are small hand-written files committed under `tests/daw/`.
- **FR-013**: The run-root version gate (newest run at export version 2 or later) is unchanged; requiring schema 2 or
  export version 3 for the newest run is MG-1091's scope.

### Key Entities

- **Run directory**: `inputs/manifest.json` (file name to SHA-256, `smf_export_version`), `inputs/*.mid`,
  `reports/<stem>.json`, optional `comparison.json`.
- **Comparison record (schema 2 run)**: per file `report_schema` 2 and the checks `notes_exact`, `controls_exact`.
- **Report (schema 2)**: the schema 1 project report plus `schema_version` 2 and, per MIDI take, `note_list` and
  `event_list`.
- **Note tuple**: (channel, pitch, velocity, start, end, muted).
- **Control event**: (kind, channel, number, value, position).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The agreeing schema 2 fixture passes with 0 unexplained disagreements, and 7 of 7 planted negatives are
  detected, each by the intended check (`notes_exact`, `controls_exact` or `tempo`), while count and range checks
  still agree.
- **SC-002**: A schema 1 fixture's stored comparison record is byte-identical before and after the feature (0 changed
  bytes).
- **SC-003**: Every note and every control event of the fixture is compared individually: 100% of the file's notes
  and events appear in the agreeing compare, none summarized.
- **SC-004**: Both native tests run in under 60 seconds each without any DAW installed.

## Assumptions

- REAPER's `MIDI_GetNote`, `MIDI_GetCC` and `MIDI_GetCCShape`-free reads give the values listed; pitch bend is read as
  LSB/MSB and converted to the centred value in the script. The script change is not executed here (no REAPER on the
  machine during the paid window); its first real run is an owner/operator step under MG-1090/MG-1091.
- The independent SMF reader pairs notes first-in first-out per channel and key; the comparator pairs the same way
  with the channel kept.
- The tolerance rule follows the planning note ("derive tolerance from division/report precision; do not widen it
  after a failure").
- Archived evidence in `.autonomy/evidence/MG-104` is not edited; `governance.daw_reaper_reports` keeps working on it.
