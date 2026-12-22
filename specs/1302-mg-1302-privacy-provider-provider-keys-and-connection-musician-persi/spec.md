# Feature Specification: Keep the Claude key for this session only when no keyring is available (MG-1302)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1302-mg-1302-privacy-provider-provider-keys-and-connection-musician-persi`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1302 (source CAP-0016, unit RR21-0008; actor musician; no predecessors; nearest MG-590, MG-488, MG-485),
started under owner decisions 311 and 323. AC-1: keep the key for this session only when no keyring is available:
three choices; a session-only key is gone after restart and never on disk. Test
`backlog.cap_0016.ac01_keep_key_session_only_without_keyrin` (fail: the connect screen skips the session-only step).

Shared with: MG-1300 (passed: keyring unavailable → typed storage error and the offers "work offline" and "use a local
model", no pasted key in any file); MG-1301 (one key-source rule for the studio's Claude route) and MG-1303 (connect
dialog presentation). This feature adds a third choice beside MG-1300's two and does not change MG-1300's behaviour.

## Background

When the desktop keyring is unavailable or locked (Linux without a running Secret Service, a locked keyring, a failing
Credential Manager), the one-step connect fails with the storage error and MG-1300 offers to work offline or to use a
local model. A musician who wants Claude for the current sitting has no way to use it: the key can be kept nowhere. The
safe middle choice is to hold the key in the studio's memory for this session only: never written to any file, gone
when the studio quits, and announced as such.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Does choosing "this session only" send the model list request again? → A: No. The failed connect already checked
  the key and selected the model; the choice commits that same result with the memory-only holder, so no second
  request is sent.
- Q: Are the provider settings and the consent still saved for a session-only connection? → A: Yes, exactly as for a
  stored key (they hold no key text); after a restart the studio finds the settings but no key and says that no Claude
  key is stored, as today.
- Q: Can key-ring keys (MG-871) be kept for the session only? → A: No; the session-only holder serves the one-key connect
  only. Ring keys still need the secure store.
- Q: How is the restart in the test made? → A: By destroying every studio object that could hold the key (the holder,
  the commit port, the route) and creating new ones over the same settings folder; a second process is not needed
  because the holder has no persistent part to find.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Use Claude for this session without a keyring (Priority: P1)

The musician pastes a valid key; the keyring is unavailable. The studio says the key cannot be saved securely and offers
three choices: keep the key for this session only, work offline, or use a local model. The musician picks "this session
only"; the studio connects, says the key is kept only until the studio closes, and Claude requests work. After the
studio restarts, no key is known and no file holds it.

**Why this priority**: the only acceptance item.

**Independent Test**: a connect with an unavailable mock keyring and a mock model list in a fresh settings folder;
pick session-only; the route reads the key from memory; after the studio objects are destroyed and recreated
(restart) no key is found, and no file in the settings and consent folder contains the pasted canary key.

**Acceptance Scenarios**:

1. **Given** an unavailable (or locked) keyring, **When** the musician connects with a valid-shaped key, **Then** the
   offered choices are exactly, in this order: keep for this session only, work offline, use a local model.
2. **Given** those choices, **When** the musician picks "this session only", **Then** the connection completes with the
   key held in memory only, the status says "Claude key kept for this session only", and nothing is written to the
   keyring, the settings, the consent records or any other file.
3. **Given** a session-only connection, **When** the studio restarts, **Then** no Claude key is known (the route reports
   that no key is stored) and the musician must paste the key again.
4. **Given** a keyring that works, **When** the musician connects, **Then** the key is stored securely as today and the
   session-only choice is not offered (old route).

### Edge Cases

- The musician picks work offline or a local model: behaviour is MG-1300's, nothing is kept.
- The musician cancels the choice: nothing is kept; the pasted key is cleared from the dialog.
- A session-only key is replaced by pasting another key: the old one is wiped from memory first.
- The musician chooses "forget key" or disconnects: the session-only key is wiped at once.
- The keyring becomes available later in the session: the session-only key is not moved into it by itself; the musician
  may connect again to store it.
- Consent: the session-only connect still records the connect consent (MG-171) exactly as a stored-key connect; the
  consent record holds no key text.
- Mock model lists are labelled mock and never count as a real connection.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a connect fails only because the key cannot be kept in the secure store (unavailable or locked), the
  studio MUST offer exactly three choices in this order: keep for this session only, work offline, use a local model.
- **FR-002**: For every other connect failure the session-only choice MUST NOT be offered; MG-1300's offers stay as they are.
- **FR-003**: Choosing "this session only" MUST complete the connection with the key held only in the studio's memory;
  no keyring write is attempted again, and no file (settings, consent, profiles, logs, ledgers, crash or temporary
  files) receives the key.
- **FR-004**: A session-only key MUST be wiped from memory on quit, disconnect, forget, or replacement, and MUST NOT be
  known after a restart.
- **FR-005**: The status and the connect result MUST say that the key is kept for this session only; the choice is never
  silent and is never made without the musician choosing it.
- **FR-006**: Nothing is sent while the choices are shown, and choosing "this session only" sends no further request:
  it commits the model list check already made by the failed connect (once, with the musician's consent, MG-587).
- **FR-007**: A connect with a working keyring MUST behave exactly as before (old route).
- **FR-008**: Provider settings and the connect consent MUST be saved for a session-only connection as for a stored key,
  without key text; after a restart the studio reports that no Claude key is stored.

### Key Entities

- **Key custody choice**: session only | work offline | local model.
- **Session-only key**: the key held in memory for the running studio, with no persistent copy.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With an unavailable keyring, 100% of connects offer exactly the three choices in the stated order.
- **SC-002**: After a session-only connect and a restart, 0 keys are known and 0 files contain the pasted key.
- **SC-003**: With a working keyring, the stored-key connect is unchanged in 100% of runs.

## Traceability

- AC-1 → User Story 1, FR-001..FR-008, SC-001..SC-003. Failure plant: a connect screen that skips the session-only step
  (two choices only, or the key written to a file) must make the test fail.

## Assumptions

- The studio-window part (the three buttons in the connect dialog) is a GUI split; this feature delivers the choice
  rule, the memory-only key holder, the connect commit with that holder and the test.
- "On disk" includes every file the studio writes in its settings and consent folders during the test; memory paging by
  the operating system is outside the studio's control and out of scope.
