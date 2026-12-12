# Implementation Plan: Optional grammar-constrained MGL decoding for the local model

**Branch**: `feat/mg-1227-1254-provider-audit` (group G-D) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Add an optional grammar to the provider request, a backend capability flag (default not supported), and one Qt-free
function that applies the person's option to a request against the backend's capabilities and returns the run record.
Only mock backends advertise support, so no live request body changes. The audit request digest includes the
grammar hash only when a grammar is attached.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang) | **Primary Dependencies**: mg_core only (ai, mgl grammar export)
**Storage**: none (record returned as JSON) | **Testing**: CTest `ai.grammar_decoding` (mg_core_tests program), plus
the unchanged request body and digest tests (`qt.*request_body*`, `core.prompt_kit_plan`)
**Target Platform**: Windows x64 (runs of record), Linux, macOS | **Project Type**: desktop app + CLI (library change)
**Performance Goals**: the EBNF text is generated once per process (cached) | **Constraints**: off by default; request
bytes and digests unchanged when off; no network; Qt-free core | **Scale/Scope**: 2 headers, 2 sources, 1 test

## Constitution Check

- Principle I (Qt-free, network-free core): new code in src/ai and include/midigenesis/ai only. PASS.
- Offline default and no silent switch: the option never changes the provider; unsupported is announced. PASS.
- Preserve historical hashes: digest unchanged without a grammar (MG-625 pattern). PASS.
- Mocks never count as real models: support is advertised by mocks only, stated in the record's announcement. PASS.

## Project Structure

```text
include/midigenesis/ai/provider.h          # StructuredRequest.grammar (optional), ProviderCapabilities.grammarConstrained
include/midigenesis/ai/grammar_decoding.h  # option, record, applyGrammarOption, mglDecodingGrammar, recordToJson
src/ai/provider/grammar_decoding.cpp
src/ai/consent/audit.cpp                   # requestHash: grammar_sha256 only when set
tests/ai/grammar/grammar.cmake             # CTest ai.grammar_decoding
tests/ai/grammar/grammar_decoding_check.cpp
tests/CMakeLists.txt                       # include grammar.cmake
```

**Structure Decision**: one new core module beside the provider code; the Qt adapters are not changed (FR-007).

## Complexity Tracking

None.
