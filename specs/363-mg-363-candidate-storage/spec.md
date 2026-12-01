# Feature Specification: MG-363 Candidate storage

**Feature Branch**: `363-mg-363-candidate-storage`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-363 Candidate storage: Persist exact note/event patch, result hash, evaluation and base revision. Acceptance: Candidate remains available even when raw transcript retention is zero."

**Dependency**: MG-362 (structured result ingestion: only accepted results and verified staged proposals become candidates). Reuses MG-329 shared candidate storage (`saveCandidate` / `acceptStoredCandidate`: a candidate is one agent revision on its own draft branch, approved by the person against its base token with hash equality), MG-320 revision envelopes, MG-490 audit linking and MG-491 transcript settings (off by default).

## Clarifications

### Session 2026-11-30

Resolved autonomously with documented, reversible defaults (round 3 agent rules); none is an owner approval.

- Q: Which metric set forms the evaluation? → A: The frozen 39 round-1 baseline metrics (the existing metric catalogue) for base and candidate, stored as id/value pairs; the full registry is larger and slower and can be added later without changing the record format (values are a map).
- Q: Is the candidate record written in the same transaction as the draft version? → A: No: the shared MG-329 storage commits the draft version first (its own compare-and-commit), then one transaction writes the patch blob, the record blob and the `candidate.stored` event. A crash in between leaves an unlinked draft version that is never shown as a saved candidate; storing again links it (idempotent).
- Q: How are a task's candidates found after reopen? → A: By the append-only `candidate.stored` events whose subject is the task id; the record hash in each event leads to the record blob.
- Q: Does storing require the task to exist as a durable task row? → A: The task id must be non-null; when the store exposes task rows (MG-359) an unknown task is refused, otherwise the id is recorded as given.
- Q: What happens to the optional raw response and transcript? → A: Nothing: the record never references a transcript; an audit row may later be linked to the result hash (MG-490) but the candidate does not depend on it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every validated musical result is saved before it is shown (Priority: P1)

When a role's result passes ingestion, MidiGenesis saves it as a candidate before it appears anywhere: the exact musical version (the candidate score with its stable ids, stored as a version on its own draft branch), the exact note patch from the base version, the result hash, the base revision and base token it was prepared against, the task and role it belongs to, which provider profile and model label produced it (and whether that was a mock), and an evaluation (counts of added, removed and modified notes, the footprint and the song's symbolic metrics before and after). A candidate is never stored as a change to the accepted song.

**Why this priority**: autocreator.md section 5 ("persist every validated musical output before display"; "raw response optional, musical result mandatory").

**Independent Test**: Ingest a valid result, store it, then read the candidate back from storage alone: its patch, hashes, base revision, evaluation and candidate score are identical to what was stored, and the main branch did not move.

**Acceptance Scenarios**:

1. **Given** an accepted ingestion result for a task, **When** it is stored, **Then** a candidate record exists with base revision, base token, result hash, patch hash, candidate revision on a draft branch and evaluation, and the main branch head is unchanged.
2. **Given** a verified staged proposal from a tool run (already on its draft branch), **When** it is stored, **Then** the same record is written without creating another branch.
3. **Given** a quarantined result, **When** storing is attempted, **Then** it is refused and nothing is written.

---

### User Story 2 - Candidates survive without any transcript (Priority: P1)

Raw provider transcripts are off by default (MG-491) and may be deleted at any time. A stored candidate never depends on them: with transcript retention at zero, and after closing and reopening the workspace, the person can list the task's candidates, inspect each patch and evaluation, audition the candidate score and approve it through the normal compare-and-commit approval.

**Why this priority**: This is the acceptance criterion.

**Independent Test**: With transcripts disabled and no transcript rows, store a candidate, reopen the workspace (a new service on the same store), list and load it, verify every hash, and approve it as the person: the accepted version's hash equals the candidate hash.

**Acceptance Scenarios**:

1. **Given** transcript settings disabled and no transcripts, **When** the workspace is reopened, **Then** the candidate is listed and loads with verified hashes.
2. **Given** a stored candidate whose base is still the head of main, **When** the person approves it, **Then** main advances to exactly the candidate content.
3. **Given** main moved after the candidate was stored, **When** the person approves it, **Then** the approval is refused as stale and the candidate stays available.

---

### User Story 3 - Tampering and corruption are detected (Priority: P2)

If a stored candidate's record, patch or score no longer matches its hashes, loading it fails with a clear integrity error instead of showing a different result.

**Independent Test**: Corrupt the stored patch bytes; loading reports an integrity error.

### Edge Cases

- Storing the same accepted result twice for the same task: the second store returns the existing candidate (idempotent by result hash and base revision) and writes nothing new.
- Read-only workspace: storing is refused (nothing written); the ingestion result stays in memory only and is labelled unsaved.
- A storage failure after the draft revision was written but before the candidate record: the draft revision is an orphan that is reported by listing (no record) and can be re-linked by storing again; nothing is silently lost or shown as saved.
- Evaluation metrics that fail to compute: the record stores the counts and footprint and marks the metrics as unavailable rather than inventing values.
- A task id that is null: refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST store a candidate only from an accepted ingestion result or a verified staged proposal (MG-362); anything else is refused with nothing written.
- **FR-002**: The candidate score MUST be stored as one agent version on its own draft branch forked at the base revision (MG-329), never on main.
- **FR-003**: A candidate record MUST hold: task, role, provider profile, model label, mock flag, base revision, base token, candidate revision and branch, candidate content hash, result hash, patch hash, footprint description, evaluation and creation time; no prompt, transcript, credential or path.
- **FR-004**: The exact note patch (canonical form) MUST be stored content-addressed and its hash MUST equal the result hash rule of MG-362.
- **FR-005**: Record, patch and score MUST be stored before the candidate is reported as saved; a failure leaves the result reported as unsaved.
- **FR-006**: Loading a candidate MUST verify every hash (record, patch, score) and fail with an integrity error on mismatch.
- **FR-007**: The task's candidates MUST be listable after reopen in storage order, independent of transcripts, audit text or the provider.
- **FR-008**: Approval MUST reuse the existing person-only compare-and-commit approval against the candidate's base token, with the committed content hash equal to the candidate hash.
- **FR-009**: Storing MUST be idempotent per task, base revision and result hash.
- **FR-010**: Evaluation MUST include note counts (added, removed, modified), the footprint and symbolic metric values of base and candidate from the existing metric catalogue, labelled as symbolic measures, not quality.
- **FR-012**: Availability after reopen MUST be demonstrated on the real on-disk workspace database as well as the in-memory reference store.
- **FR-011**: No schema migration; only existing workspace records (revisions, branches, content-addressed blobs and append-only events) are used.

### Key Entities

- **Candidate record**: the stored description listed above (FR-003), content-addressed.
- **Note patch**: the MG-362 canonical patch.
- **Evaluation**: counts, footprint, base and candidate symbolic metrics.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of stored candidates load with identical patch, hashes and score after reopen with transcript retention at zero.
- **SC-002**: 0 candidate stores change the main branch head.
- **SC-003**: 100% of corrupted records, patches or scores are detected on load.
- **SC-004**: Approving a current candidate yields an accepted version whose content hash equals the candidate hash in 100% of tests; a stale one is refused in 100%.

## Assumptions

- Candidate records are append-only events plus content-addressed blobs because the store port on main has no candidate table access and migrations are owned by another feature; if a candidate table port lands (MG-338), records can additionally be mirrored there without changing this contract.
- Rejected candidates are kept (autocreator section 5: preserve rejected candidates by default); deletion and retention are later features.
- Mock providers only in tests, labelled mock.
