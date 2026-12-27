# Implementation Plan: MG-2596 Record whether the local runtime accepted the reasoning setting

**Branch**: `feat/r7-g009-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The session audit (mg_core, src/ai/consent/audit.cpp) already records the effort handed to the transport (MG-2620) and the
usage with its reasoning breakdown flag (MG-1293). A pure function `reasoningVerdict(effortSent, usage, ok)` returns
honoured | ignored | unknown; `RecordingProvider` stores it in a new optional record field `effort_accepted` on
local-compatible calls with an effort sent. Read back from JSON; absent = no verdict. The optional-field list and the
privacy guide's "Recorded fields" table gain the name.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (no Qt) | **Storage**: session audit JSON (format 2 kept)
**Testing**: CTest `backlog.r8_323.ac01` (mg_core_tests) plus the existing audit field checks (`core.provider_ops`,
`docs.audit_fields`, r6 audit fields) | **Target Platform**: Windows x64 | **Project Type**: library
**Constraints**: records without a verdict byte-identical; src/qt/llm.cpp untouched; no request sent to learn the verdict.

## Constitution Check

- Qt-free core: audit.cpp is mg_core. PASS.
- Offline default / no extra outbound request: the verdict reads the reply only. PASS.
- Mocks never count as real models: no verdict on mock records. PASS.
- Redacted logs: the field holds one of three fixed words. PASS.
- Historical fixtures: format version 2 kept; old audits read with no verdict. PASS.

## Project Structure

```text
include/midigenesis/ai/audit.h           # effortAccepted member, kAuditRecordOptionalFields + "effort_accepted", reasoningVerdict
src/ai/consent/audit.cpp                 # verdict on record, write/read of the optional field
docs/guides/privacy-security.md          # "Recorded fields" optional list
tests/ai/audit/r8_323_reasoning_verdict_check.cpp   # new check
tests/privacy_provider_r7.cmake, tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

## Complexity Tracking

None.
