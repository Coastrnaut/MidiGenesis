# Implementation Plan: A role's tool loop keeps its time budget

**Branch**: `feat/mg-4649-role-loop-time-and-store` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4649-mg-4649-role-loop-time-and-store/spec.md`

## Summary

The loop guard of a role's tool loop (src/orchestration/roles/role.cpp, LoopBudgetGuard) refuses a turn unsent when the role's
calls or output tokens are spent, but only marks a late answer for time (MG-832). It gains a whole-loop time budget: the guard
notes the clock at its first send in this run and, before every later send, refuses with LimitExceeded `budget.time` when the time
since then is at or over the loop's budget. The refusal travels the path the call and token refusals already use (kFallbackBudget,
limitText): a first run does the role offline and names it among the roles a limit stopped; a resumed run stops at the role
(ruling 412). The composer's stop sentence gains a budget.time branch. A test seam passes a clock into the run so the window test
needs no waiting.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core orchestration (Qt-free); Qt 6 Widgets only in src/gui
**Storage**: none new (the durable loop records are unchanged: a refusal unsent keeps the turn sendable)
**Testing**: CTest; tests/core_standalone or tests/r6 (mg_core_tests), tests/gui (mg_studio_tests, offscreen)
**Target Platform**: Windows x64 (runs of record), Linux and macOS development
**Project Type**: desktop app with a Qt-free core
**Performance Goals**: one clock read per send; no measurable cost
**Constraints**: mg_core never links Qt; no provider calls in tests; nothing resent automatically
**Scale/Scope**: about 60 lines of product code in 4 files, 2 test files

## Constitution Check

- Principle I (platforms): Windows primary; no platform code. PASS.
- Qt-free core: the guard, ProviderBudget and SessionConfig stay in mg_core without Qt. PASS.
- Offline default / spend safety: the change only refuses sends; no new outbound path, no resend, no silent fallback (a first
  run's offline role is named, as for the call limit). PASS.
- Locks, transactional changes: proposals staged before the refusal are kept by the existing path. PASS.
- Tests first and planted faults (tick rule): each behaviour FR has a red test and a plant patch. PASS.

Re-check after design: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4649-mg-4649-role-loop-time-and-store/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/loop-time-budget.md
├── checklists/requirements.md
└── tasks.md (from /speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/role.h          ProviderBudget::maxLoopMillis (0 = maxMillis x turns)
src/orchestration/roles/role.cpp                  LoopBudgetGuard: first-send time, budget.time refusal; loop limit passed in
include/midigenesis/orchestration/coordinator.h   SessionConfig::roleClockMs (optional clock for the roles' budgets, a test seam)
src/orchestration/coordinator.cpp                 passes roleClockMs into each role's ProviderBudget::nowMs
src/gui/composer_session.h/.cpp                   setRoleClock (test seam, like setOfflineSource); budget.time stop sentence
tests/r6/provider_cancel/role_loop_time_check.cpp new: the guard and the loop (test clock, scripted provider)
tests/gui/test_mg4649_loop_time.cpp               new: resumed run stopped by time, its sentence, reopen sends nothing
tests/*/CMakeLists.txt                            registrations backlog.mg_4649.core_<case>, backlog.mg_4649.window_<case>
```

**Structure Decision**: the check lives in the existing guard so every tool loop of a role (durable or in memory) gets it; nothing in
the durable loop store changes.

## Complexity Tracking

No constitution violations. The clock seam in SessionConfig and ComposerSessionService exists only to test without waiting; it is
empty in the product and then the steady clock is used, as today.
