# Research notes: MG-411 Multi-track renderer

Sources: S501, S426 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S501 Logic Pro help, View multiple MIDI regions in the Piano Roll Editor | Several regions' notes are shown in one Piano Roll; notes of different regions can be selected and edited together; a tag counts selected events and their regions; region starts are marked in region colour; a note's region can be shown alone temporarily | One roll draws every visible track with per-note track identity | One roll per track; merged roll without identity | `core.pianoroll_multitrack`: committed drawn-note fixture (layer, track, note, rectangle, paint order) |
| S426 Ableton Live 12 manual 10.8 / 10.8.1 | Several clips in one editor with a foreground clip; with Focus the others are grey context | Active track drawn last (foreground), context tracks behind in layer order | Equal weight for all tracks | Front-most drawn note equals hit test at every fixture pixel; offscreen pixel oracle |

Design notes (project decisions, not source claims):

- Stacking is part of the meaning of the view, so the draw-list batching must not reorder tracks that happen to share a
  style; batches merge only within one track's run.
- Identity is derived from note IDs in the draw commands plus the scene, so the MG-407 command log stays unchanged.

## Limits

- Product manuals describe behaviour; they are not usability evidence. Pixel checks are offscreen renders, not
  screenshots of the application.
