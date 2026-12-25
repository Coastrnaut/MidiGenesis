# Research: key-ring lock

## Lock

- **Decision**: `platform::NamedProcessLock` with a bounded try loop; its name is a hash of the record's canonical, lower-cased path.
- **Rationale**: the budget journal does the same for money records (`src/ai/budget_journal.cpp`, `LockGuard`, `journalLockName`). The
  system frees the lock when its holder ends (Windows: abandoned mutex; POSIX: flock), so a crash cannot block.
- **Alternatives considered**: a lock file with an age limit (`consent_store.cpp`): a crash blocks until the age is reached and a slow
  holder can be robbed. `ProjectLock`: Qt and meant for whole sessions.

## Fresh copy or refusal on any difference

- **Decision**: apply the change to the fresh copy and refuse only when its own rule refuses.
- **Rationale**: a revision check would refuse an add because another key's spend moved.
- **Alternatives considered**: compare and refuse; merge field by field (the change functions already are that merge).

## Credential step under the lock

- **Decision**: store or delete the credential while the lock is held, after the changed record was saved; put the record back on a fault.
- **Rationale**: outside the lock, two adds of one label could overwrite each other's credential, and the refused one's roll-back would
  delete the winner's. Record first, because a program that dies in between then leaves something the list shows, for an add as well as
  for a removal, and because a save that fails has touched no credential.
- **Alternatives considered**: credential first, then the record (a killed add leaves a credential nobody sees); store first, then lock (today's order); a pending mark in the record (format change).

## Windows mutex and the same thread

- **Decision**: a per-thread flag refuses an update started inside an update.
- **Rationale**: a Windows mutex is recursive for its thread, so the inner save would be overwritten by the outer one.

## Two locks for two spend records

The budget journal and the record have separate locks and neither is taken inside the other: `updateKeyRingLedger` calls only the
change, the vault and the file. No deadlock order is needed.
