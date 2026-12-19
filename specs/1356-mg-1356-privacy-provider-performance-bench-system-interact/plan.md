# Implementation Plan: Provider latency excludes the key lookup

**Branch**: `feat/g003-privacy` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1356-mg-1356-privacy-provider-performance-bench-system-interact/spec.md`

## Summary

The provider result carries how long the adapter spent reading its key (`credentialReadMs`, 0 when none was read). The
Claude and compatible adapters measure their key read with a monotonic clock and set it on every result returned after
the read. The audit wrapper and the provider chain subtract it from their timers (clamped at 0); the account-failover
decorator adds up the lookup time of all its attempts. The value is used by timers only: it is not serialised, hashed,
logged or shown. A new Qt check sends through a real chain to a fake server on this computer with a key lookup slowed by
400 ms.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (`ai` provider types, audit, key file failover; Qt-free), mg_qtsupport (adapters,
provider factory), QtTest, `tests/support/mock_http_server.h`

**Storage**: none (the audit record format is unchanged)

**Testing**: QtTest file `tests/qt/test_provider_latency.cpp` (picked up by the tests/qt glob), CTest name
`backlog.cap_0070.ac01_start_latency_timer_after_credential`

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: desktop application and Qt-free core library

**Performance Goals**: none beyond correct figures

**Constraints**: mg_core stays Qt-free (a plain integer field); no network beyond 127.0.0.1 in the check; the lookup time
never reaches the audit record, a log or the screen

**Scale/Scope**: 1 core header field, 4 source files, 1 new test file, 1 CTest registration

## Constitution Check

- II Local-first, offline, deterministic core: core change is a plain field, no Qt, no network. PASS
- III Safe optional integrations: provider behaviour unchanged apart from the timers; no new sends, no resend. PASS
- V Proportionate verification: one targeted check with the planted early timer. PASS
- VI Honest measurement: the recorded figure now measures what it claims (provider time). PASS
- VII Privacy: the lookup time is not stored or shown; fake keys only. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1356-mg-1356-privacy-provider-performance-bench-system-interact/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/latency.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/provider.h     # StructuredResponse::credentialReadMs
src/qt/claude.cpp                     # measure the key read, stamp every later result
src/qt/llm.cpp                        # same for the compatible adapter's token read
src/ai/consent/audit.cpp              # RecordingProvider latency minus the lookup
src/qt/provider_factory.cpp           # ProviderChain wall time minus the lookup
src/ai/keys/keyfile.cpp               # AccountFailoverProvider sums the lookups of every attempt
src/ai/keys/budget.cpp                # BudgetedProvider retry loop sums them too
tests/qt/test_provider_latency.cpp    # new check
tests/qt/CMakeLists.txt               # record test name
```

**Structure Decision**: existing modules; one new test file.

## Complexity Tracking

None.
