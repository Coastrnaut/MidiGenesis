# Implementation Plan: Real provider connect check (MG-607)

**Branch**: `607-mg-607-real-provider-connect-check` | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/607-mg-607-real-provider-connect-check/spec.md`

## Summary

Two new commands of the owner-approved developer tool `tests/tools/real_validation.cpp`: `connect` (the app's one-step
Claude connect with a test-scoped credential target, plus the app's local detect) and `aisong` (brief -> MG-593 planner
-> adopt -> MG-218 coordinator with the MG-611 role tool loop -> approve every staged proposal -> final song committed to a
temporary SQLite workspace). Both reuse the tool's wire guard (cap, spend file, cross-process lock, dispatch/result
lines), checkpoint replay (no resend of an unknown outcome) and result-line format. A `--mock yes` option swaps only the
adapter (provider factory test seam) and the model-list transport (HttpClaudeModelsPort injected transport) for scripted
mocks, so a Qt test drives the very same command code in process. The tool's code becomes a static library
(`mg_real_validation`) with a one-line `main`; the QTest `test_real_validation_connect` links it. The hard cumulative
Claude cap of the tool becomes 71.711733 USD (owner, 2026-12-02: $10 for MG-607 on top of 61.711733 spent).

## Technical Context

**Language/Version**: C++20, MSVC, CMake presets
**Primary Dependencies**: Qt 6 Core/Network/Sql/Test (tool and test only), mg_qtsupport (connect service, local detect,
provider factory, credentials), mg_workspace_qt (SQLite store), mg_mcp (in-app registry, role tool resolver), mg_core
(planner, coordinator, MGL, metrics)
**Storage**: temporary SQLite workspace under `--work`; append-only JSONL spend file, wire log, checkpoint; result.json
**Testing**: QtTest `test_real_validation_connect` (mock adapter, scripted model list, loopback MockHttpServer on a random
port, real Windows Credential Manager with a unique test target)
**Target Platform**: Windows x64
**Project Type**: developer validation tool (tests/tools) plus test
**Performance Goals**: mock tests finish in under 60 s
**Constraints**: zero real requests by the agent; never port 1234 or the Claude API in tests; mg_core unchanged and Qt-free
**Scale/Scope**: one tool file (plus tiny main and header), one test, CMake wiring, runbook, spec artifacts

## Constitution Check

- I Native toolchain: MSVC/CMake/Qt only. PASS
- II Offline core: core untouched; network only in the tool, only when the lead runs it with the owner's approval; tests use
  mocks on loopback. PASS
- III Optional integrations: providers through the MG-482 factory; consent, budget, audit, privacy, isolation layers kept. PASS
- V Test-first: red-phase log recorded before implementation; mock tests cover every acceptance rule. PASS
- VI Honest quality: mock results labelled mock; real validation stays pending until the lead runs it. PASS
- VII Privacy: key only from the key file path, masked in results; test credential deleted and verified; no e-mail. PASS
- Studio 2.0: all edits go through the durable workspace service (planner events, session adoption, final version via
  DocumentBridge); approvals are explicit (the harness approves as the person, which is the run's stated purpose). PASS

## Project Structure

### Documentation (this feature)

```text
specs/607-mg-607-real-provider-connect-check/
├── plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/real-connect-check.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tests/tools/real_validation.cpp           # + connect, aisong, --mock, library entry mgrv::run; cap 71.711733
tests/tools/real_validation.h             # new: int mgrv::run(const QStringList& args)
tests/tools/real_validation_main.cpp      # new: main() -> mgrv::run
tests/qt/test_real_validation_connect.cpp # new: mock-only tests
tests/CMakeLists.txt                      # mg_real_validation library, executable, test linkage
docs/round4/real-connect-check.md         # runbook
```

**Structure Decision**: keep all harness logic in real_validation.cpp as the lead asked; split only `main` so tests call
the same code in process (a child process could not share the loopback mock server's event loop).

## Complexity Tracking

None.
