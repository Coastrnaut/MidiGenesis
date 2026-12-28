# Research: MG-4970

## R1 Deciding "not running"

- **Decision**: a new seam that answers "gone" only on the system's own no-such-process answer.
- **Rationale**: `processStartTime(pid)` returns nothing both for a gone process and for one it may not read (Windows
  `OpenProcess` access denied; `host_info_unavailable.cpp` always), so using it would remove a live process's file.
- **Alternatives**: `processStartTime` (rejected, above); file age (rejected: a guess, and a slow save under load is old).

## R2 When to clear

- **Decision**: at the next save of the same target, before writing.
- **Rationale**: the target's folder is listed once and only that target's names are concerned; no start-up scan.
- **Alternatives**: a folder scan at program start (rejected: touches other targets and costs every start).

## R3 Process id reuse

- **Decision**: a reused id reads as running, so the file stays until a later save. Never removed on a guess.

## R4 Large folders

- **Decision**: one `directory_iterator` per save; names are compared as strings, no file is opened. Measured cost is
  recorded in the T-task log after gate 6 (a folder of 10,000 entries).

## R5 Another computer's temporary file

- **Decision**: a computer mark in the temporary name; only this computer's marked files are cleared (lead 2026-12-26).
- **Rationale**: a process id is only meaningful on the computer that made it. A song folder on a network drive, or a
  synced folder (OneDrive, Dropbox, iCloud), can hold another computer's live temporary file; its id is usually not running
  here and would look abandoned.
- **Alternatives**: local fixed drives only (rejected: synced folders sit on local fixed drives, so another computer's file
  still arrives there); file age (rejected: a guess); the computer's name alone (rejected 2026-12-28: a synced folder joins
  computers of different networks, which can have the same name).
- **Installation id**: Windows `MachineGuid` (registry, 64-bit view), Linux `/etc/machine-id`, macOS `gethostuuid`. Only the
  hash of name and id is written, never the id. A copied disk image has the same id; then the name still differs as a rule.
- **Hash**: FNV-1a 64 (no dependency on the hash library from the platform layer); it only has to be stable, not secret.
