# Feature Specification: A stored Claude key is never lost silently

**Feature Branch**: `feat/mg-4683-keys-never-lost`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4683: "a stored Claude key is never lost silently. Adding or importing asks the key store itself first and never
replaces a key stored under the same label; undoing a failed add or import deletes only what that call stored. Removing writes
the key-ring record first and deletes the stored key after it, and names the step that failed."

## What is wrong today

A Claude key that a person gives to MidiGenesis lives in two places: the key itself in the computer's key store (one per
person), and an entry with label, cap and spend in a key-ring record. There can be several records, because every command
takes another one with `--ledger`, and a record can be lost.

- `keys add`, `keys import` and the Keys panel look for a free label in the record only. When the store already holds a key
  under that label, it is replaced without a word. `keys import` names its keys `key-1`, `key-2`, ... itself, so with a new or
  lost record this happens by default.
- When saving the record then fails, the undo step deletes the key under that label. The earlier key is gone as well.
- `keys remove` deletes the key first and writes the record second. When the second step fails, the key is gone although its
  entry is still listed. (MG-4756 repairs this one.)

A lost key has to be created again at the provider, and until someone notices, a run can spend on the wrong key.

This feature builds on MG-4756, which owns the order of the two steps for every change: save the record, then store or delete the
key, and put the record back when that step fails. It also owns the notices about what a killed program leaves behind. User
story 3 below is therefore met by MG-4756's code; this feature adds only that a store which cannot answer is not taken for an empty
one. Stories 1 and 2 are this feature's own work.

## Clarifications

### Session 2026-12-25

Autonomous run (owner's standing rule: documented defaults for reversible choices).

- Q: The key can't be deleted after the record was written: should the entry stay removed or be put back? → A: Put it back. Then
  the same command can be repeated, and nothing is stored without an entry. If it can't be put back, the message names the leftover.
- Q: The given key is already stored under the given label: refuse, or use it? → A: Use it and say so. This is how a person gets
  back a ring whose record was lost.
- Q: What does an import do with a label under which another key is stored? → A: Use the next number; the result names the label.
- Q: May `keys remove` be repeated for an entry that is already removed, to delete a leftover key? → A: No. The key under that label
  can belong to another record by now. The list shows the notice, and the person decides.
- Q: Is a stored value that is not a valid Claude key protected too? → A: Yes. It is never replaced.

## User Scenarios & Testing

### User Story 1 - Adding a key never replaces another (Priority: P1)

A person adds or imports a key while the key store already holds a key under that label, for example because the record was
lost or another record is in use.

**Why this priority**: the default labels of an import make this the normal case after a lost record, and the loss is silent.

**Independent Test**: a key store that holds key A under `key-1`, and an empty record. Import a file with key B.

**Acceptance Scenarios**:

1. **Given** the store holds A under `k1` and the record has no `k1`, **When** B is added as `k1` by command or panel, **Then**
   it is refused with a reason that names the label and what to do, A is still stored, and the record is unchanged.
2. **Given** the store holds A under `key-1` and an empty record, **When** a file with B is imported, **Then** B gets `key-2`
   and A is still stored under `key-1`.
3. **Given** the store holds A under `k1` and the record has no `k1`, **When** A itself is added as `k1`, **Then** the entry is
   made, nothing is written to the store, and the person is told that the key was already stored.
4. **Given** the store holds A and B under `key-1` and `key-2` and an empty record, **When** a file with B and then A is
   imported, **Then** each gets the label it is already stored under, and the store is unchanged.
5. **Given** the store cannot say whether a label is in use (locked, refused), **When** a key is added or imported, **Then**
   nothing is stored and the person is told that the store could not be asked.
6. **Given** two programs with different records add different keys under the same label at the same moment, **When** both have
   ended, **Then** one key is stored, and the other program was refused.

---

### User Story 2 - Undoing takes back only its own key (Priority: P1)

Storing fails part of the way, for example at the third key of an import.

**Why this priority**: today the undo deletes a key that was there before the command.

**Independent Test**: a store with an earlier key that refuses a later one; add and import.

**Acceptance Scenarios**:

1. **Given** the record cannot be written, **When** a key is added or imported, **Then** the store is not touched.
2. **Given** A is already stored as `key-1`, **When** a file with A and B is imported and the store refuses B, **Then** A is still
   stored afterwards.
3. **Given** an import of three keys in which the store refuses the third, **When** it ends, **Then** the first two are taken out
   again, and keys stored before the import are unchanged.
4. **Given** another program changed the key under the label after this call stored its own, **When** this call is undone,
   **Then** the other program's key stays.

---

### User Story 3 - Removing never loses the key without its entry (Priority: P1)

A person removes a key and one of the two steps fails.

**Why this priority**: a failed command today says that nothing was changed although the key is gone.

**Independent Test**: a record that cannot be written, then a store that refuses to delete; remove by command and panel.

**Acceptance Scenarios**:

1. **Given** the record cannot be written, **When** a key is removed, **Then** the key is still stored, the entry is still live,
   and the message says that the record could not be written and nothing was changed.
2. **Given** the store refuses to delete, **When** a key is removed, **Then** the entry is put back as it was, the key is still
   stored, and the message says that the key could not be deleted and the entry is still in the ring.
3. **Given** the store refuses to delete and the entry cannot be put back, **When** a key is removed, **Then** the message says
   that the entry is removed and that the key is still stored.
4. **Given** both steps work, **When** a key is removed, **Then** entry and key are gone as before.
5. **Given** a program ended between the two steps, **When** the keys are listed by command or panel, **Then** the removed entry
   is shown with the notice that a key is still stored under its label.

### Edge Cases

- The store holds something under the label that is not a Claude key: it is not replaced either.
- The key given differs from the stored one only in surrounding spaces: it is the same key.
- The store reports a fault although it stored the key: the key is taken out again when it is exactly the one just given.
- The store reports a fault although it deleted the key: when it then says that nothing is stored, the removal is complete.
- The new record is in place although the disk did not confirm it: the removal goes on, and the message says that the record
  should be checked, as in MG-4756.
- A dry run asks the store and changes nothing.

## Requirements

### Functional Requirements

- **FR-001**: Before a key is stored, the key store itself MUST be asked whether it holds anything under that label. When it does,
  the key there MUST NOT be replaced.
- **FR-002**: `keys add` and the Keys panel MUST refuse a label under which another key is stored, with the code
  `keyring.label_stored`, the exit code of a refusal, and a message that says to choose another label or delete the old key.
- **FR-003**: `keys import` MUST pass over labels under which another key is stored and use the next free one.
- **FR-004**: When exactly the given key is already stored under the label, the entry MUST be made without writing to the store,
  and the person MUST be told. `keys import` MUST prefer such a label for that key.
- **FR-005**: When the store cannot say whether a label is in use, nothing MUST be stored or changed; the message says so.
- **FR-006**: Asking and storing MUST be one step for all MidiGenesis programs of the person, whichever record they use. A program
  that cannot take its turn within 5 seconds MUST refuse.
- **FR-007**: Undoing an add or import MUST delete only keys that this call stored and that are still exactly those keys. A key it
  could not take back MUST be named by its label.
- **FR-008**: A removal MUST write the record first and delete the key only when the new record is in place (MG-4756 FR-006).
- **FR-009**: When the key cannot be deleted, the entry MUST be put back as it was before, and the message MUST name the failed
  step. When it cannot be put back, the message MUST say that the entry is removed and the key is still stored
  (MG-4756 FR-006). A deletion that reported a fault counts as done when the store then says that nothing is stored; a store that only says "nothing deleted" is asked too.
- **FR-010**: `keys list` and the Keys panel MUST show when anything is still stored under the label of a removed entry, a damaged
  value included.
- **FR-011**: No message, record or log MUST hold any part of a key. The record's format MUST stay the same.

### Key Entities

- **Stored key**: a key in the person's key store under a label.
- **Entry**: label, cap, spend, terms and state of a key in a key-ring record.
- **Key-ring record**: the file with the entries; several can exist beside one key store.

## Owner texts

New wording a person can see:

1. `another key is already stored under "k1" on this computer; it was not replaced. Choose another label, or delete the old key first; the key you gave was not stored`
2. `the key store could not say whether a key is already stored under "k1"; the key you gave was not stored` (import: `; nothing was changed`)
3. `try again: another program is storing a key and did not finish within 5 seconds; nothing was changed`
4. `this key was already stored under "k1"; the ring now uses it` (a notice, not an error)
5. `the key given for "k1" is stored but has no entry in the ring, because it could not be deleted again; add the same key as "k1" and then remove it` (replaces text 6 of MG-4756; `may still be stored` when the store cannot say)

The wording of a failed removal and of leftovers is MG-4756's (its texts 7 to 9).

## Success Criteria

### Measurable Outcomes

- **SC-001**: In every tested add, import and undo, all keys stored before the command are stored unchanged after it (100%).
- **SC-002**: In every tested failure of a removal, the key is still stored, or the entry is removed and the key deleted.
- **SC-003**: Of two programs that store different keys under one label at the same moment, exactly one succeeds, in 20 of 20 tries.
- **SC-004**: Every planted return to today's behaviour (replace, undo by label, delete first) is found by a named test.
- **SC-005**: A person who sees one of the messages can tell from it whether the key is stored and whether it is in the ring.

## What this feature proves, and what MG-4756 proves

- **MG-4683 (here)**: user stories 1 and 2, and FR-001 to FR-007; of FR-009 only that a deletion the store did not confirm is asked about;
  of FR-010 only that a damaged value counts. Tests: `backlog.mg_4683.store`, `.remove`, `.race`, `.commands`, the MG-4683 cases at
  the end of `anotherProgramChangesTheRing` in `gui.r6_keys_panel`, and `onlyNotFoundMeansNothingIsStored` in
  `backlog.cap_0014.ac01_keyring_unavailable_no_canary`.
- **MG-4756**: the lock and the fresh record, FR-008, the rest of FR-009 (record first, put back, the wording) and of FR-010 (the
  notices). Tests: `backlog.mg_4756.*`.

## What is not proven yet

The rule "nothing is replaced" needs a true answer from the store to "is anything stored under this label". That answer has its own code
per store:

| Store | Test of the answer |
|---|---|
| Linux Secret Service, macOS Keychain (studio) | yes, over a pretend keyring: stored, not found, locked, unavailable, failed |
| Windows Credential Manager (studio, and separately the command line) | **none has run yet**. T019 adds them |
| macOS Keychain (command line) | none; the rule of 2026-12-07 forbids test entries in the person's Keychain |

- All other tests of this feature use a store in memory. They prove the rule, not the Windows answer. MG-4831 (a store in memory) does
  not change that.
- Without T019 the gate shows one thing only: the command line's Windows store answers "nothing is stored" for a new label, because
  `cli.r6_studio_keys`, `cli.r6_studio_keys_redaction` and `cli.r6_studio_keys_import` add keys below `MidiGenesis/test/<random>`. It
  shows nothing about "something is stored", and nothing at all about the studio's Windows store.
- With T019 the gate shows, for both Windows stores, "nothing", "a key" and that another key is refused; for the studio's store
  also "a damaged value".
- A fault of the Windows Credential Manager cannot be caused on purpose. That a fault is not taken for "nothing" is read in the code,
  and tested only with the pretend stores.

## Assumptions

- Only MidiGenesis programs write below its own names in the key store; another tool that does so at the same instant is not covered.
- A second record that lists the same key under the same label shares that stored key. Removing it in one record deletes it for
  both; the other then shows "credential missing", as today.
- The single Claude account key of the studio (not a ring key) has its own path, which already puts the earlier key back.
- MG-4756 is part of the base: the lock, the fresh record and the refusal of stale changes are its work.
- Tests use a key store in memory and records in their own folder. The exception is T019: entries below `MidiGenesis/test/<random>` in the
  Windows Credential Manager, removed at the end, run only by the gate.
