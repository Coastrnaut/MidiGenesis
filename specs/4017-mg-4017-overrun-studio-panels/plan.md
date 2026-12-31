# Implementation Plan: The input limit of a role and the estimate overruns in the studio window (MG-4017)

**Branch**: `feat/mg-4017-studio-panels` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

## Summary

Two small additions to panels that exist. Role settings get one number field for MG-1375's input limit; the saved settings, their check and
their way into every tool loop are there already. "Cost and tokens" gets one column and one sentence from MG-1375's overrun report. The rule
of one call moves out of that report's loop, so that the column and the report can't differ.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: `RoleConfigService`, `previewRoleConfiguration` (MG-479, MG-1375), `estimateOverruns` (MG-1375), `costTokenView` (MG-463)

**Storage**: none new; the limit is `budget.maxLoopInputMultiple` in the `role.config` event

**Testing**: window test `backlog.cap_0089.ac04_studio_overrun_view` (offscreen, song in memory, no provider); part `overruns` of
`spend_guards_check` for the words

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: desktop app with a Qt-free core

**Constraints**: reads only in "Cost and tokens"; no connection; no new stored field

**Scale/Scope**: two panels, one core file, one test program, one guide paragraph

## Constitution Check

- Qt-free core: the rule and the words of the report lie in mg_core, the panels only show them. Pass.
- Spend safety: the limit can only stop a role earlier. Setting money aside, consent, no resend and no silent switch are untouched. Pass.
- Honest texts: what can't be compared reads "not known", and a percentage is given only over a known estimate. Pass.
- Human control: only the person sets the limit; a number out of range is refused aloud, never changed. Pass.
- Checked again after the design below: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4017-mg-4017-overrun-studio-panels/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/studio-panels.md
└── checklists/requirements.md, checklists/spend-panels.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/estimate_overrun.h, src/workspace/estimate_overrun.cpp   # callEstimate, callEstimateText, overrunText
src/gui/cost_token_panel.h, src/gui/cost_token_panel.cpp                               # last column and one sentence
src/gui/role_config_panel.h, src/gui/role_config_panel.cpp                             # the number field and its note
tests/gui/test_mg4017_studio_overrun_view.cpp, tests/qt/CMakeLists.txt                 # new; globbed, plus the ledger's test name
tests/core_standalone/spend_guards_check.cpp                                           # the words of one call and of the period
docs/guides/ai-composer.md                                                             # one paragraph
```

**Structure Decision**: no new panel and no command option (spec, Clarifications).
