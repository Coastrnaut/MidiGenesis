# Feature Specification: A paid run uses only its own ring's keys

**Feature Branch**: `feat/mg-4882-own-key-only`

**Created**: 2026-12-25

**Status**: Draft

**Input**: "a paid run never uses another ring's key that lies under this ring's label. If it differs, refuse before sending and name both." (lead, 2026-12-25; found while building MG-4683)

## The fault

A key ring is a list of names with caps and spending. The keys lie in the computer's key store, under the same names, and every ring on the
computer shares that store. If ring A lost its key "main" and ring B then stored its own key as "main", a paid run of ring A sends with
B's key: B's account pays, and the cost is booked on A's list. Nothing says so. Since MG-4683 each entry holds a check value of the key it was made
for, but the paid run never looks at it.

## Clarifications

### Session 2026-12-25

No one was asked; each answer is a documented default that can be changed later.

- Q: Should the run move on to the ring's next key instead of stopping? → A: No. A move to another key is a decision about money; the person first
  learns that the stored key is another's (FR-002).
- Q: Should an entry without a check value be refused? → A: No. Every ring from before MG-4683 would stop working, and nothing shows that its key is
  another's (FR-006).
- Q: Should the message show the last characters of the other key? → A: No. It belongs to someone else (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No one else's account pays (Priority: P1)

A person starts a paid run. The key stored under the name of the ring's key is not the one the ring added. The run is refused before anything is sent.

**Why this priority**: it is about whose money is spent.

**Independent Test**: store another key under the name, start a request: no request goes out, and nothing is booked.

**Acceptance Scenarios**:

1. **Given** the key in use has a check value and another key lies under its name, **When** a paid request is about to be sent, **Then** it is refused with
   `keyring.other_key`, the message names the ring's key and the stored key by their shared name and says how to go on, and nothing is
   sent, reserved, recorded or switched.
2. **Given** the key in use is full and the next key of the ring has another ring's key under its name, **When** the request would move on to it, **Then** it is
   refused in the same way.
3. **Given** another program replaces the stored key between this check and the send, **When** the key is read for the send, **Then** it is not
   used and the request does not go out.

### User Story 2 - The check before a run says it too (Priority: P2)

The person runs the free check before a paid run (`--preflight yes`), or lists the models with a ring's key.

**Why this priority**: the person should learn it before planning a run.

**Independent Test**: run the free check with another key under the name; it reports "blocked" and why.

**Acceptance Scenarios**:

1. **Given** another ring's key under the name, **When** the free check runs, **Then** it says "blocked" with `keyring.other_key`, and does not show the
   last characters of that key.
2. **Given** the same, **When** the models are listed over the ring, **Then** nothing is sent and the same reason is given.

### Edge Cases

- The entry is from before the check value (MG-4683): the program can't tell, and the run goes on as before.
- No key, or no usable key, lies under the name: the answers from before stay.
- The ring's own key was stored again: the run goes on.
- The person adds their key again under a new label, as the message says: the new label starts with a cap of its own and no spend, while the removed entry
  keeps its spend.
- The run uses made-up keys (practice run) and names no test vault: there is no store to compare with, and nothing real is sent.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before a paid request over a key ring is sent or reserved, the key stored for the entry that would pay MUST be compared with the entry's check
  value. If they differ, the request MUST be refused with `keyring.other_key`.
- **FR-002**: The refusal MUST change nothing: no reservation, no record, no switch to another key, no credit mark. It MUST NOT be treated as a
  spending refusal, after which another key would take over.
- **FR-003**: The message MUST name the ring's entry and the stored key, say that the stored key is another's and that nothing was sent, and say
  how to go on. It MUST NOT contain any part of either key.
- **FR-004**: The key that is read for the send itself MUST be compared again; one that differs MUST NOT be handed to the sending part.
- **FR-005**: The free check and the model list over a ring MUST give the same reason.
- **FR-006**: Entries without a check value, missing keys and practice runs MUST behave as before.

### Key Entities

- **Check value**: a salted, shortened fingerprint in a ring's entry of the key it was made for (MG-4683). It can't be turned back into the key.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 requests go out with a key that differs from the check value of the entry that pays (entries that have one, FR-006).
- **SC-002**: After a refusal, the ring's list is unchanged: 0 reserved, 0 records, the same key in use.
- **SC-003**: The refusal and the free check show 0 characters of a key.
- **SC-004**: Each of the four checks (before the reservation, at the send, in the free check, in the model list) has a planted fault that turns a test red.

## What this feature does not do

- It can't tell for entries made before MG-4683. They get no check value later, because the key under the name could already be another's.
- It names the other key only by its name. Whose it is can't be known: rings don't know each other.
- When the key is replaced between check and send, the reason shown is that no key is available, not that it is another's.
- The studio's window does not send over a ring; it uses one key of its own. The connection by ring name (MG-1329) has no caller in the program and
  no ring's list to compare with.

## Assumptions

- MG-4683 (the check value) and MG-4831 are part of the base.
- Only the paid-run tool sends over a key ring today; the studio's sending code takes the same check when it is given a ring.
