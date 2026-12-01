# Data model: MG-480 Reviewer dashboard (in memory only)

| Entity | Fields |
|---|---|
| DashboardFinding | id (critic id), metric, kind, track, bar, bars, value, typical, deviation, sections (labels), targetedBy (round refs "task/loop#round"), text |
| ResolvedFinding | citation (metric, kind, track, bar, bars, value, typical, deviation at the time), round ref, text "no longer flagged at this version" |
| NotMeasured | metric, reason |
| CoverageRow | section label ("whole song" when none), fromBar, toBar, status (reviewed_current, reviewed_older, pending, failed, none), taskIds, text |
| ReviewerDashboard | branch, revision id, token, basis, findings, resolved, notMeasured, coverage, notes, metricsEvaluated; counts: unresolvedCount() = findings.size(), resolvedCount(), notMeasuredCount(), sectionsCount(status) = rows with that status |

Coverage status order (best first): reviewed_current > reviewed_older > pending > failed > none. A review task covers a
section when its region overlaps it (whole song covers all). Pending = queued, ready, running, waiting_approval.
Failed = failed, cancelled, interrupted, uncertain.
