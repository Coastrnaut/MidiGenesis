# Implementation Plan: Unstated tempo and metre marked as changeable defaults (MG-1965)

**Branch**: `feat/r7-g050-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new planner prompt option `markDefaults` (off by default) changes only the brief part of the plan request and of repair
turns: each tempo or metre nobody chose is sent as a marked default line. The request event of a marked request records
`defaultsMarked: true`. `studio song create` turns the option on for new flows and stores `plan_defaults: "marked"` in the
flow record; a resumed flow reads the field and keeps the old text when it is absent (new-songs-only rule).

## Technical Context

**Language/Version**: C++20, CMake 3.25+

**Primary Dependencies**: mg_core (src/orchestration, Qt-free); mg_studio_cli (src/cli/studio)

**Storage**: workspace events (`plan.llm.request` payload) and the studio flow record draft (`studio.song`)

**Testing**: CTest; one in-process check program on mg_studio_cli + mg_core with a scripted mock provider
(`ai.prompt_defaults_marked`)

**Target Platform**: Windows x64 of record; Linux, macOS development

**Project Type**: library + CLI

**Performance Goals**: none (two text lines)

**Constraints**: option off = byte-identical requests (prompt pins, request digests, registered-run client); stored
session brief text unchanged; no provider contact; v1 prompt ignores the option

**Scale/Scope**: 3 source files, 1 test program

## Constitution Check

- I: C++/CMake only. PASS
- II: mg_core stays Qt-free and offline; no network. PASS
- III: provider use unchanged (consent, budget, mock only in tests). PASS
- V: targeted test with a planted fault. PASS
- VI: the mark states a fact (the person did not choose the value); no quality claim. PASS
- VII: no data leaves; no new stored personal data. PASS

## Project Structure

### Documentation (this feature)

```text
specs/1965-mg-1965-mgl-plan-and-diagnostics-system-create-part-2-of-part-4/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/plan-defaults.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/llm_song_plan.h  # PlanPromptOptions::markDefaults; planRequestBriefText()
src/orchestration/llm_song_plan.cpp                # request brief text, request event field
src/cli/studio/studio_song.cpp                     # flow record plan_defaults; option from the record
tests/cli/studio/song/prompt_defaults_check.cpp     # new: ai.prompt_defaults_marked
tests/core/CMakeLists.txt                          # registers it (next to studio_song_accept_plan_value_check)
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row when the core filter drops it
```

**Structure Decision**: the request text stays built in one place (llmPlanRepairRequest); the marking is a pure function
of the draft and the option so it can be tested without sending.

## Complexity Tracking

None.
