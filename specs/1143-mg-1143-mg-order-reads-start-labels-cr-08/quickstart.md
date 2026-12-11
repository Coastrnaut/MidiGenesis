# Quickstart: validating MG-1143

Prerequisite: a Release build with `mg_ledger` (`build/windows-msvc/Release/mg_ledger.exe` or the agent Ninja tree).

1. Planted cases: `ctest --preset windows-msvc-release -R "^governance\.mg_order_start_labels$"` passes. It runs every
   planted root under `tests/ledger_cpp/start_labels/` and the real checkout (see [the contract](contracts/backlog-recordable.md)).
2. Default run on the real checkout: `mg_ledger backlog --recordable` prints `open labels: PRE` and no id labelled X06 or
   T6 under `recordable:`.
3. Opened label: `mg_ledger backlog --recordable --open-labels PRE,X06` moves graph-closed X06 ids to `recordable:` and
   keeps T6 ids under `held:`.
4. Determinism: two runs of step 2 redirected to files compare equal (`cmake -E compare_files`).
5. Page unchanged: `ctest --preset windows-msvc-release -R "^governance\.backlog_view$"` still passes.
