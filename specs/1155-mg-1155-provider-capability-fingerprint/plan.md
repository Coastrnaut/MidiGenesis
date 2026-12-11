# Implementation Plan: Provider capability fingerprint

**Branch**: `round8/specs` (spec folder `specs/1155-mg-1155-provider-capability-fingerprint`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1155-mg-1155-provider-capability-fingerprint/spec.md`

## Summary

Add a Qt-free core module that turns the capability facts MidiGenesis already holds for a provider and model (MG-588's
`ModelMetadata`/`DerivedParameters`, `ProviderCapabilities`, the offered tool schema set) into canonical JSON and a
fingerprint `mg.capfp/1:<sha256 hex>`. The fingerprint is written into every audit record (new field
`capability_fingerprint`, beside `pinned_model`) and into run records. A pre-send check in the provider layer compares
each request's asked settings (tools, structured output, effort, output tokens) with the facts and refuses an unsupported
or unknown one with a named code before transport, never dropping the setting or switching provider. A fingerprint
change within a run stops that run's later sends (`capability.changed`) with both fingerprints recorded. GEN census
(MG-1145) output stays byte-identical.

## Technical Context

**Language/Version**: C++20, mg_core (no Qt, no network)

**Primary Dependencies**: `ai/model_parameters.h` (MG-588), `ai/provider.h` (`ProviderCapabilities`, `ModelProvider::send`), `ai/audit.h` (MG-657 record fields), `core/json.h` canonical writer, the existing sha256, MG-1031 boundary scanner (predecessor)

**Storage**: none new; one new field in audit and run records

**Testing**: CTest `ai.capability_fingerprint` (mg_core_tests subcommand), mock metadata and a transport spy (MG-1078's when present, a counting stand-in otherwise); `docs.audit_fields` and `core.provider_ops` updated for the new field; GEN census fixture comparison

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: desktop app, Qt-free core change

**Performance Goals**: fingerprint under 1 ms per request (a few hundred bytes hashed)

**Constraints**: no provider call to learn facts (Assumptions); offline default and consent unchanged; no secret in the input (FR-005); no silent drop, no silent switch, no automatic resend (FR-004, FR-009)

**Scale/Scope**: one new core file pair, one check in the send path, one audit field, docs field list, one test

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | standard C++20 in mg_core |
| II Local-first, deterministic core | PASS | fingerprint is a pure function of facts; computing it contacts nothing |
| III Safe optional integrations | PASS | refusal before send; no silent remote fallback or switch (CLAUDE.md offline rules) |
| IV MIDI correctness | N/A | |
| V Test-first evidence | PASS | refusal test must fail without the pre-send check (spy would count 1) |
| VI Honest claims | PASS | unknown facts recorded as `unknown`, never assumed supported |
| VII Privacy | PASS | input passes the MG-1031 scanner; no key or header in the facts |

Audit record field list change: the historical audit fixtures (`tests/ai/audit/export.golden.jsonl`) change by one
field; the change is versioned explicitly (CLAUDE.md "preserve historical fixture hashes or version changes explicitly")
and recorded in the evidence.

## Project Structure

### Documentation (this feature)

```text
specs/1155-mg-1155-provider-capability-fingerprint/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/capability-fingerprint.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/capability_fingerprint.h   # facts struct, canonical JSON, fingerprint, check result
src/ai/provider/capability_fingerprint.cpp
src/ai/provider/provider.cpp                      # pre-send check wrapper used by every send route
include/midigenesis/ai/audit.h, src/ai/...audit   # capability_fingerprint field
docs/guides/privacy-security.md                   # "Recorded fields" list (docs.audit_fields)
tests/ai/capability/capability_fingerprint_check.cpp, capability.cmake, fixtures/
```

**Structure Decision**: one core module plus a check at the single send boundary (`ModelProvider::send` callers go
through the provider factory's outer layer), so studio, CLI, MCP and `real_validation` share it.

## Dependency note

Ledger predecessor is MG-1031 only; the test also uses MG-1078's spy. Pipelined: a counting stand-in until MG-1078
lands; the recording gate uses MG-1078's spy. Start label X06 (Assumptions).

## Phase 0 and Phase 1 outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/capability-fingerprint.md](contracts/capability-fingerprint.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
