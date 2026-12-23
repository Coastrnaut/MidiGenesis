# Research: A withdrawn consent never comes back by itself (MG-4365)

Read on 2026-12-23 at base 02ccc5a8ff. Nothing was run; every fault is "read, not reproduced". Task T001 reproduces them first.

## 1. How the old state comes back

- `ConsentStoreFile::update` (`src/workspace/consent_store.cpp:318`): lock, load, change, write a temporary file, rename. Nothing looks at the lock
  again after the load. The rename itself is retried for up to 5 s.
- `StoreLock` (`:180-225`): a lock file older than 60 s is removed by whoever comes next. The file holds only the number of the process. The
  destructor removes the file by its path.
- `CliStudioRoute::save` (`src/qt/cli_studio_route.cpp:180`) writes the whole state in memory. It is called by `choose`, `setSettings`, `setProgram`,
  `recordConsent` and with each counted send. `load` runs once. `hasConsent` (`:423`) asks only the memory.

## 2. A record of its own

- **Decision**: one file per withdrawal, numbered, only added.
- **Rationale**: whatever an old state writes, it can't reach the record. No lock is needed, so a hanging program can't block a withdrawal. The same
  record serves all five kinds of consent, though they lie in four kinds of files.
- **Alternatives considered**:
  - *Only a better lock.* A look at the lock and the rename are two steps; a program can sleep between them. It also does not help the Claude Code
    file, which has no lock.
  - *A counter in the shared file, compared before writing.* The same two steps.
  - *A lock held open by the system.* It ends with the program and has no age. But a sleeping program would then block every withdrawal, and network
    folders differ.
  - *One file to which lines are added.* Two programs can mix or cut lines; `appendDurable` is not safe between programs.
  - *Times instead of numbers.* A clock can be set back; two events can have the same time.

## 3. Naming a file only once

`platform::placeNewFile` (`include/midigenesis/core/platform.h:150`) gives a finished file its name in one step only when the name is free, on all
three systems. On a disk that can't, it answers `io.no_exclusive_rename`. **Decision**: then create the file under its name only if it is new, and
fill it. A crash between leaves an empty entry, and that covers everything before it. The careful side.

## 4. The program's own undo

`StudioConnectCommitPort::rollback` (`src/qt/claude_connect_service.cpp:206`) calls the same function as the button. **Decision**: it gets a function
of its own that removes the entry it made and writes no withdrawal. Otherwise a failed connection would take back the songs' consents of the AI verbs
with that model.

## 5. Who reads consents today

| Reader | Place |
|---|---|
| window, all provider ways | `ConsentStore::grantFor`, `ConsentGatedProvider::send` (`src/qt/consent.cpp`) |
| command line | `src/cli/studio/studio_provider.cpp:186,756,790,830`, `studio_critique.cpp:200`, `studio_critique_s5a.cpp:138` |
| AI verbs | `ApiVerbRoute::consentCovers` (`src/ai/api_verb_route.cpp:171`) |
| Claude Code | `CliStudioRoute::hasConsent` |
| song batches | `consentStale` (`src/ai/factory/factory_run.cpp:566`), called before each song and after a wait for usage |

**Decision**: the readers of the shared file get the rule through its `load`; the other three ask the record themselves. A test lists the readers, so
a new one can't be missed.

## 6. Growth

One small file per click on a withdraw button. Entries already read are kept in memory; a check lists the folder. No clean-up is planned; removing
entries would open the fault again.
