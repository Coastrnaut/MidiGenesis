# Research notes: MG-413 Focus mode

Sources: S502, S504, S426, S500 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S502 Qt QUndoCommand | Undo commands are single user actions on a stack; consecutive commands can be merged by id/mergeWith; macros group commands | Record one edit per completed gesture; keep drag state transient instead of merging per-move commands | Write per mouse move and merge | `core.pianoroll_focus` (50 moves, one edit); `test_layered_roll_focus` (one change, exact undo) |
| S504 NN/g Modes | Mode slips occur when users lose track of the active mode; show the mode with several indicators, name it, give constructive messages for input meant for another mode | Show "Focus: editing track N only" as text and explain refused context-note gestures | Silent no-op | Widget status/accessible text; refusal message names the owning track |
| S426 Ableton 10.8.1 Focus Mode | Only the active clip is edited with Focus on | Focus is the default scope | Selection-defined scope | Scope = active track only |
| S500 FL Studio ghost notes | Ghost notes are editable only through an explicit option; a gesture switches to the owner channel | Context notes never editable in focus; message points to making the track active | Editable ghosts | Randomized gestures leave inactive tracks byte-identical |

Design notes (project decisions):

- Scope is re-derived from the current song and layer settings when an edit is applied; a scope change during a
  gesture refuses the edit (constitution: lock/scope/stale checks precede mutations).
- Edits use the StudioDocument undo path today; the `EditSink` seam lets MG-327 route them through the workspace.

## Limits

- No user research: automated input tests prove behaviour, not usability. Manual and DAW claims are vendor documentation.
