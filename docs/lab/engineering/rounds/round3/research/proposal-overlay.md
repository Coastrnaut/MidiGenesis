# Research notes: MG-427 Proposal overlay

Sources: S662, S663 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S662 Qt::BrushStyle (Qt 6) | QPainter fills with dense dot patterns, line, cross and diagonal patterns as well as solid colour | Pattern + outline + badge distinguish added/removed/changed notes without colour | Colour-only overlay; text badges only | `core.pianoroll_proposal` |
| S663 Microsoft, Track changes in Word | Insertions and deletions get distinct decorations over the original; changes can be stepped through and accepted or rejected one by one | Mark changes over the unchanged song with a textual change list; leave accept/reject to the approval path | Side-by-side only; candidate-only view | `core.pianoroll_proposal`, `test_layered_roll_proposal` |

Design notes (project decisions):

- The diff is by stable note ID over two validated scenes; changes are added, removed or changed (track, start,
  length, pitch or velocity). Locked notes in a proposal are shown and marked "L" / "(locked: cannot be applied)".
- The overlay lives in the Overlay and Label draw layers, which hit testing and drawnNotes() never use, so overlay
  rectangles cannot be clicked or edited.
- The preview is bound to a content fingerprint of the scene it was computed from (tracks, notes, locks, channels and
  the meter map). The roll refuses a diff made for another version and drops a shown preview when the song changes;
  an identical rebuild (for example undo back to the same content) keeps it.

## Limits

- Measured diff time is for this host only (see .autonomy/evidence/MG-427/verification.log).
- No human evaluation of cue legibility; automated checks only.
