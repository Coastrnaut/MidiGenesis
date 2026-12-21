# Feature Specification: tamper-evident revision history check and PROV export (MG-2082)

**Feature Branch**: `feat/g-evidence-checks` (spec folder `specs/2082-mg-2082-evidence-checks-mg-evidence-system-create`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-2082, evidence checks (mg_evidence), system: create. AC-1: Each stored revision records a
hash over its own content and its parent's hash, so editing the body of any stored revision makes history verification
fail, and the history can be exported as a W3C PROV document. Test backlog.cap_0484a.ac01_revision_history_tamper_evident
[fail: The parent hash covers only the revision id, so a revision body edit still verifies.]"

Source: ledger MG-2082 (CAP-0484; source units R-IDEA-7850:res1, R-IDEA-30360, R-IDEA-0044). The ledger's AC-2 (C++
runner timing for E06 and E29) was split by the full review into MG-2083 and is out of scope here.

## Clarifications

### Session 2026-12-20

Autonomous run (lead brief): each question was answered with the recommended default and recorded as a reversible
agent decision.

- Q: Which stored revisions does AC-1 mean, given that mg_evidence itself keeps no revision store? → A: The immutable
  revision store of MG-3632 (`mg.revision/1`), whose id is already the hash of the record including the parent's id
  (the parent's own content hash); this feature adds the chain verification and the PROV export as mg_evidence checks,
  and changes no stored format (so no fixture hash changes).
- Q: What is the test called? → A: The ledger's name `backlog.cap_0484a.ac01_revision_history_tamper_evident` (the
  tamper cases, US1) plus `evidence.history_prov` (US2), following the existing `backlog.cap_*` precedent in
  tests/adherence.cmake.
- Q: Must the exported document be validated against the PROV XML schema? → A: No; the export is PROV-JSON and the test
  checks its member names, relation keys and counts. Full schema validation is MG-1617's concern for the workspace
  export.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Verify a whole revision history (Priority: P1)

An auditor (or a gate) points `mg_evidence history verify` at a revision store and, optionally, one title. For every
stored revision the check confirms the record's own hash, then follows its parent link to the original, confirming each
ancestor in turn, so the result says whether the whole history is intact and names every revision that is not.

The stored revision format already makes each revision's identity the hash of its record, and the record holds the
parent's identity, which is the hash of the parent's record. Editing any part of an ancestor's body therefore changes
its hash: either the ancestor no longer matches its name, or (renamed to the new hash) its children point at a
revision that no longer exists. This feature adds the check that walks the chain and reports either break.

**Why this priority**: AC-1's core promise: a body edit to any stored revision makes history verification fail.

**Independent Test**: plant a store with an original, a step and a final for one title; verify (all intact); edit the
body of the step in place (step and final fail); restore, then edit the step's body and rename it to its new hash (the
final fails with a missing parent); restore and edit an artifact byte (the revisions naming it fail).

**Acceptance Scenarios**:

1. **Given** an intact store, **When** `history verify` runs, **Then** it exits 0 with outcome `verified` and every
   revision listed as intact.
2. **Given** the step's body edited in place, **When** `history verify` runs, **Then** it exits 5 with outcome `failed`,
   the step reports `digest_mismatch` and the final reports `ancestor_broken` naming the step.
3. **Given** the step's body edited and the file renamed to the edited body's hash, **When** `history verify` runs,
   **Then** the final reports `parent_missing` and the run exits 5; the renamed step is intact on its own (its
   ancestry is unchanged), but no stored revision descends from it.
4. **Given** a stored artifact whose bytes changed, **When** `history verify` runs, **Then** each verified revision
   naming it reports `artifact_changed` and each of their descendants reports `ancestor_broken`.
5. **Given** `--title 001`, **When** the store also holds title 002, **Then** only title 001's revisions are listed.

---

### User Story 2 - Export a verified history as W3C PROV (Priority: P2)

The same person exports one title's history as a PROV-JSON document: each revision and each artifact is an entity, each
parent link is a `wasDerivedFrom` relation (typed as a revision), and each revision's artifacts are `hadMember`
relations. Export is refused when the history does not verify, so an exported document never describes a broken chain.

**Why this priority**: AC-1's second promise ("can be exported as a W3C PROV document").

**Independent Test**: export the intact planted title; the document has only PROV-JSON top-level members (`prefix`,
`entity`, `wasDerivedFrom`, `hadMember`), one entity per revision and artifact, one derivation per parent link; export of
a tampered store is refused.

**Acceptance Scenarios**:

1. **Given** an intact title with original, step and final, **When** `history prov --title 001` runs, **Then** it exits 0
   and the document holds 3 revision entities, their artifact entities, 2 `wasDerivedFrom` relations (step from
   original, final from step) each with `prov:type` `prov:Revision`, and one `hadMember` per (revision, artifact).
2. **Given** `--out FILE`, **When** export runs, **Then** the document is written to FILE (atomic replace) and also
   returned.
3. **Given** a tampered store, **When** export runs, **Then** it exits 5 (`evidence.validation.history`) and writes no
   file.

### Edge Cases

- An empty or missing store folder: `history verify` reports 0 revisions and outcome `verified`; `history prov` for a
  title with no revisions exits 5 (nothing to export).
- A revision file that is not JSON: reported `unreadable`.
- A record whose `id` member differs from its file name: `digest_mismatch`.
- A parent of another title: `parent_title_mismatch`.
- A parent chain that loops (impossible with honest hashes, possible with planted files): `cycle`, never an endless walk.
- An original that names a parent, or a derived revision with none: `lineage_invalid`.
- A revision whose status is not `verified` (partial, quarantined, unverifiable) is checked for record integrity and
  lineage only; its artifacts are not required, since the store accepts such revisions without them.
- The store root is never written by `history verify`; `history prov` writes only `--out`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence history verify --store DIR [--title NNN]` reads every `revisions/*.json` record of the store
  (or of one title) and, for each, checks: the file parses; its `id` equals the file name and equals the SHA-256 digest
  of the record without `id` (the store's own identity rule); the kind/parent rule (an original has no parent, any
  other kind names one); and, for status `verified`, both artifacts of its pair exist under `artifacts/` and hash to
  their names.
- **FR-002**: For each revision it then walks the parent links to the original, requiring every ancestor to exist
  (`parent_missing`), to pass FR-001 (`ancestor_broken`, naming the first broken ancestor), to carry the same title
  (`parent_title_mismatch`) and to appear once (`cycle`). A revision is intact only when it and its whole ancestry pass.
- **FR-003**: The result (`mg.evidence.history_verify/1`) lists every checked revision in file-name order with its id,
  title, kind, parent, status, `intact` and its problem codes, plus counts and outcome `verified` (all intact) or
  `failed`. Exit 0 when verified, 5 when failed (the result is still printed), 3 (`evidence.io.store`) when the store
  is not a folder.
- **FR-004**: `mg_evidence history prov --store DIR --title NNN [--out FILE]` exports the title's history as PROV-JSON
  only when FR-001..FR-002 pass for every revision of the title: `prefix` (`mgrev`, `mgart`, `mg` namespaces as URN
  prefixes), `entity` (one per revision with `prov:type` `mg:revision`, `mg:title`, `mg:kind`, `mg:status`; one per
  artifact with `prov:type` `mg:artifact`), `wasDerivedFrom` (one per parent link: `prov:generatedEntity` child,
  `prov:usedEntity` parent, `prov:type` `prov:Revision`) and `hadMember` (`prov:collection` revision, `prov:entity`
  artifact). Identifiers are deterministic, so the same store gives the same bytes.
- **FR-005**: Neither command opens a network connection, starts a process or writes inside the store.
- **FR-006**: The planted test fails when verification is reduced to the parent identity alone (a body edit of an
  ancestor that leaves its child's parent link in place must fail the child's chain).

### Key Entities

- **Stored revision** (`mg.revision/1`, MG-3632): title, kind, parent id, artifact pair, receipts, alias, status,
  failure; id = SHA-256 of the record without id.
- **Artifact**: content-addressed bytes under `artifacts/<sha256>`.
- **History verification result**: per-revision intact flag and problem codes.
- **PROV document**: PROV-JSON serialisation of one title's history.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted store, 100% of single-byte body edits to any revision (in place or renamed to its new
  hash) make verification fail for that revision or its descendants; 0 intact histories are reported as failed.
- **SC-002**: The exported document for the planted title holds exactly one entity per revision and artifact and one
  derivation per parent link, and uses only PROV-JSON member names.
- **SC-003**: The same store exported twice gives byte-identical documents.

## Assumptions

- "Stored revision" means the immutable revision store of MG-3632 (`mg.revision/1`), the product's hashed revision
  history; the Song Workspace's own provenance export is MG-1617 and is not part of this feature.
- PROV-JSON (the W3C member submission serialisation of PROV-DM) is the export format; schema validation beyond the
  member names and relation keys is out of scope.
- Tests plant their own store in a work folder; no real store, run folder or holdout is read.
