# Research notes: MG-420 Note creation

Sources: S568, S569 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S568 Ableton Live 12 manual 10.4.1 Draw Mode | Draw Mode toggled with B or a button; click-drag adds notes; clicking a note deletes it; a modifier switches pitch-locked drawing | A visible draw tool toggled by B keeps creation separate from selection | Double-click creation; delete-by-click (not adopted) | `core.pianoroll_create`, `test_layered_roll_create` |
| S569 Logic Pro X help "Add notes in the Piano Roll Editor" | Pencil click places a note at the snapped position; length, velocity and channel follow the last created or edited note (project defaults 240 ticks, velocity 80); drag sets the length | Snapped start, grid-step default length, last-used velocity (100 initially), drag to lengthen | Fixed length/velocity; unsnapped placement | Default and drag checks |

Design notes (project decisions):

- Creation is one new edit kind ("Create") through the same EditSink path as every edit: scope token, track lock,
  visibility and ranges are validated again when applied, so a lock set during the gesture refuses the edit.
- Clicking an existing editable note in draw mode keeps select-tool behaviour (no stacked duplicate notes); deleting
  by click (S568) is not adopted, deletion stays an explicit command.
- The draw tool is off by default and the roll is not wired into the main window (Round 3 rule for this phase).

## Limits

- No human evaluation of the drawing workflow; automated gesture tests only.
