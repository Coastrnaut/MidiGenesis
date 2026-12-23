# Contract: change walk (MG-2498)

- `startChangeWalk(song, recordHash)`: loads and verifies the candidate; errors cand.*, review.walk.empty (no operation).
- `decide(walk, number, Accept|Reject)`: errors review.walk.step (number outside 1..steps); current moves to the next
  undecided step after it (wrapping to the first undecided), or stays when none is left.
- `nextUndecided(walk)`, `previous(walk)`: move the current step; pure.
- `walkPatch(walk)`: the accepted operations as a note patch, patch order kept.
- `applyChangeWalk(person, walk, caller, label)`: refusals in order review.walk.not_permitted (caller not the person),
  review.walk.undecided, review.walk.empty, review.walk.revalidate, then the bridge and service (ws.bridge.branch,
  ws.service.stale, ws.service.locked). All accepted: `approveCandidate`. Otherwise one person version from
  `approve(candidate of the sub-patch, record base token, label, record branch)`. Label: `<label> - ` (when given) +
  `Walk of proposal <hash first 12>: accepted steps <n, n> of <N>`.
