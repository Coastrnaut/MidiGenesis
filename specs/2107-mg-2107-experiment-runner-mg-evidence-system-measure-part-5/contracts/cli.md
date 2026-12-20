# Contract: studio lock add --kind region --scope (MG-2107)

`studio lock add --kind region [--scope section|track|chord|note|range] (--section LABEL | --start-bar A --end-bar B)
[--tracks IDS] --reason TEXT --input SONG (--base-revision R | --dry-run) [--json]`

- range (default): unchanged behaviour.
- section: needs `--section LABEL`; `--start-bar`, `--end-bar` or `--tracks` are refused.
- track, note: need `--start-bar`, `--end-bar` and `--tracks`.
- chord: needs `--start-bar`, `--end-bar`; `--tracks` refused.
- Refusals use the existing lock error (exit 2 usage or the region.* code text, as today), nothing committed.
- `studio lock remove --kind region --lock ID`: unchanged.
- The catalogue parameter schema gains `scope` (enum) and `section` is documented for region locks.

## Parity map

`lock add`, `lock remove`: kind seam, seam `arrange::addRegionLock` / `arrange::removeRegionLock`, cli hop
studio_edit.cpp, gui hop src/gui/region_lock_panel.cpp, golden true.
