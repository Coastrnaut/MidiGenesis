# Implementation Plan: Branch verbs on a stock song, named musical problems and line-by-line replay (MG-2663)

**Branch**: `feat/g-workspace` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Add `semanticFindingText` (one plain sentence per MG-745 finding) and a `text` field in `semanticFindingJson`, so every
merge report names the musical problem before anything is written. Add one Qt-free check program on the stock song
`examples/morning_canon.mgl` (imported into an in-memory workspace with a fixed clock and seeded ids) with four modes:
`semantic` (refused merge names the problem, nothing changes; accepted merge keeps the sentences), `hashes` (promote,
merge and restore heads equal pinned envelope and score hashes; the studio's own path on a copy gives the same facts),
`stale` (stale base refused, exit 7, nothing changes) and `replay` (the named script `branch-verbs` runs with a
transcript and replays with every line identical).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core, mg_studio_cli (both Qt-free)
**Storage**: in-memory workspace store (MemoryWorkspaceStore); no schema change
**Testing**: CTest `core.r6_studio_branch_stock_{semantic,hashes,stale,replay}` (mg_core_tests program
`r6_studio_branch_stock_check`), plus the existing `core.r6_studio_branch`, `core.semantic_merge*`, `cli.r6_studio_branch`
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Project Type**: desktop app + CLI; core library change plus tests
**Performance Goals**: each mode under 60 s
**Constraints**: offline; existing report fields unchanged; no new command, flag or exit code
**Scale/Scope**: 3 source files, 1 test program, 1 cmake block, 4 dropped-list rows

## Constitution Check

- II Local-first deterministic core: Qt-free, offline, fixed clock and seeded ids. PASS
- V Proportionate verification: four targeted modes on a shipped song. PASS
- VI Honest quality: the sentence is derived only from the finding's recorded facts; no judgement added. PASS
- Studio 2.0: every verb goes through the one workspace service; refusals change nothing (checked). PASS

## Project Structure

```text
specs/2663-.../ plan.md research.md data-model.md quickstart.md contracts/semantic-text.md checklists/
include/midigenesis/workspace/merge_conflicts.h   semanticFindingText
src/workspace/merge_conflicts.cpp                 sentence + "text" in semanticFindingJson
src/cli/studio/studio_branch.cpp                  "text" in the semantic item schema
tests/cli/studio/branch/studio_branch_stock_check.cpp   new check program (4 modes)
tests/core/CMakeLists.txt                         registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv   4 rows (if the core filter drops them)
```

## Complexity Tracking

None.
