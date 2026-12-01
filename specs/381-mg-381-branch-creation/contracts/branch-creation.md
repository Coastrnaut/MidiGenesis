# Contract: branch creation (MG-381)

`include/midigenesis/workspace/service.h`:

```cpp
class WorkspaceService {
    // From a version id ("rev_...") or a branch name/id (its head). Kind draft or alternative.
    // Errors: ws.service.read_only, ws.service.text (agent role), ws.service.kind (main), ws.service.name (invalid or
    // equal ignoring ASCII case to an existing branch), ws.service.revision, ws.service.branch, ws.id.* (malformed id),
    // ws.blob.* / ws.envelope.* (source content cannot be verified), ws.store.*.
    Result<BranchRecord> createBranch(std::string name, BranchKind kind, std::string_view from, const Actor& caller);
    // From a named version (MG-380). Additional errors: ws.version.unknown, ws.version.content.
    Result<BranchRecord> createBranchFromVersion(std::string name, BranchKind kind, std::string_view versionName, const Actor& caller);
};
```

Guarantees: one transaction; on success exactly one branch record and one event are added; on any error nothing is
stored. The returned record's head and fork point equal the source version.
