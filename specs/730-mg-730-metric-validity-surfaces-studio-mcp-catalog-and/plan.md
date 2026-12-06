# Implementation Plan: Metric validity surfaces: studio, MCP catalog and GUI tooltip

**Branch**: `feat/mg-705-730-metric-verification` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/730-mg-730-metric-validity-surfaces-studio-mcp-catalog-and/spec.md` (MG-730, R6-199)

## Summary

One Qt-free core rendering of the MG-646 metric card (`metricCardText`, `metricCardJson` in
`include/midigenesis/analysis/metric_registry.h` / `src/analysis/metric_registry.cpp`) feeds three surfaces: (1) a new
studio command `metrics card <id>` in `src/cli/studio_metric_cards.cpp` (picked up by the `studio_*.cpp` glob) plus an
`evidence_status` field on every metric row of `studio analyze seeds` (core `seedVarianceToJson`); (2) a required `card`
object on every item of the MCP tool `metrics.catalog` (`src/mcp/inspection_tools.cpp`); (3) the card text as the first
tooltip line, the accessible description and the keyboard-focus status line of the metric cell in the Compare metrics
view (`src/gui/compare_metrics_panel.cpp`). Three named tests prove equality with the registry card.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64), CMake presets

**Primary Dependencies**: mg_core (metric registry), mg_studio_cli (studio command registry), mg_mcp (tool registry and
schema validator), mg_gui / Qt Widgets (Compare metrics panel only)

**Storage**: none (read-only surfaces; the committed export `docs/metrics/metric-registry.json` is the test reference)

**Testing**: `cli.r6_studio_metric_card` (cmake -P driving `midigenesis_ws studio metrics card` for every id of the
export), `mcp.r6_metrics_catalog_validity` (Qt-free C++ check over the tool registry), `ux.r6_metric_tooltip`
(QtTest, offscreen, RUN_SERIAL, timeout 300)

**Target Platform**: Windows x64

**Project Type**: desktop app + CLI + MCP server over a Qt-free core

**Performance Goals**: the CLI test runs 118 commands in under 300 s; the catalog page of all 118 items stays under the
256 KiB MCP result bound (measured: card text 293..526 bytes)

**Constraints**: one source of card data (the registry); card text never clipped; offline; core and MCP Qt-free

**Scale/Scope**: 118 registered metrics (113 unchecked, 5 checked)

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | C++/CMake only; tests are C++ programs and cmake -P scripts |
| II Offline deterministic core | PASS | card text is a pure function of registry data; no Qt/network in core, CLI or MCP |
| III Modular engines | PASS | one core function, three thin surfaces |
| IV Verified MIDI correctness | N/A | no MIDI output changes |
| V Test-first | PASS | three named tests written before the surfaces |
| VI Honest quality | PASS | every surface carries "diagnostic, not quality" and the evidence status; no colour-only cue |
| VII Provenance/privacy | PASS | registry text only; no user data |

Post-design re-check: PASS.

## Design

### Core (`metric_registry`)

- `std::string metricCardText(const MetricCard&)`: exactly
  `Validity: <status>. <interpretation>. Construct: <construct>. Evidence: <reference>. Known failure modes: <failure modes>.`
  where `<status>` is `evidenceStatusName(card.status)`; fields are inserted verbatim (a field ending in `.` keeps it, so
  `..` can occur; the test recomputes the same formula independently from the export).
- `Json metricCardJson(const MetricCard&)`: `{construct, evidence_status, reference, known_failure_modes,
  interpretation, text}` (the same five keys and values as `registryJson()`'s card plus `text`).
- `registryJson()` is unchanged (the committed export keeps its bytes; `core.metric_baseline` stays green).
- `seedVarianceToJson` adds `evidence_status` per metric row (from `findMetricSpec`; `unchecked` when an id is not in
  the registry, which cannot happen for registry rows).

### Studio command (`src/cli/studio_metric_cards.cpp`)

`metrics card <id>|--all`: CommandRow{"metrics card", summary, writes=nullptr, needsPersistentStore=false, exitCodes
{0,1,2,5}, handler}, `songOptional = true`, catalog record (closed params `{args:[id], id}`; output schema
`midigenesis.r6.metric_card.v1`; sideEffect read; baseRevision none; examples: a known id → 0, no id → 2, unknown id →
5). Declared in `studio_core.h` (`addMetricCardCommand`) and called from `addBuiltinCommands`. Output: `{schema, id,
family, kind, card, relations}` with `relations = metricRelationsJson(card)`.
`--all` (a new value-less studio flag `all`, copied to `params.all` in `src/cli/studio_core.cpp`) prints
`{schema: midigenesis.r6.metric_cards.v1, count, cards: [card document, registry order]}`; the successor R6-147
extends this one card surface (prompt R6-147 names `studio metrics card <id>|--all`). `<id>` and `--all` together, or
neither, is `studio.usage.metric_id`.

### MCP (`metrics.catalog`)

The tool lives in `src/mcp/inspection_tools.cpp`; the prompt's `src/mcp/catalog.cpp` is the MG-200 tool-count catalog,
which only counts `metrics.catalog` items and needs no change (reversible lead decision: edit where the tool is).

Each item gets `card = metricCardJson(m.card)`; item schema `required` gains `card`, whose schema requires the six keys
(strings). Tool description mentions the validity card. Tool count unchanged; MCP interop goldens regenerated through
`cmake/goldens_update.cmake` (CLASS mcp) and `docs/mcp/tool-catalog.md` checked.

### GUI (`CompareMetricsPanel::fillTable`)

Metric id item: tooltip = card text + "\n" + the existing "Higher means ..." line; `Qt::AccessibleDescriptionRole` = card
text. `QTableWidget::currentCellChanged` → status line = card text of the row's metric (registry lookup by id). Text
only; no colour or icon.

### Tests

- `cli.r6_studio_metric_card` (`tests/cli/studio/metric_card/r6_studio_metric_card.cmake`): reads the export, creates a
  temporary project, runs `studio metrics card <id> --json` for every id; compares the five card fields, recomputes the
  text, checks id/family/kind, relations count 9; checks `unchecked` metrics' text prefix; negative cases (no id → 2,
  unknown → 5 with the code); a planted defect (an altered field in a copy of the export) must be reported by the same
  compare function (self-test).
- `mcp.r6_metrics_catalog_validity` (`tests/r6/metric_cards/mcp_catalog_validity_check.cpp`): pages the catalog with
  limit 25, compares each item's card with the registry and `metricCardText`, every id once; validates the output schema
  rejects an item without `card` and with an altered `evidence_status` type.
- `ux.r6_metric_tooltip` (`tests/r6/metric_cards/test_metric_tooltip.cpp`): compare two candidates (session fixture),
  every row's tooltip first line and accessible description equal the card text; keyboard (Down arrow) moves the current
  cell and the status line shows the card text; unchecked metrics start with `Validity: unchecked.`.

### Evidence

Local (gitignored) under `.autonomy/evidence/MG-730/`: the ctest log of each named test, the `studio metrics card
--all --json` output (`cards_all.json`, the golden-JSON evidence of the prompt) and the count check (`ctest -N`).

## Project Structure

```text
include/midigenesis/analysis/metric_registry.h   (+ metricCardText, metricCardJson)
src/analysis/metric_registry.cpp                 (implementations)
src/analysis/registry_report.cpp                 (evidence_status on seed rows)
src/cli/studio_metric_cards.cpp                   (new; glob)
src/cli/studio_core.h, src/cli/studio_commands.cpp  (declare + register)
src/cli/studio_analyze_seeds.cpp                 (output schema requires evidence_status)
src/mcp/inspection_tools.cpp                     (card on items + schema)
src/gui/compare_metrics_panel.cpp                (tooltip, accessible description, status line)
tests/cli/studio/metric_card/r6_studio_metric_card.cmake  (new)
tests/r6/metric_cards/mcp_catalog_validity_check.cpp      (new)
tests/r6/metric_cards/test_metric_tooltip.cpp             (new)
tests/cli/CMakeLists.txt, tests/qt/CMakeLists.txt         (registrations)
tests/fixtures/r6_registry_report/analyze_seeds_pop_n5.json, tests/fixtures/pins-manifest.json  (regenerated)
tests/fixtures/mcp/interop/*  (regenerated via goldens_update CLASS mcp)
docs/lab/reference/cli/command-catalog.md         (regenerated)
```

## Complexity Tracking

None.
