# Data model: MG-3572

- **CanonListing**: `ok` (decoded), `reason` (when not), `lines` (header lines then per-track lines), `trackStarts` (index of each track's first line), `text()` and `sha256()`.
- **ManifestRow**: `line` (1-based), `id`, `dialect` (industrial | funk), `rawReply`, `effectiveSource`, `deliveredMidi` (resolved paths), `buildDate` (optional).
- **ParityRow**: the manifest row's id and dialect, `rawReplySha256`, `effectiveSourceSha256`, `deliveredMidiSha256`, `rebuiltCanonicalSha256`, `deliveredCanonicalSha256`, `rawBytesEqual` (yes | no | empty), `match` (yes | no), `firstDifference`, `cause` (empty when matched; `canonical_differs`, `build_stopped:<code>`, `missing_file:<column>`, `delivered_unreadable`, `rebuilt_empty`).
- **ParityRun**: rows in manifest order and totals: rows, matched, mismatched (`canonical_differs`), failed (every other cause).
