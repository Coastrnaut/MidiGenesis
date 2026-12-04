# Research notes: MG-409 Track layer model

Sources: S426 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S426 Ableton Live 12 manual, 10.8 Multi-Clip Editing and 10.8.1 Focus Mode | Several clips shown in one note editor; with Focus on only the active clip is coloured and edited, others grey; with Focus off edits apply to all selected clips | One active layer edited by default; other visible layers are context; per-layer editable flag enables explicit multi-track editing | Selection-only model without a persistent active layer | `core.pianoroll_layers`: active fallback, render order, AllEditable hit tests skip non-editable layers |

Design notes (project decisions, not source claims):

- Settings are keyed by the stable track ID so rename and song reorder cannot move them.
- Visibility is a view preference separate from mute, solo and lock (Round 3 decision in autocreator section 4).
- The saved form is a versioned view-preferences document, never song metadata, so layer changes never alter the
  score or its revision (autocreator section 5 lists a separate `viewPreferences` table).

## Excluded

- Cubase Pro 16 "Handling Several MIDI Parts": automated retrieval returned only navigation; not relied on.

## Limits

- One commercial DAW manual describes a pattern; it is not usability evidence for this design.
