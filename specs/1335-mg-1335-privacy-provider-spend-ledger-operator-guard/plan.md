# Implementation Plan: Paid-run guards before the first send and after a spend refusal (MG-1335)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two acceptance tests on code that is already on main, plus the smallest fix only if a test fails.

- **AC-1** `backlog.cap_0049.ac01_refuse_paid_run_wrong_dirty_build`: a new case group `paid_run_build` in
  tests/evidence/run_preflight/run_preflight.cmake (selected with `-DCASES=paid_run_build`, like the existing
  `freeze_record` group). It drives `mg_evidence run` (tools/evidence/run.cpp, which calls `runSharedPreflight` at ~line
  464 before any entry) with a `jan1` profile and a planted spend journal on the three planted failures the self-test
  already builds (`version_mismatch`, `not_frozen_folder`, `dirty_tree`) and on the matching clean build. The stand-in CLI
  (tests/evidence/runner/standin_cli.cpp) appends one line per start other than `--version --json` to `calls.txt` beside
  itself, so "no entry started" is counted, not inferred; the spend journal's SHA-256 is compared before and after.
- **AC-2** `backlog.cap_0049.ac02_stop_driver_after_consecutive_zero_t`: a Qt test program
  tests/qt/spend_stop_http_check.cpp. A test-only factory route (`HttpMockRoute`, name `mock`, `isMock()` true, like
  `PlantedRoute` in tests/core_standalone/factory_run_check.cpp:81) whose sender wraps `ClaudeMessagesProvider`
  (include/midigenesis/qt/claude.h:58) aimed at a loopback `MockHttpServer` (tests/support/mock_http_server.h) with
  scripted replies; `runFactory` (include/midigenesis/ai/factory.h:242) runs four cells with `jobs = 1`. Reply 2 is the
  400 "You have reached your specified API usage limits" body used by tests/qt/test_resilience_http.cpp:98.

**Who runs what**: paid runs are owner/operator-run only. Agents implement and run only these planted tests: loopback
mock server, stand-in CLI, test key value, no provider, no real key, no spend.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds); CMake 3.25 scripts
**Primary Dependencies**: mg_evidence and its stand-in CLI; mg_core factory runner; mg_qtsupport `ClaudeMessagesProvider`
(Qt6::Network); the test support `MockHttpServer`
**Storage**: planted folders under the test's work folder only
**Testing**: two new tests (above); regression: `evidence.run_preflight_selftest`, `backlog.cap_0272.ac03_run_from_freeze_record`,
`core.factory_run`, `cli.factory_cli_route`, `test_resilience_http`
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core and tools
**Performance Goals**: each test under 120 s
**Constraints**: zero outbound connections beyond loopback; test key value only, never logged; mocks never count as real
model results; mg_core stays Qt-free (the Qt test links mg_qtsupport, the core is untouched); every new or edited
`cmake -P` script keeps `cmake_minimum_required(VERSION 3.25)`
**Scale/Scope**: about 60 lines of cmake cases, 10 lines in the stand-in, 180 lines of Qt test, two test registrations

## Constitution Check

- I/II Qt-free core, offline: no core change; loopback only. PASS
- III Safe optional integrations: reservation before send, no automatic resend and no silent provider or key switch are
  unchanged; the test proves the stop and that a 429 never counts as a spend refusal. PASS
- V Proportionate verification: two targeted tests on existing code; no live run. PASS
- VI Honest claims: the route and every record are mocks; never real evidence. PASS
- VII Privacy: test key value only; the existing redaction check is asserted on the refused record. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1335-mg-1335-privacy-provider-spend-ledger-operator-guard/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/guard-tests.md
└── checklists/requirements.md, checklists/paid-run-guard.md
```

### Source Code (repository root)

```text
tests/evidence/runner/standin_cli.cpp              # calls.txt: one line per start other than --version --json
tests/evidence/run_preflight/run_preflight.cmake   # case group paid_run_build (CASES filter)
tests/evidence/CMakeLists.txt                      # backlog.cap_0049.ac01_refuse_paid_run_wrong_dirty_build
tests/qt/spend_stop_http_check.cpp                 # AC-2 program (no test_ prefix: outside the tests/qt glob)
tests/qt/CMakeLists.txt                            # mg_test_program + backlog.cap_0049.ac02_stop_driver_after_consecutive_zero_t
tools/evidence/run.cpp                             # only if AC-1 shows an entry start before the refusal (FR-010)
src/ai/factory/factory_run.cpp                     # only if AC-2 shows a send after the refusal (FR-010)
```

**Structure Decision**: AC-1 extends the existing preflight script (its planted roots and builds) instead of a new
script; AC-2 sits with the Qt HTTP tests because it needs the Qt provider and the mock server. Test names are product
facing: no new command, schema or MCP tool, so the interface index is unchanged.

**Shared with**: tests/evidence/run_preflight/run_preflight.cmake with MG-1334 (adds five stream cases to the default
group; this plan adds the separate `paid_run_build` group, so neither edits the other's cases). tests/evidence/CMakeLists.txt
with every evidence test (one row). tests/evidence/runner/standin_cli.cpp is used by every runner and preflight test:
the `calls.txt` line is additive and no existing output changes. tools/evidence/run.cpp with MG-1334 (stream lock before
the output folder); a FR-010 fix here, if needed, goes before the same point and must keep MG-1334's lock order
(lock, then preflight). src/ai/factory/factory_run.cpp is also edited by MG-1378 (per-song usage); this plan edits it only
under FR-010. No sibling plans `paid_run_build`, `calls.txt`, `HttpMockRoute` or the `backlog.cap_0049.*` names (checked
specs/1314, 1334, 1336, 1337, 1374..1378 on 2026-12-22).

## Splits

None. `mg_real_run` gets no mock-server seam (research R3); its halt is unchanged and needs no new id.

## Complexity Tracking

None.
