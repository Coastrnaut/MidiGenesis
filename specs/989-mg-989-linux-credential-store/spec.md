# Feature Specification: Credential store and transcript cipher on Linux, replacing DPAPI there (MG-989)

**Feature Branch**: `feat/mg-989-991-linux-qt-hosts` (group L3, Round 7)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-989 — Credential store and transcript cipher on Linux, replacing DPAPI there. A
credential store seam: Windows keeps DPAPI and the Windows credential store; Linux uses the Secret Service over QtDBus
and refuses to store a secret when none is available (never plaintext). The transcript cipher and audit store use the
seam. Offline default and consent rules unchanged."

Authority: docs/lab/engineering/rounds/round7/round7-plan.md, group L3, MG-989 (predecessor MG-986), the plan's common
conditions (platform seams leave Windows dev outputs byte-identical; Linux CI and tests use dev fixtures only; the run
of record stays on Windows) and the CLAUDE.md platform amendment of 2026-12-06 ("a credential store replacing DPAPI
there").

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A Windows user sees no change (Priority: P1)

A person on Windows pastes a Claude API key, reopens the studio, saves an encrypted transcript or an encrypted session
audit. Everything behaves exactly as before: the same store (Windows Credential Manager), the same backend name in the
status text, the same error codes and messages, the same encrypted transcript scheme `dpapi-user-v1` and the same
`MGAUDIT1 dpapi` audit header.

**Why this priority**: Windows is the primary platform and the only one for runs of record; the seam must not change it.

**Independent Test**: run the existing credential, key-vault, transcript and audit tests on Windows (unchanged and
passing) plus the new `qt.r7_credential_store` case asserting that the platform store on Windows is the Windows
Credential Manager with the unchanged backend name.

**Acceptance Scenarios**:

1. **Given** Windows, **When** the studio asks for the platform credential store, **Then** it gets the Windows Credential
   Manager store whose backend name is `Windows Credential Manager`.
2. **Given** Windows, **When** the studio asks for the platform transcript cipher, **Then** it gets the DPAPI cipher with
   scheme `dpapi-user-v1`.
3. **Given** Windows, **When** the existing tests `test_credentials`, `test_credentials_multikey`, `test_key_file`,
   `test_ai_account`, `test_transcript_dpapi` and `test_audit_replay` run, **Then** they pass without edits.

### User Story 2 - A Linux user stores a key in the desktop keyring (Priority: P1)

A person on Linux with a running desktop keyring (a freedesktop Secret Service provider such as GNOME Keyring or
KWallet) pastes a Claude API key. The key goes into the keyring, is read back on the next start and can be deleted, and
it is never written to any MidiGenesis file.

**Why this priority**: without it a Linux user cannot connect a cloud provider at all.

**Independent Test**: the `qt.r7_credential_store` test drives the Linux store through a mock keyring (write, read,
remove, refusal) on every platform; on a Linux machine with a reachable Secret Service the same test also runs the real
round trip with a mock key and removes it afterwards, and skips that case with a named reason when none is reachable.

**Acceptance Scenarios**:

1. **Given** a reachable keyring, **When** a well-formed key is stored, **Then** it is stored under the MidiGenesis target
   label, a read returns the same key and remove returns true.
2. **Given** a reachable keyring, **When** a malformed key is stored, **Then** the same validation errors as on Windows
   are returned (`cred.empty`, `cred.too_short`, `cred.too_long`, `cred.bad_chars`) and nothing is stored.
3. **Given** a reachable but locked keyring that cannot be unlocked without a prompt, **When** a key is stored, **Then** the
   store refuses with `cred.secret_service_locked` and a message telling the person to unlock their keyring; nothing is
   written anywhere.

### User Story 3 - A Linux user without a keyring is refused clearly (Priority: P1)

A person on Linux with no Secret Service (a headless box, a minimal window manager) pastes a key. The studio refuses to
store it with a clear message that names the missing desktop keyring and how to fix it. It never falls back to a
plain-text file, QSettings, the project or the workspace.

**Why this priority**: the constitution forbids credentials in files; a silent plain-text fallback would break it.

**Independent Test**: `qt.r7_credential_store` with the mock keyring reporting "unavailable": write fails with
`cred.secret_service_unavailable`, read returns nothing, and a scan of the test's home, settings and application-data
folders finds no copy of the mock key.

**Acceptance Scenarios**:

1. **Given** no Secret Service, **When** a key is stored, **Then** the result is the error `cred.secret_service_unavailable`
   with a message naming the freedesktop Secret Service (for example GNOME Keyring or KWallet) and saying the key was not
   saved.
2. **Given** no Secret Service, **When** a key is read, **Then** nothing is returned and the studio treats the provider as
   not connected (offline default unchanged).
3. **Given** any store outcome, **When** the test scans every file under its temporary home, settings and data folders,
   **Then** the mock key bytes appear in none of them.

### User Story 4 - Encrypted transcripts and audits on Linux refuse instead of writing plain text (Priority: P2)

On Linux there is no DPAPI. Raw provider transcripts (opt-in) and encrypted session audits need an encryption scheme the
workspace accepts; this feature does not add one. Saving either on Linux refuses with a clear message, and nothing is
written in plain text. Plain (unencrypted, integrity-line) session audits keep working on Linux as on Windows.

**Why this priority**: refusing is safe and keeps the workspace format unchanged; a Linux encryption scheme needs a
workspace schema change and is a separate follow-up.

**Independent Test**: `qt.r7_transcript_cipher_linux` builds the Linux transcript cipher on every platform: protect and
unprotect fail with `transcript.encrypt_failed` / `transcript.decrypt_failed` and a message naming the missing
platform encryption; a transcript vault save with it fails and the workspace files hold no plaintext marker; on Linux the
platform cipher factory returns this cipher and an encrypted audit save fails with `audit.encrypt_failed`.

**Acceptance Scenarios**:

1. **Given** the Linux transcript cipher, **When** protect is called, **Then** it fails with `transcript.encrypt_failed`
   and returns no bytes.
2. **Given** the Linux transcript cipher, **When** a transcript vault save runs on a real workspace file, **Then** the save
   fails and no workspace file contains the transcript text.
3. **Given** Linux, **When** an encrypted session audit is saved, **Then** it fails with `audit.encrypt_failed` and a message
   saying encrypted audits need Windows data protection; a plain audit saves and loads.

### Edge Cases

- The Secret Service answers but has no default collection: treated as unavailable (`cred.secret_service_unavailable`).
- The Secret Service call times out: treated as unavailable; the call is bounded (at most 5 seconds) and never blocks
  the studio indefinitely.
- Two items with the same target exist in the keyring: the read uses the first unlocked item; a write replaces the
  existing item (replace flag), so no duplicates are added by MidiGenesis.
- A stored keyring value that fails key validation is treated as missing (same as Windows).
- The development environment override (`MIDIGENESIS_DEV_ANTHROPIC_API_KEY`, off by default) behaves identically on
  both platforms.
- Error and log text from the keyring is passed through the existing redaction, never echoes the key.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST obtain its credential store from one platform seam (a single factory) instead of naming
  the Windows store directly; every current direct construction of the Windows store in the studio and service layer
  uses the seam.
- **FR-002**: On Windows the seam MUST return the existing Windows Credential Manager store unchanged (same backend name,
  target, persistence, error codes and messages).
- **FR-003**: On Linux the seam MUST return a store backed by the freedesktop Secret Service reached over the session
  D-Bus, using the item attributes `application=MidiGenesis` and `target=<target>` and the target as the item label.
- **FR-004**: The Linux store MUST validate keys with the same shape rules and error codes as Windows before contacting
  the keyring.
- **FR-005**: When no Secret Service is reachable, the Linux store MUST refuse to store (`cred.secret_service_unavailable`)
  with a message naming the missing desktop keyring and stating that the key was not saved; read returns nothing; remove
  returns false.
- **FR-006**: When the keyring is locked and cannot be unlocked without an interactive prompt, the store MUST refuse with
  `cred.secret_service_locked`; it MUST NOT trigger an unlock prompt, show its own prompt or retry automatically.
- **FR-007**: No credential MUST ever be written to a file by MidiGenesis on any platform (no plain-text fallback, no
  QSettings, no project, workspace, log or test fixture).
- **FR-008**: Every keyring call MUST be bounded by a timeout of at most 5 seconds and MUST NOT contact the network (the
  session bus is local).
- **FR-009**: The transcript cipher MUST be obtained from a platform seam: Windows returns the DPAPI cipher (scheme
  `dpapi-user-v1`, unchanged); Linux returns a cipher that refuses to protect or unprotect with a clear message and never
  returns plaintext.
- **FR-010**: Encrypted session audits on Linux MUST refuse with `audit.encrypt_failed` and a Linux-specific message;
  the Windows message and the `MGAUDIT1 dpapi` format stay byte-identical; plain audits work on both platforms.
- **FR-011**: The offline default, consent and no-silent-switch rules MUST be unchanged: a missing or refused credential
  means "not connected", never a switch to another provider.
- **FR-012**: The test `qt.r7_credential_store` MUST cover FR-001..FR-008 with a mock keyring on every platform (real
  keyring round trip only on Linux with a reachable Secret Service, using a mock key, else skipped with a named reason);
  `qt.r7_transcript_cipher_linux` MUST cover FR-009 and FR-010.
- **FR-013**: mg_core MUST stay Qt-free; the D-Bus dependency is limited to the Qt service layer on Linux.

### Key Entities

- **Credential store**: where an API key lives (Windows Credential Manager or the Secret Service); addressed by a target
  label; never a file.
- **Keyring backend**: the Linux transport to the Secret Service (available, locked, lookup, store, delete); replaceable
  by a mock in tests.
- **Transcript cipher**: protects raw transcripts; scheme `dpapi-user-v1` on Windows; a refusing cipher on Linux.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the existing Windows credential, key, transcript and audit tests pass without edits.
- **SC-002**: On a machine without a keyring, 100% of store attempts are refused with the named error, and 0 files under
  the test's home, settings and data folders contain the key.
- **SC-003**: With a reachable keyring (mock or real), a stored key is read back identically and removed in 100% of runs.
- **SC-004**: 0 transcript or audit bytes are written in plain text when encryption is requested on Linux.
- **SC-005**: Every keyring call returns within 5 seconds, including when the keyring does not answer.

## Clarifications

### Session 2026-12-07

Resolved by the group agent with documented, reversible defaults (autonomous run rule; no question asked):

- Q: Should Linux encrypt raw transcripts and encrypted audits now, or refuse? → A: Refuse (FR-009, FR-010). A Linux
  scheme needs a new workspace scheme value (the schema CHECK admits only `dpapi-user-v1` and `test-only-v1`) and a
  migration, which is outside this feature; the follow-up is reported to the lead for a new MG id. Refusing never writes
  plaintext and keeps the workspace format and Windows outputs byte-identical.
- Q: When the keyring is locked, may MidiGenesis trigger the desktop unlock prompt? → A: It asks the Secret Service to
  unlock without a prompt only; if a prompt would be needed it refuses with `cred.secret_service_locked` (FR-006). No
  automatic retry, so no repeated prompts.
- Q: Which Secret Service session algorithm is used to move the secret over the bus? → A: `plain` on the local session
  bus (the bus is a per-user local socket; no network). The secret buffer is zeroed after use. Reversible: the D-Bus
  transport can add the `dh-ietf1024-sha256-aes128-cbc-pkcs7` algorithm later without changing the store contract.
- Q: Where is a new key written and where is it read from? → A: Written to the collection behind the `default` alias
  (replace flag set); read by attribute search across all collections, first unlocked match (Edge Cases). No `default`
  alias means unavailable.
- Q: Where does the real keyring round trip run? → A: Only on Linux with a reachable Secret Service, using a mock key
  and removing it afterwards; elsewhere that case is skipped with the reason `no Secret Service on this machine` (FR-012).

## Assumptions

- The Linux build is reached through the L1 presets (MG-983..MG-985) and the L2 platform seam (MG-986); this feature
  compiles the Secret Service transport only on Linux when the Qt D-Bus module is available, and reports "unavailable"
  otherwise.
- The seam lives in the Qt service layer and needs nothing from the MG-986 core platform header, so it is built and
  tested on Windows (mock keyring) before MG-986 lands; the Linux compile and the real keyring case run once the L1
  presets and the L4 Linux CI exist.
- Out of scope and reported to the lead as follow-ups: `midigenesis_ws studio keys` on Linux keeps refusing with
  `studio.host.no_key_store` (that host may not link the Qt service layer, MG-332); studio texts that name "Windows
  Credential Manager" stay as they are (Windows byte-identical; Linux wording is a text-only follow-up).
- A Linux transcript encryption scheme needs a new workspace scheme value and a schema migration; that is out of scope
  here and recorded as a follow-up for the lead (new MG id).
- Real keyring round trips are not possible on the Windows agent machine; the Linux behaviour is proven there with the
  mock backend, and the real round trip runs on Linux CI or a Linux developer machine when a Secret Service is present.
- No real API key is used in any test; only mock keys of valid shape.
