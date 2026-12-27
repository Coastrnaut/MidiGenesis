# Contract: recovery report (MG-3054)

```text
// include/midigenesis/workspace/recovery_report.h (mg_core, no Qt, no network)
struct RecoveryReport { ... see data-model.md ... };
Result<RecoveryReport> recoveryReport(WorkspaceService& service, const RecoveryScan& scan, bool recovered);
std::string recoveryReportText(const RecoveryReport& r);   // plain English, UTC time
Json recoveryReportJson(const RecoveryReport& r);          // "schema": "mg.ws.recovery_report/1"
Status checkRecoveryReport(const RecoveryReport& r, WorkspaceService& service, const RecoveryScan& scan); // oracle
```

Text example: "Recovered branch main at version 3 (rev_...) saved 2026-12-22T10:00:00.000Z. The recovered workspace equals the last committed version. Not part of it: 1 draft from the last checkpoint, 1 interrupted task waiting for Resume, 0 pending decisions."
Errors: those of `branches()` and `envelopeHash` (ws.store.*, ws.envelope.*). Nothing is written.
