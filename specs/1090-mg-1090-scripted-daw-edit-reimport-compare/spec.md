# Feature Specification: Scripted DAW edit and reimport compare

**Feature Branch**: `round8/mg-1088-1090-daw`
**Created**: 2026-12-10
**Status**: Draft
**Input**: MG-1090 (Round 8 F22-3, acceptance R8F22-AC04, master plan section 3.5 "Edit and roundtrip"): one deterministic
safe note edit made by a host script in a scratch project, a report before and after the edit compared against an
independently computed single-event delta; the host's own project MIDI export reimported through the existing import
script; host version, settings and input/output hashes recorded. A custom file writer or report is not a host export.
Unexplained loss blocks support. Depends on MG-1088 (report schema 2) and MG-1089.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended reversible default (lead brief: no blocking questions).

- Q: Where does the host-free delta check live? → A: As a standalone independent test program built from `tests/daw/`
  (`mg_oracle_daw_delta`, oracle family: oracle JSON reader only), beside the MG-1089 pack check; the plan entry's host
  files (`tools/daw/reaper_import_check.lua`, `cmake/owner/*.cmake`) hold only the host step.
- Q: How is the edit description written? → A: One argument `TRACK:INDEX:FIELD:AMOUNT` (for example `Keys:0:pitch:+1`,
  read from the right so a track name may hold a colon;
  FIELD one of pitch, velocity, start, end; AMOUNT a signed integer in semitones, velocity steps or ticks), or `none`
  for no change.
- Q: Which edit does the host script make? → A: Pitch +1 on note 0 of the first track that has notes (pitch -1 when the
  note is at pitch 127): deterministic, inside the note range, and it moves no note in time.
- Q: Is the host step (Lua edit mode, host export, owner record) implemented in this feature now? → A: No. The lead's
  brief allows only a cleanly separated host-free part before the owner's REAPER install; the host step is specified,
  planned and tasked, and its tasks stay open (owner step) after analyze. Only the delta check is implemented.
- Q: How are host notes matched to ticks? → A: As in MG-1088: quarter notes times the file's ticks per quarter, given as
  `--ppq N` (default 480, the product's export resolution), within 1e-6 QN, else "off grid"; start and end amounts are
  in those ticks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Only the intended edit changed (Priority: P1)

A maintainer has two host reports of the same song: one taken right after import and one taken after the host script
made one note edit. They want a verdict that the only difference between the two is exactly that edit, so that a host
edit can never hide a lost, moved or duplicated note.

**Why this priority**: This is the part that can be proven now, without a DAW, and it is what turns a host run into
evidence (R8F22-AC04 "only expected edit").

**Independent Test**: Run the delta check on a committed before/after report pair whose after report holds exactly the
declared edit; it agrees. Planted after reports (a second changed note, a lost note, a wrong edit value, an edit on
another note) each produce a named difference.

**Acceptance Scenarios**:

1. **Given** a before report, an after report and an edit description naming track, note and the change (for example
   pitch +1), **When** the after report differs from the before report by exactly that change, **Then** the check reports
   `edit agree` and exits 0.
2. **Given** an after report in which one other note also changed or vanished, **When** the check runs, **Then** it reports
   `edit DIFFER` naming the unexpected note and exits 1.
3. **Given** an after report in which the named note did not change, or changed by a different amount, **When** the check
   runs, **Then** it reports `edit DIFFER` with "expected edit not found".

---

### User Story 2 - Reimported host export matches the edited song (Priority: P2)

After the edit the host's own project MIDI export is reimported through the existing import script. The maintainer wants
the reimport report compared with the edited (after) report, so the full roundtrip shows no unexplained loss.

**Why this priority**: Needed for the host claim, but it needs a host run; the comparison itself reuses the same check.

**Independent Test**: The same delta check with an empty edit description ("no change") on an after/reimport pair agrees
on a committed pair and reports a planted lost note.

**Acceptance Scenarios**:

1. **Given** the after report and the reimport report with no declared edit, **When** they hold the same notes, **Then**
   the check agrees.
2. **Given** a reimport report missing a note, **When** the check runs, **Then** it reports the loss and exits 1.

---

### User Story 3 - Host roundtrip run is an owner step with a record (Priority: P3)

The owner, once REAPER is installed, runs the scripted edit and the host export, and gets a record naming the host
version, the settings used, and the hashes of the input file, the exported file and the reports.

**Why this priority**: The host run cannot happen in this feature's window (REAPER install pending); it stays an owner step.

**Independent Test**: Without REAPER the owner script reports SKIPPED (exit 4) and starts nothing; its dry run lists the
steps and the record fields.

**Acceptance Scenarios**:

1. **Given** no REAPER, **When** the owner script runs, **Then** it reports SKIPPED and starts nothing.
2. **Given** a host whose export cannot be scripted, **When** the owner script runs, **Then** the record names the export
   `unavailable` with the host version and the missing action; no manual export is ever asked for or recorded
   (amendment docs/lab/engineering/rounds/round8/amendments/001-no-manual-daw.md).

### Edge Cases

- Several notes share the named start and pitch: the edit description names the note by its index in the track's sorted
  note list, and ties are resolved by that order.
- The host re-sorts notes after the edit (MIDI_Sort): the comparison is by note content, not list position.
- An edit that moves a note outside the item or onto another note: reported as written; the check compares only content.
- Host normalization of note ends (for example overlapping same-key notes trimmed): reported as differences; a host
  policy that explains them is recorded by the owner, never silently accepted.
- Reports not of schema 2: refused ("not a schema 2 report").
- Muted notes or off-grid positions: compared as they are reported, like MG-1088.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A delta check MUST compare two schema 2 reports (before, after) with an edit description and print
  `edit agree` or `edit DIFFER - <lines>`, then a summary line; exit 0 on agree, 1 on any difference or unreadable or
  non-schema-2 input, 2 on usage errors.
- **FR-002**: The edit description MUST be `TRACK:INDEX:FIELD:AMOUNT`: the track by name, the note by index in that
  track's sorted note list in the before report (sorted by start, pitch, end, velocity, channel), and exactly one change
  (FIELD pitch, velocity, start or end; AMOUNT a signed integer); `none` means "no change". A malformed description, an
  unknown track, an index out of range or a result outside the MIDI range (pitch/velocity 0..127, end not after start)
  is a usage error (exit 2).
- **FR-003**: The expected after notes MUST be computed independently from the before report and the edit description
  (not read from the host), and compared with the after report as sorted multisets per track; every missing, extra or
  changed note is a difference line, and when the edited note is not in the after report the line
  `expected edit not found: TRACK note INDEX FIELD old -> new` is added.
- **FR-004**: Tempo/meter markers, track names and each track's non-note events (`event_list`: kind, channel, number,
  position, value) MUST also be equal between the two reports; a difference is reported (the edit never changes them).
- **FR-005**: The same check with an empty edit description MUST serve the after-versus-reimport comparison.
- **FR-006**: The host step (deterministic edit: pitch +1 on note 0 of the first track with notes, -1 at pitch 127) (scripted edit with the host's note get/set/sort calls, host project MIDI export, reimport)
  MUST be an owner step: without the host it reports SKIPPED (exit 4) and starts nothing; it never downloads anything, never
  touches a user project and never runs during the paid window, a gate or CI.
- **FR-007**: The owner record MUST name the host version, the edit description, the export method (scripted, or
  `unavailable` when the host cannot script it; never a manual step), and the SHA-256 of the input file, the exported file and the three reports. A file written by MidiGenesis or a
  custom writer MUST NOT be recorded as a host export.
- **FR-008**: Committed before/after/reimport fixtures and planted negatives (another note changed, a note lost, the
  expected edit missing, a different amount, a reimport loss) MUST be checked by a test run on every build.
- **FR-009**: No host, "tested in REAPER" or "tested in Live" claim is made by this feature; host evidence stays "not run"
  until the owner's run exists.

### Key Entities

- **Edit description**: track name, note index, field (pitch, velocity, start, end) and signed amount; or empty.
- **Report pair**: two schema 2 reports of the same song (before/after, or after/reimport).
- **Owner roundtrip record**: host version, settings, edit description, export method, file and report hashes.

## Success Criteria *(mandatory)*

- **SC-001**: The committed agreeing pairs (edit and no-change) both agree.
- **SC-002**: Each of the 5 planted negatives is reported as a difference naming the affected note (5 of 5).
- **SC-003**: Without a host the owner step reports SKIPPED and starts nothing (verified by its dry run or test). Part B:
  open until the owner step is implemented after the REAPER install.
- **SC-004**: The delta test finishes in under 60 seconds.

## Assumptions

- Reports follow MG-1088 schema 2 (note_list with channel, pitch, velocity, start/end in quarter notes).
- REAPER is not installed in this window; the host step, its Lua edit code path and the owner record are specified
  here and implemented only where they need no host; nothing is claimed as host-tested.
- No manual DAW steps anywhere (owner rule; amendment 001-no-manual-daw.md): REAPER 7.86 Lua automation only; Ableton
  is claimed only where an automated run exists (MG-1091).
