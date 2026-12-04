# Research: Studio CLI core (MG-662, R6-061)

## R1 Where the logic lives
- Decision: Qt-free static library mg_studio_cli; two hosts (midigenesis_ws with the SQLite store, midigenesis_studio_core in memory).
- Rationale: the core-only presets do not build Qt targets (review finding N1); the command table, envelope and exit codes must be one object.
- Alternatives: extend `midigenesis` (rejected: must link only mg_core, no store); put logic in mg_ws_cli (rejected: not buildable in core presets).

## R2 Dry run on a persistent project
- Decision: byte copy of the database and write-ahead journal into a scratch folder outside the project, opened as the run's store; lock probed before and after the copy (held -> ws.cli.in_use, 7).
- Measured: a read-only SQLite open (needed for `snapshotInto`) changes the project's -shm file, so it cannot meet byte identity.
- Rationale: no record-level copier from SQLite to MemoryWorkspaceStore exists; a store decorator would have to forward ~70 virtual methods; opening the project for writing would change the lock file.
- Alternatives: stage-only dry run (rejected: only covers change.commit); head-only memory copy (rejected: loses branches and base tokens).

## R3 Determinism
- Decision: `--clock` fixes the service clock and the id generator clock; `--seed` seeds splitmix64 feeding the id generator random source; Json dumps sorted keys; output paths not echoed.
- Rationale: RP-169 byte identity; UUIDv7 ids depend only on clock and random bytes.

## R4 Exit-code table
- Decision: one table 0-10, mapping function moved verbatim from ws_cli.cpp into mg_studio_cli; ws delegates.
- Rationale: single source; existing workspace scripts keep codes 0 and 2-7.

## R5 Qt runtime next to the workspace tools
- Decision: windeployqt (shipped with Qt) as a per-configuration custom command with a stamp; warning naming the Qt bin folder when absent.
- Alternatives: copying DLLs by hand (rejected: misses the SQL driver plugin).

## R6 Schema validation in tests
- Decision: a minimal validator for the keywords the schema uses (type, required, properties, additionalProperties, const, enum, items) in the C++ and Python tests.
- Rationale: no third-party validator is vendored; offline.

Sources: Wilson et al. 2014 doi:10.1371/journal.pbio.1001745; Sandve et al. 2013 doi:10.1371/journal.pcbi.1003285.
