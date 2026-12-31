# Quickstart: MG-4758

Targets: `mg_core_tests`, `midigenesis`.

```text
ctest --preset agent-ninja-release -R "^(core.from_cell_undo|cli.factory_from_cell)$"
```

Expected: both pass; `core.from_cell_undo` prints `from_cell_undo_check: OK`. The cases are listed in [contracts/from-cell-undo.md](contracts/from-cell-undo.md).
