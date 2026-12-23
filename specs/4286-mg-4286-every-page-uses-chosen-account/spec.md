# Feature Specification: Every page uses the Claude account the person chose

**Feature Branch**: `fix/mg-4286-4287-every-page`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4286 (cost and privacy faults, found while MG-4281 was written). In the Models panel a person can load a key file
with several Claude accounts and choose one of them. MG-4281 made the Create page follow that choice or refuse. Other pages
still take another account's key when the chosen one cannot be used: Generate > Compose, the Composer session, the Provider
studio's status check and batch, and the status bar's Retry. AI settings > Replace key stores a key and does not say which key
is used. Another account than the chosen one can be billed.

## Clarifications

### Session 2026-12-23 (documented defaults; nobody was asked)

- Q: Does Compose still move on to the next account of the key file after a rejected key? → A: Yes. The person chose the file
  with its accounts, and the move is announced. Only an unannounced change to another key is a fault (Edge Cases).
- Q: Which account does Retry check when the failed request used another one? → A: The one chosen at the press, because the
  next request will use it (FR-005).
- Q: May the results of an open batch be fetched with another key? → A: No. Another account cannot see the batch, and the
  person did not choose that key. The batch stays open until the account is back (FR-004).
- Q: Does Replace key change the choice when neither a key file nor an account is chosen? → A: No, there is nothing to change:
  the stored key is used already. The page still says that this key is used from now on (FR-006).
- Q: Is the key file forgotten after Replace key? → A: No. It stays loaded, so the person can go back to its accounts in the
  Models panel (FR-006, FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No page bills an account I did not choose (Priority: P1)

The person chose an account of a key file. The file was moved, or it no longer holds that account. Another account's key is
stored in the Credential Manager. Whatever page the person uses, nothing is sent with that other key. The page names the
account and the file, says why, and says that no other key was used.

**Why this priority**: the wrong account pays, and the person is not told on the page.

**Independent Test**: the studio window offscreen with invented keys and the key file missing; each page is used as a person
does; a MOCK model and a stand-in server on this computer note whose key each request carried.

**Acceptance Scenarios**:

1. **Given** the chosen account's key file is missing and another key is stored, **When** the person composes with a model
   from Generate > Compose, **Then** no request is made and the dialog names the account, the file and the reason.
2. **Given** the same, **When** the person starts a Composer session with the provider ticked, **Then** the session runs
   offline and its notice says the same.
3. **Given** the same, **When** the person presses Check status in the Provider studio, **Then** no request is made and the
   last-check line says the same.
4. **Given** the same, **When** the person asks for the batch offer, **Then** there is no offer, nothing is sent and the batch
   note says the same.
5. **Given** a batch was sent with the chosen account and that account's file is gone since, **When** the person asks for the
   results or stops the batch, **Then** no request is made with another key, the batch stays open and the note says why.
6. **Given** the key file is there but does not hold the chosen account, **When** any of these pages is used, **Then** no other
   account of the file is used either.
7. **Given** no account was picked and the key file is missing, **When** any of these pages is used, **Then** the refusal names
   the file's first account.
8. **Given** the chosen account cannot be used and another key is stored, **When** the person looks at the Models panel or at the
   Provider studio, **Then** neither shows another key as the active one, and the Models panel says "Active key: none".

---

### User Story 2 - Retry checks the account I chose (Priority: P1)

A request failed and the status bar offers Retry. The person presses it. The check is made with the chosen account's key, or it
is not made and the announcement says why.

**Why this priority**: Retry always takes the stored key today, also when every account is in order. It then reports on an
account the person does not use, and gives that account's key a use the person did not ask for.

**Independent Test**: a scripted model list notes whose key asked after a press on Retry.

**Acceptance Scenarios**:

1. **Given** the second account of the key file is chosen, **When** the person presses Retry, **Then** the check carries that
   account's key.
2. **Given** the person then chooses the Credential Manager key, **When** they press Retry again, **Then** the check carries
   that key.
3. **Given** the chosen account cannot be used, **When** the person presses Retry, **Then** nobody is asked, and the
   announcement names the account, the file and the reason and does not claim that Claude refused the key.

---

### User Story 3 - After Replace key I know which key is used (Priority: P2)

A key file is loaded. The person opens AI settings, pastes a key and presses Replace key. The page says that this key is used
from now on, and it is.

**Why this priority**: the person believes the new key is in use, but the key file's account goes on paying.

**Independent Test**: the page's status line, the stored choice and the key of the next requests.

**Acceptance Scenarios**:

1. **Given** a loaded key file, **When** the person replaces the key, **Then** the Credential Manager key is the chosen
   account, the page says so and names the key file whose accounts are no longer used, and the next requests carry the new key.
2. **Given** the pasted text is not a Claude key or the key cannot be stored, **When** the person presses Replace key, **Then**
   the earlier choice stays.
3. **Given** the person chose another account in the Models panel while AI settings is open, **When** they change any other
   setting there, **Then** the account choice stays as they made it.
4. **Given** a loaded key file and the person lowered the requests per session or chose another model in the Models panel while AI
   settings is open, **When** they press Replace key, **Then** only the account changes; the lower limit and the model stay.

### Edge Cases

- No key file and no choice: the Credential Manager key is used, as today, with today's messages when it is missing.
- The Credential Manager key was chosen and is no longer stored, and a key file is loaded: refused as "no API key stored"; no
  account of the file is used.
- Every account of the key file was rejected by the provider: the next request is refused with today's message, and no other key
  is used.
- Compose moves on to the next account of the key file after a rejected key and says so: stays as it is. It is announced and is
  part of the key file amendment.
- The key file disappears while the studio is open: the accounts already loaded stay usable until the file is loaded again or
  the studio starts anew.
- "Test key" in AI settings checks the stored key on purpose, whichever account is chosen, and says that it is the stored key: stays
  as it is.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every Claude request of Generate > Compose, the Composer session, the Provider studio's status check and its batch
  (send, results, stop) MUST carry the key of the account chosen in the Models panel: explicit choice, then the key file's first
  account, then the Credential Manager key.
- **FR-002**: When that account cannot be used (key file missing, unreadable, without accounts or without this account, all
  accounts rejected, or the chosen Credential Manager key no longer stored), these pages MUST send nothing and MUST NOT use
  another key.
- **FR-003**: The refusal MUST appear on the page the person is using. For an account of a key file it MUST name the account
  (or the file's first account when none was picked), the key file by its file name, and the reason. It MUST say that nothing
  was sent and no other key was used. For the chosen Credential Manager key while a key file is loaded it MUST say that no API
  key is stored there and that no other key was used. When every account of the file was rejected, today's message stays: it
  says so and names what to do.
- **FR-004**: An open batch MUST stay open and unchanged when its results or its stop are refused for this reason.
- **FR-005**: Retry in the status bar MUST check with the chosen account's key as it is at the press, or MUST make no request
  and announce the refusal of FR-003. It MUST NOT say that Claude refused a key when nobody was asked.
- **FR-006**: A stored key from Replace key MUST become the chosen account when a key file or an account is chosen. The page
  MUST say that this key is used from now on and MUST name the key file whose accounts are no longer used. A refused or failed
  save MUST leave the choice as it was. Replace key MUST NOT change any other provider setting: a limit, model or provider
  changed elsewhere since the page was opened stays.
- **FR-007**: A change of another setting in AI settings MUST NOT change the chosen account or the key file.
- **FR-008**: The Models panel and the Provider studio MUST NOT show another key as the active one while the chosen account
  cannot be used.
- **FR-009**: No key and no full file path MUST appear in a message, log or test output.
- **FR-010**: The acceptance tests MUST go the person's way through the window with invented keys and a MOCK or a stand-in on
  this computer, and MUST fail when a page takes another key again (planted faults).

### Key Entities

- **Chosen account**: an account of the key file, by e-mail address, or the Credential Manager key.
- **Key file**: the person's own file with one or more accounts; read, never changed, by this feature.
- **Refusal**: the one sentence that names account, file and reason; the same on every page.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On each of the 5 places of User Stories 1 and 2, 0 requests carry another account's key in all cases of FR-002
  that the place can meet.
- **SC-002**: On each of these places 1 message names the account, the file and the reason.
- **SC-003**: With a usable choice, every request of these places carries the chosen account's key, also after a switch.
- **SC-004**: After Replace key with a key file loaded, the next request of each page carries the new key.
- **SC-005**: Without a key file, the existing tests of these pages pass unchanged.

## Assumptions

- The rule and the sentence are those of MG-4281; this feature applies them to the remaining pages. The Create page and the AI verb
  panel follow the rule since MG-4281 and are not changed.
- The other saves of AI settings (pinned model, local connection) still write the page's own older copy of the limits, the model and
  the provider. That is older than this feature, is not repaired here and is reported.
- The e-mail address of the account may be shown to the person: the Models panel shows it already.
- The Claude Code routes use the person's subscription and have their own guard; they are not changed.
- Public pages that name this behaviour: the AI composer guide ("Which key is used", Retry in "Connection status", "AI settings
  page") and the page on privacy and security ("Which key is used"). Another branch is rewriting them, so this feature names the
  sentences that change and does not edit them.
