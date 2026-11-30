# Contract: capability map and checker CLI

## Map file

`docs/round3/ux/capability-map.md`. The checker reads only table rows whose first cell is a backticked token:

```text
| `actionSave` | action | File > Save | Global | Both | File menu or Ctrl+S | 1 | ... |
```

Header row must be exactly: `| Object | Kind | Current location | Workspace | Level | Discovery path | Steps | Notes |`.

## CLI

`python -I scripts/ux_capability_check.py [--root DIR] [--map FILE]`

- Exit 0, last line `capability map: N mapped, M extracted, 0 orphans, 0 stale, 0 defects` and one line `MG-302 cross-check: ...` (`skipped (no inventory JSON)` or `K inventory names checked`).
- Exit 1 with one `ERROR <kind> <object>: <reason>` line per defect (kinds: orphan, stale, duplicate, field, reach, extractor, inventory).
- Exit 2 unreadable map.

`python -I scripts/ux_gui_inventory.py [--json]` prints the extracted inventory (exit 1 on unknown naming site).
