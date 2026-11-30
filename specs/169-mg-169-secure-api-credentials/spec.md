# Feature Specification: MG-169 Secure API credentials

**Feature Branch**: `main` (spec directory `169-mg-169-secure-api-credentials`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-169 Secure API credentials: Use Windows Credential Manager or DPAPI-backed storage, environment override for development, redacted logs. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Secret never persisted in plaintext project/log; deletion and invalid key tests. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals. Owner blocker (unchanged): supplying a real API key and enabling
Claude are owner decisions; no real key is used anywhere in this feature.

- Q: Which storage backend is used, Credential Manager or a DPAPI-encrypted file? → A: Windows Credential Manager only (generic credential, persistence "local machine" = this user on this computer). It is DPAPI-protected per user by the OS, and a second file-based store would add a plaintext-adjacent artifact to protect.
- Q: How is "never persisted in plaintext" demonstrated? → A: A test stores a per-run fake key in a uniquely named target alongside writing the real network settings to a temporary settings file, then scans every file in that directory for the key (0 hits); a source-tree guard asserts no product code uses a settings key for API keys; Claude failure text from an echoing mock is checked for the key.
- Q: Does the studio UI get a key entry field in this feature? → A: No; the key entry UI belongs to provider settings (MG-172). This feature delivers the store, validation, source and redaction; MG-172 wires them into the Models panel.
- Q: Is the development override name fixed and how is it enabled? → A: `MIDIGENESIS_DEV_ANTHROPIC_API_KEY`, honoured only when the caller sets the policy's override switch; the default policy never reads the environment.
- Q: How are test credentials cleaned up? → A: Each test uses `MidiGenesis/test/<random id>` targets, deletes them in the test and again in the suite cleanup, and verifies they are gone.

### Amendment 2026-11-30 (owner decision)

- Q: May API keys come from a plain-text file? → A: owner decision 2026-11-30: git-ignored key file as an explicit key source; failover only for unusable keys, never for usage limits. The owner keeps `claude-api.txt` (git-ignored, with `*.keys.txt` and `*-api-keys.txt`) in the repository root; the studio reads a key file only when the user set its path in the Models panel (empty by default). Format: UTF-8, CRLF or LF, optional BOM, blocks separated by blank lines, each block an e-mail line followed by the key line; `email key` and `email,key` on one line are accepted; `#` comment lines, surrounding whitespace and trailing blank lines are ignored. Malformed blocks are reported by line number without echoing key text and skipped.
- Q: Which key is used when several sources exist? → A: Explicit GUI selection (Switch account: a key-file e-mail or the Credential Manager key) > the first key-file account > the Credential Manager key. Only the selected e-mail (or the token `credential-manager`) and the file path are persisted, never a key. A stored selection that no longer matches falls through with a visible note.
- Q: When does the studio switch accounts by itself? → A: Exactly when the provider says the key itself is unusable: HTTP 401 (authentication, e.g. invalid key) and HTTP 403 (permission, e.g. revoked key) move to the next usable account in file order (wrapping, each account at most once per call; a rejected account stays skipped for the session) with a visible notice naming both e-mails, never keys. Usage, rate and spend limits (429 including ramp limits, `enforced_spend_limit_reached`, the user-set spend limit 400, 529 overloaded, billing) never switch automatically: the call stops (MG-176/177 still retry the same account within their limits) and a notice names the account, the limit and the retry time when the API gives one, pointing to the manual Switch account action. When every key-file account was rejected the studio sends nothing more and does not fall back silently to the Credential Manager key.
- Q: How are loaded keys kept out of logs and records? → A: Every loaded key (key file, Credential Manager) is registered in a process-wide session secret registry that both redaction functions (MG-169 `redactSecrets`, MG-179 `redactText`) apply, whatever the key prefix. Keys are never written to settings, projects, exports, logs, audit records or transcripts; notices and failure texts carry e-mails, kinds and times only, and failure texts that may reach composition metadata carry no e-mail.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Store my API key safely (Priority: P1)

A user who chooses to use Claude enters an API key once. MidiGenesis keeps it in the operating
system's protected per-user credential store, never in a project, settings file, export, log or
crash text, and the Claude adapter receives it only at the moment of a request.

**Why this priority**: A leaked key can spend the user's money; this is the precondition for any
real Claude use.

**Independent Test**: Store a fake key under a unique test entry, read it back, confirm no file
written by the application contains it, then delete it.

**Acceptance Scenarios**:

1. **Given** a well-formed key, **When** it is stored, **Then** it can be read back from the protected store and no settings or project file contains it.
2. **Given** a stored key, **When** the Claude adapter sends a request to a local mock, **Then** the key arrives only in the authentication header.

---

### User Story 2 - Remove or replace my key (Priority: P1)

The user can delete the stored key at any time; afterwards no request can use it and the adapter
reports "credential missing" without contacting anything. Storing a new key replaces the old one.

**Why this priority**: Revocation and rotation are basic credential hygiene.

**Independent Test**: Store, delete, then attempt a request against a listening local mock: zero new connections; deleting again is harmless.

**Acceptance Scenarios**:

1. **Given** a stored key, **When** it is deleted, **Then** reading returns nothing and a request fails "credential missing" with no connection.
2. **Given** no stored key, **When** delete is requested, **Then** the result is "nothing to delete", not an error.

---

### User Story 3 - Invalid keys are rejected (Priority: P1)

A malformed key (empty, whitespace, too short, too long, containing spaces, control or non-ASCII
characters) is refused before storage with a clear reason that does not repeat the rejected value.

**Why this priority**: Prevents storing garbage that would later be sent over the network.

**Independent Test**: Table of invalid inputs, each with the expected reason code; nothing is stored.

**Acceptance Scenarios**:

1. **Given** a key containing a space, **When** storing it, **Then** it is rejected ("bad characters") and the store stays empty.

---

### User Story 4 - Developer override (Priority: P2)

A developer can supply a key through an environment variable for local development, but only when
the calling code explicitly enables that override; the shipped studio never enables it by default.

**Why this priority**: Development convenience without weakening the default.

**Independent Test**: With the variable set, the default policy ignores it; the opt-in policy uses it; a malformed value is ignored.

**Acceptance Scenarios**:

1. **Given** the variable is set and the override is not enabled, **When** a key is requested, **Then** none is returned.

---

### User Story 5 - Redacted diagnostics (Priority: P1)

Any diagnostic or error text that might contain a key (including a server echoing it back) shows a
fixed redaction marker instead.

**Why this priority**: Logs and error dialogs are the most common leak path.

**Independent Test**: Redaction of known secrets, key-like tokens, bearer and api-key header forms; an
echoing mock server's error never surfaces the key.

**Acceptance Scenarios**:

1. **Given** a server error message containing the key, **When** the failure is reported, **Then** the text contains the redaction marker and not the key.

### Edge Cases

- Credential store unavailable or write refused: a typed error, never a fallback to a plaintext file.
- Stored value that is no longer well-formed (edited externally): treated as missing, never sent.
- Leading/trailing whitespace pasted with the key: trimmed before validation and storage.
- Very short secrets (fewer than 4 characters) are not used as redaction patterns (would over-redact).
- Tests must use uniquely named store entries and delete them afterwards.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Keys MUST be stored only in the Windows Credential Manager as a per-user generic credential; no plaintext copy may be written to projects, settings, exports, logs or test fixtures.
- **FR-002**: The system MUST provide store, read, replace and delete operations; deleting a missing entry returns "nothing deleted" rather than an error.
- **FR-003**: Keys MUST be validated (trimmed; printable ASCII without spaces or control characters; length 20 to 512) before storage, with reason codes `cred.empty`, `cred.too_short`, `cred.too_long`, `cred.bad_chars`; rejection messages MUST NOT contain the value.
- **FR-004**: The Claude adapter MUST obtain the key through a credential source built from the store; a missing or malformed stored value yields "credential missing" before any connection.
- **FR-005**: A development environment override MUST exist, disabled by default, enabled only by explicit caller opt-in, and ignored when its value is malformed.
- **FR-006**: A redaction function MUST replace given secrets and key-like tokens (`sk-ant-...`, `Bearer <token>`, `x-api-key: <token>`) with a fixed marker; Claude failure text MUST be passed through it.
- **FR-007**: Temporary buffers holding the key in the store implementation MUST be wiped after use.
- **FR-008**: The threat register mitigation for "API key stored in plain text, written to a project or printed in logs" (T10, Windows credential storage) MUST be marked implemented with real test names.

- **FR-009** (amendment 2026-11-30): FR-001 is amended: besides the Credential Manager, an owner-managed, git-ignored plain-text key file MAY be an explicit key source, read only when its path is configured; keys from it MUST NOT be copied into settings, projects, exports, logs, audit records or transcripts.
- **FR-010**: A Qt-free parser MUST read the key-file format (two-line blocks, one-line `email key` / `email,key`, BOM, CRLF/LF, comments, trailing blanks), validate keys with the FR-003 rules (unfamiliar `sk-ant-` prefixes accepted), keep file order, skip duplicates (first wins) and report malformed blocks by line number without key text; files over 64 KiB load nothing.
- **FR-011**: Keys MUST be displayed only masked (`sk-ant-…` plus the last four characters).
- **FR-012**: Every loaded key MUST be masked by `redactSecrets` and by the MG-179 `redactText` (session secret registry).
- **FR-013**: Failover policy: 401/403 move automatically to the next usable account with a notice naming both e-mails; 429 (incl. ramp), spend limits (incl. 400 user-set limit), 529 and billing errors MUST NOT switch accounts; they stop with a notice naming the account, the limit and the retry time if given. All accounts rejected stops without silent fallback.
- **FR-014**: The repository hygiene test MUST fail when a tracked file contains a real-looking Anthropic key (`sk-ant-[a-z0-9]{3,}-[A-Za-z0-9_-]{20,}`) not marked fake, or when `claude-api.txt`, `*.keys.txt` or `*-api-keys.txt` is tracked; a negative test proves both failure modes.

### Key Entities

- **Credential store**: per-user protected storage addressed by a target name (default `MidiGenesis/claude-api-key`).
- **Key account** (amendment): e-mail, key (memory only), source line numbers; masked display form.
- **Credential policy**: target name and the development-override switch (off by default).
- **Credential origin**: none, credential manager, or development environment (for status text only).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 occurrences of a stored test key in any file written during the tests (settings file, temp directory) and in any failure text.
- **SC-002**: 100% of the invalid-key table (at least 6 cases) rejected with the expected reason, with nothing stored.
- **SC-003**: After deletion, 0 new connections are made by a request attempt.
- **SC-004**: Every test credential entry created is removed by the end of the run (verified by a final read).
- **SC-005**: All historical gates still pass.

- **SC-006** (amendment): 0 key characters in any parser issue, notice, account label, settings file or failure text in the key-file tests; 100% of 401/403 cases switch and 0% of 429/spend-limit/529 cases do.

## Assumptions

- Non-goals: the settings UI for entering the key (MG-172), consent (MG-171), log file infrastructure (MG-179 owns minimised retained payloads); DPAPI file storage is not used because the Credential Manager already provides per-user DPAPI-backed protection.
- Tests run on Windows with access to the current user's Credential Manager; they write only uniquely named test targets.
- The development override variable name is `MIDIGENESIS_DEV_ANTHROPIC_API_KEY`.
