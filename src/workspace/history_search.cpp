// History search (MG-387): red-phase stub.
#include "midigenesis/workspace/history_search.h"

namespace mg::ws {

HistoryEntry historyFacts(const RevisionMetadata&, const RevisionEnvelope*, const RevisionEnvelope&) { return {}; }

Result<HistoryIndex> HistoryIndex::build(WorkspaceService&) { return HistoryIndex{}; }
Status HistoryIndex::extend(WorkspaceService&) { return okStatus(); }
Result<HistoryPage> HistoryIndex::query(const HistoryQuery&) const { return HistoryPage{}; }
void HistoryIndex::file(const HistoryEntry&) {}
const HistoryEntry* HistoryIndex::bySequence(std::uint64_t) const { return nullptr; }

Result<HistoryPage> scanHistory(const std::vector<HistoryEntry>&, const std::vector<BranchRecord>&, const HistoryQuery&) {
    return HistoryPage{};
}

}  // namespace mg::ws
