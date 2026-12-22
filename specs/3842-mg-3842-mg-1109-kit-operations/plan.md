# Implementation Plan: Scoped paid route as kit operations (MG-3842)

**Branch**: `feat/g-flows-splits` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Restore the MG-1109 kit slices that c28088b659 reverted (store, apply, ops seams in the evidence kit, the prepare hook
of `kit run`, the scoped test script and its dev fixtures), fit them to the current kit, rename the operation ids to
simple ids (`scoped_s`, `scoped_s_nolock`, `scoped_w`) and add the pre-send check at dispatch (FR-004), with the T_S and
T_W digests taken from the run's pins. Every test runs dry_run or mock through the transport spy; none sends.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), CMake scripts for the CTest drivers
**Primary Dependencies**: mg_core (`evolution/scoped_request.h`: builder and `checkScopedBeforeSend`), mg_evidence_lib
(kit registry, run, records), the studio plan path (`orch::wb::loadPlan`, `planPathRefusal`), `mg_oracle_lock` (MG-1102)
**Storage**: run folder files (`requests/<brief>/S.request`, `W.request`, `base.mid`, `store.json`)
**Testing**: CTest `evidence.r8_kit_scoped_{dryrun,pair,nolock,refusal,repair,records,safety}` (label `evidence`,
TIMEOUT 600), plus the existing `evolution.scoped_request`, `evidence.r8_kit_*` and `evidence.kit_*` tests
**Target Platform**: Windows x64 (Linux and macOS build the same Qt-free code)
**Project Type**: CLI tool (mg_evidence) on the Qt-free core
**Performance Goals**: each scoped CTest under 60 s on the dev briefs
**Constraints**: offline; no paid mode in any test; mg_core stays Qt-free; bench route unchanged
**Scale/Scope**: 2 dev briefs x 3 arms; about 1,300 lines restored and fitted

## Constitution Check

- Principle I (Windows primary, platform seams): no platform code. Pass.
- Qt-free core: the builder and check are already in mg_core; kit code links mg_evidence_lib only. Pass.
- Offline default, no unauthorized spending: dry_run and mock only, spy count asserted 0 on every refusal; FR-010
  forbids paid mode in tests. Pass.
- No fabricated evidence: mock outputs are marked mock and refused as results (MG-1044). Pass.
- Spec Kit and ledger: MG id bound by the lead; spec folder complete. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/3842-mg-3842-mg-1109-kit-operations/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/kit-scoped-ops.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/kit/ops/scoped/{scoped.h,store.cpp,apply.cpp}   restored, ids renamed, pre-send check added
tools/evidence/kit/ops/registry.{h,cpp}                         OpContext run fields, PrepOutcome, three operations
tools/evidence/kit/run/run.cpp                                  prepare pass before the first dispatch
tools/evidence/CMakeLists.txt                                   the two new sources
tests/evidence/kit/scoped.cmake, tests/evidence/kit/scoped/      driver and dev fixtures (restored, ids renamed)
tests/evidence/CMakeLists.txt                                   the seven scoped tests
src/cli/studio/studio_plan.cpp, src/orchestration/workbench.cpp,
include/midigenesis/orchestration/workbench.h                   the plan-path refusal seam (restored)
```

**Structure Decision**: restore by reverting c28088b659 (a revert of a revert keeps history readable) and fix forward.

## Complexity Tracking

None. Split rule (Clarifications Q3): if the fitted restore does not build and pass within about 3 h, stories 1 and 4
are kept and stories 2 and 3 are proposed as a split.
