# Data model: MG-473 Agent handoff view (read model only; nothing stored)

## HandoffView
session, branch (name), headRevision, tasks (queue order), edges (stored rows order), notes, text(), find(key).

## TaskHandoff
task id, key, kind, role, region, state (MG-357), providerProfile, assignmentVersion, baseRevision, baseSequence,
baseIsHead; assignments[] (version, role, providerProfile, baseRevision, actor, reason, at); prerequisites[] (key, state,
approvedResults[] revision ids); dependents[] (keys, queue order); candidates[]; outcomes[]; staleLabels[]; stale()
(any label); text().

## HandoffCandidate
record, candidateRevision, candidateBranch, providerProfile, model, mock, decision undecided|approved|rejected|revise,
resultRevision (approved only), decisionRationale, stale (labelled), summary (MG-455, optional), createdAt.

## HandoffOutcome
outcome accepted|summarized|quarantined, issueCodes[], resultHash, at.

## HandoffStale
subject "task" | candidate record hash, causingRevision, reasons[] (kind, detail).

## HandoffEdge
task key, dependsOn key.
