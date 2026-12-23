# Implementation Plan: A new part can be accepted while the song still has its plan (MG-4112)

**Branch**: `fix/recheck-studio-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4112-mg-4112-part-accepted-while-plan-exists/spec.md`; dependency MG-4053
(`specs/4053-mg-4053-apply-detaches-plan-copy`, same branch).

## Summary

Step 4 of the selective merge (src/workspace/selective_merge.cpp:821-829) compares each side's plan as
"<attached|detached|none>:<plan hash>" and reports plan_not_merged when the incoming value equals neither the base's nor the
current side's. A part alternative is stored detached (its music changed, MG-328 / MG-4053), so its value "detached:H"
differs from "attached:H" on both other sides although the plan H is the same. Every merge, promotion and proposal
acceptance shares this function (stageMerge / stagePromotion: `studio proposals accept`, `studio branch merge`,
`midigenesis_ws merge|promote`, the studio window's Promote candidate and Merge from branch).

The fix compares the plan itself: a side's plan key is "none" when it has no plan, otherwise the plan's content hash; the
attached or detached state is left out. The conflict values (MergeValue.planHash, shown in the conflict rows) stay as they
are, so the question and its text do not change. The merged version's plan state is already decided by
`envelopeWithScore(current, merged music, ...)` (step 5), which detaches the current plan when the music changed.

## Technical Context

**Language/Version**: C++20 (MSVC 2022; GCC/Clang presets)
**Primary Dependencies**: mg_core workspace layer (selective merge, envelope); mg_ws_cli (midigenesis_ws studio host) and
mg_gui (MainWindow) for the tests
**Storage**: song workspace folders (SQLite) made by the test in a temporary directory; unchanged schema
**Testing**: one QtTest program in tests/gui (mg_studio_tests; the command line in process through mg::wscli::run, and the
studio window offscreen), one Qt-free check in tests/core_standalone (mg_core_tests)
**Target Platform**: Windows x64 (record), Linux, macOS (development)
**Project Type**: desktop studio + command line
**Performance Goals**: none (one hash comparison)
**Constraints**: mg_core stays Qt-free; plans never merged; locks and stale bases refused as today; no provider call
**Scale/Scope**: one comparison changed (about 6 lines), two test programs

## Constitution Check

- I Native toolchains: C++/CMake only. Pass.
- II Local-first deterministic core: the change is in mg_core, Qt-free, deterministic. Pass.
- III Modular engines: no engine change. Pass.
- IV MIDI correctness: no note data change. Pass.
- V Proportionate verification: person's-way tests (command line in process, studio window offscreen), a core check, one
  planted fault. Pass.
- VI Honest claims: the reproduction on drop 37b6567bed is recorded in research.md; nothing else is claimed. Pass.
- VII Provenance: no change to records. Pass.
- Studio 2.0 durable composition: plans never merged, locks and stale revisions still refused, the target keeps its plan.
  Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4112-mg-4112-part-accepted-while-plan-exists/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/plan-comparison.md
└── tasks.md
```

### Source Code

```text
src/workspace/selective_merge.cpp                  # step 4: plan key without the attached/detached state
tests/gui/test_mg4112_part_accepted_with_plan.cpp  # command line in process + studio window, offscreen
tests/qt/CMakeLists.txt                            # registration and mg_ws_cli link
tests/core_standalone/mg4112_plan_conflict_check.cpp  # Qt-free: real plan changes stay conflicts
tests/workspace/CMakeLists.txt                     # registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # sorted row for the Qt-free test
```

**Structure Decision**: change only the conflict decision; keep the conflict values and the question as they are.

## Complexity Tracking

None.
