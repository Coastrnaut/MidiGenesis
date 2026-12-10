# Implementation Plan: Authorization record and real dry-run

**Branch**: `round8/mg-1078-1101-paidroute` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1078-mg-1078-authorization-record-real-dry-run/spec.md`

## Summary

1. **`mg.auth/1` validator in the core** (`include/midigenesis/ai/authorization.h`, `src/ai/authorization.cpp`, Qt-free):
   `parseAuthorization(bytes)` (64 KiB bound, MG-1024 `Json::parseStrict`, duplicate keys and unknown or missing fields
   refused, exact micro-USD decimal parsing, `YYYY-MM-DDTHH:MM:SS[.mmm]Z` timestamps) and
   `checkAuthorization(record, request, nowUtc, shareCapMicros)` returning an `AuthorizationVerdict` (accepted, or a code
   from [contracts/auth-record.md](contracts/auth-record.md) and the failing field). The clock is a parameter.
2. **Option names refused** in `real_validation` (`mgrv::run`): one table of common names plus per-command names
   ([contracts/cli.md](contracts/cli.md)); an unknown or repeated name exits 2 (`real.unknown_option`,
   `real.duplicate_option`) before `resolveShare`, the ring lock or any file write.
3. **Authorization gate** in `mgrv::run`, right after option checks and before `resolveShare`/`RingRunLock`: a
   non-mock, non-dry-run, non-offline, non-preflight run of `fullsong`, `bench`, `aisong`, `production`, `resume`,
   `resolve`, `connect` needs `--authorization FILE`; mock runs validate when given and require it with
   `--require-authorization yes`. The verdict and the record's `authorization_id` and SHA-256 go into `result.json` /
   `dry-run.json` (`authorization` object). The effective cap is min(record cap, `--cap`, share).
4. **Real `fullsong` dry run**: a new branch at the top of `cmdFullSong` (after options and the offline reference,
   before the workspace store, checkpoint, chain builder and wire log) prices each provider window with the existing
   `preflightEstimate` path used by `bench`/`aisong` (`finishDryRun`), writes `dry-run.json` and returns.
5. **Transport spy** (`TransportSpy` in `real_validation.cpp`, reset per `mgrv::run`, read by tests through
   `mgrv::transportSpy()` declared in `real_validation.h`): counts chain builds (`ChainBuilder::build`), adapter sends
   (the wire guard and the mock adapters) and the deltas of `qt::transportCounters()`. Dry runs check every count is 0 and
   otherwise exit 3 with `real.dry_run_send`. A test-only switch `mgrv::testing::plantDryRunSend(bool)` (C++ only, no
   option) makes the fullsong dry run send one request to the mock adapter.
6. **No fallback / no swap**: a `ProviderPin` wrapper around every chain built by the tool compares each request's
   provider kind and model with the command line (and the record when present) and refuses a mismatch before transport
   with `auth.provider_swap`; a denied consent (`ConsentStore` grant `Denied`) stops the run with `consent.denied` before
   any adapter is built. `consentRequired` gets a table test for every kind and action (fail closed).
7. **Tests**: core program `auth_record_check` (CTest `core.auth_record_*`), Qt mock program
   `test_real_validation_authz` (dry run, spy, planted send, options, records, consent, swap), all mock and offline.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang dev)

**Primary Dependencies**: mg_core (`Json`, `Result`, `text.h`), Qt 6 Core in the developer tool only

**Storage**: the operator's record file (read-only); `dry-run.json` / `result.json` in `--out`

**Testing**: `core.auth_record_parse`, `core.auth_record_check`, `core.consent_policy_table` (mg_core_tests);
`test_real_validation_authz` (mg_qt_tests, RUN_SERIAL, mock only); regression `test_real_song_production`,
`test_real_validation_connect` (both already mock-only), `cli.tiers`-style real_validation guard untouched

**Target Platform**: Windows x64 (record), Linux, macOS (dev)

**Project Type**: core library + developer tool

**Performance Goals**: record validation < 10 ms; no change to run time

**Constraints**: Qt-free core; no network, no key, no credential store in any new test (the new Qt test passes
`--mock yes` and a temporary key-ring ledger only); frozen binaries untouched; wire-log field lists unchanged
(docs.audit_fields)

**Scale/Scope**: about 400 lines of core code, 250 lines in the tool, 600 lines of tests

## Constitution Check

| Principle | Check | Status |
|-----------|-------|--------|
| I Native toolchains | C++/CMake only; no new Python | PASS |
| II Local-first, offline core | validator Qt-free and network-free; dry run sends nothing; no fallback | PASS |
| III Safe optional integrations | consent and authorization before any provider; no silent switch | PASS |
| IV MIDI correctness | not touched | PASS |
| V Test-first evidence | negative tests for every refusal code, planted send proves the spy | PASS |
| VI Honest claims | mock runs labelled mock; tests never count as real evidence | PASS |
| VII Privacy | approval quote kept out of wire logs; records hold no key material; fake values in tests | PASS |

Post-design re-check: PASS (no new dependency, no network surface, no change to frozen outputs).

## Project Structure

### Documentation (this feature)

```text
specs/1078-mg-1078-authorization-record-real-dry-run/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/auth-record.md  contracts/cli.md
└── checklists/requirements.md  checklists/paid-safety.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/authorization.h   (new)
src/ai/authorization.cpp                  (new, mg_core)
src/ai/consent_policy.cpp                 (comment + no behaviour change; table test)
src/qt/consent.cpp                        (Denied grant reported as consent.denied to the tool)
src/qt/transport_counters.cpp             (resettable baseline snapshot for the spy)
tests/tools/real_validation.{h,cpp}       (options, gate, fullsong dry run, spy, pin)
tests/core_standalone/auth_record_check.cpp (new)
tests/qt/test_real_validation_authz.cpp   (new)
tests/orchestration/CMakeLists.txt, tests/qt/CMakeLists.txt (registration)
```

**Structure Decision**: core validator beside the other `src/ai` policy code so the evidence kit can use it later; tool
changes stay in the developer tool (moved to `mg_real_run` by MG-1081).

## Complexity Tracking

None.
