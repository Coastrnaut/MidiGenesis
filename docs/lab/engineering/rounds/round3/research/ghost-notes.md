# Research notes: MG-412 Ghost notes

Sources: S500, S426 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S500 FL Studio manual, Piano roll: Ghost Notes, Ghost Note Menu, Editable ghosts | Notes of other channels/clips are shown as ghosts (solid vs open blocks by origin); a menu chooses which sources show ghosts; a dedicated gesture switches to the ghost's channel; ghosts become editable only through an explicit option | Ghosts are orientation context; editing them needs an explicit mode; identifying a ghost's track must be easy | Editable ghosts inside focus mode (rejected by MG-412 acceptance) | `core.pianoroll_ghosts`: focus hit tests return no context candidates; inspection reports ghosts as context, never editable |
| S426 Ableton Live 12 manual 10.8.1 Focus Mode | With Focus on only the active clip is coloured and edited; other clips are grey | Default focus on one active track; context dimmed | Equal-weight display | Dimming on/off and floor; non-colour cues unchanged |

Design notes (project decisions, not source claims):

- Ghost outlines are drawn in a separate pass after all ghost fills, so overlapping context notes keep visible edges;
  with dimming on, overlaps also blend to a third colour.
- Dimming has a visibility floor (48/255) so context never disappears by configuration; hiding is a layer setting.

## Limits

- Product manuals describe behaviour; they are not usability evidence. Pixel checks are offscreen renders.
