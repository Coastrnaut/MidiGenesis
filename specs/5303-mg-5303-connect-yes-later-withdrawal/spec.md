# Feature Specification: A withdrawal after the yes to connect wins

**Feature Branch**: `feat/mg-5303-connect-yes-withdrawn` (id MG-5303, spec folder `specs/5303-mg-5303-connect-yes-later-withdrawal`), built on the key part (`feat/mg-4962-g13`)

**Created**: 2026-12-28

**Status**: Draft

**Input**: MG-5303 (money and consent): "The yes for connecting is given before the model list is fetched and saved seconds later; a 'Revoke all' from another window in between is overwritten. Wanted: a withdrawal that is newer than the yes wins; the connection isn't saved, and the window says so with a sentence that already exists, if there is one." Source: sixth outside reading of MG-4962's part, 28 December.

## Background (facts at the key part, 3ecb35dab8)

Words used below:

- **Yes**: the press on **Connect** in the "Connect Claude" window, with the statement of what is sent shown above it. **Use (model)** in the same window, for a key without an Opus model, is a yes of its own (MG-1320).
- **Permission**: the stored consent "always" to contact Claude, for one address and one model.
- **Withdrawal**: "Revoke all" or "Revoke consent" in the Provider studio of any window, or `studio consent withdraw`. MG-4365 numbers the withdrawals: a permission notes the number of the last one at the yes, and counts only while no later one covers it.

What happens today: the person presses **Connect**. The program sends the key to Claude, fetches the model list and picks the model, which takes seconds. Then it stores the key, the permission and the settings. The permission takes its number at that last moment. A withdrawal made while the list was fetched therefore looks older than the yes. The permission counts, although the person's last word was "no", and Claude can be used and billed.

MG-4365 asks for the number of the moment of the yes (its FR-003). Connecting is the one place where seconds lie between the yes and the saving.

## Clarifications

### Session 2026-12-28 (documented decisions; reversible)

- Q: Which sentence does the window show? → A: The one for a cancelled connection, "Connecting was cancelled. Nothing was stored.", and behind it in brackets the reason that the studio already gives when a withdrawal ends the AI verbs' connection: "the consent was withdrawn". Both exist; only their place together is new. The other sentences on a withdrawal say things that needn't be true here ("the studio continues offline", "All consents were taken back"). The lead is told (FR-006).
- Q: Does a withdrawal stop the request for the model list that is on its way? → A: No. The key was sent with the person's yes, the list holds no song content, and the refusal comes a moment later. No page more is asked than today (Edge Cases).
- Q: After the withdrawal another window got a new "always" for the same address and model. Which one holds? → A: The newest word is a yes. The permission counts, so the connection is saved (Edge Cases).
- Q: It can't be known whether something was withdrawn. Refuse, or save as today? → A: Refuse, with the text of today for a permission that can't be saved. MG-4365 decides every doubt that way (FR-005).
- Q: Another program closes a gap in the record between the yes and the saving; its entry covers everything before it. Is that a withdrawal? → A: Yes, as everywhere since MG-4365. The person presses **Connect** once more. It needs a damaged record and two programs in the same seconds (Edge Cases).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The last word counts (Priority: P1)

A person presses **Connect** in one window. While the program checks the key, they press **Revoke all** in another one. The connection isn't saved, and the window says that it was cancelled because the consent was withdrawn.

**Why this priority**: a permission against the person's last word lets song content out and can cost money.

**Independent Test**: scripted model list, no connection. Withdraw through a second program object while the list is fetched, then look at the key, the permission, the settings and the text of the window.

**Acceptance Scenarios**:

1. **Given** a person who pressed **Connect**, **When** every consent is withdrawn before the model list is there, in another window or with the command line, **Then** no key, no permission and no setting is stored, and the window says that connecting was cancelled, that nothing was stored, and that the consent was withdrawn.
2. **Given** an earlier connection with its own key, permission and settings, **When** the same happens, **Then** the earlier key and settings are as they were, and the earlier permission doesn't count, because it was withdrawn.
3. **Given** a withdrawal between the check and the saving of the permission, **When** the program goes on, **Then** the new permission doesn't count and the connection isn't saved either.
4. **Given** the refused connection, **When** the person presses **Connect** again, **Then** that is a new yes: the connection is saved and the permission counts in every window.

---

### User Story 2 - Only a later withdrawal of this permission stops it (Priority: P2)

A withdrawal from before the yes, or one that is about something else, doesn't stop the connection.

**Why this priority**: a needless refusal costs a repeat, not money or privacy.

**Independent Test**: the same, with a withdrawal before the press, of another model, and of Claude Code only.

**Acceptance Scenarios**:

1. **Given** a permission that was withdrawn, **When** the person then presses **Connect**, **Then** the connection is saved and the permission counts.
2. **Given** a withdrawal of another model or of Claude Code during the check, **When** the program goes on, **Then** the connection is saved.
3. **Given** a key without an Opus model, a withdrawal while the offer is shown, **When** the person then presses **Use (model)**, **Then** the connection is saved: that press is the newer yes.

### Edge Cases

- The withdrawal was made in the same program and couldn't be stored: it holds there all the same (MG-4365 FR-006). Made after the yes it stops the connection; made before the yes it doesn't.
- The withdrawal couldn't be stored in another program: this one can't know it and saves the connection. The other window said that the withdrawal wasn't stored (MG-4365 FR-006).
- It can't be known whether something was withdrawn (an entry is damaged or missing, or the record can't be read, at the yes or at the saving): the connection isn't saved, and the window shows the known text that saving the permission failed and that nothing was changed. Pressing **Connect** again gives a new yes, which counts as soon as the record can be read.
- Entries are missing at the end of the record: the gap is closed first, as in MG-4365 FR-005, and the connection is saved.
- A permission that counted before the yes, withdrawn meanwhile: it isn't replaced by a new one.
- The withdrawal comes after the permission was saved: the connection stays, the permission doesn't count, and the next request asks (MG-4365).
- Something couldn't be put back after a refusal: the known text of MG-4855 names it.
- The model list was already fetched when the withdrawal came: that one request was allowed by the yes; it isn't undone, and no other follows.
- The person presses **Stop**: as today.
- After the withdrawal another window got a new "always" for the same address and model: the permission counts, and the connection is saved. If it comes while this program is writing the permission, it can be lost: then the connection isn't saved, and the person is asked again.
- Another program closed a gap in the record after the yes: that entry covers everything before it, so the connection isn't saved. The next press connects.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Connecting MUST note the state of the withdrawals when the person presses **Connect**, before anything is sent, and again when they press **Use (model)**. The permission MUST be stored with that state, not with the one at the saving.
- **FR-002**: When a withdrawal that covers this permission is later than the yes, and no newer permission for the same address and model counts, the program MUST NOT save the connection. It MUST look before it stores the key, and once more after the permission was stored; in the second case it MUST take back what this attempt stored.
- **FR-003**: The saved permission MUST NOT count when a withdrawal comes between the last look and the saving. No moment may be left in which it would.
- **FR-004**: A withdrawal from before the yes, or one that doesn't cover this permission, MUST NOT stop the connection. This holds also for one that couldn't be stored and holds in this program only.
- **FR-005**: When it can't be known whether a later withdrawal covers the permission, the connection MUST NOT be saved, and the window MUST show the text it shows today when the permission can't be saved. A permission that is already stored and counts at the saving is no doubt: it's used as today.
- **FR-006**: After a refusal by FR-002 the window MUST show the text it shows today for a cancelled connection, "Connecting was cancelled. Nothing was stored.", with the known reason "the consent was withdrawn" in brackets behind it. If something couldn't be put back, it MUST show the text of MG-4855 instead. No other text changes.
- **FR-007**: The rule MUST hold for every way to connect Claude with a key: the window from the start screen, the one from the studio's connection, and the test client's `connect`.
- **FR-008**: Without a withdrawal after the yes, every stored byte and every text MUST be as before.
- **FR-009**: No test may contact a provider or open the computer's own key store. For FR-002 and FR-003 a planted fault MUST be described that turns a test red; it is run only after the owner has agreed.

### Key Entities

- **Moment of the yes**: the number of the last stored withdrawal, and which withdrawals that couldn't be stored are older. Kept in memory for one attempt; never stored by itself.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With "Revoke all" or the withdrawal of this permission after the yes (a stored withdrawal, or one of the same program), in 0 cases a key, a counting permission or a setting of this attempt is left.
- **SC-002**: With a withdrawal before the yes, of another model, of Claude Code, or before **Use (model)**, the connection is saved in all cases.
- **SC-003**: Pressing **Connect** once more after a refusal is enough to connect.
- **SC-004**: All tests of connecting, of the key and of consents that were green stay green, with no expected value changed.

## Assumptions

- MG-4365 is in place: the numbered record, what each withdrawal covers, and the rule for doubt are used, not copied. Its spec isn't changed.
- MG-4855 is in place: taking back a failed attempt and naming what couldn't be put back.
- A withdrawal doesn't interrupt the running request for the model list. It carries no song content; the key was already on its way.
- The other places that save a permission do it at the press itself. They are listed in research.md and stay as they are.
- The person guide says that a withdrawn consent never comes back by itself. This feature makes that true for connecting; its text stays.
