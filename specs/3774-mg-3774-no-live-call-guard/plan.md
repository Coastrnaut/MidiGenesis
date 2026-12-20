# Implementation Plan: No live model call outside a consented run (probe and test guard)

**Branch**: `feat/mg-3774-no-live-call` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3774-mg-3774-no-live-call-guard/spec.md`

## Summary

One Qt-free rule (`mg::ai` live-call guard) decides whether a live route may start: the switch `MG_NO_LIVE_CALLS`
(on only at exactly `1`), what a planted stand-in is (a program file carrying the planted marker; a loopback target
whose port is listed in `MG_PLANTED_STAND_IN_PORTS`) and the refusal (`provider.live_refused`, one stderr line). It is
applied at the two choke points every live route passes: the provider transport `guardedPostJson` (Claude API,
compatible HTTPS, LM Studio, local model listing and detection) and the Claude Code program starts (`runClaudeCli`,
the studio route's usage reader and version probe, and the paid-run tool-bridge client's own start). The usage reader
also checks its argument list (the item after `-p` is exactly `/usage`, once). CTest gets the switch for every test
from one deferred step at the end of the top-level configure, and `governance.no_live_calls_env` (new
`mg_repo_check no-live-calls`) fails on any test without it. The three test runners carry the marker, and the shared
mock HTTP server registers its port, so planted tests keep passing.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, AppleClang), CMake 3.28+ for the DIRECTORY form of test properties (CI needs 3.29)

**Primary Dependencies**: mg_core (Qt-free) for the rule; Qt 6 Core/Network in src/qt for the two choke points

**Storage**: environment variables only; the usage log (existing JSONL) records the usage reader's refusals

**Testing**: CTest through the runners (`mg_core_tests`, `mg_qt_tests`), `mg_repo_check` self-test, a CMake planted-listing check

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop application plus CLI tools and test harness

**Performance Goals**: the program marker check reads the program file once per path, size and time (cached with the
existing hash); the HTTP check is a string compare - no measurable cost per request

**Constraints**: mg_core links no Qt; no change with the switch off; no silent fallback; no consent or credential change;
no edits to src/gui/composer_session.*; no CHART change

**Scale/Scope**: about 4 product files, 1 new core unit, 1 repo check, 1 CMake step, test updates where a test's
assertion depends on reaching an unregistered loopback port

## Constitution Check

- **I Native toolchains**: C++ and CMake only; no new scripting. PASS.
- **II Local-first, offline, deterministic core**: the rule is pure Qt-free core; the switch only removes outbound
  routes. Strengthens offline-by-default. PASS.
- **III Safe optional integrations**: providers keep consent and credential handling; the guard adds a refusal before
  them and never switches provider (no silent fallback). PASS.
- **IV MIDI correctness**: untouched. PASS.
- **V Proportionate, honest verification**: tests use planted stand-ins only; no live call by the agent; the governance
  check proves itself on a planted listing. PASS.
- **VI No unsupported claims**: none made. PASS.
- **VII Privacy**: the refusal line holds route, target and reason only - no prompt, key or environment value. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3774-mg-3774-no-live-call-guard/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/live-call-guard.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/live_call_guard.h      # new: the Qt-free rule (switch, stand-ins, refusal, usage-argument check)
src/ai/live_call_guard.cpp                    # new
src/qt/llm.cpp                                # guardedPostJson: refusal before lookup/network object
src/qt/claude_cli.cpp                         # runClaudeCli: refusal before start; marker scan with the hash cache
include/midigenesis/qt/claude_cli.h           # cliProgramIsPlantedStandIn()
src/qt/cli_studio_route.cpp                   # readUsage: argument check + refusal; findProgram: refusal
tests/tools/cli_bridge/cli_tool_loop.cpp      # paid-run tool-bridge start: refusal
tests/support/mg_test_runner_main.cpp         # the planted marker in all three runners
tests/support/mock_http_server.h              # registers its port as a planted stand-in
CMakeLists.txt                                # deferred step: MG_NO_LIVE_CALLS=1 on every test
tools/repo_check/checks/no_live_calls.cpp     # new: mg_repo_check no-live-calls (+ self-test)
tests/governance/no_live_calls/               # new: governance.no_live_calls_env (listing + planted case)
tests/core/ai/live_call_guard_check.cpp       # new: core rule tests
tests/qt/test_live_call_guard.cpp             # new: route-level tests (both settings, mocks)
```

**Structure Decision**: existing layout; the rule in mg_core, enforcement at the existing Qt choke points.

## Complexity Tracking

No constitution violations.
