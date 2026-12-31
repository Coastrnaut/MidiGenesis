# Research: MG-4877

- **Decision**: a lock of the system per file, held for the life of the window (MG-4496 has it). **Rationale**: the system gives it back after a crash or a kill. **Alternative**: a file with the program's number; it is stale after a crash, and numbers are used again.
- **Decision**: the names `recovery.mgj`, then `recovery-2.mgj` to `recovery-99.mgj`. **Rationale**: MG-1632 uses them after "No", and MG-4496 offers them at a later start.
- **Decision** (2026-12-29): one offer for each start stays, as ruling 511 says. **Rationale**: the other files are named and stay. **Alternative**: one question for each file (the first version of this feature); it needs new words and brings back nothing that a second start doesn't.
- **Decision** (2026-12-29): the autosave waits while the question is open. **Alternative**: write into a new file at once and delete it after a restore; more files for a minute at most.
- **Open**: an older version that is open at the same time, and two sign-in sessions of one person on Windows, aren't kept apart.
