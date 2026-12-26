# Feature Specification: MG-4734 The first look for a local model server carries no key

**Feature Branch**: `feat/mg-4734-no-key-in-first-look`
**Created**: 2026-12-25
**Status**: Draft
**Input**: User description: "The first look for a model server on this computer never sends the stored local-server key; the key
goes only to a server the person picked. Follows passed MG-589."

## Background

The studio looks for a model server on this computer (LM Studio) when the person presses Connect AI and when the AI settings page
opens. A person whose server asks for a key can have that key stored in the Windows key store, under the server's address. Today
the look adds the stored key to its very first request. Whatever program listens on that port receives the key, before the person
has seen which program answers or has chosen it. This feature replaces FR-011 of MG-589 ("a stored token is used when present").

## Clarifications

### Session 2026-12-25 (documented defaults; reversible lead decisions)

- Q: Which looks count as a first look? → A: Every look that a page or a flow starts: Connect AI (and Compose with AI, which uses
  the same flow), the AI settings page when it opens, and its Detect button. None of them carries a key.
- Q: What does "the person picked the server" mean? → A: After a first look has named a server that needs its key, the person
  presses the button for the detected model on the AI settings page. Only that press starts a look with the key.
- Q: Where does that look go? → A: Only to the address the first look named, with the key stored for exactly that address.
- Q: What if two servers answer "key needed"? → A: The page names one: the one on the port of the saved or typed address if it is
  among them and has a stored key, else the first that has a stored key, else the first. The other is not contacted with a key.
- Q: Is another port on this computer the same server? → A: No. A key belongs to one address and port; a server on another port is
  another server and never gets it, not from a look and not from Retry (lead, 2026-12-25).
- Q: What if another server offers a usable model without a key? → A: That offer is shown, as today; no key is used.
- Q: What if another server answers but offers no usable model? → A: The page says so and also names the server that needs its key,
  which can be picked.
- Q: What does Connect AI do with a server that needs its key? → A: What it does today for any server that is not ready: the Claude
  dialog opens with the sentence about the server and the button that opens the AI settings, where the person can pick it.
- Q: Are new sentences needed? → A: No. The existing sentence is shortened to "The local server requires a token.", because the AI
  settings have no field for a local key (that field is MG-4779); no text here points to one. The final words are the owner's.
- Q: May a text on this path say that nothing is contacted or sent? → A: No. Opening the AI settings looks for a server on this
  computer (allowed, MG-589), so the two texts that said so lose that part (lead decision, 2026-12-25, reversible).
- Q: What does Retry in the status line send? → A: One question to the saved connection, with the key stored for exactly that
  address, read from the studio's own key store (lead decision, 2026-12-25).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No program gets my key because it happens to listen on the port (Priority: P1)

A musician has a key stored for the model server on this computer. Another program listens on that port today. The musician presses
Connect AI or opens the AI settings. The studio looks for a server, and the other program sees a plain question without the key.

**Why this priority**: The key is a secret. Handing it to an unknown program cannot be undone.

**Independent Test**: A recording listener on 127.0.0.1 with a key stored for its address; Connect AI, the AI settings page and its
Detect button are used in the real window; no recorded request contains the key or an authorization header.

**Acceptance Scenarios**:

1. **Given** a key stored for the listener's address, **When** the person presses Connect AI, **Then** the listener records at least
   one request and none has an authorization header or the key.
2. **Given** the same, **When** the AI settings page opens and **When** Detect is pressed, **Then** the same holds.
3. **Given** the same, **When** the studio starts and is reopened, **Then** the listener records no request at all.

### User Story 2 - My own server that asks for its key still works (Priority: P1)

A musician runs LM Studio with its key required and has the key stored. The AI settings say that the server needs its key. The
musician presses the button, the studio asks that server again with the key, and the model is offered.

**Why this priority**: Without it the change would lock out people who protect their server.

**Independent Test**: A listener that answers 401 without the right key and the model list with it.

**Acceptance Scenarios**:

1. **Given** a server that needs a key and a stored key for its address, **When** the first look ends, **Then** the page shows that the
   server needs its key with the server's address, and the button for the detected model can be pressed.
2. **Given** that state, **When** the person presses the button, **Then** only that address is asked, with the key stored for it, and
   the model is offered as before.
3. **Given** a server that needs a key and no stored key for its address, **When** the first look ends, **Then** the sentence is shown and the
   button cannot be pressed.
4. **Given** two servers that need a key, **When** the person presses the button, **Then** only the named one receives a request with a key,
   and it is the key stored for that one.

### Edge Cases

- The server answers "key needed" also with the key (a wrong key): the page says so again; nothing is asked again by itself, and the
  key appears in no text.
- The setting "Ask before contacting model servers on this computer" is on: neither look is made without the permission, as today.
- A key is stored for `localhost:<port>` or for another port: it is not used for `127.0.0.1:<port>`.
- The person starts another look or removes the connection before pressing: the earlier named server is forgotten. Closing the Settings
  window keeps it; the key still goes out only on the press.
- The button is pressed twice, also from the keyboard: the second press never lands on another button and saves nothing.
- A program changes between the look and the press: the key goes to the address the person picked; this feature cannot tell programs on
  one address apart.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A first look (Connect AI, Compose with AI, opening the AI settings page, Detect) MUST NOT itself read or send any stored
  key: its requests have no `Authorization` header at all. After it has ended, the page may check whether a key is stored for an address
  that answered "key needed".
- **FR-002**: A server that answers "key needed" (401 or 403) MUST be reported as found and needing its key, with its address on the AI
  settings page, also when another server answered without a usable model; the Connect AI dialog shows the sentence only.
- **FR-003**: On the AI settings page the person MUST be able to pick that server when a key is stored for its address; without a stored
  key the button MUST stay disabled.
- **FR-004**: After the pick, exactly one look MUST go to that address only, with the key stored for exactly that address. It MUST NOT
  be repeated by itself.
- **FR-005**: A look with a key to any address other than `127.0.0.1` and a picked port MUST be refused before anything is sent.
- **FR-006**: The key MUST NOT appear in a result, a text, a log or a list of asked addresses.
- **FR-007**: Requests to a connection the person has already chosen (AI requests, Check status, Retry) MUST stay as they are: the key
  stored for the chosen address goes to that address. Retry MUST ask no other address and send no other key.
- **FR-008**: The gates of MG-589 (nothing at a plain start, the setting that asks first) MUST hold for both looks.
- **FR-009**: Gate tests MUST drive the real window against a recording listener for FR-001 to FR-004, and a planted return of the old
  behaviour MUST turn them red.
- **FR-010**: No text on these paths may point to a key field that does not exist, or say that nothing is contacted or sent on a page
  that looks for a server.

### Key Entities

- **First look**: a question to the known ports on this computer, without a key.
- **Named server**: the address of one server that answered "key needed" in the last first look.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 of the recorded first-look requests carry a key, over the 3 ways to start a look.
- **SC-002**: With a stored key, a person reaches the offer of a protected server with 1 press after the first look.
- **SC-003**: With two protected servers, the one that was not picked receives 0 requests with a key.
- **SC-004**: 0 requests at a start and at a reopen of the studio.

## Assumptions

- The key is stored for an address by the person outside this page: the studio has no field for it today (known gap, reported).
- Whether Connect AI may look at all before the person agrees is decided in MG-2576 T014, not here.
- Privacy: loopback only, no new outbound connection, no telemetry; the offline default is unchanged.
