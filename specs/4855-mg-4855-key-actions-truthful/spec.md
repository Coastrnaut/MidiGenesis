# Feature Specification: Key actions tell the truth when saving or reading fails

**Feature Branch**: `feat/mg-4855-key-actions-truthful`

**Created**: 2026-12-25

**Status**: Draft

**Input**: "Key actions report truthfully after double failures and a refusing store" (X-6, X-7 and Z-10 of the key review), with the lead's ruling of
2026-12-25: repair both cases of X-6 together, and first; a stored key must never be deleted because the store couldn't be read.

## The fault

- **A failed connect can lose a working key.** Connecting to Claude first replaces the stored key, then saves the permission and the settings. When a
  later step fails, the earlier key is written back. If that write also fails, the person reads "Nothing was changed", but the earlier key is gone.
- **A key can be deleted because it couldn't be read.** If the key store can't be read when connecting starts, the program believes that there is no key. After
  a later failure it "restores" that state: it deletes the key.
- **A permission that wasn't saved counts as saved.** If the permission to contact Claude can't be written, the connection still reports success.
- **"No key is stored" is said when nobody knows.** If the key store can't be read, the program says that no Claude key is stored and asks for one. A person who
  follows that replaces a working key.

X-7 (removing a key from the ring) is already delivered by MG-4683.

## Clarifications

### Session 2026-12-25

No one was asked; each answer is a documented default that can be changed later.

- Q: May a connection go on when the key store can't say whether a key is stored? → A: No. It could replace, or later delete, a working key (FR-001).
- Q: Something is stored, but its value can't be read. May it be replaced? → A: Not by connecting, because it couldn't be put back. The person can remove it
  first (FR-001).
- Q: Should the program try again to put back what it couldn't? → A: No. It says what is wrong and what to do (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed connection never loses a key silently (Priority: P1)

A person who already has a working key connects again with a new one, and something fails on the way.

**Why this priority**: a working key can be lost while the program says that nothing was changed.

**Independent Test**: make the last step of connecting fail and make the store refuse the write back: the message names the earlier key.

**Acceptance Scenarios**:

1. **Given** a stored key, **When** a later step fails and the earlier key can't be written back, **Then** the message says that the earlier key could not be put
   back and to enter the key again, and it does not say "Nothing was changed".
2. **Given** no stored key, **When** a later step fails and the new key can't be deleted, **Then** the message says that the new key may still be stored and
   where to remove it.
3. **Given** a stored key, **When** a later step fails and everything is put back, **Then** the message says "Nothing was changed", and the earlier key is stored.
4. **Given** the permission can't be saved, **When** the person connects, **Then** the connection fails, the new key is taken back, and the message names the permission.
5. **Given** the permission was saved, **When** a later step fails and the permission can't be withdrawn, **Then** the message names it.

### User Story 2 - A key store that can't be read loses no key (Priority: P1)

The computer's key store doesn't answer, or holds something that it can't hand out. The person connects.

**Why this priority**: today this can delete a working key.

**Independent Test**: let the store refuse to answer, connect: the store sees no write and no delete.

**Acceptance Scenarios**:

1. **Given** a store that can't be read, **When** the person connects, **Then** the connection is refused before anything is stored, and the reason is the store.
2. **Given** a stored entry whose value can't be read, **When** the person connects, **Then** it is refused, and the message says to remove the stored key first.

### User Story 3 - "No key" is said only when there is none (Priority: P2)

The person opens the AI settings or starts a request while the key store can't be read.

**Why this priority**: the wrong text leads people to replace a working key.

**Independent Test**: let the store refuse to answer and read the four places that name the key's state.

**Acceptance Scenarios**:

1. **Given** a store that can't be read, **When** the person looks at the key's state in the AI settings or the model panel, or reads why a request can't start,
   **Then** the text says that the key store can't be read right now, and it asks for no key.
2. **Given** a store that says that nothing is stored, **When** the person looks at the same places, **Then** the texts are as before.
3. **Given** a store that can't be read, **When** the person tests the stored key, **Then** nothing is sent, and the same reason is shown.
4. **Given** a store that can't be read, **When** the person removes the key and that fails, **Then** the key's state still says that the store
   can't be read, never that no key is stored (MG-4823 leaves this line to this feature).

### Edge Cases

- The write back reports a failure, but the earlier key is there: nothing is reported as lost.
- The settings can't be written back: the message names the settings to check.
- Several things can't be put back: the message names each of them.
- A computer without a supported key store: the texts are as before.
- A test's refused store name (MG-4741): it still counts as "nothing stored".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Connecting MUST NOT store, replace or delete a key when the store can't say whether a key is stored, or can't hand out the stored value.
- **FR-002**: A permission that could not be saved MUST make the connection fail.
- **FR-003**: After a failed connection the program MUST put back the earlier key, permission and settings, MUST check each of them, and MUST name each one that could
  not be put back and what the person can do. In that case it MUST NOT say that nothing was changed.
- **FR-004**: "No Claude key is stored" and a request to enter one MUST appear only when the store says that nothing is stored.
- **FR-005**: When the store can't be read, the AI settings, the model panel, the reason why a request can't start and the key test MUST say so, and MUST NOT send anything.
- **FR-006**: No message may contain any part of a key.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 0 of the tested double failures does the message say that nothing was changed.
- **SC-002**: With a store that can't be read, connecting causes 0 writes and 0 deletes in it.
- **SC-003**: With a store that can't be read, 0 of the 4 places that name the key's state say that there is no key or ask for one.
- **SC-004**: The messages of the tested failures show 0 characters of a key (FR-006).
- **SC-005**: Each repaired fault has a planted copy that turns a test red.

## What this feature does not do

- It doesn't repair a key store that refuses; it says so.
- It doesn't change what the "Save key" button does: the person replaces the key there on purpose, and a failed save leaves the old one.
- The key ring's commands are covered by MG-4683, and removing the single key by MG-4823.

## Assumptions

- MG-4683 (the store can say "I can't tell") and MG-4831 are part of the base.
- A key store that refuses a delete usually refuses it again, so trying again at once would not help.
