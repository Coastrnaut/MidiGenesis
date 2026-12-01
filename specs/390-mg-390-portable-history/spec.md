# Feature Specification: MG-390 Portable history

**Feature Branch**: `worktree-agent-aff07b9121ee7c764` (spec directory `390-mg-390-portable-history`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-390 Portable history: Include graph, branch heads and referenced objects in archive manifest. Acceptance: Roundtrip preserves every revision and alternative, excluding secrets. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 ("Archive includes all referenced revision objects, tasks/candidates and
minimal provenance; excludes keys and raw transcripts by default"; "Archive import validates ... hashes before
extracting into new workspace; never overwrite original"). Builds on MG-347 (backup manifest with a snapshot summary
recomputed and compared on verification), MG-353 (portable archive embedding that backup), MG-354 (import as a new
workspace), MG-355 (transcripts excluded unless explicitly kept, never readable), MG-377..MG-389 (graph, names,
alternatives, promotions, recorded cleanups).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Where does the history description live? → A: In the snapshot summary of the MG-347 backup manifest, which the
  MG-353 archive already embeds and verifies; every backup and archive therefore carries it, and verification recomputes
  it from the copied database and refuses a mismatch. Older manifests without it stay valid (verified as before).
- Q: What does the history description contain? → A: Every branch (id, name, kind, head, fork point, archived), every
  version (id, sequence, branch, ordered parents, content identities of its parts, author label), the active version
  names, the sequences removed by recorded cleanups, the sorted list of every referenced content object (version parts
  and assistant candidate records named by their stored records) and a digest over all of it.
- Q: What counts as a secret here? → A: Credentials, keys, account e-mail, personal paths and provider transcripts. The
  description holds identifiers, content hashes, names the person typed and author labels only; transcripts stay excluded
  by default (MG-355). A test stores a transcript with a private marker text (a key-shaped fake string is refused by the
  transcript vault before storage) and checks the marker reaches neither the archive nor the imported workspace.
- Q: How is "roundtrip preserves every revision and alternative" demonstrated? → A: Export an archive of a workspace with
  versions on main, alternatives, a promoted candidate, a merge, a named version and a recorded cleanup; import it as a
  new workspace; the imported workspace's history description equals the source's exactly, every version decodes with
  the same content identity, and the graph check is clean.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Move a song with its whole history (Priority: P1)

A musician moves a song to another computer as one archive. On the other side every version, every alternative and
every named version is there, exactly as it was.

**Independent Test**: Export, import as a new workspace, compare the history descriptions and decode every version.

**Acceptance Scenarios**:

1. **Given** a workspace with main, two alternatives, a promoted candidate, a merge, a named version and a cleanup,
   **When** it is exported and imported, **Then** the imported history description equals the source's and every
   version decodes with the same content identity.
2. **Given** the archive, **When** it is inspected, **Then** its manifest lists the graph, branch heads and referenced
   objects, and verification recomputes and matches them.

---

### User Story 2 - Damage or tampering is caught (Priority: P1)

If the history description in an archive or backup does not match the database inside, verification refuses it.

**Acceptance Scenarios**:

1. **Given** a backup whose manifest history was altered, **When** it is verified, **Then** it is refused as a mismatch.
2. **Given** a backup written before this feature (no history description), **When** it is verified, **Then** it still
   verifies as before.

---

### User Story 3 - No secrets travel (Priority: P1)

The archive and its manifest carry no keys, credentials or transcripts by default.

**Acceptance Scenarios**:

1. **Given** a stored transcript containing private marker text (key-shaped text is refused before storage), **When**
   the song is archived with the default policy, **Then** neither the archive nor the imported workspace contains it or
   any transcript.

### Edge Cases

- Removed candidates (MG-389): their sequences are listed as removed, so the imported graph check stays clean.
- Archived branches: kept with their archived flag.
- Candidate records whose objects are referenced only from events: listed as referenced objects and present.
- Very large histories: the description grows with the number of versions; it stays within the manifest size limit
  (64 MiB) for at least 50,000 versions (estimated, not measured beyond the tested sizes).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every backup and archive manifest MUST include a history description: branches with heads and fork points,
  versions with parents and content identities, active names, removed sequences, referenced objects and a digest.
- **FR-002**: Verification of a backup or archive MUST recompute the history description from the copied database and
  refuse any difference; manifests without a description MUST verify as before.
- **FR-003**: Every referenced object listed MUST be present in the archive and verify.
- **FR-004**: Importing an archive MUST yield a workspace whose history description equals the source's.
- **FR-005**: The history description MUST contain no credentials, keys, account e-mail, personal paths or transcript
  content; default archives MUST exclude transcripts.
- **FR-006**: The description MUST be deterministic: the same history gives byte-identical text.

### Non-functional Requirements

- **NFR-001**: Core logic Qt-free, no network, no schema migration.

### Non-goals

- Archive encryption (separate research); partial history export; merging two workspaces' histories.

### Error states

- `ws.backup.mismatch` (description differs), `ws.backup.manifest` (malformed description), existing archive/import
  errors.

### Data ownership

The database remains authoritative; the description is derived and verified, never used to rebuild anything.

### Key Entities

- **History description**: branches, versions, names, removed sequences, objects, digest.

## Success Criteria *(mandatory)*

- **SC-001**: For the planted workspace, the imported history description equals the source's (100%) and every version
  decodes with equal content identity.
- **SC-002**: An altered description is refused; an older manifest still verifies.
- **SC-003**: The planted transcript marker and the refused key-shaped string appear nowhere in the archive or the
  imported workspace.
- **SC-004**: Building the description twice gives identical text.

## Assumptions

- The history description is part of the existing manifest format version (an optional section), so no format version
  change is needed; older readers that ignore unknown members are unaffected.
