# Contract: MG-355 portable transcript option

- `ArchiveRequest::transcripts` - `ArchiveTranscripts::Excluded` (default) or `ArchiveTranscripts::KeepProtected`.
  `ws.archive.transcripts` is no longer returned for KeepProtected.
- `ArchiveRequest` has no cipher member; `exportArchive` never calls a `TranscriptCipher`.
- Import (`importArchiveAsNewWorkspace`) accepts both policies; the imported song needs no cipher to open.
- `TranscriptVault::open(seq, cipher)` on an imported `protected` transcript returns the MG-491 errors
  (`ws.transcript.decrypt`, `ws.transcript.integrity`, `ws.transcript.scheme`) when the protection is unavailable.
