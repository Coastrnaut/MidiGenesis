# Implementation Plan: MG-173 Structured outputs

**Branch**: `main` (spec dir `173-mg-173-structured-outputs`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/173-mg-173-structured-outputs/spec.md`

## Summary

Qt-free core module (`include/midigenesis/ai/structured.h`, `src/ai/structured.cpp`, part of `mg_core`):
a bounded JSON-Schema subset validator (`validateJsonSchema`), enum-case normalisation, a provider-subset
checker (`checkProviderSchema` with optional/union counts), bounded reply parsing (`parseStructuredReply`),
the request loop `requestStructured(ModelProvider&, StructuredRequest, schema, SemanticValidator,
StructuredOptions)` (constrained output when the provider declares it, otherwise schema instructions;
bounded repair turns; no repair for refusal/truncation/provider failures), the published
`planOutputSchema()` and `requestPlanStructured()` / `planWithStructuredFallback()` using `planFromJson`
as the semantic validator. The studio's Claude planning path (`MainWindow::composeWithProvider`) switches
to `planWithStructuredFallback`. The Claude adapter already emits `output_config.format`
(MG-168); a Qt test checks the wire shape against a 127.0.0.1 mock. Threat T02's planned MG-173
mitigation becomes implemented.

## Technical Context

**Language/Version**: C++20, MSVC 2022 (/W4 /WX) | **Primary Dependencies**: `mg::Json` (bounded parser, MG-013), MG-167 provider contract, MG-061 plan validator
**Storage**: none | **Testing**: `tests/unit/test_structured.cpp` (QtTest harness, core-only code, scripted providers); `tests/qt/test_structured_claude.cpp` (Claude wire shape vs 127.0.0.1 mock, fake key)
**Target Platform**: Windows x64 | **Constraints**: core stays Qt/network-free; single transport; no real network
**Scale/Scope**: 2 new core files, 2 new test suites, one studio call-site change, threat register, docs

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| II Offline core | new code in `mg_core` uses no Qt and no network; providers are abstract | PASS |
| III Safe integrations | no new transport; local refusal of unsupported schemas avoids paid failing calls; offline fallback only | PASS |
| IV Verified correctness | bounded parse (size/depth/nodes), typed failures | PASS |
| V Test-first | red-phase log before implementation | PASS |
| VI Honest claims | scripted providers are mocks; provider output labelled nondeterministic | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/structured.h     # NEW (core)
src/ai/structured.cpp                   # NEW (core)
src/gui/mainwindow.cpp                  # Claude planning uses planWithStructuredFallback
tests/unit/test_structured.cpp          # NEW
tests/qt/test_structured_claude.cpp     # NEW
docs/security/threat-register.json, docs/security/threat-model.md, docs/security.md
```

## Migration

None. Existing `requestPlan`/`planWithFallback`/`planWithModelFallback` are unchanged (historical gates).

## Fixtures and oracles

Hand-written schema/value tables (15+ verdicts with expected JSON paths); five schema-valid semantically
invalid plans (tempo 999, unknown engine, 0 bars, unknown instrument, 17 tracks) with the expected
`plan.*` codes taken from the existing plan validator; six unsupported schemas. Oracle for provider-call
counts: `ScriptedModelProvider::calls()`.

## Negative tests

semantic-invalid x5 (fail, 0 plans, calls == attempt bound); schema violations (missing required, extra
property, wrong type, enum mismatch, too deep, too large); refusal / max_tokens / context exceeded /
pause_turn (1 call, no repair); provider failure (offline) not repaired; unsupported schemas (0 calls);
ambiguous enum case rejected.

## Research citations

Official structured-outputs, strict tool use, handle-tool-calls and stop-reason pages (fetched
2026-11-30; research.md). S065/S066 (Messages API shape) for the wire body.

## Gate

`test_structured`, `test_structured_claude`, historical `test_ai`, `test_provider_contract`,
`test_claude_messages`, `test_provider_panel`, `test_studio`, native Debug/Release and core gates;
`governance.threat_model` clean with T02 updated.

## Complexity Tracking

None.
