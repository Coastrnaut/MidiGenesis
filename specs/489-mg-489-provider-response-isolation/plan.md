# Implementation Plan: MG-489 Provider response isolation

**Branch**: worktree branch (spec dir `489-mg-489-provider-response-isolation`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Dependency divergence**: The predecessor MG-488 is done in this branch. MG-485 is deferred (it needs workspace persistence), and this feature does not use anything from it.

## Summary

A Qt-free contract in mg_core (`include/midigenesis/ai/response_isolation.h`, `src/ai/response_isolation.cpp`):

- `IsolationLimits` holds the documented defaults and maxima. `validateIsolationLimits` refuses zero values and anything above the maxima.
- `isolateResponse(req, resp, limits)` returns `std::optional<ProviderFailure>`. It runs these checks in order: failed responses pass; tool-call count and text size; UTF-8, control characters and bidi controls in the text; injection markers in the text; JSON well-formedness when an output schema was requested (fence-tolerant, using the MG-173 `parseStructuredReply` path through `Json::parse` with bounded limits) and then the bounds and markers inside the parsed value; per tool call: offered name, object input, bounds, encoding, markers, then `validateJsonSchema` against the offered tool's schema.
- `injectionMarker(text)` returns the matched marker (case-insensitive) or nullopt.

The factory's outermost `ValidatingProvider` (src/qt/provider_factory.cpp) calls `isolateResponse` after the existing `validateToolCalls`. On a denial it returns a failure (kind MalformedResponse, code as above, not retryable) that keeps the model, usage and request id and holds no text or tool calls. `ProviderChainOptions::isolation` (optional `IsolationLimits`) lets a chain tighten or loosen the limits within the maxima, and invalid limits fail the build (`isolation.invalid_limits`).

## Technical Context

**Language/Version**: C++20 MSVC /W4 /WX; mg_core only (no Qt) for the contract
**Testing**: `tests/unit/test_response_isolation.cpp` (contract, every bound at the limit and one step beyond), `tests/qt/test_response_isolation_chain.cpp` (factory chain over scripted mocks: denial, usage kept, message without model text, clean pass-through byte-identical, invalid limits), the Qt-free smoke in `tests/core_standalone/provider_routing_check.cpp`, plus the existing provider suites for regressions
**Constraints**: deterministic, no I/O, no model call

## Constitution Check

- II (deterministic core, offline): pure. Pass.
- III (safe integrations: no unrestricted tools, no model-generated code execution): enforced by the offered-tool allowlist and denials. Pass.
- V (test-first): red-phase log. Planned.

Post-design: no violations.

## Design notes

- The UTF-8 validator is local and strict (overlongs, surrogates and values above U+10FFFF are rejected).
- Disallowed characters: C0 controls except tab, line feed and carriage return; DEL; C1 controls (U+0080..U+009F); U+200E/U+200F; U+202A..U+202E; U+2066..U+2069.
- Depth, string, array and object bounds are checked by a recursive walk over the `Json` value, and the byte size of tool inputs by `dump()`.
- Fence handling matches MG-173: a single surrounding fence of three backticks, with an optional `json` tag, is stripped before parsing.

## Project Structure

```text
include/midigenesis/ai/response_isolation.h (new), src/ai/response_isolation.cpp (new)
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp (ValidatingProvider, options)
tests/unit/test_response_isolation.cpp (new), tests/qt/test_response_isolation_chain.cpp (new)
tests/core_standalone/provider_routing_check.cpp
docs/guides/provider-operations.md, docs/round3/research/mg-489-provider-response-isolation.md, docs/research/*
```

## Complexity Tracking

None.
