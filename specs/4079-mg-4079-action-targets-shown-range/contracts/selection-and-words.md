# Contract: selection, target and words

## Behaviour

- `SharedSelection::setRange(r, cause)`, `setNotes(ids, cause)`: return true and notify once when the part or the newest part changed.
- `toolbarTarget`: the first usable target in the menu's order; none when the target of the newest part is refused for another reason than "nothing selected" (`ctx.empty`).
- `contextRequestToJson`: the same keys as before. For a section target of newest bars `context.tracks` holds the range's tracks.

## Words that a person sees (for the owner)

| Place | Before | Now |
|---|---|---|
| Timeline status, notes chosen after the bars | "; selected: Bars 4-6, ..." | the same, then "; these bars are not in use, because notes were chosen later" |
| Right-click menu, while the bars are the newest choice | "Regenerate selection..." | "Regenerate selection in bar 20..." (also Vary and Revise) |
| Inspector, row Tracks of a range with empty tracks | "3" | "3 (notes in Bass, Keys)" |
| Toolbar, newest choice locked | another target opened | "No target for AI actions: every track in the target is locked (Bass); unlock one to use AI actions" (both parts existed before) |
| Preview | "...; the selection was widened to whole bars" for every target | only for a section |
