# Feature Specification: Revoke withdraws every consent, and a new yes works again (MG-4353)

**Feature Branch**: `spec/next-consent`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4353 (privacy). "Revoke all" leaves consents standing, a withdrawal that cannot be stored is told nowhere, and after Revoke and a new
yes every request stays refused until a restart. Acceptance as in the ledger, AC-1 to AC-3.

**The gap today** (read in this version, not reproduced):

1. **Revoke all is not all.** The button in the Provider studio takes back the consents for AI providers. It leaves standing: the consent for Claude
   Code of every song, the consent of every song for the AI verbs with the Claude API, and the approval of every song batch.
2. **A failed withdrawal is silent.** When the withdrawal cannot be written, nobody is told. The window then reads the old consent from the file, and
   the next new connection sends on it.
3. **A new yes does nothing.** The studio keeps its connection to an AI provider for the whole session. After Revoke that kept connection refuses for
   ever. The person says yes again, the yes is stored, and every request is still refused with "consent was revoked" until a restart or a changed
   setting.

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: Does "every consent" include the approval of a song batch? → A: Yes. It lets songs go to an AI without a further question, so it is a consent
  (FR-001).
- Q: Does it include the answer to "may you use this imported song?"? → A: No. That answer is about rights to the material, lets nothing out by
  itself, and stays as today (Assumptions).
- Q: What happens to a request that is running when the person revokes? → A: It is stopped at once for every AI, Claude Code included, as Offline does
  today. An answer that had arrived whole is kept (FR-007).
- Q: What does **Revoke consent** (one provider and model) take back? → A: The consent for that provider and model, and what builds on it: the songs'
  consents for the AI verbs with that model (FR-002).
- Q: What if the withdrawal cannot be stored? → A: This window behaves as if it had been stored, and says clearly that other programs and the next
  start may not (FR-004, FR-005).
- Q: Does a new yes start refused work again? → A: No, as today: the person starts it (FR-009).
- Q: A paid batch is still with the provider when the person revokes. What now? → A: It stays open and listed. Asking for its answers, or stopping it,
  contacts the provider, so each asks the consent question first. Today both only fail with "consent required" (FR-014).

### Session 2026-12-25

- Q: May the new messages and guide passages join before the owner has read them? → A: No (the lead). They wait on a commit of their own. Until then
  the window uses only sentences that it had, and a withdrawal that failed is never silent (FR-015).
- Q: How long does the line about a failed withdrawal stay? → A: Until a withdrawal is stored; other actions on the page don't clear it (FR-003).

### Session 2026-12-26

- Q: Which acceptance scenarios wait with the messages? → A: The parts of US1-1, US1-4, US2-1 and US2-3 that name a message, and FR-003, FR-004, FR-007,
  FR-012 and FR-014 where they ask for words. What is stopped, taken back, asked and kept holds at once (FR-015).
- Q: An answer of a paid batch is just arriving when the person revokes. Is it lost? → A: No. The handover of a batch is stopped like any request, but
  the batch stays open and listed, and its answers can be asked for again after a yes (FR-007, SC-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Revoke all means all (Priority: P1)

A person has used the Claude API, a server on the network, Claude Code and a song batch. They no longer want anything to leave this computer. They
press **Revoke all** once and believe it. From then on nothing goes out until they say yes again.

**Why this priority**: the button promises "every consent", and today a paid or subscription request can still go out on an old yes.

**Independent Test**: give one consent of each kind, press **Revoke all**, try one send on each way.

**Acceptance Scenarios**:

1. **Given** a consent of each kind, **When** the person presses **Revoke all**, **Then** all are taken back; after the
   owner's yes the window also says so and names the kinds, Claude Code included.
2. **Given** that, **When** the person sends on any of these ways, also after a restart, **Then** the question of that way comes first and nothing was
   sent before it.
3. **Given** an approved song batch that has songs left, **When** the person has pressed **Revoke all**, **Then** the batch sends no further song and
   says that its approval was taken back; the songs it has made stay, and none is sent again.
4. **Given** a request that is running, **When** the person presses **Revoke all**, **Then** it is stopped, nothing is sent again, and after
   the owner's yes the message says that it may be charged; an answer that had arrived whole is shown and kept.

---

### User Story 2 - A withdrawal that was not stored is said (Priority: P1)

The settings folder is write-protected, on a full disk, or held by another program. The person presses **Revoke all**. The window says that the
consent was not taken back for good, and why. In this window nothing is sent any more without a new yes.

**Why this priority**: the person believes that they are protected. Silence is the worst answer here.

**Independent Test**: make the place where withdrawals are stored unwritable, revoke, send.

**Acceptance Scenarios**:

1. **Given** a withdrawal that cannot be stored, **When** the person presses **Revoke all**, **Revoke consent** or **Withdraw consent**, **Then** the
   window names the button and the reason; after the owner's yes it also says that the consent was not taken back for good, and what to do.
2. **Given** that, **When** the person sends in this window, **Then** the question comes and nothing goes out without a new yes.
3. **Given** the cause is gone, **When** the person presses the button again, **Then** the withdrawal is stored and the line
   about the failure goes; after the owner's yes the message says that it was stored.
4. **Given** any of these messages, **Then** it shows no key, no account name and no full folder path (FR-006).
5. **Given** the time before the owner's yes, **Then** every sentence shown after the three buttons existed before this feature (FR-015).

---

### User Story 3 - A new yes works at once (Priority: P1)

A person sends, revokes, changes their mind, says yes in the question of the next request, and gets the answer. No restart.

**Why this priority**: today the program looks broken after Revoke, and the text of the refusal is false: the consent is there.

**Independent Test**: send, revoke, send again and answer yes, for each surface that keeps a connection.

**Acceptance Scenarios**:

1. **Given** an answered request, **When** the person revokes, sends again and answers yes, **Then** the second answer arrives, in the tab AI verbs,
   in **Compose with AI** and in the AI actions on a marked part.
2. **Given** the same, **When** the person answers no, **Then** nothing is sent.
3. **Given** a preview made before Revoke, **When** the person presses **Send** in it, **Then** nothing is sent on the old connection.
4. **Given** work that was refused by Revoke, **When** the person says yes later, **Then** that work does not start by itself.

### Edge Cases

- **Revoke all** while the studio is Offline or no provider is chosen: works the same; the button is never off.
- No consent exists: the window says that there was none to take back; nothing is an error.
- The withdrawal is stored, but old entries could not be cleared from the files: it counts. The message adds that an older version of the program
  could still read them.
- The person revokes twice: the second one says the same, and does no harm.
- A paid batch is open at the provider: Revoke does not contact the provider to stop it. The message names it, and the two buttons for it ask first
  (FR-014).
- Several withdrawals in this window were not stored; the person gives a new yes for one provider: only that one counts again.
- A request is refused because of Revoke while its question is open: a yes given after the withdrawal counts; the order is that of the person's
  clicks.
- The rights answer for an imported song stays. It never lets anything out by itself.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: **Revoke all** MUST take back every consent of this user on this computer that lets something go to an AI: for every provider, address
  and model; for every song with the AI verbs over the Claude API; for every song with Claude Code; and the approval of every song batch.
- **FR-002**: **Revoke consent** MUST take back the consent for the provider, address and model shown, and every song's consent for the AI verbs with
  that model. **Withdraw consent** for Claude Code MUST take back Claude Code for every song and for every song batch that uses it.
- **FR-003**: After each of these actions the window MUST say in plain words what was taken back, that the next request asks again, and, when there is
  one, what stays. The message MUST be readable by a screen reader and stay visible until the next action there; one about a withdrawal
  that could not be stored stays until one is stored.
- **FR-004**: When a withdrawal cannot be stored, the window MUST say that the consent was not taken back for good, name the cause, say that another
  MidiGenesis program or the next start may still use the old consent, and say how to repeat it.
- **FR-005**: In the window where the person revoked, no request on any way covered MUST go out without a new yes, whether or not the withdrawal could
  be stored.
- **FR-006**: No message MUST show a key, an account name or a full folder path.
- **FR-007**: A running request on a way covered MUST be stopped at once, and never sent again. A whole answer that had arrived MUST be kept, as today
  for Cancel. A song batch MUST end before its next song; the song it is making is finished and kept. The message MUST say that the stopped request
  may be charged. Exception: the handover of a paid batch (**Get the batch results**) can be stopped before its answers are here; the batch then
  stays open and its answers can be asked for again (FR-014, SC-005).
- **FR-008**: A connection that was kept from before the withdrawal MUST never send again. After a new yes the next request MUST go through a new
  connection and MUST be answered without a restart, a changed setting or a second yes.
- **FR-009**: A new yes MUST NOT start work again that was refused or stopped.
- **FR-010**: The limits and counts of the session (requests, tokens, cost) MUST go on after the withdrawal; a new connection MUST NOT start them at
  zero.
- **FR-011**: No consent question changes its words.
- **FR-012**: The guides MUST name what Revoke all covers, what happens when it cannot be stored, and that a new yes works at once.
- **FR-013**: The tests MUST contact no provider and start no real Claude Code.
- **FR-014**: When a paid batch is open at the provider, the message after **Revoke all** and **Revoke consent** MUST say so and that its answers can
  still be asked for. **Get the batch results** and **Stop the batch** MUST ask the consent question first when there is no consent; after a no
  nothing is contacted and the batch stays open.
- **FR-015**: Until the owner has agreed to the messages of FR-003, FR-004, FR-007 and FR-014 and to the guide passages of FR-012, the window MUST use
  only sentences that it had before this feature. A withdrawal that could not be stored MUST then be said with the button's name and the cause.

### Key Entities

- **Consent**: a stored or remembered yes for one way: provider with address and model; song with AI verbs; song with Claude Code; song batch.
- **Withdrawal**: what the person took back, when, and which consents it covers. Stored once for all of them (MG-4365).
- **Kept connection**: the studio's open way to a provider, with its counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After **Revoke all**, 0 of 4 kinds of consent count, in the window, after a restart, and for the command line's song batches.
- **SC-002**: With a withdrawal that cannot be stored, 3 of 3 buttons say so, and 0 requests leave the window without a new yes.
- **SC-003**: Send, revoke, yes, send gives the second answer on 3 of 3 surfaces that keep a connection; with a no instead of the yes 0 requests are
  sent.
- **SC-004**: The session's counts after the second answer are those of both requests together.
- **SC-005**: After Revoke, a yes in the question of **Get the batch results** brings the answers of an open batch; 0 paid answers become unreachable, also when Revoke
  stopped their handover (the exception in FR-007).
- **SC-006**: 0 changed words in the consent questions.
- **SC-007**: Before the owner's yes 0 new sentences are shown; at any time 0 messages hold a key, an account name or a full folder path.

## Assumptions

- **Order of building**: MG-4365, then this feature, then MG-4337. MG-4365 brings the one stored withdrawal that every kind of consent obeys. This
  feature lets the buttons write it, says what happened, and lets a new yes work. MG-4337 adds the account. The one rule for all three stands in
  [consent-rule.md](../4365-mg-4365-withdrawn-consent-stays-withdrawn/contracts/consent-rule.md).
- **AC-2 of the ledger** speaks of a write-protected consent file. With MG-4365 a withdrawal has a place of its own, so a protected consent file alone
  no longer stops it: the withdrawal counts, and the message only names the leftover entry. The message "could not be taken back for good" comes when the
  withdrawal itself cannot be stored. Both cases are tested.
- "Every consent" means every consent of this consent place. A window started with a settings file of its own has its own place, as today (MG-4365).
- The rights answer for imported material stays, as documented for MG-1290. Consents of the command line for the mock and the replay, which send
  nothing, are taken back as today.
- A song batch that another program is running ends before its next song, not in the middle: only that program can stop its own request.
- The words of the messages stand in [revoke-messages.md](contracts/revoke-messages.md). They wait for the owner's yes (FR-015). No consent question
  changes (FR-011).
- The command line gets its own command to withdraw with MG-4365 (`studio consent withdraw`, the lead, 2026-12-23). It covers the same as **Revoke
  all**. An open window obeys it before its next send.
- Which public page names this behaviour: `docs/guides/privacy-security.md` and `docs/guides/ai-composer.md` ("When you revoke consent"). Both change
  (FR-012).
- Same place, other ids: MG-4365 and MG-4337 (above); MG-4321 (two programs write over each other's Claude Code settings: limits and call counts stay
  with MG-4321, the consents in that file are solved by MG-4365); MG-4324 (words of the settings page and question); MG-4440 (consent follows a new
  song).
