# Data model: MG-531 Accessible arrangement

No persisted data; view state only.

- **KeyEquivalent**: id (stable, e.g. `marker.click`), pointer (gesture text), keys (key text), endState (what is compared). Ordered table; ids unique.
- **Cell status text**: `<track name> (track i of n), <section label> bars a-b: <work>`; work = overlay cell text (stored status words, exact counts) plus `stale: <ids>` when any item is stale; `no AI work recorded here`; or `AI work is shown for a song workspace only`. Without a section: `<track> (track i of n), whole song: <k> cell(s) with AI work` or the no-work text.
- **Listing**: header line, then for each track a line and one indented line per section (`<label> bars a-b: <n> notes; <work>`), then `Not tied to a track or section:` with the unscoped items.
- **Bar cursor** (view): anchorBar, focusBar in [0, endBar-1]; scope tracks = active track, or all selected tracks when several are selected and the active one is among them.

- **End state for navigation gestures** (analyze C1): an overview click or wheel scroll positions the view at an arbitrary pixel offset; its keyboard equivalent is judged on "the target tick is visible and follow is suspended", not on an identical scroll offset.
