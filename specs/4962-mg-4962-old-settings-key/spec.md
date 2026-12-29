# Feature Specification: An old settings file never costs a Claude key

**Feature Branch**: `feat/mg-4962-old-settings-key` (ledger id MG-4962)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4962: "taking over an old settings file must never write its key over a stored one when the store can't be read". Found by the
outside reader of MG-4855.

## What is wrong today

An old or hand-made settings file can hold a Claude key as plain text. At each start the studio moves such a key into the computer's key store and
removes it from the file (MG-172). Three things can go wrong:

1. The studio asks for the stored key and gets nothing. It takes that for "no key is stored", although the store may only be locked. Then it writes the
   old key over the one the person uses.
2. The store refuses the old key. The studio removes it from the file all the same. If that was the only copy, it is gone, and nothing on the screen
   says so.

3. The store gives out something that isn't a usable key. The studio takes it for a stored key and removes the usable old key from the file: the person
   has no working key left, and nothing says so.

## Clarifications

### Session 2026-12-25

No person was asked; these defaults were taken and can be changed. The first one was the owner's to decide: on 2026-12-27 the owner chose that the key stays
(decision 471), see [contracts/owner-choice.md](contracts/owner-choice.md).

- Q: What happens to the old key when the store can't take it? → A: It stays in the settings file until a later start can move it. It has been there as
  plain text all along; removing it could destroy the only copy. MG-172 said that it is always erased; this changes that rule for this case only.
- Q: Does the studio try again while it runs? → A: No, at the next start. The person first has to make the store work.
- Q: Is the key in the file used until then? → A: No. Only a stored key or a chosen key file is used, as before.
- Q: What if a stored value is there but can't be read out? → A: It is treated as a stored key: never overwritten. The old key stays in the file, since it may
  be the only one that works.
- Q: What if the store gives out a value that isn't a usable key? → A: The same: nothing is overwritten, the old key stays, and the panel says so. The studio can't
  know what the value is for; saving a key in the panel replaces it. (Added 2026-12-26 after the outside reader's finding.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The stored key is never replaced by an old one (Priority: P1)

A person's settings file still holds an old key. The key store is locked when the studio starts.

**Why this priority**: the person loses the key they use, without having done anything.

**Independent Test**: start with an old key in the file and a store in memory that can't say what it holds.

**Acceptance Scenarios**:

1. **Given** a stored key and a store that can't be read, **When** the studio starts, **Then** nothing is written to the store, and afterwards it holds the
   same key as before.
2. **Given** a stored value that can't be read out, **When** the studio starts, **Then** it is not overwritten.
3. **Given** scenario 1, **When** the studio starts again with a store that can be read, **Then** the stored key stays and the old key is removed from the
   file, as before.

---

### User Story 2 - The old key isn't lost either, and the person is told (Priority: P1)

A person's settings file holds an old key. The key store can't take it when the studio starts: it is locked, refuses the key, or holds something that isn't a
usable key. The person still has the old key afterwards, and the Models panel says where it is and what to do.

**Why this priority**: it can be the only copy.

**Independent Test**: the same start with a store that is empty, refuses the write, or gives out an unusable value.

**Acceptance Scenarios**:

1. **Given** a store that can't be read or refuses the write, **When** the studio starts, **Then** the usable old key stays in the settings file.
2. **Given** scenario 1 and no usable stored key, **When** the person looks at the state of the key in the Models panel, **Then** it says that an older
   key is still in the settings file as plain text, why, and what to do.
3. **Given** scenario 1, **When** the studio starts with a store that works and is empty, **Then** the key is moved, the file no longer holds it, and the
   message is gone.
4. **Given** a value in the file that can't be a Claude key, **When** the studio starts, **Then** it is removed from the file as before, whatever the store does.
5. **Given** a store that gives out a value that isn't a usable key, **When** the studio starts, **Then** the value is not overwritten, the usable old key stays in
   the file, and the Models panel says so and asks for a key.
6. **Given** scenario 5, **When** the person saves a key, or removes the stored value, and starts again, **Then** the store holds the saved key, or the old one, and
   the file holds none.

### Edge Cases

- No key store was given to the take-over: the old key is removed from the file, as before. The studio always gives one, so this can't happen to a person.
- The store reports a refusal but has stored the key: it is still in the file; the next start finds the stored key and cleans the file.
- Several keys in the file and a store that can't be used: all usable ones stay. When the store works again, the first is moved and the others are
  removed, as before.
- A computer whose key store never works: the message is there at each start. The person can remove the line from the file or use a key file.
- The person saves a key in the studio while the old one is still in the file: the message goes away, and the next start removes the old key.
- The key stands under one of the three names from which an old file's model ids and address are taken over (`claude/model`, `llm/model`, `llm/endpoint`), or
  in a model or address field of today: it stays there under its name. It isn't taken over as a model id or an address, no field of the studio shows it, and
  saving the settings with that field empty doesn't remove it. When the person enters another model or address into that very field, it replaces the key, and the
  message goes away unless another old key is still in the file.
- The key stands in a setting that every save writes, such as the workspace, the effort, a limit, the key file or the account: the next save replaces it, without
  moving it to the store. This is a known limit of this feature.
- The person removes the unusable stored value while the studio runs: the store works and holds nothing, so the notice only says what is left to do.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Taking over a settings file MUST write a key to the store only when the store says that nothing is stored under that name.
- **FR-002**: When the store can't say, holds a value that it can't read out or that isn't a usable key, or refuses the write, a usable key MUST stay in the settings file unchanged. Usable
  means that it passes the check that every new Claude key passes.
- **FR-003**: While a usable key stays in the file for that reason and no usable key is stored, the state of the key in the Models panel MUST say so, with the reason and
  the next step.
- **FR-004**: No message and no report line may hold any part of a key. A key that stays in the file is masked in all of the studio's texts like a loaded one.
- **FR-005**: In every other case the result MUST be as before: a usable stored key wins, a moved key and an unusable value leave the file, a second start changes nothing.
- **FR-006**: The privacy guide MUST name the case in which a key stays in the settings file.

### Owner texts

- In the Models panel, below the state of the key: `A Claude key from older settings is still in the settings file as plain text, because the key store could
  not take it. Make the key store work again (for example, unlock it) and start MidiGenesis again, or save a key here. The next start then removes it from the file.`
- The same place, when the store holds something that isn't a usable key: `A Claude key from older settings is still in the settings file as plain text, because
  the stored value was not overwritten. Save a key here, or remove the stored value, and start MidiGenesis again. That start then removes it from the file.`
- The same place, when the store works by now, holds nothing and had not refused the key (new on 2026-12-28, waits for the owner's yes): `A Claude key from older settings is still in the
  settings file as plain text, because the key store could not take it when MidiGenesis started. Start MidiGenesis again, or save a key here. The next start then removes it from the file.`
- In the privacy guide: `If the key store can't be read, refuses the key or holds something that isn't a usable key, a usable key stays in the settings file until a
  later start can move it or finds a usable stored key; the Models panel says so. Nothing stored is overwritten.`

### Key Entities

- **Old key**: a value in the settings file, in the groups of the language model settings, that looks like a key or stands under a name like key or token.
- **Stored key**: what the computer's key store holds for the studio.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the 5 tested faults (can't say with and without a stored key, stored value not readable, stored value not usable, write refused), 0 stored values change and 0 usable keys
  disappear.
- **SC-002**: After a start with a working store that holds a usable key or none, 0 keys are left in the settings file in all 5.
- **SC-003**: Each repaired fault, planted again, turns a named test red.
- **SC-004**: 0 characters of the test keys appear in the messages and report lines.

## Assumptions

- The key was already readable in the file before the studio started; leaving it there reveals nothing new.
- Built on MG-4683 (a store can say "I can't tell") and MG-4855 (the state of the key says that the store can't be read).
- Tests use stores in memory, made-up keys and settings files in a temporary folder.
- Not covered: a computer that stops between writing to the store and saving the file. The next start finds the stored key and cleans the file.
