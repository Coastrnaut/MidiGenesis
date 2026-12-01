# MG-447 Natural-language brief: evidence

Worktree agent run on 2026-12-01, on top of main 93299632 (MG-494/496 merged).

## Red phase

- `red-phase-build.log`, `red-phase.log`: `include/midigenesis/composer/brief.h`, `core.composer_brief` and
  `test_brief_panel` were written first; with stub implementations both built and failed (`core.composer_brief` at its
  first assertion, the panel test on a missing control).

## Build

- `configure.log`, `build-release.log`: full Release build with /W4 /WX: exit 0, no warnings. The tree at that time also
  held the first red-phase stubs of MG-448/MG-449 (quick-start and template files), which compile but are not part of
  this commit. `build-release-incremental.log`: rebuild of the two MG-447 targets after the convergence task T014.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: Qt-free core preset.
- `arch-check.log`: architecture clean (the new `composer` module is in the core layer of the dependency rules).

## Tests

`ctest-release-targeted.log` (76 tests: `core.composer_brief`, `test_brief_panel`, `core.shell_simple`,
`test_simple_mode`, workspace checkpoint/plan checks and all `governance.*`, `docs.*`, `research.*`, `ux.*`): 74 passed;
`ux.capability_map` and its negative suite failed on the 13 new panel controls without capability rows. Rows were added
to docs/round3/ux/capability-map.md and `ctest-release-ux-rerun.log` shows both passing.

`core.composer_brief` (Qt-free): round trip and canonical form; strict parse refusals (JSON, schema, unknown key, types,
16 KiB prompt limit, list limits, invalid UTF-8); validation table (tempo, meter, duration, genre, mood, control
characters, key-shaped text with a "fake" fixture); conversion oracle into the lead composer brief; artist references
refused at start; 1,000 draft edits through the checkpoint scheduler with 0 dispatches and 0 checkpoints, the timer
checkpoint storing the draft; `saveForDispatch` on the in-memory workspace (saver before reader, ticket hash = SHA-256
of the stored draft, checkpoint = latest; the dispatcher callback observes the identical stored draft); mismatching
re-read, failing saver, invalid/empty/imitation briefs, read-only store and a failed commit give no ticket and no
dispatch and leave the stored drafts unchanged; reopening restores the brief; a malformed stored draft is reported and
left untouched.

`test_brief_panel` (offscreen, real SQLite workspace in a temporary folder): naming scan clean and keyboard focus on
every control; 200+ typed characters and every field edit give 0 `planRequested` and unchanged transport counters,
with the brief only a dirty draft; Plan song stores first (the receiving slot re-reads the workspace and finds the
identical text and hash); busy disables the action; an invalid tempo and the imitation warning are shown; legacy and
read-only (second instance) documents refuse with nothing emitted; reattaching restores every field.

## Spec Kit

- Analyze (`analyze.md`): 0 critical, 0 high (2 medium, 2 low).
- Converge: one task appended (T014: show the imitation warning while editing) and implemented.
- Checklists left unchecked for the lead: requirements.md 0/16, natural-language-brief.md 0/24.

## Limitations

- No dispatcher exists yet beyond the ticket signal: the plan card (MG-451) and later task graphs consume it.
- The panel is not docked into the Studio 2.0 shell (seam for MG-402..406).
- No provider was contacted; no user or listening evidence is claimed.
