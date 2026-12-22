# Contract: archive-open report (MG-2535 part 1)

## Library (mg_core, include/midigenesis/workspace/archive_open_report.h)
- `Result<ArchiveOpenReport> buildArchiveOpenReport(StoreReader&, ArchiveTranscriptPolicy, TranscriptCipher* = nullptr)`
  - reads audit rows, blob presence and transcript metadata; never writes; errors only from the store (ws.store.*).
- `std::vector<std::string> archiveOpenReportLines(const ArchiveOpenReport&)`: the three lines of data-model.md.
- `Json archiveOpenReportJson(const ArchiveOpenReport&)`:
  `{"music_lost": {"count": n, "sequence": [...]},
    "transcripts_unavailable": {"count": n, "excluded_by_archive": a, "protected_not_openable_here": b, "never_recorded": c, "sequence": [...]},
    "no_candidate_or_approval": {"count": n, "sequence": [...]}}`
  (sequence arrays capped at 20).
- `ArchiveTranscriptPolicy archiveTranscriptPolicy(const BackupManifest&)`: excluded when the manifest's excluded list
  contains every name of `workspaceExportExclusions()`, else carried.

## CLI (`midigenesis_ws restore SOURCE --into DIR [--json]`)
- Text: the existing two lines, then the three report lines.
- JSON: the existing fields plus `"archive_open_report"` holding the object above.
- If the report cannot be built (store error), the restore still succeeds and prints
  `archive-open report: not available (<code>)`; exit code unchanged.

## Privacy
The report holds counts, reason names, sequence numbers and the policy name only: no prompt or answer text, hashes,
keys, credentials or paths.
