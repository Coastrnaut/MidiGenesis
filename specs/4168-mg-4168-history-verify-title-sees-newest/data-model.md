# Data model: history verify --title

- **Title anchor**: `id` (revision id text as stored, may be any string), `source` ("pointers/T.json revision",
  "pointers/T.json prior", "trusted/T.json revision"). Empty ids are skipped. The same id named twice keeps its first
  source.
- **Unreadable title file**: store-relative path ("pointers/T.json" or "trusted/T.json") of a file that exists but is not
  a JSON object.
- **Verify row** (unchanged shape, mg.evidence.history_verify/1): id, file, title, kind, parent, status, intact,
  problems [{code, detail}]. New problem codes: `anchor_missing`, `anchor` (on an already broken record),
  `title_mismatch`, `anchor_unreadable`.
