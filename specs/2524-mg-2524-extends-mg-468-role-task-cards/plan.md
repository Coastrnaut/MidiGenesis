# Implementation Plan: MG-2524 Extends MG-468 Role task cards

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2524-mg-2524-extends-mg-468-role-task-cards/spec.md`

## Summary

1. **Unreadable result row** (AC-1): in `roleTaskCardsFor` (`src/orchestration/roles/role_task_cards.cpp`), the per-task `listCandidates(service, t.record.id)` failure currently returns `cands.error()` for the whole set. Instead, the card keeps every readable candidate and gets one result with a new `TaskLastResult::unreadable` (reason code, record identity, text) per record that cannot be read; `lastResult` is unreadable when the newest record is. The session and attempt reads before it keep failing the whole load (FR-004). For a task with several candidates where only some fail to read, `listCandidates` (`src/orchestration/candidates/candidate_store.cpp:307`) returns one error from the internal `recordsOf`. The plan adds `listCandidatesEach(service, task)` to `include/midigenesis/orchestration/candidate_store.h`, returning one `Result<StoredCandidate>` per candidate record of the task (same order as `recordsOf`), so readable ones are kept and each failed one becomes an unreadable row. `listCandidates` itself is unchanged.
2. **Grouped view** (AC-2): a new pure function `groupTaskCards(const TaskCardSet&, const std::vector<Section>& sections)` in `include/midigenesis/orchestration/role_task_cards.h` returning `TaskCardGroups`: "Whole song" (cards whose `regionScope.song`), then one group per song section by `startBar` (a card goes to the section containing `regionScope.fromBar`), then "Other regions". Heading text names the label and bar range `bars <start>-<start+bars-1>`. Done count = cards with `TaskState::Succeeded` (`include/midigenesis/orchestration/task_lifecycle.h`). Text output `TaskCardGroups::text()`; "No tasks in this session" when empty.
3. **Split**: the studio drawing of group headings in `src/gui/role_task_cards_panel.cpp` is MG-2524 part 2 for the studio window slot.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev)

**Primary Dependencies**: mg_core (orchestration, workspace); no Qt in this part

**Storage**: none new; reads only (store byte-identical, FR-005)

**Testing**: CTest; stored fixtures with mock candidate records; no provider

**Target Platform**: Windows x64 (record), Linux and macOS (dev)

**Project Type**: desktop app, Qt-free core

**Performance Goals**: one extra pass over the cards; negligible

**Constraints**: mg_core Qt-free; card bytes unchanged for readable tasks (FR-003)

**Scale/Scope**: sessions of up to a few hundred tasks

## Constitution Check

- I Native toolchains: no change. PASS
- II Local-first, deterministic: pure, ordered by section start bar then queue order. PASS
- III Optional integrations: none touched. PASS
- IV MIDI correctness: no SMF change. PASS
- V Proportionate verification: two CTest tests with planted faults. PASS
- VI Honest quality: an unreadable record never supplies a model name; mock stays mock. PASS
- VII Provenance/privacy: reason codes and record hashes only, no content. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2524-mg-2524-extends-mg-468-role-task-cards/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/task-cards-ext.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/role_task_cards.h   # TaskLastResult::unreadable; TaskCardGroups; groupTaskCards()
src/orchestration/roles/role_task_cards.cpp            # per-task degradation; grouping; text
include/midigenesis/orchestration/candidate_store.h    # listCandidatesEach()
src/orchestration/candidates/candidate_store.cpp       # listCandidatesEach() beside recordsOf
tests/core_standalone/task_cards_ext_check.cpp         # new driver: modes ac01, ac02
tests/core/CMakeLists.txt                              # backlog.r8_251.ac01, backlog.r8_251.ac02
```

**Structure Decision**: extend the MG-468 files; one new driver.

## Complexity Tracking

None.

## Notes

- New tests: `backlog.r8_251.ac01`, `backlog.r8_251.ac02` (Qt-free core). Add honesty-reasons and core-step-dropped rows if needed.
- Split: MG-2524 part 2 (studio panel headings) to the studio window slot.
