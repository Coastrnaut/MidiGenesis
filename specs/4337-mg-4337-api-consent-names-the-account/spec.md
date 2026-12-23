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
- Q: Which consents does this cover? → A: Those of the AI verbs with the Claude API, one per song. The general consent for a provider ("Always allow")
  names provider, address and model, and is a question for the owner (Assumptions).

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

### Edge Cases

- The account changes while the question is open: the yes counts for the account that was named. The request is not sent, and the message says that
  the account changed.
- The account changes between the preview and **Send**: the question comes at **Send** and names the account that would be used now.
- The key can't be read, or the chosen account is gone: refused with the reasons of today; no question.
- A yes from before this version names no account: the question comes once more for each song.
- The provider rejects a key: on this way the studio changes to no other account by itself, as today. If it ever does, the rule of this feature
  applies first (FR-005).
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

### Key Entities

- **Account**: the name the window shows, and the key behind it.
- **Consent of a song**: as today, plus a mark by which the same account is recognised.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After each of 5 ways to change the account (replace key, switch in the Models panel, switch in the Provider studio, load another key
  file, new key for the same address) the question comes and 0 requests went out before it.
- **SC-002**: In 2 of 2 kinds of account the question holds the name that the window shows.
- **SC-003**: With an unchanged account 0 further questions come in 3 sends and one restart.
- **SC-004**: 0 characters of a key, beyond the mark, are found in all files and messages of the tests, and the account's name is found in the
  question only.
- **SC-005**: 0 other words of the question changed.

## Assumptions

- The rule is condition 3 of [consent-rule.md](../4365-mg-4365-withdrawn-consent-stays-withdrawn/contracts/consent-rule.md). Built after MG-4365 and
  MG-4353.
- **For the owner**: should "Always allow" for a provider also name the account and end with it? Today it names provider, address and model, and every
  way with the Claude API uses it. Its text is the owner's. Nothing is changed there; the guide keeps saying what it covers.
- MG-4286 made every page use the chosen account. This feature relies on it and changes no choice of account.
- Found on the way, not part of this: the question shows the song's internal number instead of its title (`src/gui/api_verb_transport.cpp:49`). It
  belongs to a new id or to MG-4324.
- Same text, other ids: MG-4437 (a yes counts only for the text shown; done), MG-4324 (words of the page). A changed value behind "Key:" is no changed
  text for MG-4437.
- Which public page names this behaviour: `docs/guides/privacy-security.md`, section "The tab AI verbs with the Claude API". It changes (FR-010).
