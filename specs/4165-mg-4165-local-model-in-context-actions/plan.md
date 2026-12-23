# Implementation Plan: Vary, Regenerate and Revise can use a connected local model (MG-4165)

**Branch**: `fix/mg-4165-local-context` (from main; MG-4048 is on main) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: specs/4165-mg-4165-local-model-in-context-actions/spec.md; dependency MG-4048 (on main since batch P).

## Summary

The context actions get their route from `StudioAiConnection::bindContextActions` (src/gui/ai_connection.cpp:478), which
asks `peek()` for a route and hands the action window a seam, a profile id and a model; when no route can be built it
hands over an empty seam and drops the reason (`setProviderSeam({}, {}, {}, false)`). `peek()` and `route()` already
follow the chosen provider (`entryFor(ps.provider)`), so the ledger's "Claude only" is not the literal cause; the MG-4048
window test shows the local route is still refused after the start screen connects a loopback model.

Work, in order:

1. **Probe (T001)**: the new window test prints the reason the binding receives after the local model is connected
   (the route's `unavailable` text, and whether `bindContextActions` ran after `useLocalOffer`). research.md R2 records it.
2. **Reason to the window (AC-3)**: `ContextProviderInfo` gets the reason; the route item reads "Connected model (none:
   <reason>)" and the status line names it instead of "No provider is available."
3. **Fix the binding (AC-1, AC-4)**: whatever the probe names is fixed where it lives (the binding, or the moment it
   runs), limited to what the context actions need; Claude and the API route keep their behaviour.
4. **No paid route in its place (AC-2)**: unchanged rules (the route is the chosen provider only); the test proves it
   with a stored Claude key and a Claude stand-in that must receive nothing.

## Technical Context

**Language/Version**: C++20 (MSVC 2022)
**Primary Dependencies**: mg_gui (StudioAiConnection, ContextAiActions, ContextActionDialog), mg_qt provider chain
**Storage**: song workspace in a temporary folder (unchanged schema)
**Testing**: one QtTest program in tests/gui (mg_studio_tests), offscreen; a loopback stand-in server (MockHttpServer as in
test_mg4048) and labelled MOCK adapters behind the real provider chain; no network, no provider
**Target Platform**: Windows x64 (record), Linux, macOS (development)
**Project Type**: desktop studio
**Constraints**: mg_core unchanged (Qt-free); offline default, no silent fallback or switch, no automatic resend; changes
in document.cpp/mainwindow.cpp kept to none (other agents edit them)
**Scale/Scope**: about 20-40 lines in ai_connection.cpp and the context action window, one test program

## Constitution Check

- I Native toolchains: C++/CMake only. Pass.
- II Local-first: the local loopback model works in local-only mode; no remote fallback. Pass.
- III-IV: no engine or MIDI change. Pass.
- V Proportionate verification: the window test the person's way, with a planted fault. Pass.
- VI Honest claims: the cause is recorded only after the probe; the ledger's wording is corrected in research.md. Pass.
- Studio 2.0: candidates stored before display (MG-4048), provider per role unchanged, announced offline. Pass.

## Project Structure

```text
specs/4165-mg-4165-local-model-in-context-actions/  plan.md research.md data-model.md quickstart.md contracts/ tasks.md
src/gui/ai_connection.cpp            # bindContextActions: pass the reason; the binding fix named by the probe
src/gui/context_action_dialog.h/.cpp # ContextProviderInfo.unavailable; route label and status line
src/gui/context_ai_actions.h/.cpp    # setProviderSeam with the reason
tests/gui/test_mg4165_local_context_actions.cpp
tests/qt/CMakeLists.txt              # registration
```

**Structure Decision**: keep the fix inside the connection's binding and the action window; no change to the provider
chain or to the compose path.

## Complexity Tracking

None.
