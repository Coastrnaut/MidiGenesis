# Contract: promotion view (MG-2481)

```cpp
namespace mg::ws {
enum class PromotionState { Ready, Stale, NotCandidate, NameTaken, AlreadyPromoted };
std::string_view promotionStateName(PromotionState s);  // ready | stale | not_candidate | name_taken | already_promoted
// Reads only, never promotes. Errors: ws.service.revision, ws.blob.*, ws.envelope.*, ws.service.branch (target), ws.store.*.
Result<PromotionPreview> previewPromotion(WorkspaceService& s, const PromotionRequest& request, std::optional<std::string> targetBranch = {});
enum class NoteOrigin { Base, Candidate, Later };
std::string_view noteOriginName(NoteOrigin o);  // base | candidate | later
// Reads only. Errors: ws.promote.lineage, ws.service.branch, ws.blob.*, ws.envelope.*, ws.store.*.
Result<PromotionLineage> promotionLineage(WorkspaceService& s, std::string_view alternativeBranch);
}
```

`PromotionPreview::text()`: "<state sentence> Candidate <rev> by <role> against version <base>: <a> added, <r> removed, <m> modified, <v> moved notes[; <k> other changes]."
