# Implementation Plan: MG-2709 MGL grammar as an optional plan prompt reference

**Branch**: `feat/r7-g046-mgl` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`PlanPromptOptions::grammar` (default false). In `llmPlanRepairRequest` (which `llmPlanRequest` calls), when it is on
and the version is not 1, the system text gets "\n\n" + plan.grammar v1 + `mgl::mglGrammarEbnf()` appended after the
lessons block. The header is a new catalogue entry with its own pin; no other pin changes.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: orchestration (llm_song_plan, prompt_kit) and mgl (grammar_export), both in mg_core

**Storage**: none

**Testing**: CTest `ai.mg2709_plan_grammar` (mg_core_tests program) plus the existing `core.prompt_kit` pin check and `ai.prompt_kit_lessons`

**Target Platform**: Windows x64 of record; Linux/macOS dev

**Project Type**: core library

**Performance Goals**: n/a (request text assembly)

**Constraints**: defaults unchanged (bytes and digests); version 1 never changes; existing pins unchanged; Qt-free core

**Scale/Scope**: one option, one catalogue entry, one pin, one check

## Constitution Check

- II Offline Qt-free core: mg_core only; building a request sends nothing. PASS
- III Safe integrations: opt-in only; the person or lane chooses what is sent; no provider is contacted here. PASS
- V Proportionate verification: one core check with a planted fault. PASS
- VI Honest quality: the header says it adds no rule; no benefit is claimed. PASS

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/llm_song_plan.h   # PlanPromptOptions::grammar
src/orchestration/prompt_kit.cpp                    # plan.grammar v1 (kPlanGrammarV1)
src/orchestration/llm_song_plan.cpp                 # append in llmPlanRepairRequest
tests/core_standalone/prompt_kit_check.cpp          # the new pin
tests/mgl/mg2709_plan_grammar_check.cpp             # new check
tests/mgl/CMakeLists.txt                            # ai.mg2709_plan_grammar
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row if the gate's core filter drops it
```

**Structure Decision**: the grammar text stays generated (`mglGrammarEbnf`), so the block always matches `mgl grammar`; only the header is pinned.

## Complexity Tracking

None.
