# Implementation Plan: Enter doesn't store a pasted Claude key

**Branch**: `feat/mg-4864-safe-questions` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5100-mg-5100-enter-keeps-pasted-key/spec.md`

## Summary

One test opens the real settings window over an invented key store, pastes an invented key and presses both Enter keys in every field of the
AI page. The product code that makes it pass is MG-5007's; no product code changes here.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: Qt Test

**Storage**: an invented key store in memory

**Testing**: Qt Test, offscreen, in the existing `test_settings_window`

**Target Platform**: Windows x64 first; Linux and macOS build the same test

**Project Type**: desktop application

**Performance Goals**: none

**Constraints**: never the person's key store; a failure prints the field's name, not a key

**Scale/Scope**: 1 test

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Rule | Result |
|---|---|
| Core stays free of Qt | Pass: only a window test |
| Credentials are protected | Pass: invented keys, put together at run time, in memory |
| Offline by default | Pass: the look for a local AI is a stand-in |
| A test and a planted fault for each acceptance point | Pass: see quickstart.md |

Re-check after design: unchanged.

## Project Structure

```text
specs/5100-mg-5100-enter-keeps-pasted-key/   spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, checklists/
tests/gui/test_settings_window.cpp           enterStoresNoPastedKey
```

**Structure Decision**: the test stands beside MG-5007's test of the same page.

## Complexity Tracking

No violations.
