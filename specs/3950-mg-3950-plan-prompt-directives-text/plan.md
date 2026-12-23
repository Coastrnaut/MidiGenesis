# Implementation Plan: MG-3950 The texts for the AI say which directions change the notes

**Branch**: `feat/mg-3948-3953-prompt-words` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The prompt catalogue gets corrected versions beside the old ones, made from the old text by exact replacements, as MG-3829 did. Three plan
prompt versions (8, 9, 10) put them together. The kit check learns the prompt version. The texts for a plan from a song spec get version 2,
chosen by an option.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_core orchestration, mgl | **Storage**: none | **Testing**: core checks
`core.prompt_directives_text` (new), `core.prompt_kit`, `core.prompt_kit_plan`, `core.songwriter_guide`, the song spec check, the studio
plan prompt check | **Target Platform**: Windows x64 of record, Linux and macOS | **Constraints**: older registered texts byte for byte;
default version 2; 13,600 bytes for the longest composed text; no provider call | **Scope**: about 120 lines and the check

## Constitution Check

- Qt-free core: mg_core and the command line only. PASS.
- Offline default: no request is made; the corrected versions are sent only when a person chooses them. PASS.
- Fixture preservation: every older text keeps its hash; version 2 stays the default. PASS.
- Interfaces: a wider range of an existing option, one new optional option of `mgl spec`; documented. PASS.
- Claims: no version is called better. PASS.

Checked again after the design below: unchanged.

## Project Structure

```text
src/orchestration/prompt_kit.cpp                       corrected texts, catalogue rows, composedPlanSystemPrompt
include/midigenesis/orchestration/llm_song_plan.h      versions 8 to 10, prompt version in PlanCheckOptions
src/orchestration/llm_song_plan.cpp, long_plan.cpp     kit findings by version; the two callers that know the version
include/midigenesis/orchestration/song_spec.h, src/orchestration/song_spec.cpp   text version of the prompt and of the check
src/cli/mgl_cli.cpp                                    mgl spec --prompt-version 1|2
src/cli/studio/studio_song.cpp                         wording of --plan-prompt
tests/core_standalone/prompt_directives_text_check.cpp core.prompt_directives_text
tests/core_standalone, tests/mgl, tests/cli            pins, version loops, versions 8 to 10
docs/cli/README.md                                     both options
```

Not changed on purpose: the plan language reference (it already describes the four directions), the default version, the check of a plan
repaired by hand, the experiment arms.

## Complexity Tracking

None.
