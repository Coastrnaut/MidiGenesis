# MG-442 Arrangement templates: evidence

Worktree agent run on 2026-11-30, on top of main 9348e79 (MG-437..441 arrange module merged).

## Red phase

- `red-phase-build.log` and `red-phase.log`: the header, `core.arrangement_templates` and the panel test were written
  first; with stub implementations the check built and failed at its first assertion (`all.size() == cat.size()`).

## Build

- `configure.log`, `build-release.log`: full Release build with /W4 /WX after merging main: exit 0, no warnings.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: Qt-free core preset (15/15 targeted core tests passed).

## Release tests

`ctest-release-targeted.log` (106 tests: MG-437..442 core and panel suites, `test_arrangement_templates`,
`test_mcp_arrangement`, workspace/envelope suites, `core.timeline_*`, all `ux.*`, `docs.*`, `research.*`,
`governance.*`): 105 passed; `ux.inventory_drift` failed because the panel adds a `QFileDialog` (legacy "Save
alternative as new song"). The inventory was regenerated with `scripts/ux_inventory.py generate`, and
`ctest-release-ux-rerun.log` shows all 16 `ux.*`/`docs.*` tests passing.

`core.arrangement_templates` (Qt-free):
- Catalog: summaries equal the MG-251 catalog in order; filter oracle (case-insensitive id/name/alias/family) for five
  queries; family restriction partitions the catalog; detail lists every section.
- Adaptation of a four-section fixture to a six-section template: mapping (type, cycling, closest energy), repeats and
  cuts, a per-bar oracle (target bar -> source bar) for every note of every track including role silencing, the long
  note clipped at two different target ends, the verse CC placed three times, chords (7, the chorus chord cut to two
  bars), key continuity (C, D at 6, C at 8, D at 14), tick-0 program changes kept, unique ids with first placements
  keeping theirs, envelope validation, determinism, roles off, whole-song source, empty song.
- Every catalog template x two fixtures validates with exact sections, total bars and unique ids.
- Refusals: unknown, invalid template, varying metre, locks (track, note, section listed; locks kept in place accepted),
  stale preview.
- Workspace (in-memory store): the alternative is branch `template/check_form-<seq>` of kind alternative, author
  `user`, parent = the previewed head, score equal to the adaptation; main token and score unchanged; a second
  creation gets `-2`; stale token, read-only store and locks store nothing (branch count unchanged).
- Legacy file: the open song's path and any existing path are refused (bytes unchanged); a new path loads equal.
- Large fixture: 100,000 notes adapted to the longest catalog template (688 bars) in 73 ms on this machine
  (a measurement, not a performance claim).

`test_arrangement_template_panel` (offscreen): naming scan with no defects; list count equals the catalog; filter and
family narrow it; legacy creation refuses the open file, writes a new file, and leaves the revision token, the song and
the undo depth unchanged; a change after preview re-previews; locked material disables creation and refuses it; attached
mode stores `template/pop-<seq>` (alternative, author `user`) while the main head token stays the same.

## Other checks

- `arch-check.log`: clean. `research-check.log`: S620 registered (S322 and S481 also inform MG-442); research and review
  checks clean. `ux-capability-check.log`: 9 rows added, 0 orphans.

## Spec Kit

- Analyze: 0 critical, 0 high (2 medium, 1 low; F1 fixed in tasks T010).
- Converge: converged, no tasks appended.
- Checklists left unchecked for the lead: requirements.md 0/16, arrangement-templates.md 0/23.

## Limitations

- Adaptation re-arranges existing material only; it does not generate notes or judge musical quality.
- Later tempo changes are dropped (with a notice); songs whose bars differ in length are refused.
- Opening the alternative branch in the studio is left to the branch/version features. The panel is not docked.
- No listening or user evidence is claimed.
