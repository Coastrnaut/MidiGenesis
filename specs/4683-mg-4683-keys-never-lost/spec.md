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
  entry is still listed.

A lost key has to be created again at the provider, and until someone notices, a run can spend on the wrong key.

This feature builds on MG-4756, which owns the order of the two steps for every change: save the record, then store or delete the
key, and put the record back when that step fails. It also owns the notices about what a killed program leaves behind. Stories 1 and
2 are this feature's own work. Story 3 is shared: that order and those notices (scenarios 1 to 5) come from MG-4756. This feature adds
that a stored key is compared with its entry before it is deleted, that the panel asks before every removal, and the
command when an entry has nothing to compare with, that labels differing only in upper and lower case are one stored key, and that a store which can't answer is not taken for an
empty one (scenarios 6 to 15).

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
- Q: How does a removal know that the stored key is the one of its own entry? → A: Adding or importing a key puts a check value into
  the entry. It can tell whether a key is the same one, but it holds no part of the key. Before deleting, the stored key is
  compared with it. A key that differs or can't be read is kept, and the answer says so.
- Q: And entries made before this feature? → A: They have nothing to compare with. The key under the label is deleted, but only after the
  person agreed: the panel's question says so, and the command does nothing without `--confirm-delete`; both say that the key is deleted for every
  ring on this computer. Keeping it would mean that no older key could be removed any more (lead's ruling, 2026-12-25).
- Q: What if two labels differ only in upper and lower case? → A: On Windows they are one stored key. A new label must differ from every
  label the ring has or had in more than that, on every system. In a ring that already has both, the stored key goes with the last live
  entry of the two.
- Q: Is a stored value that is not a valid Claude key protected too? → A: Yes. It is never replaced.

### Session 2026-12-26

- Q: Does the Keys panel ask before it removes a key whose entry has a check value? → A: Yes, before every removal, by the Delete key or the
  button. The question names the label, and Cancel is the default, because a deleted key can't be brought back (lead's ruling 404). The
  command stays as it is: the person types the label there, and only the case above needs `--confirm-delete`.

### Session 2026-12-28 (join for gate 13)

- Q: MG-4864 already asks before a removal in the Keys panel. Which of the two questions stays? → A: One question: the box of MG-4864 with its
  first two sentences, its buttons `Remove the key` and `Keep the key` (preset; Enter, Esc and closing the window keep the key) and its status
  text `Key k1 was not removed.` This feature adds one paragraph: what happens to the stored key. "Cancel" above means `Keep the key`.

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
7. **Given** the ring has or had `k1`, **When** a key is added as `K1`, **Then** it is refused with the reason and nothing is stored;
   an import passes over such a label and takes the next number.
8. **Given** the refusal of scenario 1, **When** the person reads it, **Then** it says when the old key may be deleted: if no ring uses it.
9. **Given** any add, import, removal or list, **When** its output and the record are read, **Then** they hold no part of a key.
10. **Given** a record from before this feature, **When** it is read, **Then** it loads and works. **Given** a record with a key added by
    this feature, **When** a program from before it reads that record, **Then** that program refuses it and changes nothing.
11. **Given** another key is stored under each of the 64 labels an import may try, **When** a file is imported, **Then** it is refused with `keyring.no_free_label`, and nothing is stored or changed.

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
6. **Given** record 1 lists `k1` for key A, and record 2 has stored B under `k1`, **When** `k1` is removed in record 1, **Then** the
   entry is removed, B is still stored, and the person is told that it was kept.
7. **Given** a record that has both `k1` and `K1`, **When** one is removed, **Then** the stored key stays and the person is told why.
8. **Given** an entry from before the check value, **When** it is removed by command without `--confirm-delete`, or the panel's question is
   answered with `Keep the key`, **Then** nothing is changed and the person has read that the key would be deleted for every ring on this computer.
9. **Given** a store that cannot say, **When** the keys are listed by command or panel, **Then** the list names the labels it could not
   ask about, and does not call their keys missing.
10. **Given** a removed entry `k1` and a damaged value stored under `k1`, **When** the keys are listed by command or panel, **Then** the
    list says that something is still stored under `k1`.
11. **Given** a live entry `k1` and another ring's key stored under `k1`, **When** the keys are listed by command, **Then** the list says that
    the stored key is not the one this ring added.
12. **Given** a ring without keys, **When** the keys are listed by command, **Then** the answer says that keys of a lost or another record are
    not listed.
13. **Given** the store reports a fault for a deletion, **When** it then says that nothing is stored, **Then** the removal is complete.
14. **Given** entries `k1` and `K1` from before the check value, which share one stored key, **When** another program removes `K1` while the
    removal of `k1` is starting, **Then** nothing is removed and the person is asked first, as in scenario 8.
15. **Given** a selected key in the Keys panel, **When** the person presses Delete and then Enter or Esc, or closes the window, **Then** they were asked with the key's
    label, and entry and key are still there. **When** they press Delete and choose `Remove the key`, **Then** that key is removed and no other.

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
  `keyring.label_stored`, the exit code of a refusal, and a message that says to choose another label, and when the old key may be deleted.
  A label that differs from one in the record only in upper and lower case is refused too, a removed entry's included, with
  `keyring.duplicate_label`; an import passes over it.
- **FR-003**: `keys import` MUST pass over labels under which another key is stored and use the next free one. It MUST ask the store about at most
  64 labels for each key; when none of them is free, the import MUST be refused with `keyring.no_free_label` and change nothing.
- **FR-004**: When exactly the given key is already stored under the label, the entry MUST be made without writing to the store,
  and the person MUST be told. `keys import` MUST prefer such a label for that key.
- **FR-005**: When the store cannot say whether a label is in use, nothing MUST be stored or changed; the message says so. This holds for `keys add`,
  the panel and `keys import`. An import with `--dry-run` asks the store the same questions and MUST end with the same refusal, not with a list of labels
  that may not be free.
- **FR-006**: Asking and storing MUST be one step for all MidiGenesis programs in the person's sign-in session, whichever record they use. A
  removal takes the same turn. A program
  that cannot take its turn within 5 seconds MUST refuse.
- **FR-007**: Undoing an add or import MUST delete only keys that this call stored and that are still exactly those keys. A key it
  could not take back MUST be named by its label. When storing fails and the record can't be put back, the message MUST follow the store's
  answer for each label (nothing, this key, another key, can't say). It MUST NOT advise removing an entry whose key may be a good one.
- **FR-008**: A removal MUST write the record first and delete the key only when the new record is in place (MG-4756 FR-006).
- **FR-009**: When the key cannot be deleted, the entry MUST be put back as it was before, and the message MUST name the failed
  step. When it cannot be put back, the message MUST say that the entry is removed and the key is still stored
  (MG-4756 FR-006). A deletion that reported a fault counts as done when the store then says that nothing is stored; a store that only says "nothing deleted" is asked too.
  Before the key is deleted it MUST be compared with the entry's check value. A key that differs or can't be read MUST be kept, and the
  message says so. The key is also kept while another live entry has the same label in other upper and lower case. An entry without
  a check value MUST be removed only after the person agreed to a text that says the key is deleted for every ring on this computer; the
  command refuses with `keyring.confirm_delete` until `--confirm-delete` is given. Whether the person must be asked MUST be decided on the
  record as it is read under the lock, just before the removal. When another program changed it so that the key would now be deleted,
  nothing is removed and the person is asked. The Keys panel MUST ask before every removal, MUST name the label in the question, and
  `Keep the key` MUST be the default answer; Enter, Esc and closing the window MUST remove nothing. Every answer of a
  removal says whether the key was deleted, and that this holds for every ring on the computer.
- **FR-010**: `keys list` and the Keys panel MUST show when anything is still stored under the label of a removed entry, a damaged
  value included. When the store can't say, they MUST say that, with the labels. `keys list` MUST also name a live entry under which
  another key is stored; for an empty ring it MUST say that keys of a lost or another record are not listed.
- **FR-011**: No message, record or log MUST hold any part of a key. The record gets one new field per
  entry, `key_mark`, written only for keys added from now on. Records without it still load. An older program refuses a record with it
  and changes nothing, as with the provider terms of MG-3528.

### Key Entities

- **Stored key**: a key in the person's key store under a label.
- **Check value** (`key_mark`): tells whether a stored key is the one the entry was made for; the key can't be worked out from it.
- **Entry**: label, cap, spend, terms, check value and state of a key in a key-ring record.
- **Key-ring record**: the file with the entries; several can exist beside one key store.

## Owner texts

New wording a person can see:

1. `another key is already stored under "k1" on this computer, or one that could not be compared with yours; it was not replaced. Choose another label. If no ring uses the old key, you can delete it in the system's key store; the key you gave was not stored`
2. `the key store could not say whether a key is already stored under "k1"; unlock the key store if it is locked, and try again; the key you gave was not stored` (import: `; nothing was changed`)
3. `try again: another program is changing the key store and did not finish within 5 seconds; nothing was changed`, or `another change to the key store could not be kept out; try again, and if it keeps failing, restart the computer; nothing was changed`
4. `this key was already stored under "k1"; the ring now uses it` (a notice, not an error)
5. `the key given for "k1" is stored but has no entry in the ring, because it could not be deleted again; add the same key as "k1" and then remove it` (replaces text 6 of MG-4756; `may still be stored` when the store cannot say)
6. `a key that is not yours, or could not be compared with it, is stored under "k1"; it was kept` (after an undo)
7. When storing failed and the record could not be put back, one per label (the first replaces MG-4756's text for that case):
   - `"k1" is listed in the ring without its key; remove "k1" and add the key under another label` (only when nothing is stored)
   - `"k1" is listed in the ring and its key is stored`
   - `"k1" is listed in the ring with the key that was already stored before`
   - `"k1" is listed in the ring, but the key stored under it is not yours, or could not be compared with it; do not delete that key`
   - `"k1" is listed in the ring, but the key store could not say whether its key is stored; check studio keys list before you remove it`
8. `a key with the label "k1" is or was in the ring, and some key stores do not tell upper and lower case apart; choose another label`,
   followed by `; the key you gave was not stored`
9. After a removal:
   - `the key stored under "k1" is deleted for every ring on this computer`
   - `the key stored under "k1" was kept, because it is not the one this ring added`
   - `the key stored under "k1" was kept, because it could not be compared with the one this ring added`
   - `the key stored under "k1" was kept, because "K1" in this ring may use the same stored key`
10. In the list: `the key stored under "k1" is not the one this ring added; if you remove "k1", that key is kept`;
    `the key store could not say whether keys are stored under "k1", "k2"`;
    `this ring has no keys; keys that belong to a lost or another key-ring record are not listed here`
11. In the panel's State column: `another program's key is stored under this label`, `the key store could not say whether its key is stored`
12. When the disk did not confirm the record: `...; the key you gave is stored`, import `...; the imported keys are stored`; after a removal `...; ` and the answer of text 9
13. `"k1" is removed from the ring, but its key is still stored on this computer; if no other ring uses it, delete it in the system's key store` (MG-4756's text 7 with the condition added; `may be` when the store cannot say)
14. Before an entry from an older version is removed: `the entry "k1" comes from an older version, so MidiGenesis can't tell whose key is stored under this label. Removing it deletes that key from this computer, also for any other key ring that uses it`; command: `; nothing was changed. To do it, add --confirm-delete`; panel: the same two sentences as the second paragraph of MG-4864's question
15. Before every other removal in the panel, as the second paragraph of MG-4864's question: `This deletes the stored key from this computer, also for any other key ring
    that uses it, and it can't be brought back. The stored key is kept if this ring didn't add it or if another entry uses it.`
16. An import that finds no free label: `no label up to "key-64" is free: another key is stored under each of the 64 labels that were tried, or one that could not be
    compared with yours. Give another --label-prefix; nothing was changed`

The other wording of a failed removal and of leftovers is MG-4756's.

## Success Criteria

### Measurable Outcomes

- **SC-001**: In every tested add, import and undo, all keys stored before the command are stored unchanged after it (100%).
- **SC-002**: In every tested failure of a removal, the key is still stored, or the entry is removed and the key deleted.
- **SC-003**: Of two programs that store different keys under one label at the same moment, exactly one succeeds, in 20 of 20 tries.
- **SC-006**: After Delete and then Enter, Esc or closing the window in the Keys panel, 0 keys and 0 entries are gone.
- **SC-004**: Every planted return to today's behaviour (replace, undo by label, delete first) is found by a named test.
- **SC-005**: Each of the 5 messages for a key that was stored but whose record could not be put back (text 7), and each of the 4 answers
  after a removal (text 9), says for its label whether the key is stored: 9 of 9. An answer of text 9 is also given when the disk didn't confirm the record.

## What this feature proves, and what MG-4756 proves

- **MG-4683 (here)**: user stories 1 and 2; of story 3 scenarios 6 to 15; FR-001 to FR-007; of FR-009 the check value, the question and
  `--confirm-delete`, upper and lower case, what every answer says about the stored key, and that a deletion the store did not confirm is
  asked about; of FR-010 a damaged value, a store that can't say, another key under a live entry and the empty ring; FR-011. Tests: `backlog.mg_4683.store`, `.remove`, `.race`, `.commands`, `deleteAsksAndEnterKeepsTheKey` and the MG-4683 cases at
  the end of `anotherProgramChangesTheRing` in `gui.r6_keys_panel`, and `onlyNotFoundMeansNothingIsStored` in
  `backlog.cap_0014.ac01_keyring_unavailable_no_canary`.
- **MG-4756**: the lock and the fresh record; of story 3 scenarios 1 to 5; FR-008, the rest of FR-009 (record first, put back, the wording)
  and of FR-010 (the notice under a removed entry). Tests: `backlog.mg_4756.*`.

## What is not proven yet

The rule "nothing is replaced" needs a true answer from the store to "is anything stored under this label". That answer has its own code
per store:

| Store | Test of the answer |
|---|---|
| Linux Secret Service, macOS Keychain (studio) | yes, over a pretend keyring: stored, not found, locked, unavailable, failed |
| Windows Credential Manager (studio, and separately the command line) | MG-4831's `real.windows_credential_store`, in the gate and in CI ([amendment 001](amendments/001.md), T019); it passed in gate 14 (MG-1807 run 20261228T230637Z) |
| macOS Keychain (command line) | none; the rule of 2026-12-07 forbids test entries in the person's Keychain |

- All other tests of this feature use a store in memory. They prove the rule, not the Windows answer. Since MG-4831 that also holds
  for `cli.r6_studio_keys`, `cli.r6_studio_keys_redaction`, `cli.r6_studio_keys_import` and `test_credentials_multikey`: they show nothing about the Windows store.
- `real.windows_credential_store` shows, for both Windows stores, "nothing", "a key" and that another key is refused; for the studio's store
  also "a damaged value". Outside the gate and CI it is reported as skipped.
- A fault of the Windows Credential Manager cannot be caused on purpose. That a fault is not taken for "nothing" is read in the code,
  and tested only with the pretend stores.

## What this feature does not do

- **Keys without an entry are not listed.** The keys of a lost record, or of another `--ledger`, stay in the store, and no list shows
  them. A key that an undo could not delete is named once, in that message. Listing the store's own entries would be a new feature.
- **A send compares the key only for entries with a check value.** Since MG-4882 a send refuses an entry whose stored key is not the one
  the ring added. An entry from an older version, without a check value, still sends with whatever key lies under its label.
- **Entries from before the check value**: a removal deletes whatever key lies under the label, after the person agreed to that.
- **An import keeps the ring's turn while it asks the store**: with a slow store another program can be told to try again. That is MG-5146.
- **Other places that delete a key**: Remove key on the AI settings page and in the model panel, and Remove local connection, still delete at
  once. That they ask first, with Cancel as the default, is MG-5182.
- **One sign-in session**: the locks work between programs of one sign-in session of the person (MG-4756 states the same); Windows shows
  the keys in all of them.
- **Two parts of the ledger's scope are left out and have ids of their own**:
  - MG-4880: a program that does not take the work ledger's lock can still write between the last check and the replacement.
  - MG-4881: a paid validation run records a change of key in the key-ring record and in its log, but not in a journal.
- The ledger line says "refuses if it does" for any stored label. The same key again is accepted here instead, see Clarifications.

## Assumptions

- Only MidiGenesis programs write below its own names in the key store; another tool that does so at the same instant is not covered.
- A second record that lists the same key under the same label shares that stored key. Removing it in one record deletes it for
  both, and the answer says so; the other then shows "credential missing".
- The single Claude account key of the studio (not a ring key) has its own path, which already puts the earlier key back.
- MG-4756 is part of the base: the lock, the fresh record and the refusal of stale changes are its work.
- MG-4756 and MG-4683 join together. MG-4756 alone can still say "nothing was changed" after a key was deleted, because it doesn't ask the
  key store again when the store reports a fault (lead's ruling, 2026-12-26).
- MG-4874 builds on this feature. There a missing key-ring record counts as lost while a key is stored (lead's ruling, 2026-12-26). Here such a
  record is still read as an empty ring, and the list says so.
- Tests use a key store in memory and records in their own folder. The exception is T019, shown by MG-4831's `real.windows_credential_store`:
  entries below `MidiGenesis/test/real-store/` in the Windows Credential Manager, removed at the end, run only by the gate and CI.
