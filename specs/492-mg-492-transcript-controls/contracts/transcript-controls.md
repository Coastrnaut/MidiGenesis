# Contract: transcript controls (MG-492)

## Core (`midigenesis/workspace/transcripts.h`)

- `TranscriptPort`: `settings()`, `configure(enabled, days)`, `list()`, `remove(seq)`, `removeAll()`,
  `purgeExpired(now)`; same errors as `TranscriptVault`. No open/decrypt method exists on the port.
- `DirectTranscriptPort(WorkspaceStore&)`, `QueuedTranscriptPort(WriterQueue&)` (not callable from a queue job).
- `workspaceExportExclusions()` -> `{"provider_transcripts", "transcript_settings"}`; `exportExclusionReason()`.

## Dialog (`mg::gui::TranscriptControlsDialog`, object name `transcriptControlsDialog`)

| Object name | Widget | Behaviour |
|---|---|---|
| `transcriptKeepCheck` | QCheckBox "&Keep encrypted transcripts" | reflects settings |
| `transcriptRetentionSpin` | QSpinBox 1..365 "days" | initial 30 when never configured |
| `transcriptApplyButton` | "&Apply" | configure(enabled, days); status line |
| `transcriptTable` | QTableWidget, read-only, row selection | seq, exchange, saved, expires, size |
| `transcriptDeleteButton` | "&Delete selected" | confirm, remove(seq) |
| `transcriptDeleteAllButton` | "Delete &all" | confirm, removeAll() |
| `transcriptPurgeButton` | "Delete &expired" | confirm, purgeExpired(now) |
| `transcriptInfoLabel` | QLabel | encryption, portability, export exclusion, residual copies, what deletion keeps |
| `transcriptStatusLabel` | QLabel | last result or error |

`setConfirmer(std::function<bool(const QString&)>)`; `setClock(std::function<UtcTime()>)`; `refresh()`;
`setReadOnly(bool, QString reason)` disables changes.
