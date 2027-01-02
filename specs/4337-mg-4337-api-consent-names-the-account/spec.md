# Feature Specification: The consent for the Claude API names the account and ends with it (MG-4337)

**Feature Branch**: `spec/next-consent`

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4337 (privacy and spending). The question before the AI verbs over the Claude API doesn't say which account pays, and an earlier yes
stays valid after the key or the account is changed. Acceptance as in the ledger, AC-1 to AC-4.

**The gap today** (read in this version, not reproduced):

1. The studio gives every key the same name, "studio" (`src/gui/ai_connection.cpp:1178`; the same default in `src/ai/api_verb_route.cpp:145`). The
   question therefore says "Key: studio", whichever account is chosen (`:109`).
2. The consent of a song is compared with that same fixed name (`:180`). After a switch to another account, another key file, or **Replace key**, the
   comparison still fits, and the next request is paid by the other account without a question.
3. The public guide says so: "It does not come again when you change the account or the key: the question calls every key "studio""
   (`docs/guides/privacy-security.md`).

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: What is the account's name? → A: The one the window already shows: the e-mail address from the key file, or "Windows Credential Manager key" for
  the key stored on this computer. That key has no other name (FR-001).
- Q: Do the words of the question change? → A: No. Only the value behind "Key:" is now the account's name instead of "studio" (FR-002).
- Q: Is a new key for the same e-mail address the same account? → A: No. The program can't know that, so it asks (FR-003).
- Q: Does the head of the tab, "Claude API … (key studio)", change too? → A: No. The same text goes into stored records, and those hold no account
  name (FR-007).
- Q: The person goes to a second account and back, without saying yes for the second. Is the old yes valid? → A: Yes. It was given for this account
  and key (FR-004).
- Q: Which consents does this cover? → A: Those of the AI verbs with the Claude API, one per song. And, as the default until the owner answers (the
  lead, 2026-12-23), the general consent for the Claude API: "Always allow" and "Allow for this session only" name the account and end with it (FR-012
  to FR-015, Assumptions).

### Session 2026-12-31 (taken over onto today's main)

No person was asked. Each answer is the careful and reversible default.

- Q: What is built now? → A: Stories 1 to 3. Story 4 with FR-012 to FR-015, SC-006 to SC-008 and tasks T016 to T021 isn't built: its added line
  stands in a question whose text is the owner's. It waits for the owner's yes and doesn't hold the rest. Until then "Always allow" for the Claude API
  counts for every account on the ways that ask for no song's consent (Compose, roles, connection check); the AI verbs ask for each song and account.
- Q: The name of the stored key where the studio keeps keys in memory only? → A: As in the Provider studio's list there; one function gives both.
- Q: Which record of costs must stay unchanged after a refusal? → A: The song's own (since MG-4716), and the shared one of older versions.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Another account asks again (Priority: P1)

A person has two Claude accounts, their own and that of their employer. They allowed the AI verbs for a song on their own account. Later they switch
to the other one, or paste a new key in the settings. The next request asks first.

**Why this priority**: without it, money is spent on an account and content goes to an account that nobody agreed to for this song.

**Independent Test**: two test keys, a scripted provider that notes which key it was called with; say yes with the first; change the key on each way
the window offers; send.

**Acceptance Scenarios**:

1. **Given** a yes for the song with the first account, **When** the person stores another key with **Replace key** and sends, **Then** the question
   comes, and nothing was sent before the answer.
2. **Given** the same, **When** the person switches the account in the Models panel, in the Provider studio, or by loading another key file, **Then**
   the same holds.
3. **Given** the same, **When** the key of the same e-mail address changed in the key file, **Then** the same holds.
4. **Given** the question, **When** the person says no, **Then** nothing is sent, and the yes for the first account stays.

---

### User Story 2 - The question says who pays (Priority: P1)

The question names the account by the name that the person knows from the window.

**Why this priority**: a yes is only worth something when the person knows what they agree to.

**Independent Test**: read the question with each kind of account.

**Acceptance Scenarios**:

1. **Given** an account from the key file, **When** the question comes, **Then** the line "Key:" holds its e-mail address.
2. **Given** the key that is stored on this computer, **Then** the line holds "Windows Credential Manager key".
3. **Given** any of them, **Then** no part of the key is in the question, in a message, in a log or in a stored file.

---

### User Story 3 - The same account is not asked twice (Priority: P2)

A person who changes nothing is asked once per song, as today.

**Why this priority**: questions that come for no reason are clicked away.

**Independent Test**: say yes, send twice, restart, send again.

**Acceptance Scenarios**:

1. **Given** a yes, **When** the person sends again, also after a restart, **Then** no question comes.
2. **Given** a yes for the first account, a switch to the second and back, **When** the person sends, **Then** no question comes.

---

### User Story 4 - "Always allow" is for one account (Priority: P1, default until the owner answers)

A person once said "Always allow" for the Claude API. Later they switch to the account of their employer. The next request asks first and names that
account.

**Why this priority**: this consent covers every way with the Claude API, so it lets the most content out and the most money be spent.

**Independent Test**: "Always allow" with the first account; change it on each of the five ways; compose with AI.

**Acceptance Scenarios**:

1. **Given** "Always allow" or "Allow for this session only" with the first account, **When** the account changes and the person sends, **Then** the
   question comes, names the account that would be used now, and nothing was sent before the answer.
2. **Given** "Always allow" for the first account, a switch to the second and back, **Then** no question comes.
3. **Given** the first key is rejected and the program would go on with another account by itself, **When** there is no consent for that account,
   **Then** nothing is sent to it, and the person is told why.
4. **Given** a server on this computer or another server that isn't the Claude API, **Then** question and consent are as today.

### Edge Cases

- The account changes while the question is open: the yes counts for the account that was named. The request is not sent, and the message says that
  the account changed.
- The account changes between the preview and **Send**: the question comes at **Send** and names the account that would be used now.
- The key can't be read, or the chosen account is gone: refused with the reasons of today; no question.
- A yes from before this version names no account: the question comes once more for each song.
- The provider rejects a key: with the AI verbs the studio changes to no other account by itself, as today. Where it does today (connection check,
  composing), it goes only to an account with a consent (FR-014).
- "Always allow" from before this version names no account: the question comes once more.
- A provider that is only a stand-in, without a key: the name "studio" stays, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The question for the consent of a song with the Claude API MUST name the account that will be used, with the name under which the window
  shows it.
- **FR-002**: Every other word of the question MUST stay as it is.
- **FR-003**: A consent MUST count only for the account and the key it was given for. A changed key MUST count as another account, also when the name
  is the same; a changed name also when the key is the same.
- **FR-004**: With the same account and key a consent MUST go on counting, after a restart and after a change to another account and back.
- **FR-005**: The account that is compared MUST be the one whose key goes with the request. When they differ, nothing MUST be sent.
- **FR-006**: Neither a key nor a part of it MUST be in the question, a message, a log or a stored file. What is stored to recognise the account MUST
  NOT let anyone find out the key or the name from it.
- **FR-007**: The records of calls, costs and rights MUST stay as they are; the account's name MUST NOT be added to them.
- **FR-008**: A consent that names no account MUST NOT count for a real key. The person is asked once more.
- **FR-009**: Cost limit and counts MUST stay as they are when the account changes: they go on for all accounts together.
- **FR-010**: The guide MUST say that the question names the account and comes again after a change.
- **FR-011**: The tests MUST contact no provider and use only made-up keys.

**Default until the owner answers (the lead, 2026-12-23)**

- **FR-012**: The question for the general consent MUST name the account for the Claude API, in one added line, with the name of FR-001. Its other
  words, those of the two choices included, MUST stay as they are.
- **FR-013**: "Always allow" and "Allow for this session only" for the Claude API MUST count only for the account and key they were given for. FR-003,
  FR-004, FR-006 and FR-008 hold for them too. A part of the program that doesn't know the account MUST treat such a consent as none.
- **FR-014**: The program MUST NOT go on with another account by itself after a rejected key, unless a consent counts for that account. Otherwise it
  MUST send nothing and say which consent is missing.
- **FR-015**: For every other provider question, stored consent and check MUST stay as they are.

### Key Entities

- **Account**: the name the window shows, and the key behind it.
- **Consent of a song**: as today, plus a mark by which the same account is recognised.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After each of 5 ways to change the account (replace key, switch in the Models panel, switch in the Provider studio, load another key
  file, new key for the same address) the question comes and 0 requests went out before it.
- **SC-002**: In 2 of 2 kinds of account the question holds the name that the window shows.
- **SC-003**: With an unchanged account 0 further questions come in 3 sends and one restart.
- **SC-004**: 0 parts of a key are in any file, message or log of the tests, and of all that this feature writes only the question holds the name.
- **SC-005**: 0 other words of the question changed.
- **SC-006**: With "Always allow" and with "this session", after each of the 5 ways of SC-001 the question comes, names the account in use, and 0
  requests went out before it; back on the first account 0 questions come.
- **SC-007**: After a rejected key 0 requests go to an account without a consent.
- **SC-008**: For providers other than the Claude API 0 changed bytes in question and stored consent.

## Assumptions

- The rule is condition 3 of [consent-rule.md](../4365-mg-4365-withdrawn-consent-stays-withdrawn/contracts/consent-rule.md). Built after MG-4365 and
  MG-4353.
- **For the owner, open**: should "Always allow" for the Claude API also name the account and end with it? Today it names provider, address and model,
  and every way with the Claude API uses it. **Default until the owner answers (the lead, 2026-12-23): yes, the stricter way** (story 4, FR-012 to
  FR-015). The added line stands in a question whose text is the owner's; the answer covers this line too. When the owner says no, story 4 and tasks
  T016 to T021 fall away and the rest stays.
- Accounts exist only for the Claude API. Another server has none to name, so nothing changes there.
- "Connect to Claude" stores "Always allow" for the account that was just connected.
- MG-4286 made every page use the chosen account. This feature relies on it and changes no choice of account.
- Found on the way, not part of this: the question shows the song's internal number instead of its title (`src/gui/api_verb_transport.cpp:49`). It
  belongs to a new id or to MG-4324.
- Same text, other ids: MG-4437 (a yes counts only for the text shown; done), MG-4324 (words of the page). A changed value behind "Key:" is no changed
  text for MG-4437.
- Which public page names this behaviour: `docs/guides/privacy-security.md`, section "The tab AI verbs with the Claude API". It changes (FR-010), and
  so does the part there on what a consent for a provider covers.
