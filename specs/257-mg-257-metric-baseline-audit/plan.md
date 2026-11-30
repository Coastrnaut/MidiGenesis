# Implementation Plan: MG-257 Metric baseline audit

**Branch**: `worktree-agent-a294d65e9bdf6786d` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/257-mg-257-metric-baseline-audit/spec.md`

## Summary

Add a Qt-free, versioned metric registry (`mg.metrics.v1`) that describes the 39 round-1 metrics with
formula, units, direction, advisory target range, scope, confidence rule, unknown conditions, kind
(descriptor vs conformance) and overlap class, and that later features extend. The round-1
`metricCatalog()`/`computeMetrics()` stay byte-for-byte unchanged. A deterministic set of reference
fixtures is defined once (shared header for tests and tool); the 39 values/confidences/unknown flags
on those fixtures are frozen in `tests/fixtures/metrics/baseline_v1.txt` with `%.17g` rendering and
checked byte-exactly by a QtTest suite and by a Qt-free `metric_tool check` CTest that also runs in the
core-only preset. The tool also regenerates `docs/metrics/metric-catalog.md` and
`docs/metrics/metric-registry.json`, and `check` fails when they are stale.

## Technical Context

**Language/Version**: C++20, MSVC (VS 2022/2026), /W4 /WX

**Primary Dependencies**: mg_core only (no Qt) for registry, snapshot and tool; QtTest for the unit suite

**Storage**: committed text fixture and generated docs (LF, compared after CRLF normalisation)

**Testing**: QtTest `tests/unit/test_metric_registry.cpp`; CTest `core.metric_baseline` (Qt-free)

**Target Platform**: Windows x64 native

**Project Type**: desktop app + core library + CLI

**Performance Goals**: full check (7 fixtures incl. 160-bar reference song) < 30 s in Debug

**Constraints**: no change to any baseline value or ID; no Qt in mg_core; deterministic output

**Scale/Scope**: 39 baseline specs, 7 reference fixtures, 273 frozen lines

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake presets only |
| II Offline deterministic core | Pass: registry and snapshot in mg_core, no Qt, no I/O except the dev tool |
| III Modular | Pass: analysis module only; generators untouched |
| IV MIDI correctness | Not affected |
| V Test-first evidence | Pass: failing build recorded before implementation; byte-exact regression |
| VI Honest quality | Pass: registry text states metrics are estimates, not taste; kinds separate descriptors from conformance scores |
| VII Provenance/MIT | Pass: original code; research refs R04-R06 cited for taxonomy only |

Post-design re-check: unchanged, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/257-mg-257-metric-baseline-audit/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/metric-registry-api.md  contracts/metric-tool-cli.md
├── checklists/requirements.md  checklists/regression.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/analysis/metric_registry.h   # MetricSpec, MetricValue, registry, count, snapshot API
src/analysis/metric_registry.cpp                 # 39 baseline specs + snapshot/diff + exports
tests/support/metric_reference_fixtures.h        # deterministic reference fixtures (header-only)
tests/unit/test_metric_registry.cpp              # QtTest suite
tests/tools/metric_tool.cpp                      # Qt-free: snapshot | freeze | write-docs | check
tests/fixtures/metrics/baseline_v1.txt           # frozen baseline values
docs/metrics/metric-catalog.md                   # generated report
docs/metrics/metric-registry.json                # generated machine-readable registry
docs/metrics/baseline-audit.md                   # hand-written audit narrative + redundancy discussion
docs/metrics/metric-schema-v1.json               # versioned JSON schema of a registry record
```

**Structure Decision**: extend the existing analysis module; tests/tools hosts the developer tool, as
with `catalog_tool`.

## Complexity Tracking

No violations.
