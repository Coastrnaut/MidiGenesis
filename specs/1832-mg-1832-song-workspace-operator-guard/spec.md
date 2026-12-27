# Feature Specification: Portable archive round trip to another machine, with the schema version checked

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1832 (ledger AC-1, source CAP-0328, owner-start): "A portable archive exported on one machine and
imported on another restores a score whose hash equals the source score hash, and the archive manifest carries the
workspace schema version that the importer checks." Test `workspace.archive_cross_machine_roundtrip`. Fail: the
importer accepts an archive without a schema version, or the restored score differs from the source. (The ledger
dropped AC-3 and AC-4 as already met by the MG-56x fault suite.)

**Already implemented on main** (named instead of new scope, per the spec-ahead rule):
- The archive manifest carries `schemaVersion` (`src/workspace/archive.cpp:143`); a manifest without it is refused as
  incomplete (`ws.archive.manifest`, archive.cpp:183-185); a version outside 1..current is refused
  (`ws.restore.schema`, `src/workspace/archive_import.cpp:158`).
- Export then import into a new folder equals the source (versions, branches, stored content digest, song id) and
  leaves the sources unchanged: `tests/workspace_qt/test_workspace_archive_import.cpp`
  `importEqualsSourceAndLeavesSourcesUnchanged`; newer schema refused: `newerSchemaRefused` (test
  `test_workspace_archive_import`). A moved archive opens with no access to the source folder:
  `tests/qt/test_fault_archive_portability.cpp` (MG-567).

Missing: one acceptance check under the ledger's test name that (a) imports on a simulated second machine (the archive
alone, in a fresh folder tree, with the source song removed), (b) compares the score hash of every branch head with
the source's, and (c) shows that a manifest with no schema version is refused with nothing created. This is a
test-only feature: no product change is expected unless the check finds a fault.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: How is the manifest without a schema version built so only that defect is tested? → A: The same way as the
  existing newer-schema case: rebuild the archive from its entries with the schema version field removed from the
  top manifest (and set to 0 for the second case), everything else consistent, so the import reaches the manifest
  check and nothing earlier refuses it.
- Q: Which score hash is compared? → A: The content hash each branch head records (the same value the version diff
  reports as the head's fingerprint), read from the source before export and from the imported song after.
- Q: Where does the test live? → A: As two new slots of the existing archive import QtTest, run under the ledger name;
  no new test program.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Move a song to another computer (Priority: P1)

A musician exports a song as a portable archive, carries the file to another computer and imports it. Every branch
plays back the same music as on the first computer.

**Why this priority**: the acceptance item.

**Independent Test**: export, move only the archive file to a new folder tree, delete the source song, import: every
branch head's score hash equals the source's.

**Acceptance Scenarios**:

1. **Given** a song with main and one alternative, **When** its archive is imported on the second machine, **Then**
   both heads' score hashes equal the source heads' hashes.
2. **Given** the import, **When** the new song is read, **Then** its schema version equals the version in the archive
   manifest.

---

### User Story 2 - An archive without a schema version is refused (Priority: P1)

An archive whose manifest has lost its schema version is refused with a plain message, and nothing is created.

**Why this priority**: the named fail.

**Independent Test**: rebuild the archive with the schema version removed from its manifest (all other checks kept
consistent): import is refused; no target folder exists.

**Acceptance Scenarios**:

1. **Given** a manifest without a schema version, **When** it is imported, **Then** it is refused as an incomplete
   manifest and the target folder does not exist.
2. **Given** a manifest with schema version 0, **When** it is imported, **Then** it is refused, nothing created.

### Edge Cases

- A newer schema version: refused as needing a newer program (already tested on main; rerun).
- An archive copied with a different file name: imports the same.
- Song kinds: workspace songs (portable archives hold workspace songs only).
- No network is used by export or import.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Importing a portable archive on a machine with no access to the source song MUST restore every branch
  head with a score hash equal to the source head's.
- **FR-002**: The archive manifest MUST carry the workspace schema version, and the import MUST refuse a manifest
  without it, or with a value outside the supported range, creating nothing.
- **FR-003**: The imported song's schema version MUST equal the manifest's.
- **FR-004**: Export and import MUST leave the archive and any source unchanged and make no network call.

### Key Entities

- **Portable archive**: one file with a manifest (schema version, song id, entries with fingerprints) and the song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 branch heads have equal score hashes after the second-machine import.
- **SC-002**: 2 of 2 planted manifests (missing, zero) are refused with 0 folders created.
- **SC-003**: The archive file's fingerprint is unchanged by the import.

## Assumptions

- "Another machine" is simulated in the test by a fresh folder tree holding only the archive, with the source song
  deleted before import; a real second machine is not available to the tests.
- The score hash is the canonical score content hash the workspace already stores per version.
- Smallest testable reading: a test-only feature; if the check passes on main with no product change, the feature
  is the test plus its record. If the check finds a fault, the fix is a scoped product change named in tasks.md
  under this id, and the stored archive format stays as it is.
