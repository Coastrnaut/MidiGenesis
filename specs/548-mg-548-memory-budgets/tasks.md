# Tasks: MG-548 Memory budgets

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md
**Tests**: required (test-first; red phase recorded)

## Phase 1: Setup

- [X] T001 Add sources S818 (and reuse S750; renumbered from S814..S815 after an ID collision) to `docs/research/sources.json`, `docs/research/source-register.md`, `docs/round3/research/research-review.md`

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/core_standalone/memory_budget_check.cpp` (validation "16 MiB..64 GiB", megabyte conversion, estimate grows with notes, UndoHistory cap: bytes <= cap after every push, current kept, single oversized copy keeps only current, cap change trims at once, dropped count) and register `core.memory_budget_standalone`
- [X] T003 Write `tests/gui/test_memory_budget.cpp` (settings applied/invalid fallback, legacy notice text, render cache cap applied and refusal reported)
- [X] T004 Write `scripts/memory_budget_check.py` with fixtures `tests/fixtures/perf/memory_budget_*.json` and register `perf.memory_budget_checker`
- [X] T005 Record the red phase in `.autonomy/evidence/MG-548/red-phase.log`

## Phase 3: US1/US2 - caps and history (P1)

- [X] T006 [US1] Implement `include/midigenesis/core/memory_budget.h`, `src/core/memory_budget.cpp`
- [X] T007 [US1] Byte cap in `UndoHistory` (`include/midigenesis/core/project.h`, `src/core/project.cpp`)
- [X] T008 [US2] `StudioDocument::setMemoryBudget/memoryBudget/memoryNotice` (`src/gui/document.*`) and settings + notices in `MainWindow` (`src/gui/mainwindow.*`)

## Phase 4: US3 - audio (P2)

- [X] T009 [US3] Apply the render-cache cap and report refused renders in `MainWindow`

## Phase 5: US4 - measurement (P1)

- [X] T010 [US4] `tests/tools/memory_budget_bench.cpp` + `tests/perf/memory_budget_smoke.cmake` + `tests/performance.cmake` (smoke, record)
- [X] T011 [US4] Native run into `.autonomy/evidence/MG-548/memory.json` / `memory.log`

## Phase 6: Polish

- [X] T012 Research note `docs/round3/research/memory-budgets.md` (measurements, limits)
- [X] T013 Release + core-only builds, targeted ctest, research_check; verification log; scoped commit

## Dependencies

T002-T005 before T006-T010; T011 after T010; T012 after T011.
