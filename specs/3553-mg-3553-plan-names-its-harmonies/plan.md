# Implementation Plan: A plan declares a harmony before it uses it

**Branch**: `feat/b1000-album-app` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

One new catalogue text (`plan.names.user`, version 1) goes into the first turn. The plan checker, which already has the loaded plan, adds the declared names to the hint of each undeclared harmony; the repair
request prints hints as "required".

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: none new | **Testing**: CTest `core.prompt_kit_plan`, `core.prompt_kit`; written and compiled, not run in this build phase

**Constraints**: the limit of 300 bytes for a hint stays; the switch `PlanDefaults::planDecides`, which only the registered client turns off, also keeps its requests as they were

## Constitution Check

I Qt-free core: pass. II deterministic: pass. III modules: no new edge. V test first: planted plan and corrected plan: pass. VI honest results: no claim about real models: pass. VII privacy: no new data in a request: pass.

**Constitution Check, again with `/speckit-plan` on 2026-12-13, after the corrections:** I same code on all platforms, Qt only in the window: pass. II offline, same seed and same input give the same result: pass. III no new edge between modules: pass. IV not touched: pass. V tests were written with a counterexample for each rule, not run in this phase: pass so far, proof at the final test run. VI no benefit is claimed: pass. VII no new data in a request: pass.

## Project Structure

```text
src/orchestration/prompt_kit.cpp, src/orchestration/llm_song_plan.cpp
tests/core_standalone/prompt_kit_plan_check.cpp, tests/core_standalone/prompt_kit_check.cpp
```
