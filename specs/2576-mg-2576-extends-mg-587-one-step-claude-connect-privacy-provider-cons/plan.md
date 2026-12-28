# Implementation Plan: MG-2576 One-step Claude connect residual (retired saved model on reopen; one connect flow)

**Branch**: `feat/r7-g008-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two Qt-free decisions in mg_core, next to MG-587's connector: (1) the reopen check of a saved model against the model list
kept with the saved settings, giving the announcement, 0 requests and the newest-Opus offer, plus applying the person's
answer and choosing the next AI step's model; (2) the ordered connect-flow steps for both entry points, consent first and a
loopback-only LM Studio offer. MG-587's `selectNewestOpus` gives the offer and `isLoopbackHost` (live_call_guard) decides
loopback, so no ordering or host rule is duplicated. The window wiring is a split for slot 8 (src/gui).

Added 2026-12-26: the wiring is part of this feature. src/gui/ai_connection.cpp asks before the look (askLocalLook), says when an
answer was not saved and renews the kept list after a key check; src/qt/providersettings.cpp gives the clock (tests can set it) and
saveKeptModelList. Tests: tests/gui/test_mg2576_retired_model_studio.cpp against a counting server on this computer.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core only (claude_connect.h, live_call_guard.h, core/json.h, core/result.h)
**Storage**: none (the kept list is input; writing it into the settings is the window split)
**Testing**: CTest, a Qt-free check program in mg_core_tests
**Target Platform**: Windows x64 (Linux/macOS dev platforms unaffected; no platform code)
**Project Type**: desktop application library (mg_core)
**Performance Goals**: n/a (lists of tens of models)
**Constraints**: Qt-free; no network; no key or account text in any output
**Scale/Scope**: one header, one source file, one check program, two CTests

## Constitution Check

- Principle I (platforms): no platform code. PASS.
- Qt-free core: the new files are in mg_core and include no Qt. PASS.
- Offline default and consent: the reopen check sends nothing; the flow puts consent before connect; only loopback is
  offered as local. PASS.
- No silent fallback or switch: a retired model is announced, never replaced without the person's answer. PASS.
- Spec Kit for an MG id: this folder. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2576-mg-2576-extends-mg-587-one-step-claude-connect-privacy-provider-cons/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/connect-reopen.md
└── tasks.md (from /speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/ai/connect_reopen.h      # new: decisions (reopen check, answer, next-step model, flow steps)
src/ai/provider/connect_reopen.cpp           # new
tests/core_standalone/mg2576_connect_reopen_check.cpp   # new: modes reopen, flow; planted reverted decisions
tests/privacy_provider_r7.cmake              # register backlog.r8_303.ac01/ac02
tests/governance/gate_core_step/core-step-dropped-tests.tsv   # rows for the two new Qt-free tests
```

**Structure Decision**: mg_core library code plus one check program, the same pattern as MG-2983/MG-2519 in this group.

## Complexity Tracking

None.

## Split (window wiring, slot 8)

The File > Connect AI item, the settings AI section's button, the reopen dialog that shows the announcement and asks, and
writing the kept model list into the saved settings at connect time are src/gui work for slot 8; they call these decisions.
