# Feature Specification: MG-355 Portable transcript option

**Feature Branch**: `worktree-agent-a603427acd7d46769` (spec directory `355-mg-355-portable-transcript-option`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-355 Portable transcript option: Explicitly exclude Windows-bound DPAPI transcripts from portable archive by default; design approved portable encryption separately if needed. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Cross-machine song opens without transcript keys; no plaintext downgrade. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 privacy ("Transcript default off; opt-in redacted encrypted DPAPI locally ...
no plaintext fallback. Windows-account-bound ciphertext not portable by default"; "No transcript requirement for
restoration"; "optional archive encryption is separate research"). Builds on MG-491 (encrypted transcripts, no
plaintext path), MG-492 (export exclusions), MG-353 (archive export with `ArchiveTranscripts`) and MG-354 (import).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. Owner
decision needed only for a future portable encryption scheme (recorded as deferred, not a blocker for this feature).

- Q: How is "another machine" demonstrated without a second machine? → A: The import side opens transcripts with a
  test-only cipher using a different key; the song is opened through the workspace service with no cipher at all.
  Real DPAPI across machines is listed as optional real validation.
- Q: What does `protected` keep? → A: The `provider_transcripts` rows (scheme, ciphertext, metadata) and
  `transcript_settings` exactly as stored; nothing is decrypted or re-encrypted.
- Q: Is `protected` offered in the studio? → A: No; the menu action always uses the default. The API offers it for
  same-account moves and tests.
- Q: Where does the deferred design live? → A: `docs/round3/research/mg-355-portable-transcripts.md` with criteria
  (owner approval, passphrase or key-file handling, key derivation parameters, authenticated encryption, recovery story,
  no silent fallback).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Archives travel without transcripts by default (Priority: P1)

The musician exports a song that has stored provider transcripts. Without choosing anything, the archive contains no
transcript ciphertext and no transcript settings; on another computer the song opens fully (every version, decision and
candidate) without any key.

**Why this priority**: Transcripts are bound to one Windows account; songs must never depend on them.

**Independent Test**: Export a song with transcripts using defaults; import it into a new folder; open it with the
workspace service and read every version; search the archive for transcript bytes.

**Acceptance Scenarios**:

1. **Given** a song with transcripts, **When** exported with defaults, **Then** the archive manifest says transcripts
   are excluded, the snapshot has no transcript rows or settings, and the archive bytes contain neither ciphertext nor
   plaintext of the transcripts.
2. **Given** that archive imported elsewhere, **When** the song is opened, **Then** every version and the stored role
   candidates are readable and no transcript is listed.

---

### User Story 2 - Optional "keep protected" for the same Windows account (Priority: P2)

The musician may explicitly choose to keep transcripts in the archive as they are protected (ciphertext only), for
example to move the song between folders on the same account. The archive records this choice; the transcripts stay
unreadable anywhere the original account's protection is unavailable, and the song still opens without them.

**Why this priority**: Gives a deliberate, honest option without ever weakening protection.

**Independent Test**: Export with "keep protected"; import; check the transcript metadata is present, the ciphertext
bytes are identical, opening a transcript with a different protection key fails, and the song opens and reads every
version without any key.

**Acceptance Scenarios**:

1. **Given** "keep protected" is chosen, **When** exported, **Then** the manifest says `protected`, the transcript rows
   are ciphertext identical to the source, and no plaintext appears anywhere in the archive.
2. **Given** that archive imported with a different protection key (another machine or account), **When** a transcript
   is opened, **Then** it is refused (`ws.transcript.decrypt` or integrity refusal); the song itself opens normally.

---

### User Story 3 - Portable encryption is a documented, deferred design (Priority: P3)

No passphrase or portable key scheme ships. A design note records why (owner approval, key management, recovery), the
options and the criteria an approved design must meet; until then there is no way to export readable transcripts.

### Edge Cases

- A transcript whose ciphertext was written with a test-only scheme: treated like any ciphertext (never decrypted on
  export).
- A song with transcripts switched off: identical behaviour; the manifest still records the policy.
- Asking to export transcripts "readable": not offered; there is no API, option or menu for it (no plaintext
  downgrade).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The default transcript policy of every archive export MUST be `excluded`: transcript rows and settings
  scrubbed from the snapshot, manifest value `excluded`.
- **FR-002**: The only alternative policy MUST be `protected`: rows and settings kept exactly as stored (ciphertext and
  scheme), manifest value `protected`; it requires an explicit request.
- **FR-003**: No export path MAY accept a transcript cipher, decrypt, or write transcript plaintext; this is enforced by
  the interface (no cipher parameter) and by tests searching archive bytes for the plaintext.
- **FR-004**: An imported song MUST open and read every version, branch head and stored candidate without any
  transcript key, for both policies.
- **FR-005**: Opening a kept transcript where its protection is unavailable MUST be refused without changing the song.
- **FR-006**: The studio export stays on the default policy (no option in the menu action); the API offers `protected`.
- **FR-007**: A design note MUST describe the deferred portable encryption (requirements, options, why deferred) and
  name it as needing owner approval.

### Non-goals

- Implementing passphrase-based or portable transcript encryption.
- Decrypting transcripts for export or re-encrypting them under another key.

### Key Entities

- **Transcript policy** (`excluded` | `protected`) recorded in `mg.archive/1`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 transcript rows and 0 transcript bytes (ciphertext or plaintext) in default archives.
- **SC-002**: 100% of versions readable after import without keys, for both policies.
- **SC-003**: 0 occurrences of transcript plaintext in `protected` archives; ciphertext identical byte for byte.

## Assumptions

- The tests use the test-only reversible cipher from the MG-491 tests to stand in for DPAPI; a different key models
  another machine. Real DPAPI behaviour across machines is not exercised (no second machine).
- Data ownership: transcripts remain the musician's local, account-bound data; archives never carry them readable.
