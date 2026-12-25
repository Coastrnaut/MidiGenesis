# Implementation Plan: The Song factory Run page shows the pinned plan it asks the person to approve

**Branch**: `spec/high-4720-4721` (feature folder `specs/4720-mg-4720-factory-pilot-shows-pinned-plan`) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4720-mg-4720-factory-pilot-shows-pinned-plan/spec.md`

## Summary

The Run page shows the pilot and caps from its boxes (`src/gui/factory_run_page.cpp:332, 337-341`) while the plan sha it
asks the person to approve is that of the pinned `run.json`, whose pilot the runner keeps (`src/ai/factory/factory_run.cpp:456,
486`). The fix: the dry run returns the pinned plan; the page renders pilot rows, pilot count, purpose and USD-eq cap from it
and refuses (`factory.pilot_pinned`) when the Pilot box differs; the page remembers the box values shown with the plan and
clears the plan when a box changes; Start and rerun refuse (`consent.required`) without a matching shown plan. New plans pin
jobs and the cell cap in `run.json` (`run_options`, OD-4720-1 reversible lead default, research R6), so the approved sha
covers them; another value on a pinned folder is refused `factory.run_options_changed` on the page and the command line.
The studio's resolver moves to a header so the page tests use it.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (studio GUI); the runner is Qt-free (`src/ai/factory`)

**Primary Dependencies**: existing `mg::ai::factory` runner, `FactoryRunPage`, `AiConnectionWiring`, `qt::makeCheckedFactoryCliRoute`

**Storage**: the run folder's `run.json` (new plans gain the optional `run_options` field; older plans unchanged) and
`consent.json` (format unchanged)

**Testing**: Qt Test `test_factory_panel` (`tests/gui/test_factory_panel.cpp`, run by `mg_studio_tests`, timeout at
`tests/qt/CMakeLists.txt:690-691`), offscreen, scratch folders, scripted mock only (no provider, no network)

**Target Platform**: Windows x64 (record), Linux, macOS (development)

**Project Type**: desktop studio (Qt Widgets) over a Qt-free runner

**Performance Goals**: none beyond today (one extra read of the dry-run result)

**Constraints**: no send whose bytes differ from an approved cell; no silent fallback, switch or resend; every new refusal
before any route is resolved; older plans and their sha, and the consent file, unchanged; the runner stays Qt-free

**Scale/Scope**: `include/midigenesis/ai/factory.h` (RunResult, RunOptions, planRun), `src/ai/factory/factory_run.cpp`
(fill RunResult, pin and check `run_options`), `src/cli/factory_batch_cli.cpp` (plan flags, given flags, detach pre-check),
`src/gui/factory_run_page.{h,cpp}`, `src/gui/studio_shell.cpp` + new `src/gui/factory_panel_routes.{h,cpp}`,
`tests/gui/test_factory_panel.cpp`

## Constitution Check

| Principle | Check | Result |
|-----------|-------|--------|
| II Offline core | Runner change is an added result field, Qt-free; no network | Pass |
| III Safe optional integrations | Consent before the first send, no fallback or switch, no resend: unchanged and now matched by what is shown | Pass |
| V Proportionate verification | Planted test plus the page suite through the real resolver; mock never counted as a real model | Pass |
| VI Honest claims | The page shows only pinned values | Pass |
| VII Privacy | No new data written or logged | Pass |
| Studio 2.0 human control | The person approves exactly what they read (decision 201) | Pass |
| Workflow | MG id, full Spec Kit folder; owner wording marked | Pass |

No violations.

## Project Structure

### Documentation (this feature)

```text
specs/4720-mg-4720-factory-pilot-shows-pinned-plan/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/run-page-plan.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h       # RunResult + pinnedPilot, pinnedPurpose, pinnedCaps, pinnedRunOptions; RunOptions +
                                       # pinRunOptions, jobsGiven, capCellsGiven; planRun + runOptions (research R6)
src/ai/factory/factory_run.cpp         # pin run_options in new plans, refuse factory.run_options_changed, use pinned values;
                                       # fill RunResult from the pin before the dry-run return (858-869)
src/cli/factory_batch_cli.cpp          # factory plan --jobs/--cap-cells; given flags; --detach pre-check passes run options
tests/cli/factory/test_factory_cli_route.cpp  # CLI pin and refusal (or the runner's own factory check that covers caps)
src/gui/factory_run_page.h/.cpp        # render from the pin; pilot check; shown-values record; clear on box change; launch check
src/gui/factory_panel_routes.h/.cpp    # new: factoryPanelRoutes(QWidget*) moved out of studio_shell.cpp's unnamed namespace
src/gui/studio_shell.cpp               # include the header; wiring at 1527 unchanged
tests/gui/test_factory_panel.cpp       # pages built with factoryPanelRoutes; guard wrapper; planted pilot test
```

**Structure Decision**: existing modules; one small new GUI source pair for the resolver (it needs the studio window to find
`AiConnectionWiring`, so it stays in the GUI library, not the runner).

## Phase 0 and Phase 1 outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/run-page-plan.md](contracts/run-page-plan.md),
[quickstart.md](quickstart.md).

## Post-design Constitution Check

Unchanged: all pass.

## Owner decisions and defaults

- OD-4720-1 (reversible lead default, outside spec review 2026-12-25): jobs and the cell cap are pinned in new plans, the
  conservative reading of decision 201 (research R6). Reversal removes `run_options`; the page binding stays.
- Owner wording: the refusals, the state line, the caps-line words and the `factory plan` usage words in
  contracts/run-page-plan.md.
- Golden changes this feature names: the plan sha of any newly planned test folder whose sha a test fixes (run.json gains
  `run_options`); older folders keep theirs.

## Complexity Tracking

None.
