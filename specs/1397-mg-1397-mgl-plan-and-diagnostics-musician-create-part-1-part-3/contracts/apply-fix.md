# Contract: studio MGL editor Apply fix (MG-1397)

- Button `mglApplyFix`, text "Apply fix", accessible name "Apply fix", accessible description naming that it replaces only
  the marked text and that Undo restores it; its tooltip is the fix rationale of the selected row.
- `bool MglEditorPanel::applyFix(int row)`: true when applied. Refusals (status set, text unchanged):
  `mgl.editor.no_fix` (no row, or no text fix), `mgl.editor.stale_fix` (text changed since the check),
  the core's `fix.range` / `fix.overlap` / `fix.form`.
- After applying: one undo step; `check()` runs at once.
