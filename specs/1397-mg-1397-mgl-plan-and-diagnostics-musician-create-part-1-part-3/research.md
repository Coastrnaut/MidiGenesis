# Research: MG-1397

## R1 One undo step
- Decision: one `QTextCursor::beginEditBlock()/endEditBlock()` around all edits, applied from the highest start down so
  earlier offsets stay valid.
- Rationale: QPlainTextEdit groups an edit block into one undo command; replacing the whole text would also be one step
  but would rewrite characters outside the ranges in the undo history and move the caret.
- Alternatives: `setPlainText(applyFix(...))` (clears the undo stack: rejected).

## R2 Byte offsets vs editor positions
- Decision: reuse the panel's `utf16Index` map (already used by the highlighter) on the whole text.
- Rationale: MG-750 edits are UTF-8 byte offsets; the editor counts UTF-16 units.

## R3 Stale fixes
- Decision: keep the text the diagnostics were computed from; refuse (`mgl.editor.stale_fix`) when the editor text differs.
- Rationale: the debounced check may not have run yet after typing; a fix computed for other text could land on the wrong bytes.

## R4 Which fixes
- Decision: text edits only (`pointer` empty). JSON-pointer fixes (JSON plans) are not offered by the text editor.
