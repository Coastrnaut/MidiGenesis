# Feature Specification: MG-333 Legacy import

**Feature Branch**: `worktree-agent-a54e08f268e5d07b4` (spec directory `333-mg-333-legacy-import`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-333 Legacy import: Import v1 .mgproj, MGL and MIDI into new workspace without overwriting originals. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Roundtrip score hashes, legacy recovery import and documented unsupported fields. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 ("Existing `.mgproj` remains import/export-compatible v1 score snapshot";
"importing ... creates a new revision in a workspace and never overwrites the original file"); ADR R3-0001 ownership
table (exports and imports are derivatives; the workspace database is authoritative); MG-122 recovery journal
(`MGJ1` records, torn tails ignored); MG-332 workspace command line.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: How is the source format chosen? → A: By extension (`.mgproj`; `.mid`/`.midi`; `.mgl`/`.json` plan); the
  journal is a separate `--journal FILE` option; an explicit `--format` overrides the extension.
- Q: What is the workspace title? → A: `--title` when given, else the score title when non-empty, else the source
  file name without extension.
- Q: Where is the import report kept? → A: Printed (text or `--json`), and a bounded summary is stored in the
  version's scope text (format, file name, source SHA-256, dropped-item count), at most 2000 bytes.
- Q: What counts as an unsupported `.mgproj` field? → A: Any JSON object key in the project body that does not
  survive the legacy load-and-reserialize round trip, reported by JSON path (for example `/tracks/0/colour`).
- Q: How large may a source be? → A: The existing legacy reader limits apply (project text 256 MiB, MIDI 64 MiB);
  over the limit is refused.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bring an existing project into a new song workspace (Priority: P1)

A musician has songs saved as v1 `.mgproj` project files. They import one into a new song workspace. The workspace's
first version holds exactly the project's score (same notes, tracks, stable IDs and locks), the original file is not
changed, and a report says what was imported and anything that could not be carried over.

**Why this priority**: Existing users' songs must move into the new authority without loss before anything else.

**Independent Test**: Import a fixture project; the imported version's score hash equals the hash of the project's
score as the legacy loader reads it; exporting that version back to `.mgproj` reproduces the original bytes (for a
canonical file); the original file's bytes are unchanged.

**Acceptance Scenarios**:

1. **Given** a valid v1 project, **When** it is imported, **Then** a new workspace exists whose main branch head has a
   score hash equal to the legacy-loaded score's hash, authored by the person, with the source format, file name and
   source content hash recorded.
2. **Given** the same import, **When** the version is exported as `.mgproj`, **Then** the legacy loader reads a score
   with the same hash.
3. **Given** any import, **When** it finishes or fails, **Then** the source file's bytes are unchanged.
4. **Given** a project file with fields the score model does not read, **When** it is imported, **Then** the report
   lists each dropped field by path, and the import still succeeds.

---

### User Story 2 - Import a MIDI file (Priority: P1)

The musician imports a standard MIDI file. The workspace's first version holds the score the existing MIDI importer
produces, and the report lists everything the importer did not carry over (system-exclusive messages, unsupported
meta events, unmatched note-offs, dangling notes, warnings).

**Why this priority**: MIDI is the most common legacy input.

**Independent Test**: Import a fixture MIDI file; compare the version's score hash with the hash of the legacy
importer's score for the same bytes; the report counts match the importer's report.

**Acceptance Scenarios**:

1. **Given** a MIDI file, **When** imported, **Then** the head score hash equals the legacy importer's score hash.
2. **Given** a MIDI file with dropped events, **When** imported, **Then** the report lists their counts and codes.

---

### User Story 3 - Import an MGL plan (Priority: P2)

The musician imports an MGL plan (text or JSON). The plan is compiled once with the given seed; the first version
holds the compiled score with the plan attached as the accepted plan. A plan with errors is refused with its
diagnostics and nothing is created.

**Why this priority**: Plans are the second legacy authoring format; the plan must arrive attached, not as text only.

**Independent Test**: Import a fixture plan; the version's plan state is attached; its score hash equals the hash of
the legacy compiler's output for the same plan and seed; an invalid plan creates no workspace.

**Acceptance Scenarios**:

1. **Given** a valid plan and seed, **When** imported, **Then** the head has plan state attached and the score hash of
   the legacy compile with the same seed.
2. **Given** a plan with errors, **When** imported, **Then** it is refused with the diagnostics and no workspace
   directory content is created.

---

### User Story 4 - Recover work from a legacy recovery journal (Priority: P2)

After a crash in the old studio, the musician has a recovery journal next to (or instead of) their project. They
import the project and the journal: the project becomes the main version, and the journal's last complete snapshot
becomes a separate draft branch named for the recovery, so the musician can compare and decide; nothing is merged
automatically. A journal with a torn tail yields its last complete snapshot; a journal with no complete snapshot is
reported and ignored.

**Why this priority**: The journal holds unsaved work that must not be lost in the migration, but must not silently
replace the saved project.

**Independent Test**: Write a journal with two snapshots plus a torn tail; import project + journal; main head is the
project score, the recovery branch head is the second snapshot's score (hash equality); the journal file is unchanged.

**Acceptance Scenarios**:

1. **Given** a project and a journal, **When** imported together, **Then** main holds the project and a draft branch
   holds the journal's last complete snapshot.
2. **Given** only a journal, **When** imported, **Then** main holds the journal's last complete snapshot.
3. **Given** a journal without a complete snapshot, **When** imported with a project, **Then** the report says so and
   only the project is imported; alone, it is refused and nothing is created.

### Edge Cases

- Target directory exists and is not empty: refused before reading anything into it; nothing written.
- Source missing, unreadable, too large, wrong format, wrong project format version or failed content hash: refused,
  no workspace created (a partially created target is removed only if this import created it).
- Source path equals or lies inside the target directory: refused.
- Score that fails workspace validation (duplicate or zero IDs): refused with the validation error; nothing created.
- Non-ASCII file names: supported.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Import MUST create a new workspace in a missing or empty directory and MUST never write to the source
  file(s) or their directories.
- **FR-002**: `.mgproj` import MUST store the legacy-loaded score unchanged (score hash equality) as the first person-
  authored version on main; locked tracks and notes of the source stay locked in the imported version.
- **FR-003**: MIDI import MUST store the legacy importer's score unchanged and report its dropped-content counts and
  warning codes.
- **FR-004**: MGL import MUST compile the plan once with the given seed (default 1) and store the result with the plan
  attached; plans with errors MUST be refused.
- **FR-005**: Journal import MUST use the journal's last complete snapshot; with a project it MUST go to a separate
  draft branch, alone it MUST become main; no automatic merge.
- **FR-006**: The report MUST list unsupported (dropped) fields: unknown `.mgproj` JSON fields by path, MIDI dropped
  event counts and warnings, MGL compile warnings; the same summary MUST be recorded with the version (bounded).
- **FR-007**: Each imported version MUST record source format, source file name (not the full path) and the source
  file's SHA-256.
- **FR-008**: On any refusal no workspace content MUST remain that this import created.
- **FR-009**: Import MUST be available from the workspace command line and its core MUST be usable without Qt.
- **FR-010**: The unsupported-field behaviour MUST be documented for users.

### Key Entities

- **Legacy source**: a `.mgproj`, `.mid`/`.midi`, MGL (`.mgl` text or JSON) or `MGJ1` journal file; read only.
- **Import report**: format, file name, source hash, score hash, version id, dropped fields/events, warnings.
- **Imported version**: the first version (and optional recovery branch) of the new workspace.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of fixture imports have score-hash equality with the legacy reader of the same file.
- **SC-002**: 100% of source files are byte-identical after import, successful or refused.
- **SC-003**: A canonical v1 project exported back after import is byte-identical to the original.
- **SC-004**: Every dropped field in the fixtures appears in the report (0 silent drops).
- **SC-005**: Refused imports leave 0 files in a target directory the import created.

## Assumptions

- The legacy readers (project loader, MIDI importer, MGL compiler, recovery journal) are the oracles; this feature
  does not change them.
- Recovery branch name: `recovered-journal` (a draft branch); main name `main` as everywhere.
- Non-goals: batch import of folders, archive (`.mgarchive`) import, library indexing (MG-334), merging journal and
  project automatically, importing undo history (v1 never persisted it).
