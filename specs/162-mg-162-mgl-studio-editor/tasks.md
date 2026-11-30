# Tasks: MG-162 MGL studio editor

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/editor.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create test sources tests/unit/test_mgl_editor_support.cpp and tests/gui/test_mgl_editor.cpp (globbed by tests/CMakeLists.txt) with original inline plans as oracles (FR-002, SC-001)

## Phase 2: Foundational

- [X] T002 Declare `HighlightKind`, `HighlightSpan`, `LineHighlight`, `highlightLine`, `CompletionKind`, `CompletionItem`, `CompletionResult`, `completeAt` ("≤ 200" items, case-insensitive prefix, sorted, unique), `PlanCheck`, `checkPlan` ("≤ 100 + overflow marker") and `compositionHasLocks` in include/midigenesis/mgl/editor.h (FR-002, FR-004, FR-005, FR-009)
- [X] T003 Declare `mg::gui::MglEditorPanel` (actions check/formatPlan/previewPlan/applyPlan/completeAtCursor, accessors) and `MglHighlighter` in src/gui/mgl_editor.h with the object/accessible names of contracts/editor.md (FR-001, FR-011)
- [X] T004 Write failing tests: core helpers in tests/unit/test_mgl_editor_support.cpp (highlight spans per kind, block comment across lines, completion contexts engine/section/theme/harmony/track/phrase/keyword/none, checkPlan equals CLI pipeline diagnostics, locks detection), GUI suite tests/gui/test_mgl_editor.cpp (valid edit, syntax error, semantic error, fix; diagnostic activation moves caret; format valid/invalid; preview; apply → undo → redo exact; refusals invalid/stale/locked leave composition unchanged; completion popup candidates; accessible names), MG-162 step in tests/core_standalone/mgl_check.cpp; record the red build to .autonomy/evidence/MG-162/red-phase-build.log

## Phase 3: User Story 1 - Live diagnostics (P1)

- [X] T005 [US1] Implement `checkPlan` and `compositionHasLocks` in src/mgl/editor.cpp (parseAny → validateSemantics → previewCompile, preview-only codes appended, cap 100) (FR-002)
- [X] T006 [US1] Implement panel construction, debounced (400 ms) and synchronous check, diagnostics list with error underlines and caret jump on activation in src/gui/mgl_editor.cpp (FR-001, FR-003)

## Phase 4: User Story 2 - Preview and reversible apply (P1)

- [X] T007 [US2] Implement formatPlan (valid plans only, `mgl.editor.invalid_plan` otherwise), previewPlan (estimate, changes, refusals; records `revisionOf(Project{plan, composition})`) in src/gui/mgl_editor.cpp (FR-006, FR-007)
- [X] T008 [US2] Implement applyPlan: refuse with `mgl.editor.stale_preview` when no or a stale preview (and re-preview), compile with the seed (base = composition when `compositionHasLocks`), replace through `StudioDocument::apply` as one undo step; refusals change nothing (FR-008, FR-009, FR-010)
- [X] T009 [US2] Add the "MGL plan" dock (`dockMgl`) and `mglEditor()` accessor in src/gui/mainwindow.h and src/gui/mainwindow.cpp (FR-001, FR-012)

## Phase 5: User Story 3 - Highlighting and completion (P2)

- [X] T010 [US3] Implement `highlightLine` and `completeAt` in src/mgl/editor.cpp (lexer tokens + comment rules; prefix context, enclosing block keyword, declared names, engines, instruments, roles) (FR-004, FR-005)
- [X] T011 [US3] Implement `MglHighlighter` (byte → UTF-16 mapping, block state) and completion popup (QCompleter, "Complete word" action, Ctrl+Space) in src/gui/mgl_editor.cpp (FR-004, FR-005)

## Phase 6: Polish

- [X] T012 [P] Append §9.11 (studio editor, no syntax change, `mgl.editor.*` GUI codes) to specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md (FR-012)
- [X] T013 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-162/ (SC-004)

## Dependencies

T001-T003 → T004 (red) → US1 (T005-T006) → US2 (T007-T009) → US3 (T010-T011) → Polish. US2 and US3 share src/gui/mgl_editor.cpp, so they run sequentially.

## Parallel Examples

T012 (contract text) can run alongside any implementation task; core (src/mgl/editor.cpp) and GUI tasks touch different files but GUI tasks depend on the core API.

## Implementation Strategy

MVP = US1 + US2 (diagnostics and reversible apply satisfy the acceptance "valid/invalid edits and undo"); US3 adds highlighting and completion.

## Phase 7: Convergence

- [X] T014 Assert the "Plan is valid" status after a successful check in tests/gui/test_mgl_editor.cpp per US1/AC1 (partial)
- [X] T015 Add a GUI test editing a JSON plan (checks, previews and applies like text) and comment-only text (error, nothing applied) in tests/gui/test_mgl_editor.cpp per Spec Edge Cases (partial)
