# MG-1412 results (2026-12-21, slot 8, Release, Ninja)

## Tests run (all pass)

- `gui.mgl_editor.context_completion` (offscreen): ten places of one plan (section bars, a range end, harmony bars, a theme
  RHYTHM value, a theme upbeat, anchor bars, a role, a tempo bar, a patch range end, a note LENGTH); exact lists; every one of
  the offered values (more than 60) validates in place; a half-typed `1/8` is replaced whole; FOLLOW TRACK offers the tracks.
- `mgl.validate.conflict_repair_validates` (Qt-free): seven conflict kinds, ten plans; the message names the item, one
  repair, the repaired plan has no error, the first place stays and the later one is repaired; seed variants of the four new
  kinds (24 each) all get a repair that validates; JSON plans get none.
- `core.r6_mgl_fixits` (results.json gains four codes, each 24 seeded, 24 offered, 24 applied clean, 0 new errors) and
  `core.r6_mgl_fixits_no_new_errors`.
- Area suites (206 tests with MG-2218's): `core.mgl_*`, `core.r6_mgl_*`, `test_mgl_*`, `gui.mgl_editor.*`, `mgl.*`,
  `cli.r6_mgl_*` (validate fix JSON goldens unchanged), `mcp.r6_mgl_grammar_tool`, `docs.mgl_grammar_complete*`,
  `governance.r6_mgl_diag_registry_fresh`, `governance.interface_index`, `governance.r6_test_honesty`.

## Planted faults (each removed afterwards; the clean rerun passes)

| Plant | Caught by | Failing line |
|-------|-----------|--------------|
| completion knows only words and roles (`values` always empty) | gui.mgl_editor.context_completion | `contextCompletion() Compared lists have different sizes` |
| a repair that leaves the item (empty edit) | mgl.validate.conflict_repair_validates | `FAIL mgl.parse.duplicate_item: one repair is offered` (and the six other cases) |
| same | core.r6_mgl_fixits_no_new_errors | `fixits_no_new_errors_check` not OK |

## Generated files changed

tests/r6/mgl/fixits/results.json: four new code entries (24/24/24/0 each); no existing entry changed.
