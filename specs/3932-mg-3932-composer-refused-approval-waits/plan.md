# Implementation Plan: A composer change that the song refuses stays waiting

**Branch**: `feat/locks-central` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3932-mg-3932-composer-refused-approval-waits/spec.md`

## Summary

`ComposerSessionService::approveRow` asks in a new order: may the session take this approval (a read-only question to the
session state), does the song take the prepared result, then the session records it. Between the first and the last step
nothing else can change the session, because the approval runs on the user interface thread while no role run is active.
The state gets the read-only question as a function that its own `approve` uses too, so there is one set of reasons.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets

**Primary Dependencies**: mg_core (`orch::CompositionState`), Qt 6 Widgets (studio only)

**Storage**: the stored session record keeps its format

**Testing**: CTest `test_composer_session` (offscreen; classic song, song folder, failed save by the store's statement
hook) and the Qt-free state check that already covers `approve`

**Target Platform**: Windows x64 (of record), Linux, macOS

**Project Type**: desktop app over one Qt-free core

**Performance Goals**: none; one more look-up per approval

**Constraints**: no request to a provider; session record and codes unchanged

**Scale/Scope**: one function in the studio, one in the core, about 40 lines besides tests

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: nothing new. PASS
- II. Offline, deterministic core: approving sends nothing (FR-008). PASS
- III. Modular engines: the reasons stay in the core state; the studio only orders the steps. PASS
- IV. MIDI correctness: no MIDI change. PASS
- V. Proportionate verification: three stories in one test program, planted old order (SC-003). PASS
- VI. No unsupported claims: none. PASS
- VII. Provenance, privacy: the version author is passed as before (MG-834). PASS
- Studio 2.0: explicit user approval, no lost proposals. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3932-mg-3932-composer-refused-approval-waits/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/approval-order.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/state.h   CompositionState::checkApproval
src/orchestration/state.cpp                 its definition, used by approve
src/gui/composer_session.cpp                approveRow: the new order
tests/gui/test_composer_session.cpp         refusals, next change, plan, failed save, both song forms
tests/core_standalone/…state check          checkApproval gives the answer of approve and changes nothing
```

**Structure Decision**: no new file in the product.

## Complexity Tracking

No violations.
