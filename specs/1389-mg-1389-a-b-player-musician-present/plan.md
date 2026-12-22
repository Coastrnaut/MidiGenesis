# Implementation Plan: MG-1389 A/B player, musician: present

**Branch**: `feat/r7-g110-studio-window` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two Qt-free text rules join mg_core: `mg::orch::judgeDecisionText` (orchestration/pairwise_judge) turns an MG-631
PairDecision into one judge line (tie with both orders and picks when they disagree; the winner when both agree; no
verdict with the invalid order named; nothing loaded / another pair), and `mg::exporter::abRenderLabels`
(export/ab_audition) gives the two label lines of an AbPair (A raw, B aligned with the count of settings changed). The
A/B panel puts the labels first in its existing settings text and shows the judge line in a new read-only label
(`abAuditionJudge`) below the state line; `setJudgeDecision(decision, pairId)` hands it in and loading another pair
clears it. A Qt-free check runs both rules on planted fixtures and on planted "skipped step" variants that must be
caught; one QTest slot reads the panel texts (string content only, no widths).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (export, orchestration), Qt 6 Widgets for the panel
**Storage**: none | **Testing**: CTest: mg_core_tests check program; mg_studio_tests QTest slot
**Target Platform**: Windows x64 (record), Linux, macOS | **Project Type**: desktop app + core library
**Performance Goals**: n/a (text of one pair) | **Constraints**: mg_core Qt-free; offline; no provider call; goldens unchanged
**Scale/Scope**: 2 core files + headers, 1 panel, 1 check, 1 QTest slot

## Constitution Check

- I/II Native toolchains, Qt-free deterministic core: the rules are pure functions in mg_core. Pass.
- III Safe optional integrations: no provider; the decision is handed in by the host. Pass.
- V Proportionate verification: named tests with planted faults. Pass.
- VI Honest quality: a flipped judge never reads as a win; no invented verdict. Pass.
- Studio accessibility: new label read-only, accessible name, Tab-reachable through the panel's existing text area; no
  new button, menu item or shortcut (no Alt letter needed). Pass.
Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/1389-mg-1389-a-b-player-musician-present/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/ab-player-text.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/pairwise_judge.h   judgeDecisionText
src/orchestration/pairwise_judge.cpp
include/midigenesis/export/ab_audition.h             abRenderLabels
src/export/ab_audition.cpp
src/gui/ab_audition_panel.h/.cpp                     judge label, labels in the settings text, setJudgeDecision
tests/core_standalone/ab_player_text_check.cpp       ac01/ac02 + planted modes
tests/candidate_comparison.cmake                     registration (backlog.cap_0099.*)
tests/gui/test_ab_audition.cpp, tests/qt/CMakeLists.txt  slot judgeAndRenderLabels -> gui.ab_audition.judge_and_render_labels
tests/governance/gate_core_step/core-step-dropped-tests.tsv  rows for the new Qt-free tests (if dropped by the core filter)
```

**Structure Decision**: extend the existing MG-500/MG-631 files; no new module.

## Complexity Tracking

None.
