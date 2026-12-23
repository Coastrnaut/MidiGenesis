# Implementation Plan: A credential in a tool result is hidden like one in a tool call (MG-4297)

**Branch**: `spec/next-consent` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4297-mg-4297-tool-results-get-the-same-credential-rule/spec.md`

## Summary

The search in text gets the names and the kinds of values that the rule for tool calls already has, and looks inside texts. All places that send or
keep text use this search. The record of a running task hides the same fields before it is written.

## Technical Context

**Language/Version**: C++20, no Qt in the rule

**Primary Dependencies**: none added

**Storage**: none changed

**Testing**: `tests/core_standalone/r6_tool_result_redaction_check.cpp` and `secret_scan_check.cpp` for the rule; a window test
`tests/gui/test_mg4297_tool_answer_credential.cpp`; named tests `backlog.mg_4297.*`

**Target Platform**: Windows x64 is of record; Linux and macOS share the code

**Project Type**: desktop program

**Performance Goals**: one pass over the text, linear, as the other passes

**Constraints**: the first stage of the search keeps its output (`core.redaction_parity`); texts without such a field keep their bytes

**Scale/Scope**: one search, one record, two guides

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- II, Qt-free core: the rule is in `src/ai`. PASS
- III, consent and exact preview: preview and request use the same search, so the preview shows `[secret]`. PASS
- V, honest verification: scripted provider, marked as mock. PASS
- VII, privacy and keys: this feature. PASS
- Older records: readable and unchanged. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4297-mg-4297-tool-results-get-the-same-credential-rule/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/credential-fields.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/secret_scan.h, src/ai/secret_scan.cpp    the one list of names; the added forms in the second stage
include/midigenesis/ai/privacy.h, src/ai/consent/privacy.cpp    redactJson uses the same list
src/workspace/durable_tool_loop.cpp                             the record of a running task
docs/guides/privacy-security.md, docs/guides/ai-composer.md
tests/core_standalone/, tests/gui/test_mg4297_tool_answer_credential.cpp
```

**Structure Decision**: the rule is changed in the one search, not at each place that uses it.

**Order**: independent of the consent group. Before MG-4328, which uses the same search for names and chart text.

## Complexity Tracking

None.
