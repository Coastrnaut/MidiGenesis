# Feature Specification: MG-567 Archive portability test

**Feature Branch**: `567-mg-567-archive-portability-test`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-567 Archive portability test: Move workspace archive to clean path/machine without credentials. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Score/history/tasks restore; no raw secret or DPAPI dependency for song."

Phase: Usability and fault-injection testing. Builds on MG-353 (portable archive), MG-354 (hostile-archive import gates),
MG-355 (transcripts excluded by default), MG-356 (persistence fingerprint), MG-390 (portable history in manifests) and
MG-491 (DPAPI transcript cipher). A portability verification; any defect found is repaired test-first.

## Clarifications

### Session 2026-12-01

Answered autonomously with documented, reversible defaults (no owner blocker).

- Q: Which transcript protection is used in the source song? → A: The real Windows DPAPI transcript cipher (MG-491) in current-user scope, so "no DPAPI dependency" is tested against real machine-bound ciphertext, not a stand-in.
- Q: How is the "other machine" represented? → A: A separate helper process whose USERPROFILE, HOMEPATH, APPDATA, LOCALAPPDATA, TEMP and TMP point into a fresh folder, started in another working directory, importing a renamed copy of the archive into a new folder whose name has spaces and non-ASCII characters; it links only the workspace storage adapter (no cipher, no credential store, no provider code).
- Q: What exactly is compared? → A: The MG-356 persistence fingerprint plus the MG-390 history manifest plus the canonical music of every stored version, serialized as one JSON text in both processes and compared byte for byte.
- Q: Which byte patterns must be absent from the archive? → A: The fake key-like text and the transcript plaintext stored in the source, the first 32 bytes of the stored ciphertext, the "sk-ant" prefix, the source folder path (native and forward-slash forms) and the user's home path.
- Q: Is the real transfer to another computer claimed? → A: No; it stays an owner-only validation.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My whole song moves to another computer (Priority: P1)

The musician exports a song with its full life (versions, an alternative, a named version, a guided session with a task,
an assistant's stored suggestion, a pending proposal) and opens the archive on another computer, in a different folder,
under a different user. Every version, the history, the session, tasks, suggestions and proposals are there exactly as
they were.

**Why this priority**: The archive is the only supported way to move a song; anything lost in transit is lost work.

**Independent Test**: Import in a separate process with a different user profile, temporary and application-data folders,
working directory and a target path with spaces and non-ASCII characters; compare a canonical description of the whole
state with the source's byte for byte.

**Acceptance Scenarios**:

1. **Given** an exported archive, **When** it is imported elsewhere by another process and user profile, **Then** the
   canonical state is byte-identical to the source.
2. **Given** the imported song, **When** it is opened read-only, **Then** every version reads without any key.

### User Story 2 - No secret and no machine-bound key travels (Priority: P1)

The song had a provider exchange whose transcript was kept encrypted with the Windows account key, and the transcript
contained key-like text. The archive carries no key text, no transcript plaintext or ciphertext and no path of the
source computer; the imported song has no transcripts and needs no Windows key to open.

### Edge Cases

- Target folder name with spaces and non-ASCII characters.
- Archive file renamed and moved before import.
- The source song is unchanged by the export and keeps its own transcript.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The canonical state (branch heads, main version and token, undo/redo depth, sessions, tasks, attempts,
  proposals, decisions, stored suggestions, full version history with names, and the music of every version) of the song
  imported elsewhere MUST equal the source byte for byte.
- **FR-002**: The import MUST succeed in a separate process with a different user profile, application data and temporary
  folders and working directory, into a new folder whose path contains spaces and non-ASCII characters.
- **FR-003**: The archive bytes MUST NOT contain key-like secret text, transcript plaintext, transcript ciphertext or the
  source computer's song folder or user-profile path.
- **FR-004**: The imported song MUST contain no transcript records and MUST open and read every version without any
  decryption key; the importing program MUST NOT contain the transcript cipher.
- **FR-005**: The source song MUST be unchanged by the export and keep its own transcript.

### Key Entities

- **Canonical state**: the deterministic text described in FR-001 (events and transcripts excluded).
- **Other machine stand-in**: a separate process with its own user-profile environment and folders.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 differing bytes between the source and imported canonical states.
- **SC-002**: 0 occurrences of secret text, transcript text or source paths in the archive.
- **SC-003**: 0 transcript records in the imported song; 100% of versions readable without a key.

## Assumptions

- A real second computer or Windows account is not available to automation; a separate process with a different
  user-profile environment stands in, and the real transfer remains an owner-only check.
- Events are excluded from the canonical state because an import appends its own restore events (MG-354).

## Non-goals

- Carrying transcripts in archives (MG-355 "keep protected" option is separate); archive encryption.
