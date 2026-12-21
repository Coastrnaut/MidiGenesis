# Data model: MG-1565

- **Finding** (existing, `theory::Finding`): ruleId, subtype, tracks (composition track indexes), voices, bar, beat, tick.
- **NotePair**: two `NoteTarget` {noteId, trackId}, in the finding's voice order.
- **Findings list row**: the wording from `describeFinding` and the finding itself (resolved on Enter).
- **Note menu state**: the cursor note id when opened; restored on close.
