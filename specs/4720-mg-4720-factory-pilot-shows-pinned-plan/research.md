# Research: MG-4720 (facts at main b75329331c)

## R1 - Where the page gets the pinned values

- **Decision**: `RunResult` (`include/midigenesis/ai/factory.h:388-399`) gains `pinnedPilot` (int), `pinnedPurpose`
  (string) and `pinnedCaps` (Json, null when the plan pins none) and `pinnedRunOptions` (Json, null when the plan pins none, R6), filled from `pin.value()` in `runFactory` before the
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
- **Still needed after R6**: an older plan without `run_options` keeps jobs and the cell cap as per-start options, so the
  page binding is what protects it; for a new plan it is a second guard beside the pin.

## R6 - Pin jobs and the cell cap in the plan (OD-4720-1, reversible lead default)

- **Decision**: `planRun` (`include/midigenesis/ai/factory.h:410-414`) gains a trailing `const Json& runOptions = Json()`
  (null = do not pin; the default keeps `factory interleave`, `factory_interleave.cpp:241`, and `factory ask`,
  `factory_ask_plan.cpp:42`, as today). For a new folder a non-null value is written into `run.json` as
  `"run_options": {"jobs": J, "cap_cells": N or null}` before the pin is saved (`factory_run.cpp:487-493`), so
  `planSha256` covers it. For an existing folder: when the old pin has `run_options`, `again["run_options"]` is set from the
  old pin for the keys the caller did not give; a given value that differs refuses `factory.run_options_changed` naming the
  pinned and given values ("...; plan a new folder to use other values; nothing was written or sent"); a pin without
  `run_options` is never extended (the given values are ignored for the pin, as the dialect rule of MG-4210).
- `RunOptions` (`factory.h:316-320`) gains `bool pinRunOptions` and `bool jobsGiven`, `bool capCellsGiven`. `runFactory`
  passes `{jobs, cap_cells}` when `pinRunOptions` is set, and after the pin uses the pinned jobs and cell cap when the pin
  has them (`:827-828` range checks apply to the given values; `:1052` and `:1632` read the effective values).
- Callers: the Run page sets `pinRunOptions` and both "given" flags from its boxes on Plan, Start and rerun (its boxes are
  always given). The CLI (`src/cli/factory_batch_cli.cpp:510-521`) sets `pinRunOptions` for `plan`, `run` and `rerun` and
  the "given" flags only when `--jobs` / `--cap-cells` were named; `factory plan` accepts them (usage line 46-48, new owner
  wording "(pinned in the plan; run and rerun keep them)"). The `--detach` pre-check (`:571-573`) passes the same run
  options to `planRun`, so a detached run cannot pin different values from the run it starts.
- **Rationale**: decision 201 approves "the caps"; the cell cap limits paid sends and jobs sets how many go out at once, so
  the conservative reading puts both under the approved sha. The MG-3656 caps and MG-4210 dialect rules already show the
  pattern (pin in new plans, keep older plans unchanged, refuse another value).
- **Alternatives**: page binding only (the earlier plan; kept as the fallback if the owner reverses OD-4720-1); let
  `factory plan` re-pin run options like the USD-eq cap (rejected for now: a new folder is simpler and changes no approved
  sha).
- **Golden effect**: plan shas of new folders change because `run.json` gains the field. Any test or fixture that names a
  fixed plan sha of a newly planned folder is a named golden change of this feature; folders planned before it keep their
  sha (`tests/cli/factory_reprove.cmake` replays existing folders).

## R4 - The studio's resolver in tests

- **Decision**: move `factoryPanelRoutes` (`src/gui/studio_shell.cpp:1130-1165`) into `src/gui/factory_panel_routes.{h,cpp}`
  (namespace `mg::gui`), unchanged in behaviour; `studio_shell.cpp:1527` calls it from there. `test_factory_panel.cpp`
  builds every page with `factoryPanelRoutes(&window)` where `window` is a plain QWidget (no `AiConnectionWiring` child, so
  Claude Code is "not connected": `factory.cli_missing`). The guarded checks wrap that resolver: the wrapper calls it and
  wraps whatever route it returns in the existing `GuardedMock` (`tests/gui/test_factory_panel.cpp:135-149`). `mockOnly`
  remains only for runner-level calls that do not build a page (`:620-625`), with a comment saying so.
- **Alternatives**: build a full `StudioShell` in the test and take `routeResolver()` from its page (rejected: heavy and
  slow; the header gives the same function).

## R7 - FR-008 regression test

- **Decision**: slot `runPageRefusalsReachNoRoute` in `tests/gui/test_factory_panel.cpp` wraps the studio resolver with a
  call counter. For each new refusal (`factory.pilot_pinned`, `factory.run_options_changed`, `consent.required` after a box
  change, `consent.required` with no shown plan) it requires 0 resolver calls, no attempt folder and `consent.json`
  byte-identical. After a valid approval it then changes one cell's `request.txt` and requires `factory.request_changed`
  with nothing sent, and with `gGuarded` set it requires the guard's refusal before any send (no fallback route tried).

## R5 - Planted test

- **Decision**: new slot `runPagePilotIsThePinnedPilot`: plan `run` with pilot 1 (page A); a fresh page B on the same folder
  with the Pilot box at 2 -> `factory.pilot_pinned`, no `consent.json`; box at 1 -> one pilot row, caps line contains
  "pilot 1", "2 at a time" and "cell cap none", `run.json` holds `run_options` `{jobs 2, cap_cells null}`, `planSha()`
  equals the sha256 of `run.json`; approve; start -> `cellStates` shows cell 1 replied and cells 2-3
  pending/held, i.e. one send before the hold (`factory.pilot_hold`).
