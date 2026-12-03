# Research notes: MG-430 Large-score indexing

Sources: S668, S669 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S668 QPainter Performance (Qt 6) | Raster engine fast paths: solid rectangle fills, simple transforms, rectangular clipping, source-over; benchmark other operations; cache expensive results | Batch solid rectangles per style, cull, cache the note-independent background/grid commands | Pixmap grid cache; per-note items | `core.pianoroll_stress`, `roll_render_bench` |
| S669 Alekseyenko & Lee 2007, NCList (abstract) | Start-sorted nested sublists give O(n + log N) interval queries, much faster than binning and R-trees in their benchmarks | A static start-sorted index bounded by the longest interval, per pitch band, is output-sensitive enough for an immutable scene | Interval tree, NCList, R-tree, binning | `core.pianoroll_stress`, `core.pianoroll_scene` |

Design notes (project decisions):

- The per-track interval index is partitioned into 16 pitch bands (8 rows each); each band keeps start order, block
  maximum ends and its own longest note, so a long pedal note only widens the start window of its own band.
- Note and track IDs have hash indexes; `drawnNotes()`, previews and overlays no longer scan the song per lookup.
- `GridCache` keeps up to 16 background/grid prefixes (LRU); `buildDrawListCached` returns exactly `buildDrawList`.
- The 100k-note fixture is generated deterministically (seed) instead of committed.

## Limits

- Measured on this host only (shared machine: other agents' builds were running; numbers vary between runs).
  The design targets of AutoCreator section 7 are compared in .autonomy/evidence/MG-430/verification.log, not claimed.
