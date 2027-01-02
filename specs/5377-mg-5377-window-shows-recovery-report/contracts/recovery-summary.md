# Contract: the summary after opening (MG-5377)

`recoverySummary()` = text of the MG-3054 report + the sentences of today after the first one (the approved take of MG-3816, the next
task, the proposals that wait).

The text of the report is that of specs/3054-mg-3054-cap-workspace-locks-workspace-recovery-report-eng/contracts/recovery-report.md with
the save time in local time. `recoveryReportText(report, timeText)` gets the time in words from its caller; without it the text is as today.

No report (a read fails): today's first sentence, then `The version could not be checked (CODE).`
No scan, or a scan that needs no attention: as today.
