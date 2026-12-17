#pragma once
// MG-3632 (F23): the rebuildable SQLite index over the immutable revision store (mg::rev::RevisionStore, mg_core).
// Library mg_workspace_qt (Qt Core + Qt Sql, the SQLite bundled in the pinned Qt, the engine of the MG-323 adapter);
// this header includes no Qt headers. The JSON store stays the authority: the index can be deleted and rebuilt at any
// time and never decides a selection.
//
// Divergence note (spec FR-8): the MG-323 adapter's typed workspace schema (MG-319, pinned migrations) has no tables
// for revisions, so the index uses the same library and engine with its own small database file instead of adding
// migrations to the workspace schema.
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/revision_store.h"

namespace mg::ws {

struct RevisionIndexCounts {
    int verified = 0;
    int failures = 0;
};

struct IndexedFailure {
    std::string id, reason;
};

class RevisionIndex {
public:
    // Deletes `databasePath` (a disposable index file), then scans `store` and inserts verified revisions only;
    // quarantined, partial and unverifiable records go to the failure table with their reasons.
    static Result<RevisionIndexCounts> rebuild(const rev::RevisionStore& store, const std::string& databasePath);
    // Opens an existing index read-only.
    static Result<std::unique_ptr<RevisionIndex>> open(const std::string& databasePath);
    ~RevisionIndex();
    RevisionIndex(const RevisionIndex&) = delete;
    RevisionIndex& operator=(const RevisionIndex&) = delete;

    Result<std::vector<std::string>> active(const std::string& title);       // verified revision ids, sorted
    Result<std::vector<std::string>> lineage(const std::string& revision);   // the revision, its parent, ... to O
    Result<std::vector<std::string>> siblings(const std::string& revision);  // other verified children of its parent
    Result<std::vector<std::string>> aliases(const std::string& title);      // "alias=id", sorted
    Result<std::vector<IndexedFailure>> failures();                          // sorted by id

    struct Impl;

private:
    explicit RevisionIndex(std::unique_ptr<Impl> impl);
    std::unique_ptr<Impl> impl_;
};

}  // namespace mg::ws
