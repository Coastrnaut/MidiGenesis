# Implementation Plan: Redirect targets and relay hosts are judged by the allowlist

**Branch**: `feat/g003-privacy` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1358-mg-1358-privacy-provider-piano-roll-system-guard/spec.md`

## Summary

`evaluateEndpoint` refuses a host on the MG-660 relay list (`mg::ai::auditHosts`, whole-label suffix match) with
`net.relay_endpoint` in every network mode, after the URL checks and before the loopback, profile and allowlist rules.
The guarded transport keeps refusing redirects; for each 3xx answer it now resolves the `Location` against the request
URL, judges it with `evaluateEndpoint` under the same settings, and records `redirectTarget` (host) and
`redirectDecision` on the result. `transportFailure` names the target host and its decision code in the `net.redirect`
message. A new Qt check exercises both with fake servers on 127.0.0.1 and names that are never resolved.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_qtsupport (netpolicy, guarded transport), mg_core `ai/connection_status` (relay list, Qt-free,
unchanged), QtTest, `tests/support/mock_http_server.h`

**Storage**: none (saved allowlist untouched)

**Testing**: `tests/qt/test_redirect_allowlist.cpp` (tests/qt glob), CTest name
`backlog.cap_0072.ac01_enforce_host_allowlist_redirect`

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: desktop application

**Constraints**: redirects never followed; the target is never resolved or contacted; refusal text carries no
credentials or body; mg_core untouched

**Scale/Scope**: 2 source files, 1 header, 1 new test file, 1 CTest registration

## Constitution Check

- II Offline, local-first: tighter network policy; no new outbound behaviour. PASS
- III Safe optional integrations: relay hosts refused (conservative), never silently switched. PASS
- V Proportionate verification: one check with the planted first-host-only guard. PASS
- VII Privacy: refusal text names hosts only; fake servers on 127.0.0.1. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1358-mg-1358-privacy-provider-piano-roll-system-guard/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/redirect-relay.md
└── tasks.md
```

### Source Code (repository root)

```text
src/qt/netpolicy.cpp                 # net.relay_endpoint in evaluateEndpoint
include/midigenesis/qt/llm.h         # GuardedHttpResult::redirectTarget, redirectDecision
src/qt/llm.cpp                       # judge the Location of every 3xx; name it in net.redirect
tests/qt/test_redirect_allowlist.cpp # new check
tests/qt/CMakeLists.txt              # record test name
```

**Structure Decision**: existing network policy and transport; one new test file.

## Complexity Tracking

None.
