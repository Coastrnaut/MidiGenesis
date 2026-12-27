# Feature Specification: Headless production MIDI equals the studio window's, for one revision (MG-1786)

**Feature Branch**: `feat/spec-ahead-9`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1786 (source CAP-0299, actor operator, artifact exported MIDI or package). AC-1 merged into CAP-0172 AC-4 and AC-3
merged into CAP-0173 AC-7: no separate acceptance. AC-2: the CLI production MIDI export equals the studio export for the same
revision, file for file (test `backlog.cap_0299.ac02_cli_production_midi_equals_studio`; fail: the CLI omits the tempo map
track). AC-4: divergent CLI-GUI pairs are known gaps, never counted as parity.

Context found in the code: MG-1517 (passed) already proves the studio's guided export equals `midigenesis midi-export` for one
song file. MG-2246 added `studio export --format production --revision ID`. The CLI-GUI parity map (MG-732) still lists the
studio window's production MIDI export as divergent with the reason "the CLI export has no production-MIDI format", which is no
longer true.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run, no owner question).

- Q: Does the parity entry become a seam? → A: No. The map's IA seam must name a seam command, and the `export` command's seam
  is the bundle export (parity_check.cpp:219), so the production MIDI entries stay divergent with a true reason (the first
  answer, a move to seam in split b, was replaced after the analysis pass). Split MG-1786b adds the shared default's call token.
- Q: How is "the studio export" of revision R produced in a test without a window? → A: By calling the shared production entry
  point with the window's options on the snapshot of R; the window's own call is checked statically by the parity map (call
  tokens).
- Q: Which folder name is compared? → A: `song`, the name the headless export always uses; the test passes `song` on both routes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One revision, the same production folder from both routes (Priority: P1)

An operator exports production MIDI of revision R headlessly (`studio export --format production --revision R`) and a musician
exports production MIDI of the same revision from the studio window. Both folders hold the same files with the same bytes:
the song file with its tempo map track first, every stem, `stems.json` and the import checklist.

**Why this priority**: an operator's scripted export must give what a person gets in the window, or scripted deliveries differ
from reviewed ones.

**Independent Test**: create a workspace with two revisions, export production MIDI of the older one by both routes (the
window's route through the same shared entry point it calls), and compare the sorted relative path lists and sha256 values.

**Acceptance Scenarios**:

1. **Given** a workspace whose revision R differs from the head, **When** production MIDI of R is exported headlessly and
   through the studio window's route, **Then** both folders hold the same relative paths with the same sha256 values.
2. **Given** the song file of either folder, **When** it is read back, **Then** track 1 is the tempo map (conductor) track with
   the song's tempo and meter events.
3. **Given** the planted fault `production-drop-conductor` (the headless route leaves out the tempo map track), **When** the
   comparison runs, **Then** it fails and names the song file.

### User Story 2 - The parity map tells the truth (Priority: P2)

A maintainer reads the CLI-GUI parity report. The studio window's production MIDI entries state the true reason they are
divergent (the map's seam for `export` is the bundle export; production MIDI is a format-level pair the map does not count as a
seam), and every divergent pair stays in the "known gaps" table and is never counted as parity.

**Why this priority**: a stale parity reason hides real parity and invites false claims.

**Independent Test**: the parity check passes with the updated map; the report holds no reason saying the CLI has no
production MIDI format, and the production entries are in the known-gaps table.

**Acceptance Scenarios**:

1. **Given** the updated map, **When** the parity check runs, **Then** it passes, and the production MIDI entries name
   `exporter::exportProductionMidi(` (and, after split b, `exporter::defaultProductionOptions(`) as their GUI calls.
2. **Given** a divergent pair, **When** the report is generated, **Then** it is listed under the known gaps table and not added
   to the seam count.

### Edge Cases

- Revision R not found: the headless export refuses with the existing `studio.usage.revision` code; nothing is written.
- The production folder already exists: both routes refuse and never replace it (existing rule).
- A song with muted tracks: both routes write every non-empty track by default (the window's default); with exclude-muted only
  the headless route has the option today, so the comparison runs with the default only.
- A song with articulations: both routes use the "none" map by default.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The headless production export of revision R and the studio window's production export of the same revision
  MUST write the same set of relative paths with the same bytes when given the same folder name.
- **FR-002**: Both routes MUST build their export options from one shared default (name, "none" articulation map, every
  non-empty track, program changes on), so the defaults cannot drift.
- **FR-003**: The song file MUST start with the tempo map track in both routes.
- **FR-004**: The reason "the CLI export has no production-MIDI format" MUST be removed from the parity map and replaced by the
  true reason; the entries stay divergent (never counted as parity), and after split b they also name the shared default's call.
- **FR-005**: Pairs that still reach different entry points MUST stay divergent with a reason and MUST never count as parity in
  the report's counts.
- **FR-006**: Existing production MIDI bytes MUST stay unchanged (the shared default equals today's options of both routes).
- **FR-007**: The planted fault `production-drop-conductor` is test-only, set only inside the test program, never exposed as a
  command line flag.

### Key Entities

- **Production folder**: the song file, stems, `stems.json`, the import checklist; compared by relative path and sha256.
- **Parity entry**: an IA action or dialog with kind seam, divergent or exempt, the calls it makes and a reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted two-revision workspace, 100% of files match by path and sha256 between the two routes.
- **SC-002**: The planted conductor fault is caught in 1 of 1 runs.
- **SC-003**: The parity report lists 0 entries whose reason says the CLI has no production MIDI format.
- **SC-004**: 0 MIDI goldens change.

## Assumptions

- "The studio export" is the studio window's File > Export production MIDI (src/gui), whose musical work is the shared
  production entry point; the test drives that entry point with the window's options, not the window itself.
- Wiring the window to the shared default is a small edit in src/gui, so it is a split for the studio window slot (see Notes).

## Notes

- Proposed split: **MG-1786a** (shared default, headless use, the comparison test, the parity map; about 2 h) and **MG-1786b**
  (studio window slot: `MainWindow::exportProductionMidiTo` calls the shared default and the map entries gain its call token;
  about 0.5 h). The entries stay divergent in both splits.
