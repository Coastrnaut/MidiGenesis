# Implementation Plan: A detached plan stays detached after a candidate is applied (MG-4053)

**Branch**: `fix/recheck-studio-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4053-mg-4053-apply-detaches-plan-copy/spec.md`

## Summary

One plan rule for every way of applying music. `envelopeWithScore` (src/workspace/document_bridge.cpp:54-80) already holds
the rule a studio edit follows: attached and changed music becomes detached with the reason and the score's plan mirror
(`metadata["mgl.plan"]`) is removed; attached and the same music stays attached; detached loses any mirror left; a plan
imported with the score but never compiled becomes a detached reference. Two other places build new versions by hand and
keep the mirror:

1. `applyManualEdit` (src/workspace/envelope.cpp:246-259), used by applying a kept candidate
   (src/orchestration/candidates/candidate_flow.cpp:407), re-importing a candidate (reimport_candidate.cpp:178) and a MIDI
   or MusicXML re-import (src/workspace/midi_reimport.cpp:89). It keeps its two lock checks and then returns
   `envelopeWithScore(base, edited, reason)`.
2. `changeFrom` (src/workspace/commands.cpp:73-94), used by `change.stage` and `change.commit` (the command line and MCP
   propose a score). When a score is given, the proposed envelope is `unwrap(envelopeWithScore(s.envelope, score, reason))`.

The workbench (src/gui/composer_workbench.cpp:277-297) reads the mirror; with it gone and the version detached it already
says "The plan is detached (<reason>) ..." and offers no proposals. Undo restores the whole earlier version
(document_bridge.cpp:277-281, `WorkspaceService::restore`), so AC-2 needs no code; the test proves it.

## Technical Context

**Language/Version**: C++20 (MSVC 2022; GCC/Clang presets)
**Primary Dependencies**: mg_core workspace layer (envelope, document bridge, commands); studio panels for the test
**Storage**: the song's workspace (unchanged format; new versions simply lack the mirror when detached)
**Testing**: one QtTest program in tests/gui (studio panels offscreen on a real workspace), one Qt-free core check in
tests/core_standalone registered on mg_core_tests
**Target Platform**: Windows x64 (record), Linux, macOS (development)
**Project Type**: desktop studio + command line + MCP
**Performance Goals**: none (one comparison of two scores per apply, as a studio edit already does)
**Constraints**: mg_core stays Qt-free; stored versions are never rewritten; locks and stale bases refused as today
**Scale/Scope**: two functions changed (about 15 lines), two test programs

## Constitution Check

- I Native toolchains: C++/CMake only. Pass.
- II Local-first deterministic core: the rule lives in mg_core; no network; same input gives the same envelope. Pass.
- III Modular engines: no engine change. Pass.
- IV MIDI correctness: note data untouched; only plan metadata of new detached versions. Pass.
- V Proportionate verification: person's-way studio test, a core check of the four ways, one planted fault. Pass.
- VI Honest claims: the differences are named (same-music apply now stays attached; old stored versions keep their mirror
  until their next version; a detached version's package no longer carries the plan text). Pass.
- VII Provenance: the detach reason each way gives today is kept. Pass.
- Studio 2.0 durable composition: lock checks and stale-revision refusal unchanged; the service still validates. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4053-mg-4053-apply-detaches-plan-copy/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/apply-rule.md
└── tasks.md
```

### Source Code

```text
src/workspace/envelope.cpp        # applyManualEdit: lock checks, then envelopeWithScore
src/workspace/commands.cpp        # changeFrom: proposed envelope from envelopeWithScore
tests/gui/test_mg4053_apply_detaches_plan.cpp        # studio: workbench + kept candidates panel on a workspace
tests/core_standalone/mg4053_apply_rule_check.cpp    # Qt-free: the four ways and old stored versions
tests/qt/CMakeLists.txt, tests/ai_actions.cmake or the workspace test list   # registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv               # sorted row for the new Qt-free test
```

**Structure Decision**: change the two hand-built paths to call the one existing rule; no new public function.

## Complexity Tracking

None.
