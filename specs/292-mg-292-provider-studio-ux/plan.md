# Implementation Plan: MG-292 Provider studio UX

**Branch**: `worktree-agent-ad4cc50045413fdd8` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/292-mg-292-provider-studio-ux/spec.md`

## Summary

One studio panel, "Provider studio", that integrates what already exists for model providers: the mode
(Offline default, Mock demo, Local server, Claude), consent state and revocation (MG-171), credentials and
accounts with masked keys and manual Switch account (MG-169/MG-172 amendment), model status with an explicit
"Check status" action, cost (user prices, worst-case estimate, session budget; MG-176) and transcript settings
(retention, sharing; MG-179). Every Local/Claude action passes the studio consent gate, then privacy filter ->
budget -> (Claude: account failover) -> adapter. No background traffic: process-wide transport counters in the
single guarded transport and the system host resolver prove zero attempts at startup, idle and while editing.

## Technical Context

**Language/Version**: C++20, MSVC (VS 2022+), /W4 /WX
**Primary Dependencies**: Qt 6 Widgets/Network (studio and service layer only); mg_core unchanged
**Storage**: per-user QSettings (INI in tests) group `studio/` (version 1), no secrets; transcripts via TranscriptStore
**Testing**: QtTest offscreen (`tests/gui/test_provider_studio.cpp`, `tests/qt/test_studio_prefs.cpp`), loopback MockHttpServer only; Qt-free core build unchanged
**Target Platform**: Windows 11 x64
**Project Type**: desktop application (studio) + Qt service library
**Performance Goals**: panel construction < 100 ms; zero idle work (no timers that touch providers)
**Constraints**: zero network without explicit action + consent; key text never in UI/settings/transcripts; no price constants
**Scale/Scope**: ~700 lines GUI, ~200 lines service, ~500 lines tests

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I Native toolchain | MSVC/CMake presets; Qt only in src/qt and src/gui | PASS |
| II Offline deterministic core | Core untouched; offline default; no automatic contact; counters prove it | PASS |
| III Safe optional integrations | Providers opt-in, consent per destination/model, budget fail-closed, no silent fallback, mock labelled | PASS |
| IV MIDI correctness | Not affected (no score changes) | PASS |
| V Test-first evidence | Red log `.autonomy/evidence/MG-292/red-phase-build.log` before implementation | PASS |
| VI Honest quality | Mock never presented as a real model; no real model run claimed; no real network in tests | PASS |
| VII Provenance, privacy | Redacted transcripts only, masked keys only, S072/S074 cited, no new external source | PASS |

Post-design re-check: PASS. Threat surface: no new network code; the counters are passive increments in the
existing transport (`src/qt/llm.cpp`) and resolver (`src/qt/netpolicy.cpp`).

## Project Structure

### Documentation (this feature)

```text
specs/292-mg-292-provider-studio-ux/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/provider-studio.md
├── checklists/requirements.md, checklists/provider-studio-quality.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/transport_counters.h   # new: TransportCounters, transportCounters()
src/qt/transport_counters.cpp                 # new: atomics
src/qt/llm.cpp                                # +2 increments in guardedPostJson
src/qt/netpolicy.cpp                          # +1 increment in systemHostResolver lambda
include/midigenesis/qt/studioprefs.h          # new: StudioProviderPrefs load/save/validate, cost text
src/qt/studioprefs.cpp                        # new
src/gui/provider_studio.h / .cpp              # new: ProviderStudio widget
src/gui/mainwindow.h / .cpp                   # minimal: create the panel as a dock, accessor providerStudio()
tests/gui/test_provider_studio.cpp            # new (auto-globbed)
tests/qt/test_studio_prefs.cpp                # new service-layer tests
docs/research/round2-musical-intelligence.md  # MG-292 entry (S072, S074)
```

**Structure Decision**: GUI in new files to avoid conflicts with MG-293 (composer workbench); MainWindow gets
small hunks only (member, dock creation, accessor).

## Complexity Tracking

None.
