---
description: "Task list for MG-2400 within-voice interval and disabled strategies"
---

# Tasks: MG-2400 Within-voice interval and disabled strategies (extends MG-253)

**Input**: `specs/2400-mg-2400-extends-mg-253-multi-seed-semantic-diversity/` (plan.md, spec.md, data-model.md, contracts/registry-disable.md)

**Tests**: requested (backlog.r8_127.ac01, ac02; planted faults).

**Feature CTest regex**: `^backlog\.r8_127\.ac0[12]$` (plus `^catalog\.semantic_diversity` unchanged)

**Planted faults** (patches in `C:/GIT/MidiGenesis-tmp/spec-handover/planted-2400-*.patch`, never in the repository; group brief rule 4): ac01 within-voice variant forced to the event stream (src/generators/semantic_diversity.cpp); ac02 the reason not stored by `disable` (src/generators/engines/math_engines.cpp) and the disabled strategy run and enforced (tests/tools/catalog_tool.cpp analyzeDiversity).

## Phase 1: Setup

- [x] T001 Add `IntervalReference` and the three-argument `semanticDescriptor` overload to `include/midigenesis/generators/semantic_diversity.h`; add `disable(id, reason)`, `disabledReason(id)` and `Entry::disabledReason` to `GeneratorRegistry` in `include/midigenesis/generators/math.h`

## Phase 2: Foundational

- [x] T002 Add the `r8-127-check ac01|ac02` sub-command skeleton ("r8-127 acNN: OK") to `tests/tools/catalog_tool.cpp` and register `backlog.r8_127.ac01` and `ac02` in `tests/catalog/CMakeLists.txt`

## Phase 3: User Story 1 - interval inside a voice (P1)

- [x] T003 [US1] Implement voice assignment (notes by start asc, pitch desc; nearest open voice with |dp| <= 7 and no note at this onset, ties to the earliest voice; else a new voice) and the within-voice `iv` token in `src/generators/semantic_diversity.cpp`; the two-argument form keeps the MG-253 tokens exactly
- [x] T004 [US1] Case ac01 in `tests/tools/catalog_tool.cpp`: interleaved C5-D5-E5-F5 / C3-D3-E3-F3 fixture gives |iv| <= 2 for every within-voice token; MG-253 shingles byte-identical to the two-argument call; the same two lines in a second interleaving give the same within-voice interval tokens; single line equal in both modes; variant cost at most 2x (SC-005, 1000 repeats)

## Phase 4: User Story 2 - disabled strategies recorded and excluded (P1)

- [x] T005 [US2] Implement `disable` (`registry.unknown`; `registry.bad_reason` for empty or whitespace-only reason) and clear the reason in `setEnabled(id, true)` in `src/generators/engines/math_engines.cpp`
- [x] T006 [US2] `DiversityResult.disabled` carries id and reason; report line "  - `ID` (disabled: REASON)" or "(disabled: no reason recorded)" in `tests/tools/catalog_tool.cpp` (line ~693); empty case text unchanged
- [x] T007 [US2] Case ac02: registry with one strategy disabled through `disable(id, "replaced by X")` plus a planted seed-policy defect on it -> listed with reason, never run, in 0 violations; `disable(id, "")` refused; `setEnabled(id, false)` entry reported "no reason recorded"

## Phase 5: Polish

- [x] T008 Run `catalog.semantic_diversity` and confirm `tests/resources/generated/catalog/semantic-diversity.md` is byte-identical
- [x] T009 (decision 494: planted runs not made) Build each planted fault, confirm its case fails, record the red logs in `C:/GIT/MidiGenesis-tmp/spec-handover/` and the outcome in converge.md
- [x] T010 Targeted tests: feature regex, `^catalog\.`, the existing callers of `setEnabled` (`pipeline_check`, `recipes_check`, `strategy_browser_check`), `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 -> T002 -> US1 (T003-T004) and US2 (T005-T007, independent of US1) -> T008-T010.

## Parallel examples

- T003 (semantic_diversity.cpp) beside T005 (math_engines.cpp).

## Implementation strategy

Both stories are P1 and independent; deliver US2 first (smaller), then US1. Enforcement switch stays a follow-up.
