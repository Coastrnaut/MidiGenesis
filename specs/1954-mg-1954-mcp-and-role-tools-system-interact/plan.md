# Implementation Plan: Cut-off tool arguments get their own code; tools withheld when the output budget is too small

**Branch**: `feat/r7-g134-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1954-mg-1954-mcp-and-role-tools-system-interact/spec.md` (MG-1954, AC-1)

## Summary

One Qt-free classifier in `src/ai/provider/toolloop.cpp` decides the failure for a tool argument that does not parse:
an output-limit or context-window stop gives `tool.arguments_truncated` (kind LimitExceeded), any other stop keeps the
caller's malformed code. The compatible route (`src/qt/llm.cpp`, one parse site) and the streamed Claude route
(`src/ai/provider/stream.cpp`, the tool-input parse at `content_block_stop`, decided in `result()` once the stop reason is
known) call it. The tool loop reports a limit stop that carries tool calls as `tool.arguments_truncated`, and gains an
optional output budget (`ToolLoopOptions::outputBudgetTokens`, `minToolCallTokens`; 0 = off) that withholds tools,
caps each request's output limit and stops with `tool.budget_exhausted` before a send. The record classifiers
(`fullsong_records.cpp`, `roles/role.cpp`) file the new code as truncated. Test `ai.toolloop_truncated_code` (a
`mg_core_tests` program, scripted providers and fixed stream bytes) plus one QtTest case in `test_local_compatible`
for the Qt route.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang presets)
**Primary Dependencies**: mg_core (`midigenesis/ai/*`, `mg::Json`); Qt 6 only in `src/qt/llm.cpp` (unchanged linkage)
**Storage**: N/A (no stored format changes; old codes in saved records replay unchanged)
**Testing**: CTest; `mg_core_tests` program `toolloop_truncated_code_check` (Qt-free) and QtTest `test_local_compatible`
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Project Type**: desktop app + Qt-free core library
**Performance Goals**: N/A (one integer comparison per send)
**Constraints**: Qt-free core; offline (scripted providers and a loopback mock HTTP server only, no provider call, no
spend); byte-identical behaviour with no budget set; no MCP tool, CLI command or schema literal added
**Scale/Scope**: about 5 source files, 1 new check program, 1 QtTest case

## Constitution Check

- I Native toolchains: C++/CMake only; no new scripting. PASS
- II Local-first, offline, deterministic core: the classifier and the budget live in mg_core, Qt-free; tests use scripted
  providers. PASS
- III Modular engines, safe optional integrations: no silent fallback or resend (FR-005b); budget off by default. PASS
- IV MIDI correctness: not touched. PASS
- V Proportionate, honest verification: named test with a planted revert that must be caught (FR-009). PASS
- VI No unsupported claims: no quality claim; protocol behaviour only. PASS
- VII Provenance/privacy: no new logging of content; the withheld event logs numbers only. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1954-mg-1954-mcp-and-role-tools-system-interact/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/failure-codes.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/ai/toolloop.h        # classifier declaration, budget options, toolsWithheld flag, code list
src/ai/provider/toolloop.cpp             # classifier, loop limit-stop code, budget rules
src/ai/provider/stream.cpp               # named minimal edit: defer the tool-input parse failure to result()
include/midigenesis/ai/stream.h          # one bool member for the deferred failure
src/qt/llm.cpp                           # named minimal edit: the compatible route's argument parse site
src/orchestration/fullsong_records.cpp   # record class "truncated" for the new code
src/orchestration/roles/role.cpp         # role fallback class truncated for the new code
tests/ai/toolloop_truncated_code_check.cpp  # new check program (core)
tests/core/CMakeLists.txt                # registers ai.toolloop_truncated_code
tests/qt/test_local_compatible.cpp       # one case: cut arguments on the Qt route
tests/r6/end_user_paths/honesty-reasons.json  # reviewed entry for the new PASS_REGULAR_EXPRESSION driver
```

**Structure Decision**: existing single-project layout; the shared rule sits beside the loop that already owns tool
failure codes.

## Complexity Tracking

None.
