# Implementation Plan: MG-3029 Start screen new brief or revise; helpers read the selected draft

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

(a) Helpers: `ComposerServicesProvider` (src/gui/composer_tabs.h) gains a branch source (the document's `activeBranch()`, "main" when empty) and exposes `branch()`; `WorkspacePanelHost::ensurePanel` (composer_tabs.cpp:55) recreates its panel when the workspace generation or the branch changes. The three factories in studio_shell.cpp (region instructions 1227, AI verbs 1248, kept candidates 1324) pass `provider->branch()` instead of "main"; each panel names the branch in its header. (b) Start screen: a "New song from a brief" heading over the two existing choices and a new "&Revise this song" button; Revise opens the selected song (as openSelectedRecent does, then `switchBranch` to the recorded draft) and enters the Compose page in revise mode. The Compose page's revise mode routes its description to the AI verbs panel's Global change (the same route MG-3589's `setAiCreateHandler` uses for Create). The last selected draft per song location is kept in the studio settings under a new key with a Qt-free codec in include/midigenesis/shell/start_screen.h.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets; shell rules Qt-free in mg_core
**Primary Dependencies**: `StartScreenDialog` (src/gui/start_screen.h; choices built by `makeChoice` at start_screen.cpp:92-98; `openSelectedRecent` 289-309; `reachComposing` 316); shell rules (include/midigenesis/shell/start_screen.h: kStartRecentKey, kMaxRecentSongs); `StudioShell::enterComposing` (studio_shell.cpp:2067); composer helper hosts (studio_shell.cpp:1135-1330); `ComposerServicesProvider`/`WorkspacePanelHost` (composer_tabs.h:27-70, composer_tabs.cpp:55-72); `StudioDocument::switchBranch`/`activeBranch` (src/gui/document.h:168-178) and its `changed()`/`projectOpened()` signals (351-357); `AiVerbPanel` (setVerb, setSentence, prepare; constructor takes the branch); `RegionInstructionPanel(song, branch)`; `CandidateFlowPanel(song, branch)`; `SimpleComposePage` (setAiCreateHandler, createButton)
**Testing**: tests/gui/test_start_screen.cpp gains slots; new tests/gui/test_helpers_selected_draft.cpp; the draft-record codec extends tests/core_standalone/shell_start_screen_check.cpp (core.shell_start_screen, tests/online_offer.cmake:17-21); GUI registration in tests/qt/CMakeLists.txt
**Constraints**: offscreen; no provider call (AI verbs are only prepared; a planted loopback-free mock transport that refuses to send); consent and outbound text unchanged; song files never written by recording the draft; keyboard.md updated for Alt+R
**Scale/Scope**: about 4 h; split 3029a (helpers) / 3029b (start screen)

## Constitution Check

- No silent fallback or switch; consent before the first call: Revise only prepares through the AI verbs; no AI chosen = refusal: PASS
- Stored songs replay unchanged; old route when no draft recorded: PASS
- Accessible keys and names; no colour-only cues: PASS
- Qt-free shell rules for the codec: PASS
Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/shell/start_screen.h + src/shell/start_screen.cpp   # kStartLastDraftKey, encode/decode of location->draft
src/gui/composer_tabs.h/.cpp        # branch source, branch(), recreate on branch change
src/gui/studio_shell.cpp            # factories use provider->branch(); record the draft on switch; revise handler
src/gui/start_screen.h/.cpp         # heading, Revise button, reviseSelectedRecent()
src/gui/simple_compose_page.h/.cpp  # revise mode: label, Revise song, New song instead, setReviseHandler
src/gui/ai_verb_panel.*, region_instruction_panel.*, candidate_flow_panel.*  # branch named in the header
tools/repo_check/data/ux/keyboard.md   # start screen Alt+R line
tests/...                            # see tasks.md
```

**Structure Decision**: keep the branch choice in the provider the hosts already share, so every helper follows one source.

## Complexity Tracking

None.
