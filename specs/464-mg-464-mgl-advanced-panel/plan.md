# Implementation Plan: MG-464 MGL advanced panel

**Branch**: `worktree-agent-a417727c7a80cfd3a` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

The MG-162 MGL editor already offers source, live diagnostics, Format, Preview (generator-free dry run), Apply (MG-328
compile through the workspace) and Save draft, and the MG-343 checkpoint keeps the editor text as the `mgl.source` draft.
The gap is the overwrite rule: Apply on a workspace whose plan is detached (hand edits since the compile), or on existing
music without an accepted plan, replaces the hand-edited score in one step. This feature adds:

1. **Compile guard** (`include/midigenesis/workspace/mgl_compile_guard.h`, mg_core ws): a pure decision function
   `compileGuard(CompileGuardInput)` returning Allowed, NeedsConfirmation or Refused with a code and fixed message, and
   `confirmationKey(dryRunRevision, token, seed)`. Codes: `mgl.panel.invalid`, `mgl.panel.dry_run_needed`,
   `mgl.panel.confirm_replace`.
2. **Panel wiring** (`src/gui/mgl_editor.{h,cpp}`): in workspace mode Apply evaluates the guard; NeedsConfirmation arms a
   confirmation bound to the confirmation key and refuses with text naming the replaced music and the dry-run change
   count ("press Apply again to replace"); a second Apply with the same key compiles; any source edit, seed change or new
   song version changes the key (and text edits clear the armed key). The Preview button keeps its object name and gets
   the label "Dry run" and an accessible description; Apply gets an accessible description of the rule. Legacy mode is
   unchanged.
3. **Advanced workspace**: the professional Compose layout already contains `dockMgl` (MG-395); a GUI test asserts it
   is visible there with named, keyboard-reachable controls, and that the draft round-trips through close/reopen.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core ws (PlanState), mgl (checkPlan/preview, revisionOf); mg_gui (MglEditorPanel, StudioDocument)
**Storage**: unchanged (revision envelope plan state; checkpoint draft bundle)
**Testing**: `core.mgl_compile_guard` (Qt-free decision table: every state x song-has-notes x valid x dry-run current x
armed; key changes with each input); `test_mgl_advanced_panel` (offscreen, real SQLite workspace: compile, hand edit,
Apply refused and armed, edit clears, confirmed compile, undo restores exactly, attached compile without confirmation,
none-with-music confirmation, draft restored after checkpoint and reopen, professional Compose shows dockMgl with names)
**Constraints**: no modal dialog; no change to the compiler or the commit path; core Qt-free

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: guard in mg_core |
| IV Locks/immutable regions | Pass: compiler unchanged (keeps locks or refuses) |
| V Test-first | Pass: red log before implementation |
| Studio 2.0 (never silently recompile and discard edits; draft separate from plan) | Pass: this is the feature |

Post-design re-check: pass.

## Thread and transaction boundaries

UI thread only; the compile is the existing single MG-328 transaction prepared against the dry-run token; nothing new is
persisted (the armed confirmation is transient UI state, intentionally lost on restart).

## Project Structure

```text
include/midigenesis/workspace/mgl_compile_guard.h, src/workspace/mgl_compile_guard.cpp
src/gui/mgl_editor.h, src/gui/mgl_editor.cpp
tests/core_standalone/mgl_compile_guard_check.cpp, tests/gui/test_mgl_advanced_panel.cpp, tests/composer_controls.cmake
docs/round3/research/mgl-advanced-panel.md, docs/research/sources.json, docs/research/source-register.md (S832)
```

## Complexity Tracking

None.
