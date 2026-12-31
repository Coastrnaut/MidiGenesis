# Contract: recovery report (MG-3054)

```text
// include/midigenesis/workspace/recovery_report.h (mg_core, no Qt, no network)
struct RecoveryReportInput { bool recovered; std::vector<std::string> keptEdits; };
struct SongRecoveryReport { ... see data-model.md ... };
Result<SongRecoveryReport> recoveryReport(WorkspaceService&, const RecoveryScan&, const RecoveryReportInput& = {});
std::string recoveryReportText(const SongRecoveryReport&);   // plain English, UTC time
Json recoveryReportJson(const SongRecoveryReport&);          // "schema": "mg.ws.recovery_report/1"
Status checkRecoveryReport(const SongRecoveryReport&, WorkspaceService&, const RecoveryScan&);
```

Text: "Recovered version 3 of 'main', saved 2026-12-22T10:00:00.000Z. It was read back and equals the last saved version. Changes made
after this version and not saved are not in it. Kept beside the song: 1 draft (mgl.source), 1 interrupted task."

- "Opened" in place of "Recovered" when Recover was not used. The last sentence is left out when nothing is kept.
- Read-only with a newer version: "It was read back and equals what was saved. A newer version was stored since (version 5)."
- No match: "It is not the last saved version of this branch." and/or "It differs from what was saved under that number."

Errors: those of the reads (ws.service.*, ws.store.*, ws.blob.*, ws.envelope.*); then there is no report.
`checkRecoveryReport`: ws.recovery_report.mismatch. Nothing is written.
