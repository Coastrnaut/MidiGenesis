# Data Model: MG-217 Revision specialist

## RevisionGuard (named to avoid the MG-205 melody RevisionConstraints)

objectives (MG-274 objectives; empty = Target band of each critic metric), maxRegression (finite, >= 0, default 0.02),
protectTracks (track names).

## RevisionRequest

findings (ids; empty = the most severe), maxFindings (1..16, default 4), candidatesPerFinding (1..8, default 2),
constraints.

## RevisionCandidate

| Field | Notes |
|---|---|
| id | `rev-<n>-<track>-b<bar>-s<seed>` |
| findingId, metric, track | the finding and the patched track |
| bar, bars | window, 1-based score bars |
| seed | regeneration seed |
| deviationBefore / deviationAfter | critic value / re-measured value (|after| < |before|) |
| objectiveBefore / objectiveAfter | known objective values on the 0..1 scale |
| notesAdded / notesRemoved / notesModified | MGL diff counts |
| front, preference | MG-274 ranking |
| rationale, transaction, source | proposal text, one regenerate_phrase op, "offline" |

## RevisionRejection

findingId, candidate ("seed N" or "" for a skipped finding), reason.

## RevisionResult

candidates, skipped, rejected, objectives, error (`orch.revision.bad_request`, `orch.revision.no_findings`,
`orch.revision.infeasible`), provenance.

## State transitions

Candidate -> `revisionProposal` -> MG-202 pending transaction (author `revision_specialist`) -> user approval -> new
snapshot.
