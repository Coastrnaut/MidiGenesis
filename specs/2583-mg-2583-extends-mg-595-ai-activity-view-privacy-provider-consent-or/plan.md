# Implementation Plan: AI activity view additions: cancelled runs, keyboard reach, unknown counts (MG-2583)

**Branch**: `feat/r7-g001-privacy` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2583-mg-2583-extends-mg-595-ai-activity-view-privacy-provider-consent-or/spec.md`

## Summary

Extend the MG-595 read model `orch::buildAiActivity` with the 5 newest cancelled song sessions (cancel time, roles, provider
requests by those roles sent after the cancel) and a count of earlier ones; name unknown cost and unknown token use in the cost
line; show the cancelled section in the window's view; and prove keyboard reach of the status-bar button under a long status
message. Reads only; nothing is written or sent.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang)

**Primary Dependencies**: mg_core (orchestration, workspace provider ledger); Qt 6 Widgets for the view only

**Storage**: existing workspace store, read only (sessions, tasks, provider attempts)

**Testing**: CTest: `backlog.r8_310.ac01` (mg_core_tests program `ai_activity_cancel_check`), `test_ai_activity_reach` (mg_studio_tests),
plus the existing `core.ai_activity` and `test_ai_activity_view`

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: one extra pass over cancelled sessions and the attempts of stored budget periods; negligible

**Constraints**: Qt-free core; building the activity writes nothing (existing event count check); MG-595 texts unchanged except the
new section and sentence

**Scale/Scope**: 2 core files, 1 GUI file, 2 tests

## Constitution Check

- I Native toolchains: C++/CMake. Pass.
- II Offline deterministic core: read model in mg_core, no network. Pass.
- III Safe integrations: mock ledger records only; no provider. Pass.
- IV MIDI correctness: untouched. Pass.
- V Proportionate verification: named tests with planted MG-595 behaviour. Pass.
- VI Honest claims: unknowns named, never zero; costs still labelled estimates. Pass.
- VII Privacy: shows roles and counts only, no request content. Pass.

Post-design re-check: all pass.

## Project Structure

### Documentation (this feature)

```text
specs/2583-mg-2583-extends-mg-595-ai-activity-view-privacy-provider-consent-or/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/ai-activity-additions.md, tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/ai_activity.h   # ActivityCancelled, AiActivity::cancelled/earlierCancelled, ActivityCost::unknownUsageAttempts
src/orchestration/ai_activity.cpp                 # read cancelled sessions and attempts after the cancel; texts
src/gui/ai_activity_view.cpp                      # "Recently cancelled" section
tests/core_standalone/ai_activity_cancel_check.cpp  # backlog.r8_310.ac01 (AC-1, AC-3)
tests/ai_actions.cmake                            # registration
tests/gui/test_ai_activity_reach.cpp              # AC-2 (globbed into mg_studio_tests)
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row for the new core test if the core filter drops it
```

**Structure Decision**: extend the MG-595 files only; the provider window (slot 8) is not touched.

## Complexity Tracking

None.
