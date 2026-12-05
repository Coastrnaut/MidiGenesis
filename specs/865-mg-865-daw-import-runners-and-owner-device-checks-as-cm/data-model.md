# Data model: owner CMake scripts

## Owner CMake script
- Fields: name (`reaper_import`, `ableton_import`, `gpu_console_check`, `midi_device_check`), options (`-D` values),
  `DRY_RUN` (bool).
- Exit codes: 0 success or dry run, 1 refused/failed, 2 tools not built (pending), 3 refused remote session (GPU),
  4 skipped (DAW absent).
- Final lines: `<name>: DRY RUN OK`, `<name>: DONE ...`, `<name>: SKIPPED (...)`, `REFUSED: ...`.

## Evidence folder
- Path: `<EVIDENCE_ROOT>/<ID>/owner-<yyyyMMddTHHmmssZ>[-n]`; IDs MG-429 (GPU), MG-521 and MG-523 (MIDI, one stamp).
- Content: `console.log`/`midi-device-check.log`, raw logs, `summary.md`; user paths redacted.
- Rule: never reused; a new suffix when the folder exists.

## Live stage record (`ableton-stage.json` in OUT_DIR)
- `target` (redacted), `project` (redacted), `script_home`, `created_remote_parent` (bool), `files` (count).
- `config.json` in the staged folder: `out_dir`, `modes[]`, `files[]` (sorted), `browser_root` =
  `current_project`, `browser_path` = [].

## Parity case
- `case`, `old` {exit, defects, defects_digest}, `new` {same}; defects = `ERROR` lines (sorted, script file name
  normalised to its role for the gpu/midi/doc rules).

## State transitions (Live run)
- none -> staged (stage) -> done marker present (Live script) -> cleaned (cleanup). Stage refuses when staged.
