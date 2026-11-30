# Contract: ux_inventory tool and scripts/ux_inventory.py

## Native tool `ux_inventory`
```
ux_inventory --json OUT.json [--screenshots DIR] [--models-dir DIR]
```
- Builds `MainWindow` with a fresh `QTemporaryDir` for settings/journal/library, `autosaveMs=0`, `audioDevice=false`, in-memory credential store; never calls `exec()`.
- Writes the live part (menus, actions, docks, controls, shortcuts, live dialogs, window) to OUT.json via temp file + rename.
- `--screenshots DIR`: also writes PNGs and `DIR/manifest.json` (fields per data-model, without `location`).
- Exit 0 ok; 1 enumeration error (`ERROR ...` on stderr); 2 usage; 3 path leak detected.

## Script `python -I scripts/ux_inventory.py`
- `generate --tool EXE` : runs tool, merges source scan + gaps + counts, writes `docs/round3/ux/inventory.json` and `inventory.md`.
- `check --tool EXE` : same in memory; exit 1 with `DRIFT <id or file>` lines when different; also reference check of `baseline-review.md` (`UNRESOLVED <id>`).
- `screenshots --tool EXE` : runs the tool under `offscreen` and `windows`; files PNGs by the 200 KB rule; writes `docs/round3/ux/screenshots/manifest.json`.
- Library functions `build(live, src_root)`, `render_md(inv)`, `refs_in(text)`, `check_refs(inv, text)` are imported by the negative test.
