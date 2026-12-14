# Data Model: MG-3574

- **CorpusScan**: rows (ManifestRow + `rawFrom`), skipped (folder, reason). Rows ordered by song number.
- **CorpusRow**: ParityRow (MG-3572) + `rawFrom` (replies | reply-original | source), `rawFirstPass` (yes | no | stopped | empty), `rawFirstPassCause` (empty | canonical_differs | build_stopped:<code> | missing_file:raw_reply | rebuilt_empty).
- **CorpusTotals** per dialect and overall: songs, matched, mismatched, failed, rawFirstPassYes. matched + mismatched + failed = songs.
- Classification: matched = ParityRow.match; mismatched = cause `canonical_differs`; failed = every other cause.
