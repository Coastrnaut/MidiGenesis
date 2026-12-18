# Tasks: Song factory panel in the studio (MG-3661)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/panel.md, quickstart.md
**Tests**: requested by the spec (AC-3, FR-014): one Qt-free core test and one offscreen panel test, mock route only.
**Order**: Briefs, Sheets and Songs pages first; the Run page last, after MG-3656 is on the integration branch (or its
branch `feat/mg-3651-factory-batch` is merged into this one).

## Phase 1: Setup

- [x] T001 Register the tests: `core.factory_songs` (tests/core/test_factory_songs.cpp in the core runner, beside the
  other factory tests) and properties for the globbed `test_factory_panel` in tests/qt/CMakeLists.txt (TIMEOUT 300,
  RESOURCE_LOCK qt-offscreen); re-run `cmake --preset windows-msvc-ninja` after the CMake edits

## Phase 2: Foundational

- [x] T002 Write include/midigenesis/orchestration/factory_songs.h and src/orchestration/factory_songs.cpp (Qt-free):
  `SongRow { rel, state, events, problems, title }`, `listSongs(runDir)` (folders at most three levels down whose
  record.json has schema `mg.factory.song/1`; `checkRecord` on each; "`rel`: folder relative to the run folder, `/`
  separators"; "Sorted by `rel` (byte order)"; "Symlinked folders are not followed"), `Pick { order, cell, file,
  sha256 }`, `readPicks(runDir)` reading `0 Play first/picks.json` then `picks.json` (`mg.factory.picks/1`;
  `factory.picks_missing`, `factory.picks_schema`)
- [x] T003 [P] Write tests/core/test_factory_songs.cpp: planted run with three song folders (delivered, held, planned)
  at depths 1..3, one at depth 4 (ignored), a non-song json (ignored), a tampered record (problem listed); picks read
  in order; missing and malformed picks codes

## Phase 3: User Story 1 - Prepare a brief pool and see the exact prompt (P1)

**Independent test**: pool of 5 (seed 7) saved bytes equal `poolToJson` output (what `factory pool` writes); prompt
for brief 1 equals `assemblePrompt` text; a bad pool lists its problems and is not marked checked.

- [x] T004 [US1] Write src/gui/factory_panel.h/.cpp: `FactoryPanel(QWidget*, settingsFile)` with `factoryTabs` (Ctrl+Tab between pages; Alt mnemonics, no new Ctrl shortcuts),
  `statusPosted(text, assertive)`, author name in QSettings `factory/author` (`factoryAuthor`)
- [x] T005 [US1] Briefs page in src/gui/factory_panel.cpp: profile, count, seed, Build, Import TSV, Open pool file, Check,
  Save, briefs table with sha256, problems list with codes (MG-3653 functions only)
- [x] T006 [US1] Sheets page in src/gui/factory_panel.cpp: sheet list (`builtinSheets`), brief picker, read-only prompt
  view (`assemblePrompt`), variant label `id sha256`; refusals shown with their code
- [x] T007 [P] [US1] tests/gui/test_factory_panel.cpp: Briefs and Sheets cases above, accessible names non-empty

## Phase 4: User Story 3 - Follow up on the songs (P2)

**Independent test**: planted run folder lists three states; a listen note adds one listen event and the notes show
it; a decision adds one checked decision; picks listed in order; empty folder message.

- [x] T008 [US3] Songs page in src/gui/factory_panel.cpp: `factorySongs` from `listSongs`, Open folder (injectable
  opener; QDesktopServices local file URL by default), notes from `renderNotes`, Add listening note (`appendEvent`
  kind listen, author kind person, then `writeNotes`), Record decision (`appendDecision`), Rebuild MIDI (`rebuildMidi`
  with the song's recorded chart and MIDI), picks from `readPicks`; empty author refuses; a record with problems
  enables only Open folder; "no song records in this folder"
- [x] T009 [P] [US3] tests/gui/test_factory_panel.cpp: Songs cases above (records planted through `writeHeader`
  and `appendEvent`, fixed utc)

## Phase 5: User Story 4 - Keyboard and assistive technology (P2)

- [x] T010 [US4] Shortcuts and tab order for every page in src/gui/factory_panel.cpp; polite messages for state
  changes, assertive for refusals
- [x] T011 [P] [US4] tests/gui/test_factory_panel.cpp: every enabled button reachable by Tab with a non-empty
  accessible name and an Alt mnemonic; Space on the focused Build button builds

## Phase 6: Studio wiring (pages without the runner)

- [x] T012 Add the "Song factory" tab to the AI composer in src/gui/studio_shell.cpp (statusPosted to the alert center)

## Phase 7: User Story 2 - Plan, approve and run a factory arm (P1, built last)

**Precondition**: MG-3656 on the integration branch. Lead ruling 2026-12-17: do not merge feat/mg-3651-factory-batch
into this branch; the lead sends word when MG-3656 is on proto. MG-3656 renames its cell pool schema to
`mg.factory.cells/1` (the MG-3653 brief pool keeps `mg.factory.pool/1`) and converts an MG-3653 pool into cells, so the
Run page can take the pool from the Briefs page. MG-3656's resolver is `RouteResolver(arm, runDir)`.
**Independent test**: mock route only: plan 6 cells; Start without approval shows `consent.required`; approve and
start; the table ends with the mock states; the run folder equals the one `factory run` makes from the same arm,
pool and mock (timestamps aside); Pause/Stop flags; Rerun of a held cell makes attempt 2 of that cell only; a cli arm
with the mock-only resolver shows `factory.route_unavailable` and nothing starts.

- [x] T013 [US2] Use MG-3665's shared Claude Code route (`mg::qt::makeFactoryCliRoute`, merged from
  feat/mg-3665-ask-for-n; lead ruling: no second move of the host resolver); the CLI's pool reader moves into orchestration as `mg::factory::readCellsOrBriefPool` (one reader for both);
  the threat register names no factory_host entry; `cli.factory*` tests stay green
- [x] T014 [US2] Write src/gui/factory_run_page.h/.cpp: arm and pool files (arm facts shown read only), jobs, cap, pilot, Plan (dry
  run as `factory plan`; the runner refuses another plan), plan table with `factoryCellRequest`, plan sha256, Approve (`writeConsent`),
  usage fields and Use these readings (`writeUsage`), reading shown with source and age, Start on a worker thread
  (`runFactory` with the injected resolver; `setSynchronous` for tests), Pause/Resume/Stop (`setFlag`), cell table from
  `cellStates` and `runStatus` re-read after each printed attempt and every second while running, Rerun this cell
  (held, failed or uncertain only), blank usage or cost when absent
- [x] T015 [US2] Close during a run in src/gui/factory_run_page.cpp and the shell: ask, write STOP, wait for the worker
- [x] T016 [US2] Pass the studio resolver (mock, or the connected Claude Code route through `mg::qt::makeFactoryCliRoute`)
  from src/gui/studio_shell.cpp into the panel
- [x] T017 [P] [US2] tests/gui/test_factory_panel.cpp: the Run cases above, plus the CLI parity check against a run
  made by `runFactory` called directly with the same inputs

## Phase 8: Polish

- [x] T018 Targeted tests: `core.factory_songs`, `test_factory_panel`, `cli.factory`, `core.factory`, `test_cli_send_preview`
- [x] T019 Update docs that list studio panels if they count them (search for the composer tab list)

## Dependencies

- T002 before T008; T004 before T005..T012; T012 before T016; T013 before T014..T016 (needs MG-3656).
- US1, US3, US4 are independent of MG-3656; US2 waits for it.

## Parallel examples

- T003 with T004..T006 (different files).
- T007, T009, T011 are one test file: write them in sequence, run once.

## Implementation strategy

MVP: Phases 1..6 (Briefs, Sheets, Songs in the studio). Then Phase 7 once MG-3656 is available, then Phase 8.

## Phase 9: Convergence

- [ ] T020 Show each cell's brief in the Run plan table and the caps (jobs, cell cap, pilot, pause limit) with the plan sha256 in src/gui/factory_run_page.cpp, checked in tests/gui/test_factory_panel.cpp, per FR-004 (partial)
