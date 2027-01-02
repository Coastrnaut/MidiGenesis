# Research: MG-4790

> Written for the first design. MG-4496 and MG-4877 on main deliver it in another form: see "State on main" in [spec.md](spec.md). Only the test
> `unreadableFileSurvivesSaveAndClose` in tests/gui/test_recovery_journal_kept.cpp comes from this feature.

## R1. Rename, or leave the file where it is
- **Decision**: rename it.
- **Rationale**: it is then named once instead of at every start, the name is free for a window again, and an older installed version, which
  deletes `recovery.mgj` at a normal close, doesn't find it.
- **Alternatives considered**: MG-4877's state (leave it and name it at each start): safe with this version only.

## R2. When is a file really unreadable
- **Decision**: every reading fault is a passing one, except "too large". A file with a passing fault isn't renamed.
- **Rationale**: a virus scanner or a backup can block a good file for a moment. After a renaming its song would never be offered again.
- **Alternatives considered**: try again for some seconds: it delays the start and decides nothing.

## R3. Two windows, and other programs
- **Decision**: hold the name (MG-4877), read again, then rename.
- **Rationale**: a window writes only into a name that it holds. So nobody can put a new song in the place of the old file between the
  second look and the renaming.
- **Alternatives considered**: a lock file (the first design): a second lock beside the one of MG-4877.

## R4. The renaming call
- **Decision**: `platform::placeNewFile`.
- **Rationale**: it never replaces a file, in one step of the system, and it is what the kept copies of MG-4833 use.
- **Limit**: it writes the file to the disk first, so a write-protected file isn't renamed on every system. It is then named at each start.

## R5. Who else touches these files
`src/workspace/legacy_import.cpp` reads a recovery file that the person names. `MainWindow::checkRecovery` is the only product caller of
`waitingJournals` with the list of unreadable files, and the only caller of `setAsideUnreadable`.
