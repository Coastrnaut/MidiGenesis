#pragma once
// Revision graph (MG-377). Contract: specs/377-mg-377-revision-graph/contracts/revision-graph.md. A read-only view of
// the version history of one store snapshot: immutable revision nodes (MG-319 revisions + revision_parents), ordered
// parent links (first parent = the version a change was prepared on, further parents = merged versions) and one head
// per branch. load() walks parent links from every branch head (heads only advance and nothing is deleted, so every
// version is reachable); check() reports structural findings and never repairs anything; verifyRevisionGraph() adds
// content-hash validation through the verified blob store. Findings carry stable codes, typed ids and bounded detail
// only (no score text, paths or credentials). Part of mg_core: no Qt, no network, no filesystem.
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

struct GraphFinding {
    std::string code;     // ws.graph.*
    std::string subject;  // a 40-character typed id, or empty
    std::string detail;   // ids and numbers only
};

struct GraphReport {
    std::size_t nodes = 0, edges = 0, branches = 0;
    bool contentChecked = false;
    std::vector<GraphFinding> findings;
    bool ok() const { return findings.empty(); }
    bool has(const std::string& code) const;
    bool has(const std::string& code, const std::string& subject) const;
};

class RevisionGraph {
public:
    // Pure construction from records (no validation; check() reports problems). Never fails.
    static RevisionGraph fromRecords(std::vector<RevisionRecord> revisions, std::vector<BranchRecord> branches, std::uint64_t maxSequence);
    // Walks parent links from every branch head on one snapshot. Missing records are left out. Errors: ws.store.*.
    static Result<RevisionGraph> load(StoreReader& reader);

    std::size_t size() const { return nodes_.size(); }
    std::uint64_t maxSequence() const { return maxSequence_; }
    // MG-389: sequences of versions removed by a recorded explicit cleanup (history.cleanup); never reported missing.
    const std::set<std::uint64_t>& removedSequences() const { return removedSequences_; }
    const RevisionRecord* node(const RevisionId& id) const;  // nullptr when absent
    const std::vector<BranchRecord>& branches() const { return branches_; }
    std::vector<RevisionRecord> records() const;              // ascending sequence
    std::vector<RevisionId> children(const RevisionId& id) const;  // ascending sequence
    std::vector<RevisionId> topologicalOrder() const;              // ascending sequence (parents first when valid)
    // True when a == b or a is reachable from b through parent links (both must be present).
    bool isAncestor(const RevisionId& a, const RevisionId& b) const;
    // The common ancestor with the highest sequence; nullopt when none or when a node is absent.
    std::optional<RevisionId> nearestCommonAncestor(const RevisionId& a, const RevisionId& b) const;
    // MG-1642: every candidate merge base - a common ancestor that is not an ancestor of another common ancestor - in
    // ascending sequence (a criss-cross history gives two); empty when unrelated or a node is absent. With one base it
    // equals nearestCommonAncestor.
    std::vector<RevisionId> mergeBases(const RevisionId& a, const RevisionId& b) const;
    // Structural findings in a deterministic order; never modifies anything.
    GraphReport check() const;

private:
    std::map<RevisionId, RevisionRecord> nodes_;
    std::vector<BranchRecord> branches_;
    std::uint64_t maxSequence_ = 0;
    std::set<std::uint64_t> removedSequences_;  // MG-389: removed by an explicit, recorded cleanup
};

// load + check on one snapshot; with `content`, every version is re-decoded through the verified blob store and the
// recomputed component hashes are compared with the record (ws.graph.content). Never writes. Errors: ws.store.*.
Result<GraphReport> verifyRevisionGraph(StoreReader& reader, bool content);

}  // namespace mg::ws
