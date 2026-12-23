# Implementation Plan: The tooltip of Offline says what is true (MG-4438)

**Branch**: `feat/mg-4436-4438-shown-offline` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4438-mg-4438-offline-tooltip-is-true/spec.md`

## Summary

Two tooltips in the list of network modes get true texts. A window test opens the list, rests the pointer on both entries and reads them. The page
**What is sent and to whom** gets true texts for the case without an AI provider; the window test of MG-4318 that changes the provider reads them.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: none added

**Storage**: none

**Testing**: `test_unchosen_network_mode`, new case `tooltipsNameTheBatchThatGoesOn`; `test_mg4318_settings_keep_newer`, case
`receiverFollowsTheProvider`; `backlog.r8_082.ac01`

**Target Platform**: Windows x64 is of record; Linux and macOS share the code

**Project Type**: desktop program

**Performance Goals**: none

**Constraints**: only texts change

**Scale/Scope**: two tooltips, four sentences of a page, one new test case

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I and II, native toolchains and Qt-free core: a text in the window; the core is not touched. PASS
- III, consent before a remote provider: unchanged. PASS
- V, honest verification: the statement about the batch is guarded by the test of MG-4331 (`cli.factory_auto_usage`). PASS
- VI, no unsupported claims: a claim that went too far goes away. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4438-mg-4438-offline-tooltip-is-true/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/tooltips.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/panels.cpp                              the two tooltips of the list
src/ai/consent/privacy.cpp                      who keeps what, without a provider
src/ai/consent/privacy_summary.cpp              the page's sentences without a provider
docs/guides/ai-composer.md                      the page describes the chosen provider only
tests/gui/test_unchosen_network_mode.cpp        the pointer rests on both entries
tests/gui/test_mg4318_settings_keep_newer.cpp   the person chooses no provider and reads the page
tests/ai/privacy/mg2355_retention_role_check.cpp  the sentence about who keeps what
```

**Structure Decision**: the texts stay where the list is built. The sentence about the batch is written once and used by both.

## Complexity Tracking

None.
