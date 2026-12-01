# MG-449 Prompt templates: evidence

Worktree agent run on 2026-12-01, on top of the MG-448 commit.

## Red phase

- `red-phase-build.log`, `red-phase.log`: `include/midigenesis/composer/templates.h`, `core.composer_templates` and
  `test_template_panel` were written first; with stubs both built and failed (`core.composer_templates` on the first
  valid template; the panel test on a missing control).

## Build

- `build-targets.log`: the two targets after the implementation (two MSVC shadowing warnings fixed; final build clean).
- `configure.log`, `build-release.log`: full Release build with /W4 /WX, exit 0, no warnings.
- `core-build-debug.log`, `ctest-core-debug.log`: Qt-free core preset; `core.composer_*` 4/4 passed (brief, quick start,
  templates and the registered checks of the module at that time).
- `arch-check.log`: clean.

## Tests

`ctest-release-targeted.log` (77 tests: `core.composer_*`, the three composer panels, the wizard, lead composer and
genre suites, all `governance.*`, `docs.*`, `research.*`, `ux.*`): 76 passed. `governance.workspace_sqlite_oracle`
failed only because the worktree already held the next feature's uncommitted migration file
`src/workspace/schema/0008_prompt_history.sql` (MG-450, not part of this commit); with that file moved aside the test
passed (`ctest-release-oracle-rerun.log`). The UX capability rows and the regenerated UX inventory (new confirmation
dialog) were in place before the run; `scripts/ux_gui_inventory.py` registers the `promptTemplateParam_*` editor family.

`core.composer_templates` (Qt-free): a valid template renders as expected; schema refusals (bad JSON, schema, unknown
field, bad id, bad category, undeclared/malformed placeholders, literal braces, unused parameter, off-range and off-step
defaults, choice default not listed, text limit, duplicate parameter, genre not a preset, body limit, min >= max, a
number field that is not one whole placeholder); hidden characters (U+0007, U+0085, U+00AD, U+200B, U+200E, U+202E,
U+2066, U+2060, U+FEFF, U+E0041 as a surrogate pair, U+E000) refused in body, name and choices; eleven
instruction-override phrases refused in body and choices; artist/work phrases refused; typed-value refusals (range,
step, not a number, choice not listed, length, braces, control, hidden, override, artist, unknown parameter); every one
of the 10 built-in templates passes the scan, renders a valid brief with its defaults whose description equals the
preview, contains no leftover braces, rebuilds exactly from the body and the visible values, and renders
deterministically; ids unique; both categories; genre fields are known presets; category and text filtering.

`test_template_panel` (offscreen): naming scan clean; every control including the generated parameter editors takes
keyboard focus; the list equals the catalogue and narrows by category and text; the preview equals `renderTemplate` for
every template and for edited values; a hidden character typed into a text parameter blanks the preview and refuses
apply; Use template fills the brief panel exactly (description, tempo, genre) and only marks the workspace draft dirty;
no transport activity; a non-empty brief needs confirmation and declining keeps it.

## Spec Kit

- Analyze (`analyze.md`): 0 critical, 0 high (1 medium, 2 low).
- Converge: one task appended (T013, keyboard focus on generated editors) and implemented.
- Checklists left unchecked for the lead: requirements.md 0/16, prompt-templates.md 0/21.

## Limitations

- The override phrase list is a content rule for shipped text; it does not make prompts injection-proof.
- Templates are built in; user-imported templates are not in scope. The panel is not docked (seam for MG-402..406).
- No provider was contacted; templates are not musical-quality claims.
