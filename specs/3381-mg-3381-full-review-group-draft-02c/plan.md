# Implementation Plan: MG-3381 Bare tonic keeps the mode unspecified

**Branch**: `feat/r7-g004-studio-cli` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The prompt compiler already knows, per stated key, whether the mode was written (`StatedKey.modeStated`, src/ai/ai.cpp
currentKeys/round1Keys) but drops it: `KeyResolution` has only `stated`, `matched` and `announcement`, and
`keyAnnouncement` prints `prompt key: E major (stated "in E")` for a bare tonic. This feature carries the flag into
`KeyResolution.modeStated` and makes the announcement and the resolution text say `tonic stated "<text>"; mode not
stated, major by default` for a bare tonic. The key value is untouched, so plans and written songs are unchanged.
AC-2 is already true by construction (`planFromConstraints` uses `c.key.value_or(preset.defaultKey)`), and gets a
named test over every preset.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets) | **Primary Dependencies**: mg_core only (Qt-free) |
**Storage**: none | **Testing**: CTest; Qt-free `mg_core_tests prompt_key_check`, CLI `midigenesis generate` |
**Target Platform**: Windows x64 (Linux/macOS dev) | **Project Type**: library + CLI |
**Performance Goals**: n/a | **Constraints**: seeded output byte-identical; no provider contact | **Scale/Scope**: 2 source files, 1 test file, 2 CMake files

## Constitution Check

- Qt-free core: change is in src/ai (mg_core); no Qt include. PASS.
- Offline default / no silent default: the change makes a default visible (announced), never sends. PASS.
- Historical fixtures: no golden file changes; two CLI PASS_REGULAR_EXPRESSION texts change because the feature requires it (named in FR-005). The Round1 grammar (MG-286 pinned) sets modeStated = true for every key, so its reports are unchanged. PASS.
- C++ tooling, no new Python. PASS.

## Project Structure

```text
include/midigenesis/ai/ai.h            KeyResolution gains bool modeStated
src/ai/ai.cpp                          compilePrompt sets it; keyAnnouncement + resolution text branch on it
tests/core_standalone/prompt_key_check.cpp   new mode "modesource"
tests/core/CMakeLists.txt              backlog.mg3381.ac01_bare_tonic_mode_unstated, backlog.mg3381.ac02_stated_mode_beats_preset
tests/cli/CMakeLists.txt               cli.prompt_key_bare, cli.prompt_fields.lowercase_key expected text amended
```

**Structure Decision**: extend the existing MG-064 prompt-key check rather than add a new program (no new honesty entry; mg_core_tests already has one).

## Complexity Tracking

None.
