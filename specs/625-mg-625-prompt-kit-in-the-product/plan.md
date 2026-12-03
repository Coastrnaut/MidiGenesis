# Implementation Plan: Prompt kit in the product

**Branch**: `feat/mg-625-prompt-kit` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/625-mg-625-prompt-kit-in-the-product/spec.md`

## Summary

One versioned prompt catalogue in the Qt-free core (`midigenesis/orchestration/prompt_kit.h`) holds the product prompts
of this feature with id, version, lab source and SHA-256: the MG-593 plan prompt and repair wording (v1, historical) and
the lab-kit versions (v2), the melody hook prompt (v1 historical, v2 with chords per beat), the critic MGL-diff prompt,
the album bible, track list and pairwise judge prompts with their repair texts. `{{NAME}}` templates render strictly.

The MG-593 planner builds its request from the catalogue (`PlanPromptOptions`: version 2 by default, kit enforcement
off, local reasoning `low`). `checkLlmPlanReply` gains an options overload that attaches the MG-619 lint report and
`plan.kit.*` advisories; the planner refuses lint errors of model replies and sends the v2 repair turn (`code | where |
message | required: hint` per reason plus the bounded lint report). `PlanReason` gains an optional `hint`, serialized
only when non-empty. `ai::StructuredRequest` gains `reasoning` (empty = model default); the local OpenAI-compatible body
maps it to `reasoning_effort` or `chat_template_kwargs.enable_thinking=false`; the Claude body ignores it; digests
include it only when set. The melody hook request takes chord slots; the melody specialist brief lists the window's
chords per beat. The independent critic, given plan text, requests and checks an MGL diff citing facts. The A/B protocol
is a contract document checked by `scripts/prompt_kit_ab_check.py` (CTest `docs.prompt_kit_ab_mg625`).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, CMake presets; Qt 6 only in the local adapter body (`src/qt/llm.cpp`)

**Primary Dependencies**: none new; mg_core (orchestration, mgl lint, ai), mg_qt (llm adapter)

**Storage**: none new. Plan events unchanged except an optional `hint` per reason (only when non-empty)

**Testing**: core standalone `prompt_kit_check` (catalogue, hashes, rendering, builders, critic diff checker, melody
chords), extended scenarios in a new `prompt_kit_plan_check` (mock planner repair with lint report, v1 digest
equivalence, kit enforcement, reasoning in digest); Qt test `test_prompt_kit_local_body` (body fields); Python checker
for the A/B protocol. Existing `core.llm_song_plan`, `core.refused_plan`, `core.ai_song_flow`, specialist and critic
tests must pass unchanged.

**Target Platform**: Windows x64 **Project Type**: desktop app + core library

**Performance Goals**: lint on a reply adds < 1 s for a 64 KiB plan (engine probes are cached per run in MG-619)

**Constraints**: core Qt/network-free; no real provider calls; repair text <= 16 KiB added

**Scale/Scope**: ~15 catalogue entries; 4 product call sites (plan, repair, melody, critic) + 3 builders for later callers

## Constitution Check

- I Native toolchain: C++20/MSVC/CMake only. PASS
- II Offline deterministic core: catalogue, builders and checkers are pure; no network. PASS
- III Safe optional integrations: reasoning field only reaches the local adapter when set; Claude unchanged. PASS
- IV MIDI correctness: no generation change. PASS
- V Test-first: red-phase log before implementation (`.autonomy/evidence/MG-625/red-phase.log`). PASS
- VI No unsupported claims: the A/B is defined, not run; no benefit claimed. PASS
- VII Provenance/licence: lab texts are project-authored (MIT), attributed per entry. PASS
- Studio 2.0: no new mutable score; critic diffs are never applied; consent/budget path unchanged. PASS

## Project Structure

```text
include/midigenesis/orchestration/prompt_kit.h      (new) catalogue, render, builders, critic diff check
src/orchestration/prompt_kit.cpp                     (new)
include/midigenesis/orchestration/llm_song_plan.h    PlanPromptOptions, PlanReason.hint, LlmPlanCheck lint/advisories
src/orchestration/llm_song_plan.cpp                  request from catalogue, v2 repair, lint refusal, kit checks
include/midigenesis/ai/provider.h                    StructuredRequest.reasoning
src/ai/audit.cpp                                     requestHash includes reasoning only when set
src/qt/llm.cpp                                       body maps reasoning
include/midigenesis/orchestration/melody_specialist.h / .cpp   chord slots, v2 prompt, strong-beat guard
src/orchestration/specialist_stage.cpp               melody brief: chords per beat
include/midigenesis/orchestration/independent_critic.h / .cpp  planMgl option, diff request/check
tests/core_standalone/prompt_kit_check.cpp, prompt_kit_plan_check.cpp (new); tests/qt/test_prompt_kit_local_body.cpp
tests/round5_prompt_kit.cmake (new, included from tests/CMakeLists.txt)
scripts/prompt_kit_ab_check.py (new); specs/.../contracts/ab-protocol.md
CMakeLists (src list) for prompt_kit.cpp
```

**Structure Decision**: one catalogue module in `orchestration` (MG-628 songwriter-guide prompts and MG-629/631 callers
add to it).

## Complexity Tracking

None. Kit enforcement off by default avoids changing MG-593 outcomes; documented in research R2.
