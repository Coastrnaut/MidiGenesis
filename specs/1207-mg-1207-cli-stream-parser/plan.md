# Implementation Plan: MG-1207 CLI stream-json parser

**Branch**: `feat/mg-1205-1209-cli-adapter` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free function `parseCliStream(stream, expectations, mock)` in the core provider area
(include/midigenesis/ai/claude_cli.h, src/ai/provider/claude_cli_stream.cpp) reads Claude Code's stream-json line by
line with the core Json parser, applies the void, auth-source and model rules, maps the result event to the provider's
StructuredResponse (text, tool calls, usage, model, stop reason, typed failure) and returns it with a CliStreamRecord.
`streamRecordJson` serialises the record (schema `mg.claude_cli.stream_record/1`). Tests parse hand-written fixtures
under tests/fixtures/claude_cli/ (no real data).

## Technical Context

**Language/Version**: C++20, CMake 3.28+
**Primary Dependencies**: mg_core only (Json, provider types); no Qt
**Storage**: none (the caller stores the raw stream, owner Q7)
**Testing**: `test_claude_cli_stream` (Qt test runner, GUI-less, pure core calls) over fixtures; fixtures text eol=lf
**Target Platform**: all three development platforms; Windows of record
**Project Type**: library
**Performance Goals**: 1 MiB stream parsed in under 1 s (SC-004)
**Constraints**: Qt-free; reads no file; prints nothing; never stores malformed-line or thinking text
**Scale/Scope**: 1 header section, 1 source, 1 test, about 14 fixtures

## Constitution Check

- I Native toolchains: C++. PASS.
- II Qt-free core: the parser is in mg_ai (mg_core); governance.qt_free_core keeps guarding it. PASS.
- III Safe integrations: refuses non-isolated streams (void rule, owner Q8) and API-key auth (MG-1209 tie-in). PASS.
- V Test-first: fixture tests first. PASS.
- VI Honest evidence: mocks never count (isMock carried); cost recorded as an estimate only (Q3); the CLI version on
  every record (Q5). PASS.
- VII Privacy: no credential text, no thinking text, no malformed-line text (Q6). PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/claude_cli.h        # + CliExpectations, CliStreamRecord, parseCliStream, streamRecordJson
src/ai/provider/claude_cli_stream.cpp      # new
tests/qt/test_claude_cli_stream.cpp        # new
tests/fixtures/claude_cli/*.jsonl          # + stream fixtures
```

**Structure Decision**: same header as MG-1205/1206 (one CLI header for the core part); the Qt test glob picks the
test up automatically; the existing `test_claude_cli*` defines give it the fixture folder.

## Complexity Tracking

None.
