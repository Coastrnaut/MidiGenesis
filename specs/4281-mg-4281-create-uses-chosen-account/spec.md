# Feature Specification: The Create page uses the Claude account the person chose

**Feature Branch**: `fix/mg-4280-4281-cost`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4281 (reserved; research point A11 of group R63). In the Models panel a person can load a key file with several
Claude accounts and choose one of them. The Create page, and Vary, Regenerate and Revise with AI, ignore that choice and
always use the key stored in the Credential Manager. Another account than the chosen one can be billed.

## Clarifications

### Session 2026-12-23 (documented defaults; nobody was asked)

- Q: What is used when a key file is loaded and no account was picked? → A: The first account of the file, as the user guide
  and the Models panel say (FR-001).
- Q: Is a missing key file also refused when no account was picked? → A: Yes. The person chose the file; taking the stored key
  instead would be the silent switch this feature removes (FR-002).
- Q: Does the Create page move on to the next account after a rejected key? → A: No. It must not send again by itself. After
  an announced move by Compose it uses the account that the Models panel shows as active (Edge Cases).
- Q: Which account is chosen after connecting with a pasted key? → A: The Credential Manager key, because entering a key and
  pressing Connect is a choice (FR-006).
- Q: Does a missing file stop accounts that are already loaded? → A: No, only a start or a reload reads the file, as for the
  other requests (Edge Cases).

### Wording repair 2026-12-23 (after reader G, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md)

- FR-001 now names the AI verb panel beside the Create page, Vary, Regenerate and Revise with AI (fa9b436c29). The code already sent
  these requests with the chosen account; only the text left the panel out (reader G, account.md CHK001).
- The assumption on Compose, the composer session and the Provider studio's status check and batch now says that they follow the same
  rule through MG-4286 (account.md CHK010); before, it said they used the Credential Manager key.
- No requirement changed what the code must do. Every box of the checklists stays open until a reader has read this text.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The Create page bills the account I chose (Priority: P1)

The person loaded a key file and chose an account in it. A second key, of another account, is stored in the Credential
Manager. They ask for a song on the Create page. The request uses the key of the chosen account.

**Why this priority**: the wrong account pays, and the person is not told.

**Independent Test**: the studio window offscreen with an invented key file and an invented stored key; the Create page asks
for a plan; a scripted MOCK model notes whether the request carried the chosen account's key.

**Acceptance Scenarios**:

1. **Given** a key file with two accounts, the second one chosen, and another key in the Credential Manager, **When** the
   person asks for a plan on the Create page, **Then** the request carries the second account's key.
2. **Given** a key file and no explicit choice, **When** the person asks for a plan, **Then** the request carries the first
   account's key, as the user guide says.
3. **Given** the Credential Manager key was chosen while a key file is loaded, **When** the person asks for a plan, **Then**
   the request carries the Credential Manager key.
4. **Given** a request was made with one account, **When** the person switches to another and asks again, **Then** the
   second request carries the new account's key.

---

### User Story 2 - An account that cannot be used is refused by name (Priority: P1)

The chosen account's key file was moved, cannot be read or no longer holds the account. The Create page sends nothing. It
names the account and the file, says why, and says that no other key was used.

**Why this priority**: a silent switch to another key is the same fault in another form.

**Independent Test**: as above, with the key file removed, emptied or without the chosen account before the studio starts.

**Acceptance Scenarios**:

1. **Given** the chosen account's key file is missing, **When** the person asks for a plan, **Then** nothing is sent although
   another key is stored, and the message names the account, the file and the reason.
2. **Given** the key file cannot be read or holds no account, **When** the person asks for a plan, **Then** the same.
3. **Given** the key file holds other accounts but not the chosen one, **When** the person asks for a plan, **Then** nothing
   is sent with any of them, and the message says that the account is not in the file.

---

### User Story 3 - A key I just connected is the one that is used (Priority: P2)

A key file is loaded. The person opens Connect AI, pastes a key and connects. From then on that key is the chosen one.

**Why this priority**: without this, the fix would bill the key file's account right after the person entered another key.

**Independent Test**: the settings after a completed connect, with and without a key file.

**Acceptance Scenarios**:

1. **Given** a loaded key file, **When** the person connects with a pasted key, **Then** the Credential Manager key is the
   chosen account and the next Create request carries it.
2. **Given** the connect is undone because a step failed, **When** it has ended, **Then** the earlier choice is back.

### Edge Cases

- No key file and no choice: the Credential Manager key is used, as today, with today's messages when it is missing.
- The Credential Manager key was chosen and is no longer stored: refused as "no Claude key is stored", although a key file
  holds accounts.
- Every account of the key file was rejected by the provider during Compose: refused by name.
- Compose moved on to the next account of the key file after a rejected key and said so: the Create page uses the account
  that the Models panel now shows as active.
- The key file disappears while the studio is open: the accounts already loaded stay usable until the file is loaded again
  or the studio starts anew, as for the other requests.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every Claude API request of the Create page, the AI verb panel, Vary, Regenerate and Revise with AI MUST use the key of the account
  that is chosen in the Models panel, by the rule of the user guide: explicit choice, then the key file's first account,
  then the Credential Manager key.
- **FR-002**: When an account of a key file is chosen by that rule and cannot be used (file missing, unreadable, without
  accounts, without this account, or all accounts rejected), the request MUST be refused before anything is sent.
- **FR-003**: The refusal MUST name the chosen account (or the key file's first account when none was picked), the key file
  by its file name, and the reason, and MUST say that nothing was sent and no other key was used.
- **FR-004**: These requests MUST NOT fall back to another key.
- **FR-005**: A change of account MUST hold from the next request on, without a restart and without starting the counts of
  the limits again.
- **FR-006**: Connecting with a pasted key while a key file or an account is chosen MUST make the Credential Manager key the
  chosen account; an undone connect MUST restore the earlier choice.
- **FR-007**: No key and no full file path MUST appear in a message, log or test output.
- **FR-008**: The acceptance tests MUST go the person's way through the window with invented keys and a MOCK, and MUST fail
  when the Create page takes the stored key again (planted fault).

### Key Entities

- **Chosen account**: an account of the key file, by e-mail address, or the Credential Manager key.
- **Key file**: the person's own file with one or more accounts; read, never changed, by this feature.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all cases of User Story 1, every request carries the chosen account's key and 0 requests carry another.
- **SC-002**: In all cases of User Story 2, 0 requests reach the model and 1 message names account, file and reason.
- **SC-003**: After a connect with a pasted key while a key file is loaded, the next request carries the pasted key.
- **SC-004**: Without a key file, the existing tests of the Create page pass unchanged.

## Assumptions

- The e-mail address of the account may be shown to the person: the Models panel shows it already.
- The Create page does not move on to another account by itself after a rejected key; only Compose does that, and says so.
- Compose, the composer session, the Provider studio's status check and its batch follow the same rule through MG-4286; they are not
  part of this feature.
- The user guide already describes the rule; another branch is rewriting its sentences on today's behaviour.
