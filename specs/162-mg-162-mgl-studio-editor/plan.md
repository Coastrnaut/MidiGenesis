# Implementation Plan: MG-162 MGL studio editor

**Branch**: `worktree-agent-aa9a42e42997b4240` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add an "MGL plan" dock to the studio (`MglEditorPanel`, src/gui) with a plain-text editor, a lexer-driven syntax highlighter,
context-aware completion, a diagnostics list, a preview view and Check / Format / Preview / Apply actions. All language logic
stays in Qt-free core: a new `include/midigenesis/mgl/editor.h` (`highlightLine`, `completeAt`, `compositionHasLocks`,
`checkPlan`) built on the existing lexer, parser, semantic validation, preview, formatter, compiler and transaction revision.
Apply compiles with the editor seed (over the open composition as base when it holds any lock) and replaces the composition
through `StudioDocument::apply`, so it is one undo step. A stale preview (revision of plan + composition changed) refuses Apply.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: mg_core MGL modules (lexer, parser, semantic, preview, format, compiler, transaction), generator
registry, theory instrument catalog; Qt 6 Widgets only in src/gui (`QPlainTextEdit`, `QSyntaxHighlighter`, `QCompleter`,
`QListWidget`, `QTimer`).

**Storage**: none (plan text lives in the panel; the composition is the studio document)

**Testing**: QtTest `tests/unit/test_mgl_editor_support.cpp` (core helpers, links mg_core only), offscreen GUI suite
`tests/gui/test_mgl_editor.cpp`, MG-162 step in `tests/core_standalone/mgl_check.cpp` (core-only preset), existing
`test_studio` accessibility smoke over the main window (now including the dock).

**Target Platform**: Windows x64 (Debug, Release; core helpers also in the core-only build)

**Project Type**: desktop GUI panel + core library helpers

**Performance Goals**: check of the 150-bar reference plan < 1 s Debug (debounced 400 ms; no generation in check/preview)

**Constraints**: mg_core Qt-free (governance.architecture); every interactive widget named (accessibility smoke, Qt 6.8 names
every QAbstractButton); no network; locks never bypassed (compiler base path); historical tests unchanged.

**Scale/Scope**: 1 core header/source, 2 GUI files, MainWindow wiring, 3 test files, contract §9.11.

## Constitution Check

- I Native toolchain: MSVC/CMake/Qt 6 only — PASS.
- II Local-first deterministic core: helpers pure functions of text; apply = deterministic compile with explicit seed — PASS.
- III Modular engines: GUI uses only public core APIs; no new dependency — PASS.
- IV MIDI correctness: compiled compositions pass `validateComposition` inside `compile` — PASS.
- V Test-first: red phase recorded before implementation — PASS (planned).
- VI Honest quality: no claims beyond tests — PASS.
- VII Provenance: no third-party content; test plans are original — PASS.
Post-design re-check: PASS, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/162-mg-162-mgl-studio-editor/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/editor.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/editor.h      # NEW: HighlightKind/Span/LineHighlight, highlightLine; CompletionKind/Item/Result, completeAt;
                                      #      PlanCheck checkPlan(text); compositionHasLocks(comp)
src/mgl/editor.cpp                    # NEW (mg_core, Qt-free)
src/gui/mgl_editor.h / .cpp           # NEW: MglHighlighter (QSyntaxHighlighter), MglEditorPanel (QWidget)
src/gui/mainwindow.h / .cpp           # dock "MGL plan" (dockMgl), accessor mglEditor()
tests/unit/test_mgl_editor_support.cpp # NEW: core helpers
tests/gui/test_mgl_editor.cpp         # NEW: valid/invalid edits, format, preview, apply/undo/redo, lock and stale refusals
tests/core_standalone/mgl_check.cpp   # + MG-162 step
specs/147-.../contracts/mgl-ast-v1.md  # + §9.11 (no syntax change)
```

**Structure Decision**: language intelligence in core (testable in the core-only build, reusable by the CLI/assistant later);
the Qt layer only maps byte offsets to UTF-16 positions, schedules checks and calls `StudioDocument::apply`.

## Complexity Tracking

No violations.
