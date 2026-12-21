# Implementation Plan: The prompt compiler names the words it does not support (MG-2207)

**Branch**: `feat/g-prompt-checks` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2207-mg-2207-rs-004-residual-compileprompt-src-ai-ai-cpp-544-640-emits-on/spec.md`

## Summary

Add one Qt-free function to the offline prompt compiler that lists the prompt's unsupported words by removing each
word in turn (blanked with the same number of `x` characters, so no neighbouring words join) and comparing the
compiler's reading before and after; a word that changes nothing, does nothing on its own and is neither common nor
part of the matched genre phrase is unsupported. A second function turns the list into the notice line. The offline
planning report (`FallbackReport`) gains `unsupportedNote`, set beside `keyNote` and `tempoNote`, and
`generate --prompt` prints it after the key and tempo lines. Nothing stored changes (research.md R1-R4).

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: none new; `mg_core` only (no Qt, no network)
**Storage**: N/A (the notice is never stored; FR-007)
**Testing**: CTest; new test `backlog.cap_0566.ac01_name_unsupported_prompt_words` on the existing `prompt_key_check`
program (mg_core_tests driver), with a planted-fault mode
**Target Platform**: Windows x64 (record), Linux x64, macOS arm64
**Project Type**: desktop app with CLI; change in the core library and the CLI
**Performance Goals**: at most 2 x (words + 1) compiles per prompt; prompts over 2,000 words are not checked (FR-011)
**Constraints**: offline, deterministic, byte-identical plans and outputs
**Scale/Scope**: about 120 lines of code and 80 lines of test

## Constitution Check

- I Native toolchains: C++/CMake only. PASS.
- II Local-first, offline, deterministic core: the function is pure, in `mg_core`, contacts nothing. PASS.
- III Modular engines: one function beside the compiler; no new dependency. PASS.
- IV Verified MIDI correctness: no MIDI byte changes; the test compares plans with and without the feature path. PASS.
- V Proportionate, honest verification: one targeted test with a planted fault; existing core.prompt_key and
  core.prompt_tempo rerun. PASS.
- VI Honest quality claims: the notice says only what the compiler ignored. PASS.
- VII Provenance, privacy: the notice quotes the user's own words only to the user; nothing is sent or stored. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2207-mg-2207-rs-004-residual-compileprompt-src-ai-ai-cpp-544-640-emits-on/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/unsupported-words.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/ai.h          # FallbackReport.unsupportedNote; unsupportedPromptWords(); unsupportedWordsNotice()
src/ai/ai.cpp                        # the two functions; planWithFallback sets unsupportedNote
src/cli/main.cpp                     # generate --prompt prints the notice after the key and tempo lines
tests/core_standalone/prompt_key_check.cpp   # new mode "unsupported" (and "unsupported-planted")
tests/adherence.cmake                # registers backlog.cap_0566.ac01_name_unsupported_prompt_words
```

**Structure Decision**: extend the existing compiler and its existing key check program; no new program, so no new
honesty-reasons entry (the test runs an existing driver, mg_core_tests prompt_key_check).

## Complexity Tracking

None.
