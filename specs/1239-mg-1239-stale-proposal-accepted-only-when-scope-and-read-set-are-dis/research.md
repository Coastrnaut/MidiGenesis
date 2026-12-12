# Research

## R1 Placement
- Decision: replace the head's notes of the scope tracks with start in [begin, end) by the proposal result's notes in
  that range; ids kept unless used on the head (then allocated).
- Alternatives: three-way note merge (MG-384 selective merge) - heavier and reports conflicts the context check already
  covers.

## R2 Semantic check
- Decision: MG-745 `semanticFindings(StagedMerge{current = head, proposed = placed})`; only added findings refuse.
- Alternatives: a full critique pass (slow, not the named check).

## R3 Refusal codes
- Decision: `ws.proposal.context_stale` (MG-1238) and `ws.proposal.semantic`; the message names kind, bar and tracks.
