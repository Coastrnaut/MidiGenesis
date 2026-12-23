# Research: MG-2498

## R1 Applying a part through the approval path
- Decision: `DocumentBridge::approve(proposed, baseToken, label, origin)` (include/midigenesis/workspace/document_bridge.h)
  passes the proposal's base token unchanged, so a moved head is refused as `ws.service.stale`, and `origin` gives the
  MG-382 `ws.bridge.branch` refusal before anything is written. All accepted uses `approveCandidate`
  (include/midigenesis/orchestration/candidate_store.h) so the full approval is exactly MG-329.
- Alternatives: MG-1581 `acceptNonClashingParts` (rejected: it chooses the parts by clash, not by the person's choice,
  and writes a `proposal.partial` record); MG-508 selective acceptance (rejected: it selects by tracks and bars, not by
  single operation).

## R2 Revalidating the accepted part
- Decision: `checkNotePatch(base score, IngestScope::song(role), subPatch)`; an operation subset of an accepted patch is
  normally valid, but the check still runs (locks, ranges); failure is `review.walk.revalidate`.

## R3 Step order and labels
- Decision: bar and beat from the version the operation reads (base for remove and change, candidate position for add
  and the new position of a change), then track name, then operation (remove, change, add), then patch order. Cues
  follow MG-498: "+", "x", "~".
