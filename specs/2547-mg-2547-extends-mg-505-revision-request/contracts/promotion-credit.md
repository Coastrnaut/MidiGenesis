# Contract: model credit through merge promotion (MG-2547)

- `DocumentBridge::promote(merged, baseToken, candidate, candidateHash, label, origin = nullopt, provider = nullopt)`.
- `commitPromotion(person, staged, label)` passes `staged.provider`.
- Service rule: `provider` allowed for agent_patch, approval, and merge with a promote decision; otherwise
  `ws.service.provider` as today.
- Readers: `revisionMetadata(promoted).provider == revisionMetadata(candidate).provider`; phrase lineage step model =
  that model.

| Test | Planted |
|------|---------|
| backlog.r8_274.ac01 | planted-passed-promotion |
