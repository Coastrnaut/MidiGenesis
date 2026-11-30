# Contract: task-analysis document and checker

`python -I scripts/task_analysis_check.py [--doc PATH] [--inventory PATH]`
- Defaults: `docs/round3/ux/task-analysis.md`, `docs/round3/ux/inventory.json`.
- Exit 0 with `OK: 6 journeys, N steps, F failure points, all references resolve`; exit 1 with one `ERROR <journey> <row/node>: <reason>` per defect; exit 2 if a file is unreadable.
- Library: `parse(text) -> dict`, `check(doc, inventory_ids) -> list[str]` (used by the negative test).
- Document format: see data-model.md.
