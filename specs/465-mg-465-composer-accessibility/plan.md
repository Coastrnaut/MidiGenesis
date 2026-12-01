# Implementation Plan: MG-465 Composer accessibility

**Branch**: `worktree-agent-a417727c7a80cfd3a` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

1. **Composer catalogue** (`include/midigenesis/shell/composer_access.h`, mg_core shell): the AI composer tabs in order
   (id, label, needs workspace, needs session) and the composer controls by kind (prompt, approval, progress, error) with
   their tab and object name; `menuBarAccessKeys()` is not in core (live data) - the GUI test reads the live menu bar.
   Qt-free check: unique tabs and objects, every kind covered, every control's tab exists.
2. **Composer tabs** (`src/gui/composer_tabs.{h,cpp}`, mg_gui): `ComposerServices` (per workspace service: session
   service, request journal, variant jobs, run policy, session controls) and `WorkspacePanelHost` (lazy: creates its panel
   from a factory when shown with a workspace, recreates it when the workspace changes, otherwise shows a text placeholder
   naming what to open; binds session panels to the latest open session). `StudioShell` adds, after Session and Workbench:
   Brief, Templates, History, Plan card (document panels), Plan editor, Regions, Approvals, Proposal, Correction, Variants,
   Run policy, Run controls, Next step (hosted), then Offline fallback and Cost and tokens (MG-462/463).
3. **Access keys**: captions of the composer panels whose mnemonic letter is a menu-bar access key (F, E, G, T, N, V, H)
   move the `&` to another letter of the caption, unique within the panel (string-only edits in the MG-447..461 panels).
4. **Announcements**: `OfflineFallbackPanel` and `CostTokenPanel` emit `statusPosted(text, assertive)`; the shell posts
   them to `MainWindow::alertCenter()` (Provider kind; assertive for refusals/errors, polite for results).
5. **Tests**: `core.composer_access` (catalogue); `test_composer_accessibility` (Studio 2.0 window with a real workspace:
   every catalogued tab exists in order; each catalogued control is found after raising its tab, has a spoken name and Tab
   focus or is a named status label; the MG-529 naming scan reports 0 defects per tab; Tab leaves each control (no trap);
   composer access keys never equal a live menu-bar access key and are unique per tab; an offline-fallback refusal and a
   choice post one assertive and one polite alert and focus stays; decision rows state their state in words).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_gui (StudioShell, AlertCenter, accessible_naming), the MG-447..464 panels and services
**Storage**: none new
**Testing**: as above, plus regressions: test_dock_consolidation, test_accessible_naming, test_focus_traversal,
test_keyboard_action_map, test_accessibility_gate, ux.* (capability map rows for new tab hosts; inventory regenerated),
the MG-447..461 panel tests (caption changes)
**Constraints**: no new window-level shortcuts (keyboard table unchanged); panels created on the UI thread when shown

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: catalogue in mg_core shell |
| VI Honest | Pass: automated checks only; Narrator walkthrough owner-pending (MG-540) |
| Studio 2.0 accessible UI | Pass: this feature |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/shell/composer_access.h, src/shell/composer_access.cpp
src/gui/composer_tabs.h, src/gui/composer_tabs.cpp, src/gui/studio_shell.cpp
src/gui/offline_fallback_panel.{h,cpp}, src/gui/cost_token_panel.{h,cpp} (statusPosted)
src/gui/{brief,template,prompt_history,plan_card,plan_editor,region_instruction,approval_inbox,inline_correction,
         variant_generation,run_policy,session_controls_bar,next_action_card}*.cpp (access-key captions only)
tests/core_standalone/composer_access_check.cpp, tests/gui/test_composer_accessibility.cpp, tests/composer_controls.cmake
docs/round3/ux/capability-map.md, docs/round3/ux/inventory.*, docs/round3/research/composer-accessibility.md, S833
```

## Complexity Tracking

Lazy hosts are needed because the workspace-bound panels take a `WorkspaceService&` at construction while the shell is
built before a song workspace is attached; recreating them per workspace avoids dangling references.
