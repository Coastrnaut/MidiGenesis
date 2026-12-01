# Feature Specification: MG-354 Archive import

**Feature Branch**: `worktree-agent-a603427acd7d46769` (spec directory `354-mg-354-archive-import`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-354 Archive import: Validate entries, paths, sizes, symlinks, duplicate names and compression ratios before extraction. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Zip-slip/bomb and corrupt manifest refused; import into fresh workspace. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 ("Archive import validates paths, symlinks, duplicate names, limits and
hashes before extracting into new workspace; never overwrite original"; "Recovery browser offers inspect, resume,
restore as new workspace, export; no destructive default"). Builds on MG-353 (archive container, `mg.archive/1`,
`inspectArchive`) and MG-349 (`restoreBackupAsNewWorkspace`: staging folder, re-hash, writable open there, restored
event, integrity check, one rename).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: How is "before extraction" ordered? → A: Three gates in order: (1) container directory and every entry's raw
  fields (names, types, flags, method, ratio, sizes, duplicates, header agreement) with no data read except the
  manifest entry; (2) the manifest (`mg.archive/1`, exact entry set); (3) extraction into the new staging folder with
  checksum, size and SHA-256 per file. Any refusal at gate 1 or 2 creates no folder at all.
- Q: How is the archive's origin recorded in the new workspace? → A: The MG-349 `workspace.restored` event names the
  snapshot; an additional `archive.imported` event records the archive id, its creation time and the asset count, written
  in the new workspace before the import reports success (a failure removes the whole new folder).
- Q: Where do assets go? → A: `<new workspace>/assets/<name>` plus `assets/LICENCES.json` with each name and licence
  statement; never inside the database.
- Q: How are hostile archives produced for tests? → A: A test-only raw writer in the Qt-free check crafts headers
  directly (names, attributes, flags, methods, sizes); no hostile archive files are committed.
- Q: Which limits apply? → A: Defaults: archive 4 GiB - 1, 256 entries, names 240 bytes, manifest 1 MiB, asset 1 GiB,
  declared total 8 GiB; the importer accepts tighter limits from the caller (tests use small ones).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Open a song received as an archive, as a new workspace (Priority: P1)

The musician chooses a `.mgarchive` file and a new folder. MidiGenesis checks the whole archive first and, only if every
check passes, creates a new song workspace there with the archive's full history; nothing existing is touched.

**Why this priority**: Transfer is only useful if the receiving side can open the song safely.

**Independent Test**: Export a workspace (MG-353), import it into a new folder, compare every version id, head and
record count; check the original workspace and the archive file are unchanged.

**Acceptance Scenarios**:

1. **Given** a valid archive and a folder that does not exist, **When** imported, **Then** a new song workspace exists
   there with the same versions, branch heads and records, a record of where it came from, and the declared assets in
   its `assets` folder with their licence statements.
2. **Given** the target folder exists (even empty), **When** importing, **Then** the import is refused and nothing is
   created or changed.

---

### User Story 2 - Hostile or damaged archives are refused before anything is written (Priority: P1)

Archives can come from anywhere. Names that would escape the target folder, absolute paths, drive letters, links,
duplicate or case-colliding names, encrypted or compressed entries, entries whose declared expansion is out of
proportion, oversize entries or archives, too many entries, overlapping entries, mismatched headers, a corrupt or
missing manifest, unlisted or missing entries and hash mismatches are all refused with a plain reason before a single
file is extracted, and no target or temporary folder remains.

**Why this priority**: This is the feature's acceptance criterion (zip-slip, bombs and corrupt manifests refused).

**Independent Test**: Craft one archive per hostile case; import each; check the error code, that the target folder does
not exist, that no temporary folder remains, and that nothing was written outside the target's parent.

**Acceptance Scenarios**:

1. **Given** an entry named `../evil`, `assets/../../evil`, `/abs`, `C:/x`, `assets\..\x` or `assets/CON`, **When**
   imported, **Then** refused (`ws.archive.path`) and no file named `evil` or `x` exists anywhere near the target.
2. **Given** an entry marked as a symbolic link (UNIX host type) or a folder entry, **When** imported, **Then** refused
   (`ws.archive.link` / `ws.archive.path`).
3. **Given** entries `assets/a.wav` and `ASSETS/A.WAV`, or the same name twice, **When** imported, **Then** refused
   (`ws.archive.duplicate`).
4. **Given** an entry whose declared uncompressed size is far larger than its stored size (a bomb), **When** imported,
   **Then** refused (`ws.archive.ratio`) without reading its data.
5. **Given** a manifest that is not JSON, lists a wrong hash, misses an entry or names an unknown schema, **When**
   imported, **Then** refused (`ws.archive.manifest`, `ws.archive.entries` or `ws.archive.hash`).

---

### User Story 3 - Import from the studio (Priority: P2)

File > Import Portable Archive as New Workspace... asks for the archive and a new folder name and reports one plain
sentence; the open song is unchanged.

### Edge Cases

- Archive larger than the import limit (default 4 GiB) or with more than 256 entries: refused (`ws.archive.limit`).
- Archive from a newer MidiGenesis (schema above this build): refused (`ws.restore.schema` via MG-349).
- Encrypted entries or entries with a trailing data descriptor: refused (`ws.archive.method`).
- Disk full or permission errors while extracting: refused; staging removed.
- The archive file itself is never modified (opened read-only).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before any extraction, every entry MUST pass: name rules (UTF-8, at most 240 bytes, no control
  characters, no backslash, no colon, no leading slash, no empty, `.` or `..` component, no trailing dot or space in a
  component, no Windows device name such as CON, PRN, AUX, NUL, COM1-9, LPT1-9, no folder entries), no link or
  non-regular file type in the external attributes, no duplicate names ignoring ASCII case, method 0 only, no
  encryption or data-descriptor flags, local header equal to the central record, declared expansion ratio at most 1:1
  for stored data (any declared ratio above 100 is reported as a bomb even for other methods), entry size limits
  (manifest 1 MiB, snapshot 4 GiB - 1, asset 1 GiB), total size limit and entry count limit.
- **FR-002**: The allowed entry set is exactly `mgarchive.json` (first), `backup/manifest.json`, `backup/backup.sqlite`
  and `assets/<plain name>`; anything else is refused.
- **FR-003**: Extraction MUST go only into a new staging folder next to the target; every extracted file is checked
  against its checksum, size and manifest SHA-256; the snapshot is verified with the MG-347/349 checks.
- **FR-004**: The workspace MUST be created only through the MG-349 restore-as-new path (new folder, staging, writable
  open there, restored event naming the archive id, integrity check, one rename); assets are copied into `assets/` of
  the new workspace with a licence listing; any failure removes everything created.
- **FR-005**: Import MUST never write into an existing folder, never modify the archive and never open the source
  workspace.
- **FR-006**: Error messages MUST name the rule, never an absolute path; entry names in messages are shown escaped and
  truncated (at most 60 characters).
- **FR-007**: The studio MUST offer File > Import Portable Archive as New Workspace... returning one plain sentence.

### Non-goals

- Importing generic ZIP files, compressed entries (deflate) or archives from other applications.
- Merging an archive into an existing workspace.
- Opening the imported workspace automatically.

### Key Entities

- **Import validation report**: list of refused rules (first one returned).
- **Imported workspace**: new folder with the database file, `assets/` (optional) and `assets/LICENCES.json`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the hostile cases in the test matrix (at least 20 crafted archives) are refused before any file is
  extracted, with 0 files created outside the system temporary test folder and 0 leftovers.
- **SC-002**: An exported archive imports into a new folder with 100% of versions, heads and record counts equal.
- **SC-003**: 0 bytes change in the archive file and the source workspace during import.

## Assumptions

- Only archives written by MidiGenesis (MG-353 subset) are importable; this keeps validation exact.
- The licence listing in the imported workspace is the archive's own statements, copied as data.
- Data ownership: the imported workspace belongs to the musician; MidiGenesis records only the archive id it came from.
