# Implementation Plan: Provider limits authoritative or unknown, context fit warning, effort on the wire (MG-2577)

**Branch**: `feat/r7-g002-privacy` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Two Qt-free read models are added next to MG-588's derivation in mg_core: `contextFit` (fits, too small, unknown, with the
plan's input estimate and the output limit) and `limitsView` (each limit as the provider's value, the person's setting or
"unknown" with the working assumption named separately). The provider parameters panel shows the context-fit warning in its
existing message line; its value rows stay byte-identical. A Qt test proves the wire: the Claude request body built from
the saved provider settings omits effort for a no-effort model and carries an explicit supported level.

## Technical Context

**Language/Version**: C++20, CMake presets

**Primary Dependencies**: mg_core (ai/model_parameters, ai/claude_connect), mg_qtsupport (provider_parameters, claude body
builder), mg_gui (provider_parameters_panel)

**Storage**: existing provider settings (QSettings ini in tests); no layout change

**Testing**: `mg_core_tests` program `provider_limits_check` (CTest `backlog.r8_304.ac01`, `backlog.r8_304.ac02`); Qt test
`test_provider_wire_effort` (tests/qt, globbed); GUI slot in tests/gui/test_provider_parameters_panel.cpp

**Target Platform**: Windows x64 of record; Linux and macOS dev

**Project Type**: desktop app with Qt-free core

**Performance Goals**: n/a (pure functions)

**Constraints**: mg_core stays Qt-free; no network; planted model lists and mock ports only

**Scale/Scope**: about 80 lines of core code, 10 lines of panel code, three test files

## Constitution Check

- II Local-first deterministic core: pure functions, no provider contact. Pass.
- III Modular: core read models, the GUI only displays. Pass.
- V Proportionate verification: targeted tests with a planted fault (warning removed). Pass.
- VI Honest claims: unknown limits are said to be unknown. Pass.
- VII Privacy: no key persisted; test keys contain "fake". Pass.

Post-design re-check: Pass.

## Project Structure

```text
include/midigenesis/ai/model_parameters.h        # ContextFit, contextFit(), LimitView, limitsView(), kPlannedRequestInputTokens
src/ai/provider/model_parameters.cpp             # implementations
src/gui/provider_parameters_panel.h/.cpp         # setPlannedInputTokens(); refresh() shows the warning in the message line
tests/core_standalone/provider_limits_check.cpp  # ac01 (fit + planted fault), ac02 (retired-newest flow + limits view)
tests/qt/test_provider_wire_effort.cpp           # AC-3 wire body from saved settings
tests/gui/test_provider_parameters_panel.cpp     # panel warning slot
tests/privacy_provider.cmake                     # register backlog.r8_304.ac01 / ac02
```

**Structure Decision**: the read models sit with the derivation they read; the panel already owns a message line, so no new
control (no IA catalogue change).

## Complexity Tracking

No violations.

## Results

Targeted run 2026-12-22 (slot 2, Release Ninja): backlog.r8_304.ac01, backlog.r8_304.ac02, test_provider_wire_effort, test_provider_parameters, test_provider_parameters_panel, governance.r6_test_honesty, governance.gate_core_step_dropped_list(_selftest) passed. Planted always-fits rule refused. No golden changed.
