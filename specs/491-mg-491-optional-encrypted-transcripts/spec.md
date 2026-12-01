# Feature Specification: MG-491 Optional encrypted transcripts

**Feature Branch**: `worktree-agent-afb2dbbf6867cc385` (spec directory `491-mg-491-optional-encrypted-transcripts`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-491 Optional encrypted transcripts: use Windows DPAPI (CryptProtectData, current-user scope) for opted-in REDACTED request/response text in the workspace (migration 0004_provider_transcripts), with TTL and deletion. Acceptance: default off; ciphertext at rest; cannot decrypt under a different user (tested with a wrong-entropy/foreign blob); no plaintext fallback ever. Persistence through the workspace store/writer queue."

**Design basis**: autocreator.md section 5 ("Transcript default off; opt-in redacted encrypted DPAPI locally,
configurable TTL and delete, no plaintext fallback. Windows-account-bound ciphertext not portable by default") and
section 3 (DPAPI row: current-user scope, portability limitations, wrong-user and archive-exclusion tests). Builds on
MG-179 redaction, MG-180 DPAPI audit files and MG-490 workspace audit rows (each transcript belongs to one audit row).

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Where does encryption happen, given the core must stay Qt-free and portable? → A: The core vault takes an
  abstract cipher; the Windows DPAPI cipher lives in the Qt service library next to the MG-180 DPAPI code. A core-only
  host has no cipher and therefore can never store transcripts (no fallback).
- Q: How is "cannot decrypt under a different user" tested without a second Windows account? → A: With a different
  optional entropy (another protection context), a blob protected under another context, and a corrupted blob; all
  must fail. A real second-account check is owner-only and not claimed.
- Q: What exactly is stored? → A: One JSON document {request, response} of redacted text per audit row, protected as
  a whole; plus scheme label, ciphertext SHA-256 (integrity check before decrypting), plaintext byte count and times.
- Q: Does changing the retention re-date existing transcripts? → A: No; each keeps the expiry computed when saved.
  Purge uses "expires_at <= now".
- Q: What does "delete" do to the bytes? → A: The ciphertext is overwritten with zeros in the same transaction and the
  row is deleted; older copies in the write-ahead log, backups or exports are a documented limit (MG-492 shows it).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Nothing is kept unless I opt in (Priority: P1)

A new or existing project keeps no provider conversation text. Only audit rows (fingerprints, MG-490) are stored. The
musician has to switch transcripts on, and choose how long they are kept, before any text is saved.

**Independent Test**: With default settings, try to save a transcript; nothing is stored and the refusal says that
transcripts are off.

**Acceptance Scenarios**:

1. **Given** a new workspace, **When** the transcript settings are read, **Then** they are off with no retention.
2. **Given** transcripts off, **When** a transcript save is attempted, **Then** it is refused and nothing is written.

---

### User Story 2 - What is kept is encrypted to me (Priority: P1)

With transcripts on, the redacted request and answer text of an exchange is encrypted for the current Windows user
before it reaches the project file. The database holds ciphertext only. If encryption is unavailable or fails, nothing
is saved: there is never a plaintext copy.

**Independent Test**: Save a transcript with a known marker; the project files on disk do not contain the marker; the
same user can decrypt it; a different protection context (other entropy) or a blob protected elsewhere cannot.

**Acceptance Scenarios**:

1. **Given** transcripts on, **When** a transcript is saved and the files are inspected, **Then** the marker text
   does not appear anywhere in them.
2. **Given** a saved transcript, **When** the same user opens it, **Then** the redacted text comes back exactly.
3. **Given** ciphertext bound to a different protection context, or a foreign/corrupted blob, **When** it is
   opened, **Then** decryption fails with an error and no text is returned.
4. **Given** a failing or unavailable encryption service, **When** a save is attempted, **Then** it is refused and
   nothing is written.
5. **Given** text that still contains a key-like secret (not redacted), **When** a save is attempted, **Then** it is
   refused.

---

### User Story 3 - Transcripts expire and can be deleted (Priority: P2)

Each transcript has an expiry derived from the retention chosen when it was saved. Expired transcripts are purged on
request; any transcript or all transcripts can be deleted. Deleting never removes the song, versions, candidates or
the minimal audit row.

**Acceptance Scenarios**:

1. **Given** transcripts past their expiry, **When** purge runs, **Then** exactly those are removed.
2. **Given** a transcript, **When** it is deleted, **Then** it can no longer be read and its audit row remains.
3. **Given** a reopened workspace, **When** transcripts are listed, **Then** metadata (audit link, times, size) is
   shown without decrypting anything.

### Edge Cases

- Retention outside 1..365 days: refused.
- Turning transcripts off does not delete existing ones (deletion is explicit) but stops new saves.
- A transcript must belong to an existing audit row; at most one transcript per audit row.
- Oversized text (above 1 MiB of plaintext): refused, not truncated silently.
- Deleted ciphertext is overwritten before the row is removed; copies in backups, exports or not-yet-checkpointed
  journal pages may remain until they are rotated (documented limit).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Transcript settings (enabled, retention days 1..365) MUST be stored in the workspace, default off.
- **FR-002**: A transcript MUST only be stored when enabled, for an existing audit row, from text that passes a
  re-redaction check (redacting it again changes nothing).
- **FR-003**: Stored transcripts MUST be ciphertext produced by the current-user data protection service with an
  application-specific entropy; the plaintext MUST never be written to the workspace.
- **FR-004**: If protection fails or is unavailable, the save MUST fail and store nothing (no plaintext fallback).
- **FR-005**: Reading MUST decrypt only with the same user and entropy; any failure returns an error, never partial
  text.
- **FR-006**: Each transcript MUST carry created and expiry times; purge MUST remove exactly the expired ones;
  delete-one and delete-all MUST exist; deletion overwrites the ciphertext before removing the row.
- **FR-007**: Listing MUST return metadata only (no decryption).
- **FR-008**: The schema change MUST be migration 0004 with a pinned hash; earlier migrations unchanged.
- **FR-009**: Deleting transcripts MUST leave audit rows, attempts, revisions, blobs and candidates untouched.

### Key Entities

- **Transcript settings**: enabled flag, retention days, updated time (one per workspace).
- **Transcript**: sequence, audit row, protection scheme label, ciphertext, ciphertext fingerprint, plaintext size,
  created and expiry times.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 transcripts are stored with default settings.
- **SC-002**: 0 occurrences of the plaintext marker in the workspace files after saving.
- **SC-003**: 100% of decryptions with a different protection context or a foreign blob fail.
- **SC-004**: 0 rows written when protection fails.
- **SC-005**: After deleting all transcripts, 100% of audit rows, revisions and attempts remain.

## Assumptions

- The data protection service is Windows DPAPI in current-user mode; a second Windows account is not available to
  automated tests, so "different user" is demonstrated with a different optional entropy (a different protection
  context) and a blob protected by another context/corrupted blob; real cross-account validation is owner-only.
- Text is redacted by the MG-179 pipeline before it reaches the vault; the vault re-checks and refuses unredacted text.
- The existing MG-179 transcript files (plain JSON) and MG-180 audit files are unchanged by this feature; the workspace
  vault is the Round 3 path and never writes plaintext.
- Export exclusion and UI controls are MG-492.
