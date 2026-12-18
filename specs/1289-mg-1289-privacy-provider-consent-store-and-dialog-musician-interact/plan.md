# Implementation Plan: Hand off from the failure notice to offline work

**Branch**: `feat/w1-g001-provider` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

The offline fallback panel (the failure notice) gains "Hand off...": for a selected offer with a session it calls an
opener the studio shell sets; the shell's opener opens the MG-461 ProviderHandoffDialog over the attached workspace's
composer services for that session, every role, Offline preselected. A Qt-free helper turns an offer into the handoff
scope. An unwired panel disables the action and says so. A Qt-free check runs the acceptance flow (three-task guided
session, middle role failed at a provider, notice -> handoff to Offline -> moved ids, no dispatch to the finished role,
song finishes); an offscreen check drives the panel -> dialog path and the planted unwired panel; the composer journey
test checks the studio wires the opener.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (gui only)
**Primary Dependencies**: mg::orch offline_fallback (MG-462), provider_handoff (MG-461), session service (MG-359)
**Storage**: unchanged (assignments through MG-494)
**Testing**: `backlog.cap_0003.ac01_fail_middle_role_handoff_offline` (mg_core_tests, Qt-free);
`gui.offline_fallback_panel` (extended, offscreen); `gui.composer_journey` (one wiring assertion)
**Constraints**: core stays Qt-free; nothing sent; no consent needed for offline; no provider target on this path
**Scale/Scope**: one core helper, one panel action, one shell wiring, one dialog opener helper

## Constitution Check

- Qt-free core: pass (helper in mg_core; widgets in mg_gui).
- Offline default, no silent switch: pass (Offline only, chosen by the person; nothing sent).
- Person decides: pass (applyHandoff remains user-only).

Re-check after design: pass.

## Project Structure

```text
include/midigenesis/orchestration/offline_fallback.h   # handoffScopeForOffer
src/orchestration/offline_fallback.cpp
src/gui/offline_fallback_panel.{h,cpp}                  # Hand off... action, opener, reachability
src/gui/provider_handoff_dialog.{h,cpp}                 # openOfflineHandoff helper
src/gui/studio_shell.cpp                                 # wires the opener
tests/core_standalone/notice_handoff_offline_check.cpp  # new (acceptance flow)
tests/core/CMakeLists.txt                                # registration
tests/gui/test_offline_fallback_panel.cpp               # panel -> dialog; planted unwired panel
tests/gui/test_composer_journey.cpp                     # the studio wires the opener
```

## Artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/notice-handoff.md](contracts/notice-handoff.md),
[quickstart.md](quickstart.md)
