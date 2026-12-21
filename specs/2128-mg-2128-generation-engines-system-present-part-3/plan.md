# Implementation Plan: Engine rule report

**Branch**: `feat/g-engines` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free module `include/midigenesis/generators/engine_rules.h` / `src/generators/engine_rules.cpp` (picked up by the
`src/generators` glob). `engineRules(info, input)` lists the labelled rules for an engine and an input (register width
and role decide the register rule's guarantee and which pitch rules apply). `measureRules(info, input, notes)` measures
every listed rule on a render: checked, violations, rate. `renderRuleReport(registry, id, input, seed)` runs the engine
through the registry and measures it. `validateRuleReport(report)` refuses a report with an unlabelled rule, an
unmeasured guaranteed rule or a missing per-rule measurement. `formatRuleReport` prints one line per rule. No engine or
registry change, so outputs and fingerprints are unchanged.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `mg_core` (registry, theory scales, MG-621 strong beat) |
**Storage**: none | **Testing**: `engine_rules_check` (CTest `backlog.cap_0509b.ac01_rule_labels_and_violation_rates`,
`tests/generators/CMakeLists.txt`, pass text `engine_rules_check: OK`, timeout 600: renders every built-in engine once)
| **Target Platform**: Windows x64 of record, Linux and macOS dev | **Project Type**: library | **Constraints**:
deterministic, Qt-free, read-only over notes | **Scale/Scope**: every built-in engine on the catalogue fixture

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass |
| II. Local-first, deterministic core | Pass |
| III. Modular engines | Pass: report reads registry metadata and notes only |
| IV. MIDI correctness | Pass: span, duration, velocity and register measured on every render |
| V. Proportionate verification | Pass: one check over the whole catalogue plus planted lists and reports |
| VI. Honest claims | Pass: guaranteed rules are measured, not assumed; soft-rule rates reported as measured |
| VII. Provenance | Pass |

Post-design re-check: Pass.

## Project Structure

```text
include/midigenesis/generators/engine_rules.h
src/generators/engine_rules.cpp
tests/core_standalone/engine_rules_check.cpp
tests/generators/CMakeLists.txt
tests/governance/gate_core_step/core-step-dropped-tests.tsv   one row
```

## Complexity Tracking

None.
