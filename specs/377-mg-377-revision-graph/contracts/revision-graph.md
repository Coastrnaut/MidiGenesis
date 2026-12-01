# Contract: revision graph (MG-377)

Header `include/midigenesis/workspace/revision_graph.h` (namespace `mg::ws`, mg_core, no Qt/network/filesystem).

```cpp
struct GraphFinding { std::string code, subject, detail; };
struct GraphReport {
    std::size_t nodes = 0, edges = 0, branches = 0;
    bool contentChecked = false;
    std::vector<GraphFinding> findings;
    bool ok() const;
};

class RevisionGraph {
public:
    // Pure construction from records (tests build damaged sets this way). Never fails.
    static RevisionGraph fromRecords(std::vector<RevisionRecord> revisions, std::vector<BranchRecord> branches,
                                     std::uint64_t maxSequence);
    // Walks parent links from every branch head on one snapshot. Missing records are left out (check() reports them).
    // Errors: ws.store.* only.
    static Result<RevisionGraph> load(StoreReader& reader);

    std::size_t size() const;
    std::uint64_t maxSequence() const;                                 // highest stored sequence
    std::vector<RevisionRecord> records() const;                      // ascending sequence (copies)
    const RevisionRecord* node(const RevisionId& id) const;           // nullptr when absent
    const std::vector<BranchRecord>& branches() const;
    std::vector<RevisionId> children(const RevisionId& id) const;     // ascending sequence
    bool isAncestor(const RevisionId& a, const RevisionId& b) const;  // a == b or a reachable from b
    std::optional<RevisionId> nearestCommonAncestor(const RevisionId& a, const RevisionId& b) const;
    std::vector<RevisionId> topologicalOrder() const;                 // ascending sequence (parents first)
    GraphReport check() const;                                         // structural findings, deterministic order
};

// One snapshot: load + check, plus (content = true) re-decoding every version through the verified blob store and
// comparing recomputed component hashes with the record (ws.graph.content). Never writes. Errors: ws.store.*.
Result<GraphReport> verifyRevisionGraph(StoreReader& reader, bool content);
```

Service (`service.h`): `Result<RevisionGraph> graph();` and `Result<GraphReport> verifyGraph(bool content = false);`
(one read snapshot each, also on read-only workspaces).

Storage rule (both `MemoryWorkspaceStore` and the SQLite store, `StoreTransaction::setBranchHead`): when the branch has
a head, the new head must be that head or a descendant of it; otherwise `ws.store.constraint` and nothing changes.
Existing rules kept: `insertRevision` refuses an existing id and a non-increasing sequence; parents must exist.

Finding order: by code group in check order (heads, parents, cycle, sequence, root, branches), then subject.
