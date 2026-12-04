# Research notes: MG-414 Explicit multitrack edit

Sources: S505, S501, S502, S504, S426 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S505 NN/g Avoiding Conscious Mistakes | Preview results, confirm consequential actions (sparingly), support undo, warn before errors | Show scope always; confirm once per scope before the first bulk edit; exact undo | Confirm every edit; no confirmation | `core.pianoroll_multiedit` confirmation rule and exact undo |
| S501 Logic Pro multiple regions | Notes from several regions can be selected and edited together; a tag counts events and regions | Edit descriptions count notes per track | Single count only | `describeEdit` text |
| S426 Ableton multi-clip editing | Focus off: edits apply to all selected clips | Multi-track editing is an explicit mode | Implicit by selection | Mode switch API, focus default |
| S504 NN/g Modes | Mode slips; show the mode clearly | Banner text and accessible description in multi mode | Visual cue only | `test_layered_roll_multiedit` banner text |
| S502 Qt QUndoCommand | One undo command per user action | Each bulk edit or key press is one undo step | Merged per-move commands | GUI undo tests |

Design notes (project decisions): the edit path (sink) is the authority for confirmation and verification, so every
input route is covered; nothing is queued when a bulk edit is refused for missing confirmation.

## Limits

- Practitioner guidance and vendor manuals, not studies of this design; no user research was done.
