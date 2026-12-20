# Implementation Plan: Local model call record with context length (MG-1693)

**Branch**: `feat/g-studio-window-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Add a fourth runtime field, `context_length`, to MG-1228's call identity record and move its schema to
`mg.provider_call_identity/2`. The reader still accepts schema 1 lines (context length unavailable, "not recorded by
schema 1"). The local route records its settings' context length (source `settings`) or unavailable; cloud routes
record unavailable with the cloud reason. One new core test, mock providers only.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets) | **Primary Dependencies**: mg_core (Qt-free); mg_qt provider factory
**Storage**: the append-only JSON-lines call identity log (unchanged location and locking)
**Testing**: CTest `ai.call_identity_context_length` (new program `call_identity_context_check`, mg_core_tests);
`ai.call_identity` (MG-1228) must still pass unchanged
**Target Platform**: Windows x64 primary; Linux and macOS build the same core code
**Constraints**: no Qt in mg_core; no network; no prompt text, credential or path in a record

## Constitution Check

- Qt-free core: the record type, reader, writer and `localRuntime()` stay in mg_core; only the factory (mg_qt) calls it. PASS
- Offline and privacy: no new outbound path; the record adds one number. PASS
- Historical records: schema 1 logs still read; the version change is explicit. PASS
- Mock only: tests use the existing dispatch spy and mock providers. PASS

## Project Structure

```text
include/midigenesis/ai/call_identity.h        # schema 2 literal, schema 1 literal, contextLength fields, localRuntime()
src/ai/provider/call_identity.cpp             # write/read/compare the field; read schema 1
src/qt/provider_factory.cpp                   # local route: localRuntime(o.local->contextTokens)
tests/ai/identity/context_length_check.cpp    # new test program
tests/ai/identity/identity.cmake              # registration of ai.call_identity_context_length
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row: dropped by the core filter like ai.call_identity (honesty: existing test-runners entry)
tests/resources/generated/reference/interfaces/interface-index.json  # regenerated for the schema literal
```

## Phase 0 and 1

See [research.md](research.md), [data-model.md](data-model.md), [contracts/call-identity-v2.md](contracts/call-identity-v2.md)
and [quickstart.md](quickstart.md). Post-design check: unchanged, PASS.
