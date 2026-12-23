# Quickstart: MG-4113

Build (when a build is assigned): `mg_qt_tests` target `test_mg4113_save_check` (and `midigenesis_ws`).

Run: `ctest --preset agent-ninja-release -R "^backlog\.mg4113\."`

- `backlog.mg4113.ac01_check_does_not_grow`: 1 and 200 versions; both studio writes stored; N200 <= 1.2 x N1.
- `backlog.mg4113.ac02_damaged_older_still_named`: older version damaged; `health` exit 5 naming it; the studio write
  stored.
- `backlog.mg4113.ac03_damaged_newest_refused`: newest damaged; the studio write refused `ws.health.corrupt`; bytes
  unchanged.

Planted fault: `checkWriteScope` also calls the whole-history `integrityProblems()` and adds every blob it re-hashes to
the count (env `MG_PLANT_MG4113`); ac01 fails (N200 far above 1.2 x N1) and ac02 fails (the write is refused).

Neighbours: `^test_ws_cli$`, `^test_fault_corruption$`, `^core\.workspace_health`, `^cli\.r6_studio_edit$`.
