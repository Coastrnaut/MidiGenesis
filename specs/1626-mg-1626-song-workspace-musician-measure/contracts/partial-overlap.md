# Contract: partial overlaps in region merges (MG-1626)

- A region merge's `left_out` lists `{"part": "note:<id>", "reason": "partial_overlap"}` (and chord, section) for each
  changed in-scope item that starts before the region and overlaps it; sorted by part with the other entries.
- Nothing else in the staged merge changes; items starting inside the region are taken whole.
