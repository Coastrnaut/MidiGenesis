# Implementation Plan: MG-2662 Edit-op routes refuse alike, look-alike sibling intact

**Branch**: `feat/r7-g004-studio-cli` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Test-only residual of MG-689. A new mode `mg2662` of the Qt-free program `r6_studio_edit_check`
(tests/cli/studio/edit/studio_edit_core_check.cpp) runs fixed invalid examples through the CLI and the studio piano-roll
edit path on identical in-memory copies (AC-1), and seeds a look-alike note pair to prove edits go by id, a stale base is
refused and identities outside the targets are kept (AC-2). AC-3/AC-4 are named by MG-689's existing tests. No product
code changes and no lock check is touched.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (workspace service, document bridge, roll::applyEdit), mg_studio_cli (studio driver)
**Storage**: MemoryWorkspaceStore fixtures (deterministic ids and clock, as MG-689's check)
**Testing**: CTest `core.mg2662_edit_routes_refuse_alike`, `core.mg2662_edit_sibling_intact` (PASS_REGULAR_EXPRESSION "r6_studio_edit_check: OK" of the existing program, already covered by the mg_core_tests honesty entry)
**Target Platform**: Windows x64 record, Linux/macOS dev
**Project Type**: CLI + Qt-free core
**Constraints**: offline; no Qt; existing modes `ops` and `locks` unchanged
**Scale/Scope**: 3 invalid examples x 2 routes; 2 look-alike edits + 1 stale base

## Constitution Check

- II Qt-free core: the check links mg_core and mg_studio_cli only. PASS
- V Honest verification: each new case names its planted fault (route accepts, edit by content). PASS
- Studio 2.0 locks and stale refusal unchanged (FR-007). PASS

Post-design: PASS.

## Project Structure

```text
specs/2662-mg-2662-extends-mg-689-edit-op-and-lock-commands/  plan.md research.md data-model.md quickstart.md contracts/ tasks.md
tests/cli/studio/edit/studio_edit_core_check.cpp   # new mode mg2662 (routesRefuseAlike, siblingIntact)
tests/core/CMakeLists.txt                           # two registrations
```

## Complexity Tracking

None.
