# Implementation Plan: metrics say "unknown" when their input is missing (MG-3527)

**Branch**: `feat/mg-3527-metric-unknown` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Four engine metrics (dissonance_rate, leap_recovery, accent_alignment, role_separation) report unknown with a reason
when their input is missing, instead of 0.0, 1.0 or 0.5. The old fallback stays in the stored value, so the readers
that must not move still see it:
- the chart scorer, which must stay byte-identical (FR-006);
- version-1 diversity descriptors (FR-004).

User-facing outputs already show unknown metrics as "unknown" or null.

Changes:
- Composites leave the four metrics out where they are now unknown, and list them, as they already do for other
  unknown metrics.
- Diversity search gains a version-2 descriptor rule, chosen by name. Version 1 stays the default, so its goldens hold.
- Capped metrics state the measured scope in their detail.

Before any engine change, a chart byte harness records the chart scorer's outputs on the dev fixtures and on planted
cases. It must match byte for byte afterwards (FR-006); a mismatch stops the work and is reported to the lead.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang).
**Primary Dependencies**: mg_core analysis (analysis.cpp, metric_registry.cpp, chart_analysis.cpp) and evolution
(diversity_search.cpp).
**Storage**: none. There are committed test fixtures and regenerated goldens.
**Testing**:
- new CTests: `core.metric_unknown_inputs` (FR-001, FR-002, FR-003), `core.chart_bytes_mg3527` (FR-006) and
  `core.diversity_descriptor_rule` (FR-004 migration);
- the existing metric, chart, evaluation, MCP and evolution suites, plus the product guards.
**Target Platform**: Windows x64 for the record; Linux and macOS build the same code.
**Project Type**: core library and CLI.
**Performance Goals**: no change. The reasons and scope notes are string work on paths that already run.
**Constraints**:
- Qt-free core;
- deterministic;
- the chart scorer byte-identical;
- no silent golden edits;
- the "confidence" field untouched (MG-2065).
**Scale/Scope**: about 150 lines of C++ and three tests.

## Constitution Check

- II (offline, deterministic core): pure analysis changes in mg_core. PASS
- IV (verified MIDI correctness): no MIDI writing changes. PASS
- V (proportionate verification): planted cases per metric, the chart byte harness and the migration test. PASS
- VI (honest claims): unknown is never shown as a measurement, and the composites name what they left out. PASS
- Lead guard rail: every changed value or composite is versioned, regenerated with a reason, and covered by the
  migration test. PASS

Post-design re-check: PASS. The stored legacy value (research R1) is the one trade-off, and it is documented.

## Project Structure

```text
src/analysis/analysis.cpp                   four fallbacks -> unknown(reason), stored value kept; scope notes at caps
src/analysis/metric_registry.cpp            definitions of the four metrics gain their unknown rule
src/analysis/metric_interval.cpp, metric_literature.cpp, metric_rhythm.cpp, metric_texture.cpp, metric_form.cpp
                                            scope note when a cap applied (value unchanged)
src/evolution/diversity_search.cpp          descriptor rule v1 (default, today's) and v2; rule version in the output
include/midigenesis/evolution/diversity_search.h   DiversityConfig descriptor rule field
tests/core_standalone/metric_unknown_inputs_check.cpp   planted songs per metric and per cap; composite exclusions
tests/cli/chart_bytes_mg3527.cmake + expected/          recorded chart scorer outputs (taken before the engine change)
tests/core_standalone/diversity_descriptor_rule_check.cpp  v1 vs v2 on a planted search (migration)
```

## Design decisions

See [research.md](research.md): R1 (stored legacy value), R2 (the chart byte harness first), R3 (the descriptor rule
v2), R4 (cap scope notes), R5 (which goldens may move, and historical evidence).
