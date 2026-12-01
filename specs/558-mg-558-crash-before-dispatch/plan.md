# Implementation Plan: MG-558 Crash before dispatch

**Branch**: `worktree-agent-a1f399a845d2cfd9a` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/558-mg-558-crash-before-dispatch/spec.md`

## Summary

Kill a real child process at three exact points between "request intent committed" and "transport reached", on a real
SQLite song folder, then reopen the folder through the studio's own startup (`StudioDocument::attachWorkspace`, scan
then default Recover) and check: the acknowledged canonical state is unchanged (nothing lost or duplicated, locks and
revision intact), the request is classified never sent (K1) or uncertain (K2, K3), the accounted budget is unchanged,
nothing is sent on reopen (scripted transport attempt log and process transport counters), and only a person's explicit
Send / acknowledged Retry sends exactly one request. A shared fault-injection harness (child support + parent harness +
oracle) is introduced here and reused by MG-559..MG-562. Every check has a sensitivity check with a realistic defect.

## Technical Context

**Language/Version**: C++20, MSVC (VS 2026; CI VS 2022)
**Primary Dependencies**: mg_core (request journal, provider budget ledger, startup recovery, resume routing), mg_workspace_qt
(SQLite store, statement hook), mg_qtsupport (provider factory, consent store, transport counters), mg_gui (StudioDocument
for the studio reopen path), Qt 6 Test
**Storage**: real SQLite song folder (`workspace.sqlite`, WAL, synchronous FULL) in a temporary directory
**Testing**: QtTest executable `test_crash_before_dispatch` + helper `fault_dispatch_child`; CTest RUN_SERIAL (spawns
processes, shares nothing else); offscreen platform
**Target Platform**: Windows x64 (TerminateProcess)
**Project Type**: desktop application test harness (no product code change expected)
**Performance Goals**: suite under 120 s on the reference host
**Constraints**: offline (scripted mock adapters only), no Debug build in the worktree, no window on screen
(QT_QPA_PLATFORM=offscreen), mg_core stays Qt-free (all new code is test code in `tests/fault/`)
**Scale/Scope**: 3 kill points, 1 explicit-decision path per point, 4 sensitivity defects

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC/CMake presets, Windows process API in test code only |
| II Local-first, offline core | Pass: no network; mg_core untouched; scripted providers |
| III Modular, safe integrations | Pass: providers built only through the MG-482 factory (adapter seam), consent store in a temp folder |
| IV Verified correctness | Pass: real SQLite file, independent reopen in another process |
| V Test-first evidence | Pass: red log recorded before the harness is completed; raw logs in `.autonomy/evidence/MG-558/` |
| VI Honest claims | Pass: labelled process-kill simulation; power cut owner-pending (MG-351); mocks never model evidence |
| VII Privacy | Pass: no prompts/keys in logs; consent ini in temp folder, never user settings |
| Studio 2.0 durable composition | Pass: exercises intent-before-request, no silent retry, no automatic network on reopen |

No violations; no complexity tracking needed.

## Project Structure

### Documentation (this feature)

```text
specs/558-mg-558-crash-before-dispatch/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/crash-harness.md
└── checklists/requirements.md, checklists/fault-injection.md
```

### Source Code (repository root)

```text
tests/fault/
├── fault_child_support.h      # child side: self-kill, READY/ACK lines, transport attempt log, logging scripted adapter,
│                              # song project setup, Claude-like factory chain
├── fault_oracle.h             # Qt-free crash fingerprint and violation checks (shared by child and parent)
├── fault_harness.h            # parent side: start/kill child, read lines, studio reopen, transport counters
├── fault_dispatch_child.cpp   # MG-558 (and MG-559) kill points around dispatch
└── test_crash_before_dispatch.cpp
tests/fault_injection.cmake    # targets and CTest registration (included from tests/CMakeLists.txt)
docs/round3/research/mg-558-crash-before-dispatch.md
```

**Structure Decision**: a new `tests/fault/` folder (not globbed) with an explicit cmake include, so the MG-558..MG-562
suites share one harness without touching other agents' files. `src/gui/document.*` is used through its public API only.

## Phase 0 / Phase 1

See [research.md](research.md), [data-model.md](data-model.md), [contracts/crash-harness.md](contracts/crash-harness.md),
[quickstart.md](quickstart.md). Post-design Constitution Check: unchanged, all pass.
