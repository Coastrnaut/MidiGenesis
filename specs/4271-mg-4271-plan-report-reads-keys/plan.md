# Implementation Plan: The report on brief and plan compares keys (MG-4271)

**Branch**: `feat/mg-2715-specfix-1253-4201-4457-4161-4271` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

The rule is in the product since MG-3986: `comparedKey` in src/orchestration/plan_report.cpp reads the brief's key
(`planKeyFromText`) and compares the key note by pitch class and the mode by plain words; a text that is no key falls
back to the words comparison (`compared`). Its product caller is the plan check of an LLM song plan
(src/orchestration/llm_song_plan.cpp:816, `out.translation = planTranslation(wanted, doc)`), stored with the attempt by
`putPlanReports` and read back by `readPlanReports` through `planTranslationFromJson`, never computed again. This
feature adds one Qt-free check program with three modes for the three acceptance points and a plant outside the repo.
No product code changes unless a case fails.

## Technical Context

**Language/Version**: C++20. **Primary Dependencies**: mg_core (orchestration plan report, mgl plan loading).
**Storage**: the stored report is JSON in the plan attempt's event (field `translation`), read as is. **Testing**: new
`tests/core_standalone/mg4271_plan_report_keys_check.cpp` in mg_core_tests, modes `ac01` `ac02` `ac03`, registered in
tests/ai_song_flow.cmake beside `plan_edit_check` as `backlog.mg_4271.ac01..ac03`. **Target Platform**: Windows x64
(Linux and macOS CI as usual). **Project Type**: library plus CLI. **Constraints**: offline, no provider, synthetic
plans only. **Scale/Scope**: 6 key pairs, 2 stored reports.

## Constitution Check

- Qt-free core, offline, deterministic: the test links mg_core only. PASS
- Stored data unchanged: the test proves the stored report keeps its bytes. PASS
- No golden song, MGL 1 text or CHART change. PASS
Post-design: PASS.

## Project Structure

```text
specs/4271-mg-4271-plan-report-reads-keys/   spec, plan, research, data-model, quickstart, tasks, checklists
tests/core_standalone/mg4271_plan_report_keys_check.cpp   new: ac01 kept pairs, ac02 changed pairs, ac03 stored reports
tests/ai_song_flow.cmake                                   register backlog.mg_4271.ac01..ac03
C:/GIT/MidiGenesis-tmp/w-2715/plant-4271-words-compare.diff   outside the repo: comparedKey keeps the words result
```

**Structure Decision**: one check program beside plan_edit_check, which already builds the plan report from an inline
plan; no contracts folder (no new interface).

## Complexity Tracking

None.
