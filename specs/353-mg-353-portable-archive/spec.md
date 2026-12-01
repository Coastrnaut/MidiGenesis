# Feature Specification: MG-353 Portable archive

**Feature Branch**: `worktree-agent-a603427acd7d46769` (spec directory `353-mg-353-portable-archive`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-353 Portable archive: Export consistent database snapshot plus manifest and optional licensed assets into single .mgarchive. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No WAL sidecar dependence, no credentials/transcripts by default; hash verified. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 ("portable `.mgarchive` (single file containing consistent snapshot and
manifest, optional rights-cleared assets)"; "Archive includes all referenced revision objects, tasks/candidates and
minimal provenance; excludes keys and raw transcripts by default"; "use archive for transfer"), section 5 privacy ("No
API key, account email or personal paths in exports or logs"), docs/round3/adr/0001-workspace.md (archive is the
transfer format). Builds on MG-347 (engine snapshot, `mg.backup/1` manifest, export exclusions scrubbed from the copy)
and MG-492 (`workspaceExportExclusions`).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: Which single-file container is used? → A: The ZIP format restricted to stored entries (no compression, no
  encryption, no data descriptors, no ZIP64, UTF-8 names), written and read by MidiGenesis's own small Qt-free code; any
  ZIP tool can list it, and the strict subset keeps MG-354's import validation small.
- Q: How is "no write-ahead side-file dependence" demonstrated? → A: The archive contains no `-wal`/`-shm` entry; the
  extracted snapshot file's header reports the rollback journal (header bytes 18/19 = 1) and it opens and verifies when
  copied alone into an empty folder; the live store had unfolded journal content at export time.
- Q: How is "hash verified" demonstrated? → A: The export re-reads its own archive before publishing (every entry's
  CRC-32 while extracting, SHA-256 and size against `mgarchive.json`, backup-folder verification); the tests also
  re-check independently and refuse a byte-flipped archive.
- Q: Can the person keep transcripts in an archive? → A: Not in MG-353 (excluded always); MG-355 defines the explicit
  portable-transcript option.
- Q: Which interface exports? → A: The Qt-free `exportArchive` used by the studio's File > Export Portable Archive...
  (pending edits stored first); assets are available through the API (the studio action exports without assets).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Save the whole song as one portable file (Priority: P1)

The musician exports the open song workspace to a single `.mgarchive` file to move it to another computer or keep it
safe. The file holds everything the song's history needs (every version, branch, session, task, candidate, proposal,
decision and the minimal provenance) as one consistent snapshot, plus a manifest that lists what is inside with hashes.

**Why this priority**: The archive is the approved way to transfer a song; a live database with its journal files must
not be copied around.

**Independent Test**: Build a workspace with several versions, sessions, tasks and candidates; export it; inspect the
archive: exactly the listed entries, every hash and size matching, the snapshot opening on its own (no journal side
files) with every version and record count of the live song.

**Acceptance Scenarios**:

1. **Given** an open song workspace whose latest versions are still only in the write-ahead journal, **When** the
   musician exports, **Then** one `.mgarchive` file appears whose snapshot contains every version, and nothing else is
   left next to it.
2. **Given** an exported archive, **When** it is checked, **Then** every entry matches the size and SHA-256 recorded in
   its manifest, and the snapshot passes the integrity check and equals the snapshot summary in its manifest.
3. **Given** the archive is moved without any other file, **When** its snapshot is opened, **Then** it opens complete
   (no dependency on journal side files).

---

### User Story 2 - No keys, no transcripts by default (Priority: P1)

The archive never contains credentials, and by default it contains no provider transcripts (ciphertext or settings);
musical work, prompts the musician wrote and minimal provenance stay.

**Why this priority**: Archives travel; privacy defaults must hold without the musician doing anything.

**Independent Test**: Store a transcript and a key-shaped value in the local environment; export; search the archive
bytes for the transcript ciphertext, the plaintext and the key-shaped text; check transcript tables in the snapshot.

**Acceptance Scenarios**:

1. **Given** a workspace with a stored transcript, **When** exported with defaults, **Then** the snapshot holds no
   transcript rows and no transcript settings, the manifest records the transcripts as excluded, and the live workspace
   still has its transcript.
2. **Given** any export, **When** the archive bytes are searched, **Then** no API-key-shaped text, no user-profile path
   and no absolute path of the source workspace appears.

---

### User Story 3 - Optional licensed assets (Priority: P2)

The musician may add files (for example a reference audio render or a sound bank) only by stating the rights they hold
for each; the archive lists each asset with its licence statement and hash.

**Independent Test**: Export with two assets and licence statements; check entries, hashes and the manifest's asset
list; try an asset without a licence, with an unsafe name, a duplicate name, a folder or a link: refused before any file
is written.

### User Story 4 - Export from the studio (Priority: P2)

File > Export Portable Archive... asks for a file name and reports a plain result; the open song is unchanged.

### Edge Cases

- Target already exists: refused, never overwritten (`ws.archive.exists`).
- Target name without `.mgarchive`, or its folder missing: refused (`ws.archive.target`).
- Snapshot or verification fails (disk full, permission): nothing is published; temporary files are removed.
- Archive would exceed 4 GiB: refused (`ws.archive.too_large`).
- A write transaction is open on the store: refused as busy (MG-347 rule).
- Read-only workspace: export is allowed (export reads only).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Export MUST produce one file containing `mgarchive.json`, the MG-347 backup manifest and snapshot of the
  workspace, and the declared assets, nothing else.
- **FR-002**: The snapshot MUST be written by the engine as one consistent snapshot in the rollback-journal mode (no
  write-ahead side file), and verified (integrity, foreign keys, blob re-hash, summary) before packing.
- **FR-003**: `mgarchive.json` (`mg.archive/1`) MUST record archive id, creation time, workspace id, schema version,
  transcript policy, every other entry with SHA-256 and size, and the assets with their licence statements.
- **FR-004**: After writing, the archive MUST be re-read and verified (container structure, every entry's checksum,
  SHA-256 and size against the manifest, backup folder verification) before it is published under its name.
- **FR-005**: Publishing MUST never replace an existing file; failures leave no target and no temporary files.
- **FR-006**: By default the export-excluded transcript tables MUST be scrubbed from the snapshot; the manifest records
  `"transcripts": "excluded"`.
- **FR-007**: The archive MUST NOT contain credentials (the workspace stores none) or absolute paths of the source.
- **FR-008**: Assets MUST have a plain name (`[A-Za-z0-9._-]`, no leading dot, at most 100 bytes, unique ignoring
  case), a licence statement (1..300 bytes, no control characters), be regular files (no links or folders), and at
  most 64 assets.
- **FR-009**: The studio MUST offer File > Export Portable Archive... for an attached song workspace, storing pending
  edits first, and report success or the refusal reason in one sentence.
- **FR-010**: Error messages MUST NOT contain absolute paths.

### Non-goals

- Import (MG-354), portable transcript encryption (MG-355), archive encryption (separate research).
- Compression (entries are stored; the container stays simple and its import validation strict).
- Judging whether a licence statement is legally sufficient (the musician states it; the archive records it).

### Key Entities

- **Archive** (`.mgarchive`): single file in a stored-only ZIP-compatible container.
- **Archive manifest** (`mg.archive/1`), **snapshot** (MG-347 backup files), **asset** (file + licence statement).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of exported archives verify (every entry hash and size, snapshot integrity and summary) right after
  export and after being copied alone to another folder.
- **SC-002**: 0 transcript rows, 0 key-shaped strings and 0 source absolute paths in default archives.
- **SC-003**: 0 files left behind (target or temporary) after each refused or failed export in the test matrix.
- **SC-004**: The snapshot in the archive has the same version list, branch heads and record counts as the live song.

## Assumptions

- Container: the ZIP format restricted to stored entries so any ZIP tool can list it; a single entry and the whole
  archive stay below 4 GiB (no ZIP64).
- The archive is built from a staging backup next to the target (same volume) and removed afterwards.
- Licence statements are the musician's own words; nothing is checked online.
- Data ownership: the archive is the musician's file; MidiGenesis never uploads it.
