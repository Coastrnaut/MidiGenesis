# Feature Specification: No program silently undoes another's change to the key ring

**Feature Branch**: `feat/mg-4756-key-ring-lock` (ledger id MG-4756)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4756, a money fix: every change to the Claude key-ring record is made on a fresh copy under a lock, so that no
program silently undoes another's key, cap, terms, removal or spend; a refused change leaves no credential without an entry
and no entry without its credential unless the person is told; the Keys panel shows the fresh state after a change.

## Background (facts at integ/rolling 9c3edf840f)

The key ring has two halves: a **record** (one file: labels, caps, spend, reservations, terms, the active key, the rollover log;
never key text) and a **credential** per label in the system's secure store.

Each program reads the whole record, changes its copy and writes the whole copy back. There is no lock and no comparison. What
another program saved between the read and the write is lost, and neither program says so. A lowered cap can come back, a
removed key can become live again, and spend can go down.

| Writer | Fault today |
|---|---|
| `studio keys add` | yes, and the gap lasts as long as the person needs to type the key |
| `studio keys caps`, `terms`, `remove`, `import` | yes, short gap (`import` checks the store for every key in it) |
| Keys panel: add, remove, set cap | yes, short gap (the panel reads the record again at each click) |
| Paid session on the key ring (used by the real-validation tool) | yes, the gap is the whole session: the record is read once at the start and every reservation and cost writes the whole old copy |

A second fault: `keys remove` deletes the credential first. If the record then cannot be written, it says "nothing was
changed", which is not true.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (reversible).

- Q: In which order does a removal touch the two halves? → A: As every change: check, save the record, then store or delete the credential, all under the lock; when the credential step fails, the record is put back. A program that dies in between leaves something `keys list` and the panel show: after an add an entry "credential missing", after a removal the notice that a key is still stored under a removed entry. (Changed after the outside reading; before, the credential came first.)
- Q: Is a change refused when the record changed at all meanwhile, or only when the change no longer applies? → A: Only when it no longer applies. Refusing on any difference would make people type the key again for nothing.
- Q: What happens when a cost cannot be booked because the lock is busy? → A: As for any booking that cannot be written today: the worst case stays reserved in the record, the session says so and sends nothing more. A busy lock before a request stops the run too: that request is not sent, the session says so, and nothing is lost. (Changed 2026-12-28 for the join of gate 13, see below; before, only that request was refused.)
- Q: What does a paid session do when a booking is in place but the disk did not confirm it? → A: It says that the cost is booked and stops, because the next change could be lost the same way. A reservation that is not confirmed sends nothing; it stays reserved, and the message names the amount and the key.
- Q: Is the real-validation tool, which keeps a paid session on the ring, in scope? → A: Yes. It is the only program that opens such a session today, so without it the largest gap would stay.
- Q: How long is a short wait? → A: 5 seconds for every writer (the window waits 2 seconds since the join of 2026-12-28). A change holds the lock for milliseconds; the time covers a slow disk or a virus scanner.

### Session 2026-12-28 (join for gate 13)

- Q: MG-5239 locks the same record for the commands, the window and the paid client. Which lock stays? → A: MG-5239's, because two locks would not exclude each other. This feature's shared operation takes that lock, and its own lock name and first two sentences of text 1 are gone. The code `keyring.ledger_busy` stays; a lock that can't be made is `keyring.lock_failed`.
- Q: How long does the window wait? → A: 2 seconds, as MG-5239 has it, because the window stands still meanwhile. Every other writer waits 5 seconds.
- Q: How does the paid client change the record? → A: Its session follows the file (MG-5239): it holds the lock while it reads the record again, decides, changes and saves. The record's guard against lowered spend is then the comparison of MG-5239 (`keyring.ledger_changed`), and a busy lock before a request stops the run.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Two programs change the key ring and both changes stay (Priority: P1)

A person adds a key in one window and takes their time to paste it. Meanwhile another window, or a running paid session, changes
the ring. When the paste arrives, the new key is added to the ring as it is now.

**Why this priority**: caps limit what can be spent. A lowered cap that comes back is a money fault.

**Independent Test**: while `keys add` waits for its input, run another change on the same record; then finish the add.

**Acceptance Scenarios**:

1. **Given** `keys add k2` is waiting for the key, **When** another command adds `k3` and the key then arrives, **Then** the record
   holds `k2` and `k3`, each with its credential.
2. **Given** the same wait, **When** another command lowers the cap of `k1` from 200 to 50 US dollars, **Then** after the add the
   cap of `k1` is 50.
3. **Given** the same wait, **When** another command records terms for `k1`, or removes `k1`, **Then** after the add the terms are
   there, or `k1` is still removed.
4. **Given** another program is in the middle of its own change, **When** any of the writers in the table above makes its change,
   **Then** it waits for the other to finish and both changes are in the record.
5. **Given** several separate programs that each make many changes to one record at the same time, **When** all have ended,
   **Then** every change that was reported as made is in the record.
6. **Given** a paid session is waiting for the answer to a request it sent, **When** another command changes the ring, **Then** that
   command does not have to wait for the answer, and its change is in the record.
7. **Given** a record written by the version before this feature, **When** it is saved again with the same content, **Then** the file is
   the same byte for byte.

---

### User Story 2 - Recorded spend never goes down (Priority: P1)

A paid session reserves and books cost on the ring while a person changes the ring, or while a second session runs.

**Why this priority**: the caps are checked against the recorded spend. Lost spend allows spending above a cap.

**Independent Test**: two sessions on one record each book a cost; a cap is lowered between them.

**Acceptance Scenarios**:

1. **Given** two sessions opened on one record, **When** each books 1 US dollar on `k1`, **Then** the record shows 2 US dollars.
2. **Given** an open session, **When** another program lowers the cap of the active key below what the next request can cost,
   **Then** that request is not sent on that key.
3. **Given** an open session, **When** another program removes the active key, **Then** the next request is not sent on that key.
4. **Given** a change that would lower a key's recorded spend, drop a key or bring back a removed key, **When** it is about to be
   saved, **Then** it is refused and the record is unchanged.

---

### User Story 3 - A refused change is said and leaves the two halves together (Priority: P1)

A person adds, imports, changes or removes a key, and it can't be done: the label was taken meanwhile, the file can't be written, or
the secure store refuses. They read why, and what is true now. Entry and credential still belong together; where that could not be
kept, the message names the label.

**Why this priority**: a credential nobody knows about is a security fault; an entry without its credential stops paid work.

**Independent Test**: take the label, remove the key or make the record unwritable while a command waits, then finish it.

**Acceptance Scenarios**:

1. **Given** `keys add k2` is waiting for the key, **When** another command adds `k2` first, **Then** the waiting command is refused
   with the reason, and the first command's credential for `k2` is untouched.
2. **Given** a cap or terms change for `k1`, **When** `k1` was removed meanwhile, **Then** the change is refused with the reason.
3. **Given** an add, import or removal, **When** the record cannot be written, **Then** the secure store is not touched and the message
   says that nothing was changed.
4. **Given** the record is saved, **When** the secure store refuses to store or delete the credential, **Then** the record is put back as
   it was and credentials this command stored are taken back; what could not be put or taken back is named with its label.
5. **Given** the record was replaced but the disk did not confirm it, **When** the change ends, **Then** the credential step is done
   all the same and the message says that the change is in place, also when the record cannot be read at that moment.
6. **Given** another program holds the lock and does not finish, **When** a change waits 5 seconds, **Then** it is refused, says so,
   and has changed nothing in the record or the secure store.
7. **Given** a program was killed while it held the lock, **When** another program makes a change, **Then** it is not blocked.
8. **Given** a program was killed between saving the record and storing or deleting the credential, **When** the keys are listed by
   command or panel, **Then** the entry is shown as "credential missing" (add, import), or the list says that a key is still stored
   under the removed entry (removal).
9. **Given** a change that is refused or fails for any reason above, **When** its message, the record and the names of the locks are
   read, **Then** none of them holds any part of a key.
10. **Given** a paid session, **When** the disk does not confirm a booked cost, **Then** the session says that the cost is booked and
   stops; **When** it does not confirm a reservation, **Then** nothing is sent and the message names the amount that stays reserved.

---

### User Story 4 - The Keys panel shows what is there now (Priority: P2)

A person leaves the Keys panel open while a command or a paid session changes the ring. After their next action in the panel, done
or refused, the table shows the ring as it is now.

**Why this priority**: an old table misleads, but it can't undo anything: story 1 already makes each change on the fresh record.

**Independent Test**: open the panel, change the record from outside, then act in the panel.

**Acceptance Scenarios**:

1. **Given** an open panel, **When** another program added `k3` and the person sets a cap for `k1`, **Then** the table shows `k3`
   and the new cap.
2. **Given** an open panel that still lists `k1` as usable, **When** another program removed `k1` and the person sets its cap,
   **Then** the panel says why it was refused and the table shows `k1` as removed.

### Edge Cases

- The same key is added in two windows under two labels: both stay, as today (only `import` looks for duplicates).
- `import` picks its free labels and looks for duplicates on the record as it is when it saves, not as it was when it started.
- `--dry-run` changes nothing and takes no lock.
- A missing record is an empty ring. A damaged record is refused and never reset, also when it became damaged during the wait.
- Two ways to write the folder of one record use the same lock. A link that is the record file itself is not resolved.
- A record that is deleted from outside while a person types is an empty ring, as at any other time; the add then starts a new record.
- A change started from inside another change of the same program is refused at once as busy, never nested.
- A cost that cannot be booked keeps its worst case reserved and stops further paid requests of that session, as today.
- A program that dies between saving and storing leaves the key listed as "credential missing"; removing the entry works. One that dies
  between saving and deleting leaves a stored key, which `keys list` and the panel name under the removed entry.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every program that changes the key-ring record MUST take the record's lock, read the record again, apply one change to that
  fresh copy, check the ring's rules, save atomically and release the lock. This covers `studio keys add`, `remove`, `caps`, `terms` and
  `import`, the three actions of the Keys panel, and every write of a paid session on the key ring. All of them MUST use one shared
  operation for these steps, except a paid session that follows the file: it does them itself, under the same lock (MG-5239).
- **FR-002**: The lock MUST NOT be held while a person types, pastes or is asked something, nor while a request is sent.
- **FR-003**: A change MUST be refused, with the record unchanged, when it would lower a key's recorded spend, drop a key or a
  rollover entry, or make a removed key live again. A key's reservation may only go down when a cost is settled.
- **FR-004**: Before each request a paid session MUST decide on the fresh record which key the request uses and whether it fits the caps,
  never on what it read earlier. Once a session has stopped, it MUST send nothing more.
- **FR-005**: When the change no longer applies (label taken, key removed, ring full), it MUST be refused with the reason before the
  secure store is touched. `keys add` and the panel's add MUST then also say that the given key was not stored.
- **FR-006**: The credential MUST be stored or deleted while the lock is held, after the changed record was saved. When that fails, the
  record MUST be put back as it was and credentials stored by this change MUST be taken back. What cannot be put or taken back MUST be
  named with its label and what to do. A failed change MUST NOT say "nothing was changed" when something was. A stored credential
  without an entry, or an entry without its credential, that a killed program leaves MUST be shown by `keys list` and the panel.
- **FR-007**: When the new record is in place although saving reported a fault, the change MUST be completed, a stored credential MUST
  NOT be deleted, and the message MUST say that the change is in place (code `keyring.ledger_unconfirmed`). A paid session MUST then
  say that a cost is booked, never that it could not be recorded, and stop; an unconfirmed reservation MUST stay reserved, MUST send
  nothing, and its amount and key MUST be named.
- **FR-008**: A lock that is not free within 5 seconds (2 seconds in the window) MUST lead to a refusal with the code `keyring.ledger_busy` (exit code of an
  input/output failure) that says nothing was changed. A lock whose holder ended or was killed MUST NOT block.
- **FR-009**: The Keys panel MUST show the record as it is on disk after every action, refused actions included.
- **FR-010**: The record's format and bytes for the same content MUST stay the same. No message, record or lock name holds key text.

### Owner texts (wait for the owner's yes)

Text 6, the add/import form of text 7, and the removal form of text 7 are replaced by MG-4683's texts 5, 7 and 13.

1. Busy lock: `another program is using the key list; nothing was changed. Try again`. A lock that can't be made:
   `the lock of the key list could not be made on this computer; nothing was changed`. Both are MG-5239's words. From inside another change:
   `the key ring is already being changed by this program; nothing was changed`.
   Before a request of a paid run, a busy lock or one that can't be made stops the run, so the text doesn't say "Try again". It is MG-5239's (its contract
   `booking-and-refusals.md`): `Paid Claude work stopped: another program is using the key list. The run was stopped; this request was not sent.`, or
   `Paid Claude work stopped: the lock of the key list could not be made on this computer. The run was stopped; this request was not sent.`
2. `...; the key you gave was not stored` (added to the reason of a refused add)
3. `the change would lower recorded spend or bring back a removed key; nothing was changed`. The same text stands for every loss that this guard finds: also
   a key or an entry of the rollover log that would be missing, and a reservation that would get smaller without a booking. Only a fault in the program can
   cause one of these, so the person has no separate step for each
4. `the change would leave the key ring invalid; nothing was changed`
5. `...; the new key-ring record is in place. Check it with studio keys list`
6. `the credential of "k1" is stored but has no entry in the ring, because it could not be deleted again; add "k1" again and then remove it`
7. When the record could not be put back: `"k1" is listed in the ring without its key; remove "k1" and add the key under another label` (add, import);
   `"k1" is removed from the ring, but its key is still stored on this computer; delete it in the system's key store` (removal)
8. Keys panel: `The key was not added: <reason>`, `The key was not removed: <reason>`, `The cap was not changed: <reason>`; text 5 stands without such a start; state of a removed key: `removed, key still stored`
9. `keys list`: `a key is still stored under "k1", which is removed from this ring; if no other ring uses it, delete it in the system's key store`
10. Paid session: `Paid Claude work stopped: the cost of a request is booked in the key ring, but the disk did not confirm it. Check the disk and start again to continue.`
11. Refused request: `...; nothing was sent`, `...; nothing was changed or sent`, and for an unconfirmed reservation `...; nothing was sent. 2.000000 USD stay reserved on "k1"`;
    after that `an earlier change to the key ring is in place, but the disk did not confirm it; nothing was sent. Start again, so that the ledger is read again`

### Key Entities

- **Key-ring record**: one file; per key its label, cap, spend, reservation, state and terms; the active key; the rollover log.
- **Credential**: the key text of one label in the system's secure store.
- **Lock**: belongs to one record file and one user on one computer; held for one change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With 3 programs making at least 60 changes to one record at the same time, every change reported as made is in the
  record: 0 lost.
- **SC-002**: For each of the 8 command and panel writers and for the paid session, a test in which another program saves in between
  passes with this feature and fails with the old way of saving.
- **SC-003**: In every refusal tested, the labels with a credential equal the live labels in the record, or the message names the
  label that differs.
- **SC-004**: A program waiting on a stuck lock answers within 7 seconds; after the holder is killed the next change needs under
  2 seconds.

## What this feature proves, and what MG-4683 proves

- **MG-4756 (here)**: no program undoes another's change to the record; recorded spend never goes down; record first, then the
  credential, and the way back when a step fails; what a killed program leaves is shown. Tests: `backlog.mg_4756.*`,
  `fullsong.fsa_other_program` and the case `anotherProgramChangesTheRing` of `gui.r6_keys_panel`.
- **MG-4683 (built on this one)**: the secure store itself is asked before a credential is stored, nothing in it is replaced, an undo
  deletes only what the call stored, and a deletion the store did not confirm is asked about. Tests: `backlog.mg_4683.*`.
- Not claimed here: with MG-4756 alone, a credential stored under the same label by another record can still be replaced.

## Assumptions

- MG-4756 and MG-4683 join together. MG-4756 alone can still say "nothing was changed" after a key was deleted, because it doesn't ask the
  key store again when the store reports a fault (lead's ruling, 2026-12-26).
- Every program that writes the record on this computer is of this version. An older program does not take the lock.
- All programs run as the same user in one sign-in session on one computer, with the same temporary folder on Linux and macOS. A second
  session of that user (remote desktop, a background task) and a record on a network share used from two computers have another lock and
  are out of scope.
- A paid session sends one request at a time, so the request uses the key it was reserved on. Requests in parallel through one session
  are not covered.
- When two people set the cap of one key, the later one holds. This is a change on the fresh record, not a lost change.
- Only this record is in scope: not the Claude account key, the budget journal or the spend file.
- Tests use a pretend secure store in memory or in their own temporary folder, and a record in that folder.
