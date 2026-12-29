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
   back, which key is stored instead (the one just entered, or another one), and to enter the key again, and it does not say "Nothing was changed".
2. **Given** no stored key, **When** a later step fails and the new key can't be deleted, **Then** the message says that the new key may still be stored and
   where to remove it.
3. **Given** a stored key, **When** a later step fails and everything is put back, **Then** the message says "Nothing was changed", and the earlier key is stored.
4. **Given** the permission can't be saved, **When** the person connects, **Then** the connection fails, the new key is taken back, and the message names the permission.
   When the store holds neither the new key nor this permission afterwards, the message also says "Nothing was changed".
5. **Given** the permission was saved, **When** a later step fails and the permission can't be withdrawn, **Then** the message says
   that it may have been saved and where to take it back.
6. **Given** a store that takes the new key and still reports a failure, **When** the person connects, **Then** the earlier key is stored again
   (or nothing, if there was none) and the message says "Nothing was changed"; if that can't be done, the message says so as in 1 and 2.
7. **Given** scenario 6 with an earlier key, **When** the store can't be read afterwards, **Then** the message says that it is not known which
   key is stored now.
8. **Given** another window or program stored a different key while this one connects, **When** a later step fails, **Then** that key stays, and the message
   says so.
9. **Given** an earlier key, and another window or program removed the stored key while this one connects, **When** a later step fails, **Then** the earlier
   key is not put back, and the message says so. Without an earlier key the message says "Nothing was changed".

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
5. **Given** a stored value that can't be read, **When** the person removes the key, **Then** the message says that the key was deleted, not that there was none.
6. **Given** a store that deletes nothing and can't be read afterwards, **When** the person removes the key, **Then** the message says that nothing was removed and
   that it is not known whether a key is stored.
7. **Given** a delete that is done but reported as failed, **When** the person removes a key that was there, **Then** the message says that it was deleted.

### Edge Cases

- Storing the new key reports a failure, although the store has taken it: it is undone like a key that was stored.
- The write back reports a failure, but the earlier key is there: nothing is reported as lost.
- Saving the permission reports a failure, although it was saved: this permission is withdrawn like one that was saved, no other one is, and the message says
  "Nothing was changed". If it can't be withdrawn either, the message is the one of story 1, scenario 5 (lead's ruling 490, 2026-12-28, after the outside
  reader's finding; before, it stayed and the message said that it could not be saved).
- The person had allowed Claude for this session only: that permission counts again after a failed connection, unless it was withdrawn meanwhile. While
  it counts, undoing the connection is no withdrawal: no AI request that is running under it is stopped (lead's ruling 493, 2026-12-28).
- The person has a saved permission, and one for this session on top of it (for example for imported music): the connection writes no new permission, so both stay
  as they were, whether the connection fails or not.
- An AI request that starts at the very moment the connection saves its permission, while only a permission for this session counted before: it can be refused as "no
  permission". Nothing is sent; the person can start it again.
- Another window or program stores or removes a key while this one connects: story 1, scenarios 8 and 9. If it put the earlier key back itself, nothing is written
  and the message says "Nothing was changed".
- The settings can't be written back: the message names the settings to check.
- Several things can't be put back: the message names each of them.
- A computer without a supported key store: the texts are as before.
- A test's refused store name (MG-4741): it still counts as "nothing stored".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Connecting MUST NOT store, replace or delete a key when the store can't say whether a key is stored, or can't hand out the stored value.
- **FR-002**: A permission that could not be saved MUST make the connection fail.
- **FR-003**: After a failed connection, also when it was the storing of the new key that was reported as failed, the program MUST put back the earlier key, permission and settings, MUST check each of them (for the key: what the store holds afterwards, not what it
  answered), and MUST name each one that could
  not be put back and what the person can do. In that case it MUST NOT say that nothing was changed.
- **FR-004**: "No Claude key is stored" and a request to enter one MUST appear only when the store says that nothing is stored.
  "No key was stored; nothing to remove" too. After a removal, what the store holds counts, not what it answered. When it deleted nothing and can't be asked, the text MUST say that it is not known.
- **FR-005**: When the store can't be read, the AI settings, the model panel, the reason why a request can't start and the key test MUST say so, and MUST NOT send anything.
- **FR-006**: No message may contain any part of a key.
- **FR-007**: Undoing a connection MUST change the stored key only while the store holds the key of this attempt, or when nothing is stored after a failed storing. A
  different key stays, and one that was removed meanwhile is not put back; the message MUST say which of the two happened. When the store can't be read, the entry
  MUST stay as it is, and the message says that it is not known what is stored.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 0 of the tested double failures does the message say that nothing was changed.
- **SC-002**: With a store that can't be read, connecting causes 0 writes and 0 deletes in it.
- **SC-003**: With a store that can't be read, 0 of the 4 places that name the key's state say that there is no key or ask for one.
- **SC-004**: The messages of the tested failures show 0 characters of a key (FR-006).
- **SC-005**: Each repaired fault has a planted copy that turns a test red.

## What this feature does not do

- It doesn't repair a key store that refuses; it says so.
- It doesn't change what the "Save key" button does: the person replaces the key there on purpose, and a failed save is reported as failed.
- It doesn't protect against a program that ends while it connects (crash, power): the earlier key is only in memory until then, so it can be
  lost without a message. By that time Claude has accepted the new key. At the next start the person sees "A Claude key is stored"; it is the
  new one, with the earlier model and settings or the new ones, depending on the moment. To use the earlier key they enter it again.
- It doesn't change how an old settings file is taken over: that could write its key over a stored one when the store can't be read (repaired by
  MG-4962).
- Undoing looks at the stored key right before it changes it. A key that another program stores between that look and the change can still be replaced or deleted;
  the computer's key stores offer no way to do both in one step.
- When another window stored the same key as this attempt, nobody can tell the two apart: undoing takes it back.
- When storing the new key is reported as failed and another program removes the earlier key at the same moment, nobody can tell this from a store that lost the
  earlier key: undoing writes the earlier key back.
- The key ring's commands are covered by MG-4683, and removing the single key by MG-4823.

## Assumptions

- MG-4683 (the store can say "I can't tell") and MG-4831 are part of the base.
- A key store that refuses a delete usually refuses it again, so trying again at once would not help.
