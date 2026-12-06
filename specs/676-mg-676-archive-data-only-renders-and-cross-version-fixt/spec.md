# Feature Specification: Archive data-only renders and cross-version fixture

**Feature Branch**: `feat/mg-691-album-export-commands` (feature group of slot 8)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-676 (R6-023), theme T6 (Reproducibility); informs paper reason C09-R4 (inventory.md; moves no claim
reason). Spec Kit prompts: docs/lab/round6/prompts.md#r6-023. Predecessors MG-645, MG-659, MG-651, MG-652 (all pass).

## Clarifications

### Session 2026-12-06

- Q: What does adding renders cost in archive size, and can it be turned off? → A: Measured and reported (the archive
  report states the render bytes); renders are optional with default on (FR-007).
- Q: Are transcripts now part of the archive? → A: No. Still excluded by default (FR-012); renders carry notes and
  track names only.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-013).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read the notes of an archive without MidiGenesis (Priority: P1)

A person, reviewer or experiment runner receives a portable `.mgarchive` of a song workspace. Without installing
MidiGenesis they open it with any ZIP tool and find, next to the project database, a plain Standard MIDI File and a
plain JSON note list for the head of every branch, plus a small index naming which file belongs to which branch and
revision. Any MIDI player or a few lines of code in any language read the notes.

**Why this priority**: an archive that only MidiGenesis can read does not support the reproducibility claim C09-R4.

**Independent Test**: `core.r6_archive_data_only` builds a workspace with two branches, writes the data-only renders of
its heads into an archive container, and reads them back from the container alone (no database), parsing the MIDI with
an independent reader written in the test.

**Acceptance Scenarios**:

1. **Given** a workspace with a main branch and a draft branch, each with a head revision, **When** a portable archive is
   exported with default options, **Then** the archive holds one `.mid` file and one note-list JSON file per branch head
   and an index that lists, per branch, its name, head revision id, score content hash and both file names.
2. **Given** that archive, **When** the MIDI render is parsed by a reader that uses no MidiGenesis code, **Then** every
   note (pitch, start tick, duration in ticks, channel, velocity) equals the note list JSON and the score of that head
   revision, in the same order, with the same ticks-per-quarter.
3. **Given** that archive, **When** it is read without opening the project database, **Then** the renders and the
   index are found and returned; each render's size and SHA-256 equal the archive manifest.
4. **Given** an export with renders turned off, **When** the archive is inspected, **Then** it holds no render entries
   and is otherwise the archive the previous build wrote (old archives without renders still open).
5. **Given** an archive whose render entry was altered and repacked after export (sizes and checksums of the container consistent), **When** it is inspected, **Then** inspection
   fails with `ws.archive.hash` and nothing is accepted.
6. **Given** an archive that holds a render entry with a name outside the render rules, or a render entry not listed in
   its manifest, **When** it is inspected, **Then** inspection fails with `ws.archive.entries`.

---

### User Story 2 - A committed archive from an earlier build keeps opening (Priority: P1)

A maintainer keeps one archive, written by the build of this feature from a committed fixture song, in the repository.
Every later build opens it and checks that its notes still reproduce.

**Why this priority**: the format promise only holds if a test fails the day a later build can no longer read an
archive written before it.

**Independent Test**: `core.r6_archive_cross_version` opens the committed fixture archive with the current build.

**Acceptance Scenarios**:

1. **Given** the committed fixture archive and its committed expectation file, **When** the current build reads the
   archive container, **Then** the manifest parses, every entry's size and SHA-256 equal the manifest, and the renders
   and index are read without the database.
2. **Given** the same fixture, **When** its MIDI render is read by the current build's MIDI reader and by the test's
   independent reader, **Then** both note lists equal the archived note list JSON and the counts and hashes recorded in
   the expectation file.
3. **Given** the same fixture, **When** it is fully inspected and imported with the real project store (full build
   only), **Then** the imported head score re-rendered by the current build gives MIDI and note-list bytes equal to the
   archived renders. In a core-only build (no project store) scenarios 1, 2 and 4 run and scenario 3 is skipped and
   says so in the test output.
4. **Given** a copy of the fixture with one render byte changed in place, **When** it is opened, **Then** the open fails with
   `ws.archive.crc` (the container checksum) or `ws.archive.hash` (a detectable failure, never a silent pass).

### Edge Cases

- A branch without a head revision gets no render and no index row.
- An archived (hidden) branch with a head still gets its render: the archive is the whole workspace.
- An empty score (no notes) renders a valid MIDI file with no notes and an empty note list.
- Branch names may hold any characters: render file names use the head revision id only; the branch name appears only
  inside the index JSON.
- Two branches whose heads are the same revision share one pair of render files; the index lists both branches.
- The archive limit of 256 container entries still holds: the number of rendered heads is capped (see FR-008).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A portable archive export MUST, by default, add data-only renders: for the head revision of every branch
  that has one, `renders/<revision-id>.mid` (Standard MIDI File, format 1) and `renders/<revision-id>.notes.json`, plus
  one `renders/index.json`.
- **FR-002**: The note list JSON (schema `mg.archive.notes/1`) MUST hold the head revision id, the score content hash,
  the MIDI export version, `ticks_per_quarter`, the tempo list (tick, beats per minute), the count of same-key overlap
  rewrites and a `tracks` array (score track index, name, channel, program) each with its `notes` (pitch, start,
  duration, velocity in ticks and MIDI units) sorted by start then pitch; it MUST be plain JSON readable by any JSON
  parser.
- **FR-003**: The index (schema `mg.archive.renders/1`) MUST list per branch: name, kind, head revision id, score content
  hash, and the MIDI and note-list entry names, sorted by branch name.
- **FR-004**: Every render entry MUST be listed in the archive manifest with size and SHA-256, like every other entry,
  and inspection MUST check them; an altered render fails with `ws.archive.hash`.
- **FR-005**: The MIDI render and the note list of a head MUST describe the same notes: the notes of the SMF equal the
  note list exactly (pitch, start, duration, channel, velocity). Against the head's score, every note keeps its pitch,
  start, channel and velocity (clamped to 1..127) and its duration, except notes the current MIDI export rewrites to
  resolve a same-key overlap (shortened, or a unison double restarted later); those are counted in the note list
  (overlap rewrites) and the note count is unchanged.
- **FR-006**: The renders MUST be readable from the archive file alone: a reader opens the container and returns the
  index and render bytes without opening the project database.
- **FR-007**: Renders MUST be optional and on by default; an export with renders off writes the previous archive layout.
  The archive report MUST state the total render bytes (the measured size cost).
- **FR-008**: At most 64 heads are rendered; when a workspace has more branch heads, the newest 64 by creation are
  rendered and the index states `truncated: true` with the total head count.
- **FR-009**: Inspection and import MUST accept archives with and without renders; import ignores the renders (the
  database stays the source of truth) and never writes them into the workspace.
- **FR-010**: Render entry names MUST match `renders/index.json` or `renders/<revision-id>.(mid|notes.json)`; any other
  name under `renders/` is refused with `ws.archive.entries`.
- **FR-011**: A cross-version fixture archive MUST be committed under `tests/fixtures/r6/archive/` with an expectation
  file (fixture song path and sha256, writing build commit, note counts and render hashes) and a README giving the
  command that wrote it; `core.r6_archive_cross_version` opens it with every later build.
- **FR-012**: Transcripts stay excluded by default (unchanged); renders carry only notes and track names, no prompts,
  transcripts or credentials.
- **FR-013**: The feature is offline only: no provider, no network, no process launch, 0 USD.

### Key Entities

- **Render set**: per branch head, a MIDI file and a note list; one index for the whole archive.
- **Render index**: branch name, kind, head revision id, score hash, entry names; truncation flag and head count.
- **Fixture expectation**: fixture song, writing build, note counts, hashes of the renders.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of branch heads (up to the cap) in an exported archive have a MIDI render and a note list whose notes
  equal the head score, checked by a reader that uses no MidiGenesis code.
- **SC-002**: The renders are read from the archive file with zero database opens.
- **SC-003**: The committed fixture opens on the current build with 0 hash mismatches and its notes reproduce exactly.
- **SC-004**: 100% of planted faults (altered render byte, unlisted render, bad render name) are refused with the named
  diagnostic.
- **SC-005**: The named tests `core.r6_archive_data_only` and `core.r6_archive_cross_version` pass on the Release build.
- **SC-006**: The test log of both named tests is kept as evidence under `.autonomy/evidence/MG-676/` (command, exit
  code, log sha256, revision).

## Assumptions

- Format 1 SMF is the render format MidiGenesis already writes for song export; a reader needs no MidiGenesis code.
- "Without MidiGenesis" means with a ZIP tool and a JSON parser or MIDI player; the database is not needed.
- Size cost is reported in the archive report; no size limit is introduced besides the existing container limits.
