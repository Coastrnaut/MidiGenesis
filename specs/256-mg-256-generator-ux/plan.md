# Implementation Plan: MG-256 Generator UX

**Branch**: `worktree-agent-a4396ff705c70cfd1` (spec dir `256-mg-256-generator-ux`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free browsing/preview layer in `mg_core` (`midigenesis/generators/strategy_browser.h`): strategy query
(text/category/role/seed policy), preview requests realised as a one-stage MG-254 pipeline (so preview and apply
are the same computation), single-track preview compositions for export and metrics, and a pins JSON format. The CLI
gains `midigenesis strategies` and `midigenesis preview`. The studio gains a `GeneratorBrowserPanel` (dock
"Generators", tabified with the right-side docks) with a strategy table model, filters, details, bounded parameter
spin boxes, seed + pin, role/target/region controls, Preview / Keep A / Keep B / Apply / Export / Reset actions and
an A/B comparison table reusing the MG-276 `CandidateDiffModel`. Apply goes through `StudioDocument::apply` with
`applyPipeline` (one undo step, locks honoured).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets in `src/gui` only
**Primary Dependencies**: `GeneratorRegistry`, MG-254 `Pipeline`/`runPipeline`/`applyPipeline`, `analysis::computeSymbolicMetrics`, `analysis::candidateDifferences`, `CandidateDiffModel` (MG-276), `StudioDocument`, `QSettings`
**Storage**: pins in the studio settings file (key `generators/pins`, JSON text); CLI pins file via `--pins`
**Testing**: `core.strategy_browser` (Qt-free, every preset), `cli.strategies_search`, `cli.strategies_pins`, `cli.preview_export`, `cli.preview_pins`, `cli.preview_reject`, `test_generator_browser` (QtTest offscreen)
**Target Platform**: Windows 11 x64 Debug/Release/core-only Debug
**Performance Goals**: filtering the full catalog < 100 ms (measured in the UI test)
**Constraints**: no network; no edits to src/qt, src/mcp, src/ai, src/mgl, src/orchestration, src/evolution; existing panels unchanged except MainWindow wiring
**Scale/Scope**: 292 strategies; preview bounded by MG-254 bounds (64 bars, 4096 notes)

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I Native toolchain | Qt Widgets in `src/gui`; core Qt-free | PASS |
| II Offline deterministic core | query/preview/pins in mg_core; preview deterministic per seed | PASS |
| IV Locks | apply only via `applyPipeline` inside `StudioDocument::apply` (transactional, undoable) | PASS |
| V Test-first | red build of `strategy_browser_check` and `test_generator_browser` before implementation | PASS (planned) |
| VI Honest claims | comparison = metric values and differences, no quality wording | PASS |
| VII Provenance | details show provenance; no new sources (feature_map rationale for MG-256) | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/generators/strategy_browser.h
src/generators/strategy_browser.cpp
src/cli/main.cpp                          # strategies, preview
src/gui/generator_browser.h / .cpp        # StrategyTableModel, GeneratorBrowserPanel
src/gui/mainwindow.h / .cpp               # dock "Generators" (dockGenerators), accessor generatorBrowser()
tests/core_standalone/strategy_browser_check.cpp
tests/gui/test_generator_browser.cpp
tests/fixtures/pipeline/pins.json, pins_bad.json
tests/CMakeLists.txt
docs/guides/generator-browser.md
```

## Design

- `StrategyQuery {text, category, role?, seedPolicy?, includeDisabled}`; `findStrategies(reg, q)`; `strategyCategories(reg)`; `parseSeedPolicy(name)`.
- `PreviewRequest {strategy, params, seed, role?, track, startBar=0, bars=8}`; `previewPipeline(req, reg) -> Result<Pipeline>` = one `generate` stage id `preview` + one output (role or track); `previewStrategy(req, ctx, reg) -> Result<StrategyPreview {pipeline, result, notes, role, type, fingerprint}>`; `previewComposition(preview, base)` = base's tempo/meter/key/chords + one track.
- Pins: `parsePins(json, reg) -> Result<map<string,uint64>>` (`pins.bad_schema`, `pins.bad_version`, `pins.unknown_key`, `pins.unknown_strategy`, `pins.bad_seed`); `pinsJson(map)`.
- GUI: `StrategyTableModel` (columns id, name, category, roles, seed policy); panel builds filters -> `findStrategies`; details `QTextBrowser`; parameter `QDoubleSpinBox` per param (accessible name "Parameter <name>"); seed `QSpinBox`; pin `QCheckBox`; role/target `QComboBox`; start/bars `QSpinBox`; buttons with explicit panel shortcuts shown in their labels (implementation finding: mnemonics do not fire under the offscreen platform plugin, explicit shortcuts do); comparison `QTableView` over `CandidateDiffModel`; status `QLabel`. Enter on table -> preview (event filter on Return/Enter). Ctrl+F -> search focus (`QShortcut`). Pins saved in `QSettings(settingsFile)`.
- Test hooks: public accessors for the models and widgets by objectName; `previewNow()`, `applyNow()`, `exportPreview(path)` return status.

## Complexity Tracking

None.
