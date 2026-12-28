# Implementation Plan: A proposal is made on the song with the edit that is still waiting

**Branch**: `platform/macos-arm64` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5266-mg-5266-waiting-edit-proposals/spec.md`

## Summary

One new window test with two cases. Each opens a song with a workspace, holds the next edit back from storing, makes the edit
and starts the command at once. It then looks at the proposal and accepts it. The program isn't changed.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: Qt Test, the window library `mg_gui`, the sample extension of the repository; nothing new
**Storage**: a song folder in a temporary folder of the test
**Testing**: `test_mg5266_waiting_edit_proposals`, offscreen, on all platforms
**Target Platform**: Windows x64, Linux x64, macOS arm64
**Project Type**: desktop program; test only
**Performance Goals**: under 10 s for both cases (SC-003)
**Constraints**: no program change; no wait and no event handling between edit and command (FR-002)
**Scale/Scope**: one test file, two cases

## Constitution Check

| Principle | Holds because |
|---|---|
| I Native toolchains, Windows byte-identical | no program file changes |
| II Offline core without Qt | the test is a window test; the core isn't touched |
| III Separate modules | the test uses public functions of the window only |
| IV Verified correctness | the expected notes are written out by hand, not taken from the program |
| V, VI Honest verification | the spec says what can't be red on Windows; Windows and Linux aren't run here |
| VII Privacy | no network, no key, no provider |

No violation. Checked again after the design: the same.

## Project Structure

### Documentation (this feature)

```text
specs/5266-mg-5266-waiting-edit-proposals/
  spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md  analysis.md  converge.md
  checklists/  red-20479b7e12.txt
```

No contracts folder: nothing is offered to others.

### Source Code (repository root)

```text
tests/gui/test_mg5266_waiting_edit_proposals.cpp   new; found by the file list in tests/qt/CMakeLists.txt
tests/qt/CMakeLists.txt                            time limit and the lock shared by the offscreen window tests
```

**Structure Decision**: a file of its own, because both cases need the same thing that no window test has yet: a song whose edit is held back.

## What each story needs

- **Story 1**: the extension of the repository, enabled and used once before the edit (R3); the menu's action; accept.
- **Story 2**: the panel's fields set before the edit; the button's click; the proposal's song and version; accept.

## Complexity Tracking

Nothing to justify.
