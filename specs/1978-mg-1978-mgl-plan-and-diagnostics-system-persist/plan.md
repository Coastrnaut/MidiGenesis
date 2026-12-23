# Implementation Plan: plan duration fit (MG-1978)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add one Qt-free check in src/mgl that computes an MGL plan's length in seconds (sections, tempo and metre changes,
pickup) and compares it with a brief length using the tolerance max(10% of the brief, one bar of the last section).
The AI plan check (`orch::checkLlmPlanReply`) records the result as an optional `lengthFit` beside `divergences`, the
plan event stores it under an optional `length_fit` key, and the CLI studio song JSON and the core AI song flow note
show it before realisation. `midigenesis mgl validate --brief` adds warning `mgl.sem.brief_duration_mismatch` when the
brief file states `duration_seconds`.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core only (src/mgl, src/orchestration, src/composer); CLI in src/cli
**Storage**: plan events in the song workspace (JSON payload; new optional key `length_fit`)
**Testing**: CTest; new `mgl.plan_duration_fit` (core program, scripted mock provider replies) and
`cli.mgl_validate_brief_duration` (CMake script around the CLI)
**Target Platform**: Windows x64 (Linux/macOS dev)
**Project Type**: desktop app with Qt-free core
**Performance Goals**: the length computation is a loop over bars, no notes generated
**Constraints**: Qt-free core; no provider calls in tests; stored plan events without the key read as "no length fit"
**Scale/Scope**: about 2.5 h without the GUI split

## Real code read

- `src/orchestration/llm_song_plan.cpp` ~line 715: `checkLlmPlanReply` compares TEMPO and METER with the brief
  (`compareValue`, `out.divergences`). `PlanDraft::brief.targetSeconds` (include/midigenesis/orchestration/plan_editing.h:51,
  0 = unspecified) is the brief length.
- Plan events: `putPlanReports` / `readPlanReports` (llm_song_plan.cpp:92-102) write and read the optional MG-1982
  reports; divergences are written at lines 962 and 1096 and read at 1178 and 1191. `length_fit` follows the same
  pattern (written only when present, read as absent when missing).
- `include/midigenesis/orchestration/llm_song_plan.h`: `LlmPlanCheck` (line 234), `LlmPlanOutcome`, `PlanAttemptView`
  (line 321) get `std::optional<mgl::PlanLengthFit> lengthFit`.
- `src/cli/studio/studio_song.cpp:300` `planJson` prints `divergences`; it adds `length_fit` text when present.
- `src/composer/ai_song_flow.cpp:120` adds the divergence sentences to `snap.note`; it adds the length sentence the same way.
- `src/composer/plan_card.cpp:139` `estimatePlanSeconds` ignores the pickup and lives in composer; it stays unchanged so
  plan cards keep their text. The new mgl function is separate and documented as including the pickup.
- `src/cli/mgl_cli.cpp:300` `cmdValidate` with `--brief` calls `mgl::checkPlanAgainstBrief` (semantic.h:46) through
  `mg::cli::briefGenre` (src/cli/brief_options.cpp:121); a sibling `briefDurationSeconds` reads `duration_seconds`
  from a brief/1 file (hints-style files have none).
- `src/analysis/adherence/brief_form.cpp:169` (MG-1968) already uses 10% of the target as the default length tolerance
  for a realised song; this plan check uses the same 10% plus the one-bar floor.
- The draft keeps the brief's TEMPO/METER when the plan's differ (llm_song_plan.cpp ~line 740), so the length basis uses
  the kept first tempo and metre.
- The AI repair prompt (`planConflictSetText`, llm_song_plan.cpp:455) is not changed: no length text goes to a provider.

## Constitution Check

- Qt-free core: the new code is in src/mgl and src/orchestration. PASS
- Offline default / no silent fallback: no provider call is added; tests use scripted mock replies. PASS
- Stored projects replay unchanged: `length_fit` is optional and absent in old events; briefs without a length give none. PASS
- Diagnostics carry a stable code and name: `mgl.sem.brief_duration_mismatch`, "plan length differs from the brief",
  added to the diagnostic registry as a warning. PASS
- No grammar change, no metric registry row, no CHART change. PASS

## Project Structure

```text
include/midigenesis/mgl/semantic.h        PlanLengthFit, planLengthSeconds, planLengthFit, checkPlanDurationAgainstBrief
src/mgl/semantic.cpp                      implementation
src/mgl/diagnostic_registry.cpp            one warning row (and src/mgl/diagnostic_census.cpp if it lists codes)
include/midigenesis/orchestration/llm_song_plan.h  lengthFit fields, lengthFitText
src/orchestration/llm_song_plan.cpp       compute, store, read, text
src/composer/ai_song_flow.cpp             note sentence
src/cli/studio/studio_song.cpp            JSON key
src/cli/brief_options.cpp/.h              briefDurationSeconds
src/cli/mgl_cli.cpp                       validate --brief warning
tests/core_standalone/plan_duration_fit_check.cpp, tests/ai_song_flow.cmake
tests/mgl/cli/mgl_validate_brief_duration.cmake, tests/mgl/CMakeLists.txt, tests/fixtures/mgl/mg1978/
```

## Complexity Tracking

None.
