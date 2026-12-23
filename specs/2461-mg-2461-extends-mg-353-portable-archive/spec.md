# Feature Specification: MG-2461 Extends MG-353 Portable archive

**Feature Branch**: `feat/spec-ahead-4` (spec directory `2461-mg-2461-extends-mg-353-portable-archive`)

**Created**: 2026-12-22

**Status**: Draft (spec-ahead: specify..analyze only)

**Input**: User description: "MG-2461 Extends MG-353 Portable archive (rule-8; R8-188). AC-1 archive embeds a schema
description; AC-2 archives are self-contained, documented and in open self-describing formats (MIDI, text) needing no
re-execution; AC-3 the archive-open report shows missing render assets; AC-4 file roles, schema description, tool
versions and an open-formats list are specified and tested; AC-5 hardened import is already delivered by MG-354
(regression only). Older archives import unchanged; no provider calls."

**Builds on**: MG-353 (portable archive, pass), MG-354 (hardened import, pass), MG-676 (data-only renders, pass),
MG-2645 (writer and take records in the manifest). Rule 8: MG-353 is not reopened.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: recommended documented defaults under the owner's standing instruction (decisions 311 and
323). No owner blocker.

- Q: Where are the table and column lists taken from? → A: From the snapshot being archived (its actual tables and
  columns), each with a one-line meaning from a fixed list kept with the product; a table or column not on that list is
  still listed, marked "no description yet", so the description never omits what the file holds.
- Q: Where does the "missing render" information appear? → A: In the archive-open report the product already gives
  after opening an archive (a new render section beside the transcript section); the studio's display of it is a split
  for the studio window slot; the command line prints it as today's report does.
- Q: Does adding the description change older parts of the archive? → A: No: the snapshot, its manifest and the renders
  keep their bytes; only new entries are added and listed in the archive's integrity list.
- Q: Is a reader required to trust the description? → A: No: it is covered by the archive's integrity list like every
  entry, so an altered description makes the archive refused on import (MG-354).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Someone without MidiGenesis can understand an archive (Priority: P1)

A musician sends a song archive to a collaborator, or keeps it for years. Inside the archive a plain description says
what every file is for, which open format it uses, which tool and version wrote it, and how the stored song database is
laid out. With only a ZIP tool, a text viewer and a MIDI player the reader gets the notes and understands the rest; no
program has to be run again.

**Why this priority**: An archive that only MidiGenesis can read is not portable or durable.

**Independent Test**: Export an archive, open it with a plain container reader (no MidiGenesis code), read the
description, check every archive entry has a stated role and format, the formats are on the open-formats list, the
tool versions are present, and the MIDI and note files can be read with an independent reader. Planted fault: an
archive written as MG-353 passed (no description) fails.

**Acceptance Scenarios**:

1. **Given** a new archive, **When** its description is read, **Then** every entry of the archive has one role and one
   format, and each format is on the open-formats list.
2. **Given** the description, **When** read, **Then** it names the writing tool, its version and the database schema
   version, and describes each stored table with its columns.
3. **Given** the renders in the archive, **When** read without MidiGenesis, **Then** the notes of each branch head are
   available as a MIDI file and as plain text, matching each other.

---

### User Story 2 - Opening an archive tells me which renders are missing (Priority: P1)

When the musician opens an archive as a new song, the open report says, per branch head, whether its renders (MIDI and
note list) are present, and names the heads whose renders are missing (for example an archive written with renders
turned off, or by an older version). The song still opens; nothing is invented to fill the gap.

**Why this priority**: A missing render is silent today, so a reader may believe the archive is complete.

**Independent Test**: Open an archive written with renders off, and one with renders on; the first report lists every
head as missing its render, the second lists none. Planted fault: a report that leaves out the render section (MG-353
as passed) fails.

**Acceptance Scenarios**:

1. **Given** an archive without renders, **When** opened, **Then** the report lists each branch head as "render missing"
   with the branch name.
2. **Given** an archive with renders for some heads only (more heads than the render limit), **When** opened, **Then**
   only the heads without renders are listed.
3. **Given** an archive with all renders, **When** opened, **Then** the render section says all are present.

---

### User Story 3 - Hardened import stays in force (Priority: P3)

Path escapes, links, duplicates, compression, bad sizes, altered manifests and newer schemas are still refused on
import (delivered by MG-354), also for archives with the new description.

**Why this priority**: Regression guard only.

**Independent Test**: The MG-354 refusal checks pass unchanged, and an archive whose description entry is altered is
refused like any other altered entry.

**Acceptance Scenarios**:

1. **Given** an archive whose description was altered after export, **When** imported, **Then** it is refused as an
   altered entry.

### Edge Cases

- Archives written before this feature (no description): import unchanged; the open report says "no description" and
  still lists missing renders from what the archive holds.
- An accepted entry the description does not list (a description from another writer): reported as "not described",
  not refused for that alone. Unknown entry names are still refused by the MG-354 rules.
- A program from before this feature opening a new archive: refuses it as holding an unexpected entry, as it already
  does for archives with renders from before MG-676; newer archives are not promised to open in older programs.
- A description naming an entry that is not in the archive: the archive is refused as altered (the manifest covers the
  description).
- No branch has a head with notes: render section lists the heads with "empty song" rather than missing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every new archive MUST contain a description entry covered by the archive's own integrity list.
- **FR-002**: The description MUST give, for every archive entry (by name or name pattern), its role and its format.
- **FR-003**: The description MUST list the open formats used and state for each where its public definition is
  (MIDI file format 1, JSON text, SQLite 3 database file format, UTF-8 plain text).
- **FR-004**: The description MUST name the writing tool and version and the stored database schema version, and
  describe every table and column of the archived snapshot with a one-line meaning; any not on the product's list is
  listed as "no description yet".
- **FR-005**: The description MUST include a plain-text reading guide telling a reader without MidiGenesis how to get
  the notes (renders) and what each folder holds.
- **FR-006**: The archive-open report MUST list, per branch head, whether its renders are present, and name the heads
  whose renders are missing; it MUST say "no description" for archives without one. Each head is in one state:
  present, missing, empty song (no notes) or over the render limit.
- **FR-007**: Archives written before this feature MUST import and open unchanged; the new report section reads only
  what the archive holds.
- **FR-008**: The hardened import rules of MG-354 MUST still refuse all their cases, including an altered description.
- **FR-010**: The description MUST hold no file paths, keys, credentials, prompts or transcripts, and is at most 64 KiB.
- **FR-011**: Showing the render section in the studio's archive-open view (src/gui) is a split for the studio window
  slot; this feature gives the report values and the command-line output.
- **FR-009**: Each acceptance test MUST include a planted case it rejects (no description; render section missing).
  Tests contact no provider.

### Key Entities

- **Archive description**: one machine-readable entry plus one plain-text reading guide, both inside the archive.
- **Entry role**: what an archive entry is for (manifest, database snapshot, snapshot manifest, asset, render, render
  index, description).
- **Render presence**: per branch head, present or missing.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of entries of a new archive have a role and a format in its description.
- **SC-002**: 100% of formats used are on the open-formats list with a public definition named.
- **SC-003**: The open report names 100% of heads without renders and 0 heads with renders.
- **SC-004**: All MG-353, MG-354 and MG-676 checks pass unchanged; older fixture archives import unchanged.

## Assumptions

- The description is written by the same export that writes the manifest, so its content matches the archive.
- Tool version = the product version and engine version the writer already records (MG-2645 "written by").

## Notes

- Size: about 3 h (description ~2 h, open-report render section ~1 h). Proposed split if over: part 1 description
  (AC-1, AC-2, AC-4), part 2 open-report renders (AC-3).
