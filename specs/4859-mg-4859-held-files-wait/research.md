# Research: MG-4859

## R1. One wait
- **Decision**: MG-5245's `tryWhileHeld`, `renameFolder` and thread limits. This feature adds only a scope for what a person started and waits for: 5 s, on
  the window's thread 1 s.
- **Alternatives considered**: the wait of the old branch, with events of the window running during a save. MG-5245 decided against long waits on the
  window's thread; two waits side by side would have two sets of limits.

## R2. Why a song file can't be read
- **Decision**: only after the database engine said that it can't read the file: ask the system for the first byte, with every sharing right.
- **Rationale**: the engine reports many causes with one code. Windows has own numbers for files that are only online. A song that another window of this
  program has open isn't in the way, because the engine shares everything.
- **Alternatives considered**: the file's attributes. They say "online only" also for a file that can be fetched right now.
- **Limitation**: not done on Linux and macOS, where closing such a read could drop this program's own locks on the song.

## R3. Held against writing
- **Decision**: a program that wants to write asks for the right to write, too.
- **Rationale**: a scanner often lets others read. The engine then opens the file read-only by itself, and the first write fails with a text about
  permissions.

## R4. What isn't a hold
- **Decision**: "access denied" on the song file isn't called held.
- **Rationale**: it is the answer for a missing right, which waiting doesn't mend.
