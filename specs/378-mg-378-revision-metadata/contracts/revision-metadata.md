# Contract: revision metadata (MG-378)

`include/midigenesis/workspace/service.h` (mg_core):

```cpp
struct ProviderRef {
    std::string profile;  // opaque MG-483 profile id
    std::string model;    // display label
    bool operator==(const ProviderRef&) const = default;
};
// ws.service.provider when invalid (see data-model.md).
Status validateProviderRef(const ProviderRef& p);

struct ChangeRequest {
    ... existing fields ...
    std::optional<ProviderRef> provider;      // agent_patch and approval only
    std::optional<RevisionId> restoreTarget;  // restore kinds only; set by restore()
};

struct RevisionMetadata {
    RevisionId revision;
    std::uint64_t sequence = 0;
    BranchId branch;
    ActorKind authorType = ActorKind::User;
    std::string role, author;          // author = Actor label
    std::string operation;             // "create" or changeKindName
    std::optional<RevisionId> baseRevision;
    std::optional<std::string> baseHash;
    std::string resultHash;
    std::vector<RevisionId> mergeParents;
    std::optional<RevisionId> target;  // restore, undo, redo
    std::string scope, rationale;
    std::optional<ProviderRef> provider;
    UtcTime createdAt;
    bool recorded = false;             // false = derived for a version saved before MG-378
};

class WorkspaceService {
    // Errors: ws.service.revision (unknown/malformed id), ws.service.metadata (recorded metadata disagrees with the
    // version record), ws.store.*.
    Result<RevisionMetadata> revisionMetadata(std::string_view revision);
};
```

Commit rules: `restoreTarget` given with a non-restore kind, or naming a version whose content differs from the
proposal, is refused (`ws.service.restore`). Provider details are validated in `stage` and `commit` before anything is
stored.
