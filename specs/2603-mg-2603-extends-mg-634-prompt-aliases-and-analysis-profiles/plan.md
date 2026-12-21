# Implementation Plan: Prompt fields honoured or announced (MG-2603, part 1 of 2)

**Branch**: `feat/g-engines-6` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`midigenesis generate --prompt` reads tempo words (a new pure `ai::tempoWordsInPrompt` and `ai::applyTempoWords`,
applied before the plan so a stated length counts bars at that tempo), announces the tempo word with the preset band,
announces the metre and the length (stated or default) and a tempo word that a stated tempo overrode. The key reader
accepts a lowercase note with a joined accidental after "in"/"key"/"key of". `compilePrompt` itself does not read tempo
words, so every other prompt reader is unchanged. New CLI tests `cli.prompt_fields.*` and new cases in core.prompt_key.

## Technical Context

**Language/Version**: C++20, CMake
**Primary Dependencies**: mg_core (src/ai/ai.cpp prompt compiler; Qt-free), the CLI (src/cli/main.cpp)
**Storage**: none
**Testing**: CTest cli.prompt_fields.* (tests/cli/CMakeLists.txt), core.prompt_key (new cases)
**Target Platform**: Windows x64 of record; Linux and macOS CI
**Performance Goals**: n/a
**Constraints**: offline; no output change except the new lines of `generate --prompt` and the newly read keys; the
pinned prompt texts are unchanged; no file of src/ai's prompt versions is touched
**Scale/Scope**: two source files, two test files

## Constitution Check

- I/II Qt-free offline core: the reader stays in mg_core, pure; passes.
- Announce, never silent (offline default rule): every field gets a line; passes.
- V Proportionate verification: CLI tests per field plus negatives; passes. Post-design re-check: unchanged.

## Project Structure

```text
include/midigenesis/ai/ai.h            # TempoWord, tempoWordsInPrompt, applyTempoWords, TempoResolution word fields,
                                       # ConstraintSet durationText/meterText, key grammar comment
src/ai/ai.cpp                          # implementation; currentKeys lowercase joined-accidental rule
src/cli/main.cpp                       # requestFrom reads tempo words; cmdGenerate prints metre/length/unused-word lines
src/evolution/lab_commands.cpp         # generateLikeCli mirrors requestFrom (P-text, P-hint)
tests/cli/CMakeLists.txt               # cli.prompt_fields.*
tests/core_standalone/prompt_key_check.cpp  # new key cases
```

## Complexity Tracking

None.
