# Data model: MG-475 Agent result summaries (read model only)

## OutputOutcome
accepted | rejected | revision requested | withdrawn | waiting.

## WithdrawnCause
none | superseded | conflict | stale | task cancelled.

## OutputLine
record, task id, task key, role, provider label ("scripted test result (mock)" | "native algorithms (offline)" |
"provider profile <id>, model label <m>"), mock, outcome, cause, reason (recorded text or "no reason recorded"), also[]
(other applicable records), resultRevision (accepted), candidateRevision, candidateBranch, patchHash, summary (MG-455,
optional), createdAt, text().

## ResultOutcomeLine
task key, role, outcome summarized | quarantined, issue codes, text().

## ResultSummary
session, branch, lines (grouped by role, first appearance order; within a role queue then storage order), results,
counts (accepted, rejected, revision requested, withdrawn, waiting, summarized, quarantined), notes, text().
