# Research: MG-4720 (facts at main b75329331c)

## R1 - Where the page gets the pinned values

- **Decision**: `RunResult` (`include/midigenesis/ai/factory.h:388-399`) gains `pinnedPilot` (int), `pinnedPurpose`
  (string) and `pinnedCaps` (Json, null when the plan pins none), filled from `pin.value()` in `runFactory` before the
  dry-run return (`src/ai/factory/factory_run.cpp:858-869`), and on every other return path for completeness.
- **Rationale**: the runner already holds the exact pin it hashes (`:865`); reading `run.json` again in the page could race
  with another writer and would duplicate the pin rules.
- **Alternatives**: page reads `run.json` itself (rejected: second reader of the format); a new `planOnly` API (rejected:
  the dry run already is that).

## R2 - Pilot mismatch

- **Decision**: after the dry run, if `pinnedPilot != pilot_->value()` the page refuses `factory.pilot_pinned` with owner
  wording naming both values, clears the shown plan and writes nothing. For an existing folder the dry run writes nothing
  (`factory_run.cpp:442-486` returns the pin); for a new folder the plan was made with the box value, so the values match.
- **Alternatives**: set the box to the pinned value (rejected in Clarifications: a silent change of the person's input).

## R3 - Shown values and box changes

- **Decision**: the page keeps `shown_ = {planSha, pilot, jobs, capCells, runDir}` after a successful plan. `valueChanged`
  of `pilot_`, `jobs_`, `cap_` clears `planSha_`, the table, the request view and `shown_` (as the run-folder change does,
  `factory_run_page.cpp:232-236`). `approve()` already refuses without `planSha_` (`:362`). `launch()` (`:432`) refuses
  `consent.required` before any route is resolved when `shown_` is empty or differs from `options()`.
- **Rationale**: jobs and the cell cap are not in `run.json` (`factory_run.cpp:827-828, 1052, 1632`); the only way to keep
  "what I read is what runs" without changing the plan format is to bind them to the shown plan in the page.
- **Open**: OD-4720-1, whether they should be pinned in `run.json` (a plan-format change).

## R4 - The studio's resolver in tests

- **Decision**: move `factoryPanelRoutes` (`src/gui/studio_shell.cpp:1130-1165`) into `src/gui/factory_panel_routes.{h,cpp}`
  (namespace `mg::gui`), unchanged in behaviour; `studio_shell.cpp:1527` calls it from there. `test_factory_panel.cpp`
  builds every page with `factoryPanelRoutes(&window)` where `window` is a plain QWidget (no `AiConnectionWiring` child, so
  Claude Code is "not connected": `factory.cli_missing`). The guarded checks wrap that resolver: the wrapper calls it and
  wraps whatever route it returns in the existing `GuardedMock` (`tests/gui/test_factory_panel.cpp:135-149`). `mockOnly`
  remains only for runner-level calls that do not build a page (`:620-625`), with a comment saying so.
- **Alternatives**: build a full `StudioShell` in the test and take `routeResolver()` from its page (rejected: heavy and
  slow; the header gives the same function).

## R5 - Planted test

- **Decision**: new slot `runPagePilotIsThePinnedPilot`: plan `run` with pilot 1 (page A); a fresh page B on the same folder
  with the Pilot box at 2 -> `factory.pilot_pinned`, no `consent.json`; box at 1 -> one pilot row, caps line contains
  "pilot 1", `planSha()` equals the sha256 of `run.json`; approve; start -> `cellStates` shows cell 1 replied and cells 2-3
  pending/held, i.e. one send before the hold (`factory.pilot_hold`).
