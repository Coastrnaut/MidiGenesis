# Contract: MGL studio editor (MG-162)

## Core (include/midigenesis/mgl/editor.h, Qt-free)

| Function | Contract |
|---|---|
| `LineHighlight highlightLine(std::string_view line, bool inBlockComment)` | Spans in bytes, ascending, non-overlapping, within the line; tokens per core lexer; `//` to end of line and `/* */` as Comment; unterminated `/*` sets `endsInBlockComment`. Never fails. |
| `CompletionResult completeAt(std::string_view text, std::size_t offset, const gen::GeneratorRegistry* = nullptr)` | `offset` clamped to text size; word = maximal `[A-Za-z0-9_#]` run ending at offset; items filtered by case-insensitive prefix, sorted, unique, ≤ 200; never fails on invalid text. |
| `PlanCheck checkPlan(std::string_view text, const Composition* base = nullptr)` | parse (text or JSON) → semantic → preview; diagnostics identical to the CLI's for the same input; ≤ 100 + overflow marker. |
| `bool compositionHasLocks(const Composition&)` | true if any track, note, chord or section is locked. |

## GUI (src/gui/mgl_editor.h, `mg::gui::MglEditorPanel`)

Widgets (object name → accessible name): `mglText` "MGL plan text", `mglDiagnostics` "MGL diagnostics", `mglPreview`
"MGL plan preview", `mglSeed` "Compile seed", buttons `mglCheck` "Check plan", `mglFormat` "Format plan", `mglPreviewButton`
"Preview plan", `mglApply` "Apply plan", `mglComplete` "Complete word"; status label `mglStatus`.

Actions: `check()` (sync), `formatPlan()` (valid plans only), `previewPlan()`, `applyPlan()`, `completeAtCursor()`; activating a
diagnostics row moves the caret to its line/column. Apply is enabled only when the last check has no errors.

Refusal codes shown in the diagnostics list (GUI level): `mgl.editor.stale_preview` (no preview or preview stale), `mgl.editor.compile_refused` (compiler refusal after a current preview),
`mgl.editor.invalid_plan` (apply/format with errors); compile refusals keep their MG-157 codes. Refusals change nothing.
