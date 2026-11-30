# Implementation Plan: MG-275 Metric catalog target

**Branch**: `worktree-agent-ace89066549200fa2` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Audit and enforce the round-2 catalog target without changing any metric. `MetricSpec` gains a trailing `source`
field, assigned per family in `buildRegistry()` from the family research (register ids + "original
implementation"); `registryJson()` exports it and `registryMarkdown()` adds a source column and a "Catalog target"
section (unique ids, distinct after deduplication, merged groups, per-family and per-kind counts, disclaimer).
New Qt-free `include/midigenesis/analysis/metric_catalog.h` / `src/analysis/metric_catalog.cpp`:
`metricCatalogSummary()` / `summarizeCatalog(specs)` (union-find over high-overlap declarations; field audit).
`metric_tool catalog-check <root>` (CTest `core.metric_catalog_target`, every preset) enforces >= 100 distinct,
0 field gaps and every id named under `tests/` (excluding `tests/fixtures/`). QtTest `test_metric_catalog` covers
the API, negative cases on modified spec lists and fixture coverage (symbolic metrics known on a reference or
calibration fixture; audio known on a rendered reference fixture). Generated docs are regenerated with
`metric_tool write-docs docs/metrics`; the schema document gains the optional `source` property.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only

**Storage**: generated docs `docs/metrics/metric-catalog.md`, `docs/metrics/metric-registry.json` (checked by `core.metric_baseline`)

**Testing**: QtTest `test_metric_catalog`; CTest `core.metric_catalog_target`; `core.metric_baseline`; `governance.protocol` (reads registry ids)

**Target Platform**: Windows x64 native

**Project Type**: core library + test tool

**Performance Goals**: catalog check < 2 s (file scan of tests/)

**Constraints**: metric ids, order, formulas and values unchanged; frozen baseline byte-identical; additive schema field

**Scale/Scope**: 110 registered metrics, 0 new

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines | Pass: additive field; families unchanged |
| IV MIDI correctness | Not affected |
| V Test-first | Pass: red build to `.autonomy/evidence/MG-275/red-phase-build.log` |
| VI Honest quality | Pass: catalog states values are estimates, not quality; dedup prevents counting overlapping metrics twice |
| VII Provenance | Pass: per-metric source statements cite existing register entries only; no new source needed |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/metric_registry.h  # + MetricSpec::source (trailing)
src/analysis/metric_registry.cpp                # family source table; JSON/markdown export
include/midigenesis/analysis/metric_catalog.h   # new
src/analysis/metric_catalog.cpp                 # new
tests/unit/test_metric_catalog.cpp              # new
tests/tools/metric_tool.cpp                     # + catalog-check
tests/CMakeLists.txt                            # + core.metric_catalog_target
docs/metrics/{metric-catalog.md,metric-registry.json}  # regenerated
docs/metrics/metric-schema-v1.json              # + optional source property
docs/metrics/round2-families.md                 # + catalog target section
```

## Complexity Tracking

None.
