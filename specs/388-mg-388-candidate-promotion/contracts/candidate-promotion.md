# Contract: candidate promotion (MG-388)

`include/midigenesis/workspace/service.h`:

```cpp
struct PromotionRequest { std::string candidate, candidateHash, alternativeName, versionName, rationale;
                          std::optional<std::string> recordHash; };
struct PromotionResult { BranchRecord branch; DecisionId decision; EventId event; std::optional<NamedVersion> name;
                         RevisionId candidate; std::string candidateHash; };
// One transaction. Errors: ws.service.read_only, ws.service.not_permitted (not the person), ws.service.revision,
// ws.promote.candidate, ws.promote.hash, ws.promote.record, ws.service.name, ws.version.name, ws.version.exists,
// ws.service.text, ws.blob.*, ws.envelope.*, ws.store.*.
Result<PromotionResult> WorkspaceService::promoteCandidate(const PromotionRequest& r, const Actor& caller);
```

`include/midigenesis/workspace/candidate_promotion.h`:

```cpp
struct CandidateVersion { RevisionId revision; std::string branch, hash, role; std::optional<ProviderRef> provider;
                          std::string reason; std::uint64_t sequence; };
Result<std::vector<CandidateVersion>> listCandidateVersions(WorkspaceService&);  // non-main branch heads by agents
struct StagedPromotion { RevisionId candidate; std::string candidateHash; std::string author;
                         std::optional<ProviderRef> provider; StagedMerge merge; };
// Reads only. Errors: ws.promote.*, ws.merge.*, ws.service.*, ws.blob.*, ws.envelope.*.
Result<StagedPromotion> stagePromotion(WorkspaceService&, std::string_view target, std::string_view candidate,
                                       std::string_view candidateHash, const MergeScope& scope = {});
// Person's commit. Errors: ws.merge.conflicts, ws.bridge.*, ws.service.{stale,locked,read_only}.
Result<CommitResult> commitPromotion(DocumentBridge& person, const StagedPromotion& staged, std::string label);
```

`DocumentBridge::promote(merged, baseToken, candidate, candidateHash, label, origin)`: kind merge, candidate as second
parent, decision `promote` whose rationale names the candidate hash.

Guarantees: refusals write nothing; staging writes nothing; only the new alternative (or, on acceptance, the target)
changes; the candidate version is never modified.
