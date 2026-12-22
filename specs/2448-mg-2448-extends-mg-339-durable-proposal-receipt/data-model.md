# Data model: MG-2448

## LandingState
landed | received_not_landed | not_landed_unchanged | not_landed_changed

## EditLanding
- attempt, task, branch
- requestOutcome: MG-341 outcome name (context only)
- baseRevision, baseScoreHash; headRevision, headScoreHash
- scoreUnchanged: headScoreHash == baseScoreHash (pre/post identity)
- candidate (optional), proposedScoreHash (when a candidate exists)
- landedRevision (optional): newest first-parent version before the base whose scoreHash == proposedScoreHash
- baseIsAncestor: false when the walk did not reach the base
- state, text()

## RestoredReceipt
- count: 0 or 1
- candidate (optional CandidateRecord), proposed (optional envelope), proposedHash
- original (optional): base revision id and its envelope hash, read by id and verified

## Validation
- candidate.baseRevision == task.baseRevision, else ws.landing.base_mismatch
- branch must be the base revision's branch, else ws.landing.branch
- unknown attempt: ws.landing.not_found
