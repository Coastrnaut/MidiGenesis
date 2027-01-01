# Implementation Plan: A handoff and a run policy change are stored whole or not at all (MG-4854)

**Branch**: `feat/mg-4854-one-transaction` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4854-mg-4854-handoff-policy-one-transaction/spec.md`

## Summary

Each of the two decisions opens one write transaction, writes every step into it and commits once. The services get variants that write into a
transaction the caller owns, as `SessionService::transitionIn` does today. The two windows set the message after they refresh.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the two windows

**Primary Dependencies**: none new

**Storage**: the song's SQLite store and the memory store; no new table, no new field, no new record

**Testing**: CTest; `core.provider_handoff`, `core.run_policy` (memory store, planted commit failures), `test_provider_handoff_dialog`,
`test_run_policy_panel` (real SQLite file, planted statement failures, reopened)

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop studio plus Qt-free core library

**Performance Goals**: no measurable change; fewer commits than before

**Constraints**: mg_core stays Qt-free; the records of a successful decision keep their form and order; nothing is sent

**Scale/Scope**: 5 core source files with their headers, 2 GUI files, 4 test files

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ only; no platform switch | pass |
| II Local-first, offline core | no network | pass |
| III Safe optional integrations | no task goes to a provider without a stored approval; nothing is sent | pass |
| V Proportionate verification | one test per acceptance scenario, a plant for each fault of today | pass |
| VII Provenance and privacy | the approval names every moved task; no new text is stored | pass |
| Studio 2.0 | one atomic commit per decision of the person | pass |

Post-design re-check: unchanged, pass.

## Design by FR

- **FR-001**: `applyHandoff` prepares every switch (checks that read the request journal and the tool loops), opens one transaction,
  writes every assignment and the approval event into it, and commits.
- **FR-002**: `RunPolicyService::apply` opens one transaction, writes the mode, the milestones and the policy event into it, and commits. The step that
  put the old mode back goes.
- **FR-003**: `ProviderHandoffDialog::handOff` and `RunPolicyPanel::apply` refresh first and set the message last.
- **FR-004**: `commitDecision` reads the decision's last event back after a failed commit; if it is there, the decision is stored.
- **FR-005**: an error of one task carries the task's key, as today.
- **FR-006, FR-007**: the single-task entry points call the same code with their own transaction; their results, errors and records stay as they are.

## Project Structure

### Documentation (this feature)

```text
specs/4854-mg-4854-handoff-policy-one-transaction/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/one-transaction.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/   session_service.h, task_assignment.h, resume_routing.h, collaborative_mode.h, provider_handoff.h, run_policy.h
src/orchestration/                   session_service.cpp, tasks/task_assignment.cpp, resume_routing.cpp, collaborative_mode.cpp,
                                     provider_handoff.cpp, run_policy.cpp
src/gui/                             provider_handoff_dialog.cpp, run_policy_panel.cpp
tests/core_standalone/               provider_handoff_check.cpp, run_policy_check.cpp
tests/gui/                           test_provider_handoff_dialog.cpp, test_run_policy_panel.cpp
```

**Structure Decision**: existing folders; no new file outside the spec folder.

## Complexity Tracking

No violation to justify.
