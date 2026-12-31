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

### Session 2026-12-31

Research's sentences of 2026-12-25 (ledger notes of MG-1302), taken over as they are. They replace what the first session
said differently.

- Q: What happens when the secure store gives a key after a session-only one? → A: When a session-only key was used and the
  secure store later gives a key, the studio sends nothing with that key until the person has confirmed it. The record says
  only that the last key was kept for one session; it holds no part of the key. An unreadable record counts as not
  confirmed. (FR-008)
- Q: Where are the three choices? → A: The connect window shows the three choices. Enter and Esc choose none of them; Esc
  and Cancel keep nothing. After "this session only", a request in the same window uses this key, and after a restart none
  does. (FR-009. Research asks for an id of its own for the window; it is built here, because nobody could reach the choice
  otherwise, and named for the ledger in the build notes.)
- Q: Which failures offer them? → A: The three choices appear only when writing the key to the secure store failed. When the
  consent or the settings can't be written, the message names that file, and this choice is not offered. (FR-001, FR-002)
- Q: And after another model than Opus was accepted? → A: "This session only" connects with that same model. (FR-003)
- Q: What is said? → A: Wherever the state of the key is shown, it says: "This Claude key is kept until the studio closes.
  Other windows and the command line can't use it." (FR-005)
- Q: Is the key wiped? → A: The program forgets the key on closing, disconnecting, removing or replacing it. It can't
  promise that no copy stays in the computer's memory. (FR-004)
- Q: Does "writing failed" include a store that is locked or missing, where nothing is written because it can't be asked
  what it holds (MG-4855)? → A: Yes: the secure store did not take the key. This is the case of AC-1.
- Q: How does the person confirm a stored key? → A: By entering a key (connecting or replacing it), or with the button
  "Use the stored key" in the AI settings, which is shown only then.
- Q: What does "Remove key" do while a session-only key is in use? → A: It forgets that key and leaves a stored one as it is;
  the line above then says whether one is stored.
- Q: When is the record written, and what if the program ends half-way? → A: Before the permission and the settings are saved. A
  program that ends after any step can only leave a stored key waiting for the person's yes, never in use without one. An attempt
  that fails and is put back also puts the record back as it was. (Outside read of 2026-12-31.)
- Q: Whose permission counts for "revokes the permission to contact Claude"? → A: Claude's, whichever provider is chosen at that
  moment. Taking back the permission for a local model keeps the key.
- Q: Do the command line and the MCP server obey the record? → A: Not in this feature. They read a stored key as before; SC-004
  speaks of the studio window. A new id for them is proposed to the lead (they read the record too and refuse, naming how to give the yes).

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
   key held in memory only, the status says "This Claude key is kept until the studio closes. Other windows and the command
   line can't use it.", and no part of the key is written to the keyring, the settings, the consent records or any other file.
3. **Given** a session-only connection, **When** the studio restarts, **Then** no Claude key is known (the route reports
   that no key is stored) and the musician must paste the key again.
4. **Given** a keyring that works, **When** the musician connects, **Then** the key is stored securely as today and the
   session-only choice is not offered (old route).
5. **Given** a connect that fails for another reason than the key store, **When** the window shows the failure, **Then** the
   session-only choice is not offered; when the permission or the settings can't be written, the message names that file. (FR-002)
6. **Given** a model other than Opus that the musician accepted and a key store that then refuses, **When** they pick "this session
   only", **Then** the studio connects with that same model, without another write to the key store and without a second request for
   the model list. (FR-003, FR-006)
7. **Given** a session-only key, **When** the musician closes the studio, removes the key, connects with another one or takes back the
   permission to contact Claude, **Then** the studio no longer knows the session-only key. This also holds while another provider is
   chosen; taking back the permission for a local model keeps the key. (FR-004)
8. **Given** an earlier session-only connection and a secure store that gives a key later, **When** the studio starts and the musician
   asks for something from Claude, **Then** nothing is sent with that key until they enter a key or press "Use the stored key". The
   same holds when the record can't be read. (FR-008)
9. **Given** a stored key from before, **When** the program ends after any step of keeping another key for this session, **Then** at the
   next start the stored key waits for the musician's yes. **When** the attempt fails and is put back instead, **Then** the stored key
   is as it was before. (FR-008)
10. **Given** the three choices on the screen, **When** the musician presses Enter or Esc or picks Cancel, **Then** none of the three is
    chosen and no key is kept. (FR-009)
11. **Given** "this session only" was picked, **When** the musician asks for something from Claude in the same window, **Then** the
    request uses this key. (FR-009)

### Edge Cases

- The musician picks work offline or a local model: behaviour is MG-1300's, nothing is kept.
- The musician cancels the choice: nothing is kept; the pasted key is cleared from the dialog.
- A session-only key is replaced by pasting another key: the old one is forgotten.
- The musician removes the key or revokes the permission to contact Claude: the session-only key is forgotten at once.
- The keyring becomes available later in the session: the session-only key is not moved into it by itself; the musician
  may connect again to store it. A key that the keyring holds is not used until the person confirms it (FR-008).
- The person types another key while the choices are shown: that key was not checked, so the choices disappear.
- The permission is revoked between the check and the choice: the revocation wins and nothing is kept.
- Consent: the session-only connect still records the connect consent (MG-171) exactly as a stored-key connect; the
  consent record holds no key text.
- Mock model lists are labelled mock and never count as a real connection.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a connect fails only because the key cannot be kept in the secure store (unavailable or locked), the
  studio MUST offer exactly three choices in this order: keep for this session only, work offline, use a local model.
- **FR-002**: For every other connect failure the session-only choice MUST NOT be offered; MG-1300's offers stay as they are.
  When the consent or the settings can't be written, the message MUST name that file.
- **FR-003**: Choosing "this session only" MUST complete the connection with the key held only in the studio's memory;
  no keyring write is attempted again, and no file (settings, consent, profiles, logs, ledgers, crash or temporary
  files) receives the key. If the person accepted another model than Opus before, it MUST connect with that same model.
- **FR-004**: The program MUST forget a session-only key on closing, disconnecting, removing or replacing it, and MUST NOT
  know it after a restart. It can't promise that no copy stays in the computer's memory.
- **FR-005**: The connect result, the AI settings and the Models panel MUST say: "This Claude key is kept until the studio
  closes. Other windows and the command line can't use it."; the choice is never silent and is never made without the musician choosing it.
- **FR-006**: Nothing is sent while the choices are shown, and choosing "this session only" sends no further request:
  it commits the model list check already made by the failed connect (once, with the musician's consent, MG-587).
- **FR-007**: A connect with a working keyring MUST behave exactly as before (old route).
- **FR-008**: Provider settings and the connect consent MUST be saved for a session-only connection as for a stored key,
  without key text; after a restart the studio reports that no Claude key is stored. The studio MUST record that the last
  key was kept for one session, without any part of the key, before it saves the permission and the settings; without that record the
  key is not kept. When the secure store
  gives a key later, the studio MUST send nothing with it until the person has confirmed it. A record that can't be read
  counts as not confirmed.
- **FR-009**: The connect window MUST show the three choices. Enter and Esc choose none of them; Esc and Cancel keep nothing.
  After "this session only", a request in the same window uses this key.

### Key Entities

- **Key custody choice**: session only | work offline | local model.
- **Session-only key**: the key held in memory for the running studio, with no persistent copy.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With an unavailable keyring, 100% of connects offer exactly the three choices in the stated order.
- **SC-002**: After a session-only connect and a restart, 0 keys are known and 0 files contain the pasted key.
- **SC-003**: With a working keyring, the stored-key connect is unchanged in 100% of runs.
- **SC-004**: 0 requests of the studio window use a stored key between a session-only connection and the person's confirmation, also
  when the program ended half-way through that connection.

## Traceability

- Requirement → scenarios of User Story 1: FR-001 → 1; FR-002 → 5; FR-003 → 2, 6; FR-004 → 3, 7; FR-005 → 2; FR-006 → 6; FR-007 → 4;
  FR-008 → 3, 8, 9; FR-009 → 1, 10, 11.
- AC-1 → User Story 1, FR-001..FR-009, SC-001..SC-004. Failure plant: a connect screen that skips the session-only step
  (two choices only, or the key written to a file) must make the test fail.

## Assumptions

- The command line keeps no key for a session: it has no window whose closing would end it.
- Until the proposed id is built, the command line and the MCP server use a stored key without asking about the record.
- That nobody knows the key after a restart rests on the search of every file and on the empty key store. No test looks into the
  memory of an ended program.
- "On disk" includes every file the studio writes in its settings and consent folders during the test; memory paging by
  the operating system is outside the studio's control and out of scope.
