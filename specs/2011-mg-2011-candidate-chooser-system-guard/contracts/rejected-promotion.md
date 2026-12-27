# Contract: rejected-candidate promotion guard (MG-2011)
- `refuseRejectedCandidate(reader, candidate)`: ok, or `ws.promote.rejected` "version <id> was rejected; reinstate it before promoting it".
- `verifyCandidate`/`stagePromotion` and a commit with `DecisionKind::Promote` merge parents: refuse with that code; nothing stored.
- `WorkspaceService::promoteCandidate` (keep as alternative) is unchanged (MG-509).
- Earlier refusal codes keep their order. Reinstated candidates promote as before.
