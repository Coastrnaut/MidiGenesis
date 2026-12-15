// Archived ledger rows (phase 2 wave 0, owner decision 97, "### 5. Live ledger"). A passed feature's full row may be
// replaced by a compact stub {"id", "name", "kind": "archived", "state": "pass", "source_revision"}. The ledger then
// holds one pointer, "archived_from": {"commit": <40-hex>, "path": <repository-relative ledger path>}, to the commit
// whose ledger still holds the full rows (evidence, checks, spec_path, original predecessors). The full row stays
// retrievable from Git: a stub is valid only when the row with its id at that commit is a pass with the same name and
// source_revision (followed through that ledger's own pointer when the row there is itself a stub). "kind" is only a
// row discriminator: there is no archive folder or other store. Reopen = restore the full row; an id is never reused.
#pragma once

#include "json.h"
#include "ledger.h"

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace mgledger {

inline constexpr const char* kArchivedKind = "archived";
inline constexpr const char* kArchivedFromKey = "archived_from";

// The row is an object whose "kind" is "archived".
bool isArchivedRow(const Value& f);

struct ArchiveSource {
    std::string commit;  // 40 lowercase hex digits
    std::string path;    // repository-relative, '/' separators
};
// The ledger's archived_from pointer; nullopt when absent. `why` names a malformed pointer (nullopt returned).
std::optional<ArchiveSource> archiveSource(const Value& doc, std::string* why = nullptr);

// Reads ledgers at commits through `git show` (each one once) and finds the full row a stub stands for.
class ArchiveResolver {
public:
    explicit ArchiveResolver(fs::path root) : root_(std::move(root)) {}
    // The full row of `id` in the ledger at src, following that ledger's own archived_from while the row there is a
    // stub (at most 32 steps). nullopt with `why` when the id is absent, used by more than one row, or a step fails.
    std::optional<Value> fullRow(const ArchiveSource& src, const std::string& id, std::string& why);
    // The ledger at src; nullptr with `why` when git cannot show it or it is not JSON.
    const Value* ledgerAt(const ArchiveSource& src, std::string& why);

private:
    fs::path root_;
    std::map<std::string, std::shared_ptr<Value>> cache_;
};

// The ledger's features with every archived row replaced by its full row from archived_from, for readers that need
// spec_path or predecessors (repath's gated-spec guard, spec-history, spec-lifecycle). A stub that cannot be resolved
// (no git, no pointer, or a broken one) stays a stub; validate reports it.
std::vector<Value> resolvedFeatures(const Value& doc, const fs::path& root);
bool hasArchivedRows(const Value& doc);

// The stub of a full row (id, name, kind, state, source_revision, in that order).
Value makeArchivedStub(const Value& full);

// The validator's archived-row rules (one message per problem, "ID: ..." for a row): row shape, the pointer, and each
// stub against its full row at the pointer's commit. haveGit false with any stub present is one problem.
std::vector<std::string> archivedRowProblems(const Value& doc, const fs::path& root, bool haveGit);

// Replaces the stub of `id` in doc with its full row from the parent. "" on success, else the reason (doc unchanged).
std::string restoreArchivedRow(const fs::path& root, Value& doc, const std::string& id);

// `mg_ledger compact --parent REV [--path P] [--keep ID]... [--dry-run]` and `mg_ledger restore ID`.
int cmdCompact(const Paths& paths, const std::vector<std::string>& rest);
int cmdRestore(const Paths& paths, const std::vector<std::string>& rest);

}  // namespace mgledger
