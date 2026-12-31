# Feature Specification: Another account or key of the same AI is named and asks before it pays

**Feature Branch**: `feat/mg-5429-other-account`

**Created**: 2026-12-31

**Status**: Draft

**Input**: "MG-5429 other-account-asks-again: after a switch of the account or key of the same AI, Start generation (up to 32 requests), the
Session tab, the plan request and the region actions are paid by the new account and nothing says so." Source: finding 2 of the reading of
2026-12-31; decided by the lead (Question A), the owner can object.

## Clarifications

### Session 2026-12-31

Nobody was asked; these are documented defaults that can be reversed.

- Q: Does a refused press with a second press, as for another AI (MG-4844), count as asking? → A: No. For the account a question with No preset
  comes, because the acceptance says so. When the AI itself changed, the refused press of MG-4844 stays, and its texts name the accounts.
- Q: Is the account compared by name only? → A: By name and key, as a salted checksum; a replaced key asks too.
- Q: What does an approval or a record without an account mean? → A: It can't be determined, so the question comes once.
- Q: Has a person who comes back to "Compose with AI" seen the new account? → A: No (lead, 2026-12-31). The page goes on naming the account
  last named, agreed to or used in this song's session, and the press asks once. Another AI is named at once, as MG-4844 says.
- Q: "Names both accounts" (AC-1): what holds after a restart, when the song has only a checksum? → A: Each account of the key file and the key
  stored on this computer are compared with it, and the question names the one that fits. When none fits (the key was replaced or removed),
  AC-1 is read as: the earlier account is described, the account of now is named (lead, 2026-12-31).
- Q: How long does a Yes count? → A: For the page until the account changes again; for a run until its end. Nothing is stored about the Yes
  except the checksum in the run's record.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The plan and its generation are paid by the account that I saw (Priority: P1)

A person has two Claude accounts in a key file. The page "Compose with AI" names the AI and the account. After a switch of the account the
person presses a button that sends. The studio names both accounts and asks. Without a Yes nothing is sent.

**Why this priority**: one press can send up to 32 paid requests.

**Independent Test**: approve a plan with the first account, close the song, choose the second account, open the song and press Start
generation. A question names both accounts, and no request has left before the answer.

**Acceptance Scenarios**:

1. **Given** the page names account A for the plan request, **When** account B is chosen and "Ask AI for a plan" is pressed, **Then** a question
   names A and B with No preset, and no request is recorded or sent before a Yes.
2. **Given** a plan was approved with account A, **When** Start generation is pressed with account B, also after a restart, **Then** the same
   question comes; after a No nothing is sent, after a Yes every request is paid by B.
3. **Given** a plan was approved and the account is the same, **When** Start generation is pressed, **Then** no question about the account comes.
4. **Given** the approval says nothing about an account, **When** Start generation is pressed with a Claude account, **Then** the question comes.

---

### User Story 2 - A session is paid by the account that I saw (Priority: P1)

The Session tab names the account beside the AI. A start and a "Resume interrupted run" compare it.

**Why this priority**: a session sends several paid requests; a resumed run continues one that another account may have paid for.

**Independent Test**: tick the use of the AI, switch the account, start; then interrupt a run, switch the account and resume.

**Acceptance Scenarios**:

1. **Given** the Session tab names account A, **When** account B is chosen and a session is started, **Then** the question comes and nothing is
   sent before a Yes.
2. **Given** a run that account A paid for was interrupted, **When** it is resumed with account B, **Then** the question comes; after a No the run
   is kept and nothing is sent.
3. **Given** a session is running with account A, **When** the account changes before the next request, **Then** that request isn't sent, the run
   stops, what arrived is kept, and the tab says why.

---

### User Story 3 - A changed part of the song is paid by the account that I saw (Priority: P1)

The window of the region actions (Vary, Regenerate, Revise with AI) names the account.

**Why this priority**: it sends up to eight paid requests.

**Independent Test**: open the window, switch the account, press Create.

**Acceptance Scenarios**:

1. **Given** the window names account A, **When** account B is chosen and Create is pressed, **Then** the question comes and nothing is sent before a
   Yes.
2. **Given** several alternatives are asked for, **When** the account changes between two of them, **Then** the rest isn't sent.

### Edge Cases

- The key was replaced and the account has the same name: this counts as another account, and the question says that the key is another one.
- The account can't be determined, before or now: it counts as different. When it can't be determined now, nothing can pay, so nothing is sent and
  no question is needed; the page says so.
- The account changes while the question itself, the consent question or another question is open: nothing is sent.
- The provider refuses the key and the key file's next account would take over: the request isn't sent with that account.
- The AI is on this computer, or it is a compatible server: it has no Claude account; nothing is compared and no account is named.
- AI and account both changed: the existing notice about another AI comes, and its texts name the accounts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan request, Start generation (with Approve plan and generate), the Session tab (start and resume) and the region actions MUST
  name the Claude account beside the AI.
- **FR-002**: When the account or key in use differs from the one shown, approved or stored with the run, the way MUST name both and ask, with No
  preset. The song holds no name, so the account of an approval or of a run is matched against the accounts that the studio knows now and
  MUST be named when one fits; when none fits, it is described ("the account that this plan was approved with"). It MUST NOT record or send a request
  before a Yes.
- **FR-003**: An account that can't be determined, now or then, MUST count as different.
- **FR-004**: Directly before each request the account MUST be compared again with the one agreed to, and the key that is sent MUST be the one
  that was compared. On a difference the request MUST NOT be sent.
  A run then stops, keeps what arrived, and MUST NOT continue offline in place of the AI.
- **FR-005**: For the comparison the studio MUST NOT show, log or store a key. It shows the account name or the label that the studio already uses.
  In the song it stores only a salted checksum, which holds neither key nor name.
- **FR-006**: With the same account no question about it MUST come, also after a restart.
- **FR-007**: One place MUST decide whether the account differs, and all four ways MUST use it.

### Key Entities

- **Shown account**: the name for the person, and a salted checksum over name and key by which the same account is recognised.
- **Approval of a plan** and **record of a run**: each keeps the checksum. Older ones have none, which counts as "can't be determined".

## Success Criteria *(mandatory)*

- **SC-001**: In each of the four ways, 0 requests leave between a change of the account and a Yes.
- **SC-002**: After a Yes every request is paid by the account that the question named.
- **SC-003**: With an unchanged account there are 0 additional questions, before and after a restart.
- **SC-004**: No key and no part of a key is found in the texts, the stored approval or the stored record.

## Assumptions

- The AI verbs (Write panel) already compare the account (MG-4337) and aren't changed.
- The token of a compatible server stays uncompared.
- "Compose" in the classic window, the album, the batch and the command line aren't part of this feature.
- Requests already sent when the account changes are finished and booked as before; nothing is sent again.
- Predecessor: MG-4844, which names and compares the AI, its address and its model.
