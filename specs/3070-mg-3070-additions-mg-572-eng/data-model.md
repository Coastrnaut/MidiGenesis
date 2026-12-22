# Data Model: MG-3070 (test-only)

- **FolderHashes**: relative file path -> SHA-256 for every file under a folder. Taken for the damaged song folder after
  the damage, and for the restored folder after the restore; compared after each later step (FR-003, FR-007).
- **BackupFacts**: backup folder path, main head version id and content hash, and the version ids the backup holds.
- **ExportOutcome**: `copied` (file exists, loads, content equals a stored version) or `refused` (no file); FR-004.
- **ProcedureSection**: the text of the guide between the "Restore procedure" heading and the next heading; FR-008.
- Order: set-up -> damage -> check -> rescue export -> restore (+ altered refusal) -> validate/history -> library
  resolve/forget -> guide check.
