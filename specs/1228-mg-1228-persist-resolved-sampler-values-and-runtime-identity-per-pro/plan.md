# Implementation Plan: Persist resolved sampler values and runtime identity per provider call

**Branch**: `feat/mg-1227-1254-provider-audit` (group G-D) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free core module writes one call identity record (`mg.provider_call_identity/1`) per provider call before the
call is sent: five sampler fields (`requested` value or `provider_default`) and three runtime fields (`known` value or
`unavailable` with a reason). A provider decorator resolves the record from the request and the route's settings at
send time, appends it durably to a JSON-lines log, and only then forwards the send; a failed append refuses the send.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (ai, core/platform appendDurable, core sha256File)
**Storage**: append-only JSON-lines file chosen by the caller (beside the budget journal); no workspace schema change
**Testing**: CTest `ai.call_identity` (Qt-free check program, dispatch spy, planted weights file in the build tree)
**Target Platform**: Windows x64 (record), Linux/macOS dev | **Project Type**: desktop app + CLI over a Qt-free core
**Performance Goals**: one small durable append per provider call (calls take seconds; negligible)
**Constraints**: no prompt/credential/path in records; no network; deterministic record bytes for equal inputs
**Scale/Scope**: 1 header, 1 source, 1 test program

## Constitution Check

- I toolchains: C++/CMake. PASS - II offline core: no network; file I/O like the budget journal. PASS
- III optional integration: a decorator; routes opt in; no behaviour change without it. PASS
- V test-first: AC-1..AC-4 in `ai.call_identity`. PASS - VI honest: `unavailable` with reason, never guessed. PASS
- VII privacy: no prompt, credential or path stored (tested). PASS
Post-design: unchanged.

## Project Structure

```text
include/midigenesis/ai/call_identity.h        # record, fields, resolvers, log, IdentityRecordingProvider
src/ai/provider/call_identity.cpp             # implementation (globbed into mg_core)
tests/ai/identity/identity.cmake              # CTest ai.call_identity
tests/ai/identity/call_identity_check.cpp
tests/CMakeLists.txt                          # include identity.cmake
```

## Complexity Tracking

None.
