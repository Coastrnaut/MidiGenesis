# Implementation Plan: API thinking blocks kept between tool turns (MG-1214)

**Branch**: `feat/mg-1210-1214-cli-bridge` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1214-mg-1214-api-thinking-roundtrip/spec.md`

## Summary

The Claude adapter keeps an answer's content blocks in order whenever the answer holds a thinking or redacted_thinking
block; the shared tool loop carries them onto the assistant turn; the request builder sends that turn back as the same
blocks. Answers without thinking keep no blocks, so every existing request is built by the unchanged code path (byte
identical). The streamed parser assembles the same blocks from thinking_delta and signature_delta events.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: `mg::Json` (core); Qt 6 Core only in the Claude adapter (src/qt/claude.cpp)

**Storage**: none (blocks live in memory for the length of one loop)

**Testing**: QtTest program `tests/qt/test_api_thinking_roundtrip.cpp` (auto-registered by the tests/qt glob, runner
mg_qt_tests); recorded JSON fixtures in `tests/fixtures/mg1214/`

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (development)

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: no measurable cost; only answers with thinking keep an extra copy of their blocks

**Constraints**: core stays Qt-free; requests without preserved blocks byte identical; thinking never logged or hashed

**Scale/Scope**: 4 source files changed (provider.h, toolloop.cpp, stream.cpp, claude.cpp), 1 test program, 3 fixtures

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++/CMake only, no new tool |
| II Offline deterministic core | Pass: provider.h, toolloop.cpp, stream.cpp stay Qt-free and network-free; the change adds a field |
| III Modular safe integrations | Pass: only the Claude adapter fills the field; other providers unchanged |
| IV MIDI correctness | Not affected |
| V Test-first evidence | Pass: replay and byte-identity tests written before the code (tasks order) |
| VI Honest quality | Pass: recorded fixtures are labelled synthetic (shape from the Messages API documentation), never a real run |
| VII Privacy | Pass: thinking is opaque, never logged, hashed or written (FR-008); the journal format is unchanged (clarification 2) |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/1214-mg-1214-api-thinking-roundtrip/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/preserved-blocks.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/provider.h     # contentBlocks on StructuredResponse and ChatTurn
src/ai/provider/toolloop.cpp          # assistant turns carry r.contentBlocks
src/ai/provider/stream.cpp            # thinking / redacted_thinking assembly (+ stream.h Block fields)
include/midigenesis/ai/stream.h
src/qt/claude.cpp                     # parse keeps blocks; builder sends them back
tests/qt/test_api_thinking_roundtrip.cpp
tests/fixtures/mg1214/                # recorded message, stream and expected-body fixtures
```

**Structure Decision**: existing files only, plus one test program and its fixtures.

## Complexity Tracking

None.
