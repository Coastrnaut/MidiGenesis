# Data model: analysis shelf

- **Analyser**: `version` (1..64 bytes: letters, digits, `.`, `-`, `_`, `+`, space), `run` (Composition → Result<Json>).
- **AnalysisRecord** (`mg.analysis_record/1`): `schema`, `revision`, `score_hash`, `analyser_version`, `result` (Json).
- **ShelfEntry** (listing): record (when readable), `status` (`current` | `stale` | `damaged`), `code` (`ws.analysis.stale`
  / `ws.analysis.damaged` or empty), file name.
- **StoreOutcome**: `stored` | `already_present`.
- Lifecycle: records are only created; never changed or removed by this module.
