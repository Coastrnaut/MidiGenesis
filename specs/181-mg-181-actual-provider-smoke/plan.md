# Implementation Plan: MG-181 Actual provider smoke

**Branch**: `main` (spec directory `181-mg-181-actual-provider-smoke`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/181-mg-181-actual-provider-smoke/spec.md`

## Summary

A test-tooling console program `provider_smoke` (tests/tools, never in default CTest) runs one fixed original brief
through the app's own provider stack twice: once against the real Claude API inside the owner's approved scope
(key-file account 1, Claude Opus 5.5, one model listing, at most one plan request plus one repair turn, 2048
output tokens per turn) and once against the approved local Qwen model in LM Studio (MG-128 settings). Each
accepted plan is composed with the offline engine and compared with the algorithmic baseline on conformance only.
The guard rails (scope guard, model scope, endpoint gate, key-free evidence) live in a static library
`mg_provider_smoke` covered by default CTest against the loopback mock server. One small adapter extension adds an
optional `effort` field to the Claude adapter so the model's internal reasoning does not use up the 2048-token cap.

## Technical Context

**Language/Version**: C++20, MSVC 2022 (/W4 /WX), CMake presets
**Primary Dependencies**: Qt 6 Core/Network (tool and service layer only); mg_core, mg_qtsupport, mg_hybrid_run
**Storage**: evidence files under `.autonomy/evidence/MG-181/real-smoke/<UTC>/`; consent in a temporary settings file
**Testing**: QtTest (`tests/qt/test_provider_smoke.cpp`) with `tests/support/mock_http_server.h`
**Target Platform**: Windows 11 x64
**Project Type**: native desktop application with test tooling
**Performance Goals**: none beyond the provider timeouts (Claude 300 s, local 900 s per request)
**Constraints**: at most 3 requests to the Claude host; no key, e-mail, prompt or reasoning text in evidence
**Scale/Scope**: one brief, two providers, one run

## Constitution Check

| Principle | How this plan complies | Status |
|---|---|---|
| I Native Windows toolchain | MSVC/CMake/Qt 6 console tool | PASS |
| II Local-first, offline core | Core unchanged and Qt-free; network only in the tool via the guarded Qt transport after explicit owner approval | PASS |
| III Safe optional integrations | Endpoint policy (approved-remote, single allowlisted host), consent, budget, privacy filter, audit all reused | PASS |
| IV Verified MIDI correctness | MIDI written by the existing writer; SHA-256 recorded | PASS |
| V Test-first evidence | Red-phase log before implementation; mock tests in default CTest; one real run with raw logs | PASS |
| VI Honest quality claims | Conformance metrics only; fallback never reported as validated; cost only from owner prices | PASS |
| VII Provenance, privacy, license | Owner approvals quoted verbatim; key and e-mail never written; Qwen license recorded | PASS |

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/181-mg-181-actual-provider-smoke/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/provider-smoke.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/claude.h      # ClaudeConfig::effort (optional, empty = not sent), validateEffort
src/qt/claude.cpp                    # output_config.effort in the body when set
src/qt/payload.cpp                   # preview passes the same effort (byte-identical body)
tests/tools/hybrid_run_lib.{h,cpp}   # expose composeArm and the hashing recorder for reuse
tests/tools/provider_smoke_lib.{h,cpp}  # scope guard, endpoint gate, model listing, runSmoke, evidence
tests/tools/provider_smoke.cpp       # console entry point
tests/qt/test_provider_smoke.cpp     # default-CTest guard-rail tests (mocks only)
tests/qt/test_claude_provider.cpp    # effort body test (existing file extended) if present, else in the new test
tests/CMakeLists.txt                 # mg_provider_smoke library, provider_smoke executable, test link
docs/guides/provider-operations.md   # "Real provider smoke, MG-181" section
.autonomy/evidence/MG-181/           # red-phase log, build/test logs, real-smoke evidence
```

**Structure Decision**: tool code stays in tests/tools like MG-128; product change limited to the optional effort field.

## Complexity Tracking

No constitution violations.
