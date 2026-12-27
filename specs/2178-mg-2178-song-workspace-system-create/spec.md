# Feature Specification: Version record chain checked from the first version (MG-2178)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `2178-mg-2178-song-workspace-system-create`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2178 (CAP-0542 part 1; nearest MG-661, MG-553), song workspace, system: create, started under owner
decisions 311 and 323. Ledger AC-2 (the only remaining AC; AC-1 was merged into CAP-0504): verification checks the
content hash of every revision and provenance record, starting from the first revision, and detects any altered record;
if the chain is only recomputed on read, the documentation states the trusting-reader limit. Test
`backlog.cap_0542a.ac01_verify_revision_and_provenance_hashes` [fail: verification checks only that records exist,
skips the first revision, or re-hashes edits on read and accepts them].

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing authorization, not owner approvals.

- Q: Which saves record a fingerprint? → A: Every committed version (manual edits, MGL, agents, merges, restores of a
  single version); checkpoints and autosave drafts that are not versions do not.
- Q: What happens to fingerprints when a song folder is exported to a portable archive and restored as a new workspace?
  → A: Restore copies each version's stored fingerprint unchanged when the archive has one and leaves it empty (unchained)
  when it has none; restore never computes a fingerprint for an old version.
- Q: Does validate stop at the first broken version? → A: No; it reports the first broken version as broken-at, checks
  every version, and lists up to 20 broken versions (the MG-3832 listing bound) with a count of the rest.
- Q: Which stores must keep the fingerprint? → A: Both workspace stores (the in-memory reference store and the song-folder
  database), so the core tests and the folder tests check the same rule.
- Q: Is a fingerprint mismatch on a version that later versions depend on reported once or for each dependant? → A: The
  altered version is reported as `fields_changed`; each later version whose recorded parent fingerprint no longer
  matches is reported as `parent_link_changed`, so a reader sees where the damage starts.

## Background

`midigenesis_ws validate` already checks the database integrity, that every stored blob still matches its content hash,
the provider audit hash chain (MG-1718) and that every version's snapshot can be loaded. It does not check the version
records themselves: who wrote a version, the reason and scope, its parents and the build that wrote it (MG-645) can be
changed in the file and validate still says "no problems found", because those fields are only re-read, never compared
with anything recorded when the version was saved.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Validate finds a changed version record (Priority: P1)

A musician (or a support person helping them) runs the workspace check on a song folder. Every version, from the very
first one to the newest on every branch, is checked against a fingerprint recorded when that version was saved. A
version whose author, reason, scope, parents, content references or build record was changed afterwards is reported by
name, with the field group that no longer matches, and the check ends with a problem exit.

**Why this priority**: the AC; a history that can be edited unseen cannot back provenance claims.

**Independent Test**: save a planted chain of versions, change one field of one stored version record (including the
first version), run validate and read the report.

**Acceptance Scenarios**:

1. **Given** an untouched song folder with 5 versions on 2 branches, **When** validate runs, **Then** it reports every
   version as checked (5), the version chain as intact, and no problems.
2. **Given** the author of the first version was changed in the file, **When** validate runs, **Then** it names that
   version and reports the version chain broken there, with a problem exit.
3. **Given** a parent link, the reason, the build record or a content reference of a middle version was changed,
   **When** validate runs, **Then** that version is named; versions after it whose own fingerprint depends on it are
   reported as following a broken link, not as clean.
4. **Given** a version record was deleted or two were swapped, **When** validate runs, **Then** the chain is reported
   broken at the first version that no longer links.

---

### User Story 2 - Older versions and the honest limit (Priority: P2)

A song folder written before this feature has versions with no recorded fingerprint. Validate does not call them
altered; it reports how many versions are unchained (written before the chain existed) and checks the chained ones. The
user guide says plainly what the chain proves and what it does not: someone who rewrites a record and every later
fingerprint with the same rule is not detected, because the check trusts the file it reads (the trusting-reader limit).

**Acceptance Scenarios**:

1. **Given** a folder with 3 versions saved before the feature and 2 after, **When** validate runs, **Then** it reports
   3 unchained and 2 chained versions and no problems.
2. **Given** the guide's validate section, **When** a reader looks up the version chain, **Then** it states the
   trusting-reader limit in one plain sentence.

### Edge Cases

- A version saved after the feature whose parent is an unchained (older) version: its fingerprint starts from that
  parent's record as stored; the chain is checked from there.
- A merge version with up to 8 parents: every parent's fingerprint is part of its own.
- A recorded clean-up that removed versions (MG-3832 `chainComplete` false): reported as an incomplete chain, not as an
  alteration.
- A damaged fingerprint value (not 64 lowercase hex): reported as broken at that version.
- Classic `.mgproj` songs have no version records: validate applies to song folders only, unchanged for classic songs.
- Checking never repairs, rewrites or adds a fingerprint; it reads only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a version is saved, the workspace MUST record a fingerprint over its record fields (branch,
  sequence, envelope, score, plan, constraint and lock references, author, reason, scope, creation time, parents,
  engine version and build record) and the fingerprints of its parents, in the same atomic save.
- **FR-002**: Validate MUST check every version from the first saved one (lowest sequence) to the newest, on every
  branch, recompute each chained version's fingerprint from its stored fields and its parents' stored fingerprints, and
  compare it with the recorded value.
- **FR-003**: A mismatch MUST be reported as `revision_chain_broken` with the version id and the reason (fields
  changed, parent link changed, fingerprint damaged, parent missing); validate MUST exit with its existing problem code.
- **FR-004**: Versions saved before the feature (no fingerprint) MUST be counted as unchained and MUST NOT be reported
  as problems (old route).
- **FR-005**: Validate's report MUST add a version-chain section (status intact | broken | none, chained, unchained,
  broken-at, reason) beside the existing audit-chain section; existing report fields MUST keep their names and meaning.
- **FR-006**: The user documentation for validate (the command reference) MUST state the trusting-reader limit.
- **FR-007**: Validate MUST stay read-only and offline: it never repairs, rewrites or recomputes a stored fingerprint,
  and never contacts any provider.
- **FR-008**: The existing blob-hash check (content references decode to their hash) MUST still run for every version;
  the record chain is added to it, not a replacement.
- **FR-009**: Restoring a portable archive as a new workspace MUST copy each version's stored fingerprint unchanged and
  MUST NOT compute fingerprints for versions that had none.
- **FR-010**: Validate MUST list at most 20 broken versions in detail and count the rest; `fields_changed` names the
  altered version and `parent_link_changed` each later version whose parent fingerprint no longer matches.


### Key Entities

- **Version fingerprint**: a fixed-length fingerprint value stored with each version saved after the feature.
- **Version chain report**: status, chained count, unchained count, first broken version and reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a planted folder, each of 8 single-field alterations (author, reason, scope, parents, created time,
  engine version, build record, content reference), applied once to the first, a middle and the newest version, is
  reported at the altered version: 24 of 24.
- **SC-002**: An untouched folder and a folder of only pre-feature versions report 0 problems.
- **SC-003**: A deleted and a swapped version record are reported broken in 2 of 2 cases.
- **SC-004**: Validate of a 1,000-version folder takes at most 2 seconds longer than today.

## Assumptions

- The fingerprint follows the same rule style as the MG-1718 provider audit chain (fields in a fixed order plus the
  previous fingerprints).
- "Provenance record" in the AC means the version's build record (MG-645) and its engine version, which live on the
  version record; separate provenance events are out of scope.
- Classic `.mgproj` files are out of scope (they have no stored version chain); MG-3928 handles their locks, not this.
