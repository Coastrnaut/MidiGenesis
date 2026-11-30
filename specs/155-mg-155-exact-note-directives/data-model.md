# Data model: MG-155

- **PatchStmt**: `track` (composition track name), `from`, `to` (MGL bars, inclusive), `ops[]` (≥1).
- **PatchOp**: `op` (clear|note|velocity|articulation|cc|bend); `target?` (notes|controls|all, clear only), `pitch?` (note), `at?` (position: note, cc, bend), `length?` (duration: note), `velocity?` 1..127 (note, velocity), `articulation?` (note, articulation), `controller?` 0..127 (cc), `value?` (cc 0..127, bend −8192..8191).
- **PatchReport**: notesAdded, notesRemoved, notesModified, controlsAdded, controlsReplaced, controlsRemoved, warnings.
- **PatchResult**: ok, diagnostics (errors and warnings), report.
