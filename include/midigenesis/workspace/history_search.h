#pragma once
// History search (MG-387). Contract: specs/387-mg-387-history-search/contracts/history-search.md.
// A derived, in-memory read model over the retained versions of one workspace: one HistoryEntry per version with its
// MG-378 attribution (author kind, agent role, provider profile and model, operation, time), the decisions recorded with
// it (the result of an approve/merge/restore/promote/revise/lock/detach_plan decision; `reject` when a proposal prepared
// on it was rejected) and what its change touched compared with its first parent (MG-383 identity diff): tracks
// (stable id, name, GM program) and sections (label, start bar). HistoryIndex files every entry into lookup lists per
// filter value and answers a query by walking the shortest applicable list newest first and probing the others; it is
// extended incrementally because versions are immutable. scanHistory is the plain reference scan used as the test
// oracle. Ordering is the workspace version sequence, newest first (unique, never reused). Nothing is ever written and
// nothing is saved: no prompts, transcripts, credentials or paths are indexed. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/section_move_detect.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

inline constexpr std::size_t kDefaultHistoryPage = 200;
inline constexpr std::size_t kMaxHistoryPage = 1000;

struct TouchedTrack {
    StableId id = 0;
    std::string name;  // as stored (newer side; older side when removed)
    int program = 0;   // GM program 0..127
    bool operator==(const TouchedTrack&) const = default;
};

struct TouchedSection {
    std::string label;  // as stored
    int startBar = 0;
    bool operator==(const TouchedSection&) const = default;
};

// MG-1642 (AC-1): a merge that carried a version into another branch. Merge M recorded on branch T carries version V
// when V is reachable from M's second (or later) parent and not from M's first parent.
struct MergeLink {
    std::uint64_t sequence = 0;  // the merge version's sequence
    BranchId targetBranch;       // the branch the merge was recorded on
    bool operator==(const MergeLink&) const = default;
};

struct HistoryEntry {
    std::uint64_t sequence = 0;
    RevisionId revision;
    BranchId branch;
    ActorKind authorType = ActorKind::User;
    std::string role;       // agents only
    std::string author;     // Actor label as stored
    std::string operation;  // "create" or changeKindName
    std::optional<ProviderRef> provider;
    std::optional<PlanOrigin> planOrigin;  // MG-1236
    UtcTime createdAt;
    std::vector<TouchedTrack> tracks;       // by id
    std::vector<TouchedSection> sections;   // by start bar, then label
    std::vector<DecisionKind> decisions;    // sorted, unique
    std::string summary;                    // MG-383 change summary against the first parent; MG-1643: a section move is
                                            // named once ("Moved section ..."), then the changes it does not explain
    std::vector<SectionMove> sectionMoves;  // MG-1643: sections moved by this version (empty: not a section reorder)
    std::vector<MergeLink> mergedVia;       // MG-1642: merges that carried this version, ascending sequence; empty for
                                            // versions never merged (derived by the index, refreshed by extend)
    bool recorded = false;                  // MG-378 metadata recorded (false: derived)
    bool operator==(const HistoryEntry&) const = default;
};

// Filters combine with AND; empty text / empty optional = no filter. Text compares after trimming ASCII spaces and
// ignoring ASCII case. instrument: "trk:<id>", "program:<0..127>" or a track name. section: "bar:<n>" or a label.
struct HistoryQuery {
    std::optional<ActorKind> authorType;
    std::string role;
    std::string providerProfile;
    std::string model;
    std::optional<UtcTime> from, to;  // inclusive
    std::string instrument;
    std::string section;
    std::optional<DecisionKind> decision;  // Reject matches versions on which a proposal was rejected
    std::string branch;                    // branch name or id; versions recorded on that branch
    std::size_t limit = kDefaultHistoryPage;  // 1..1000
    std::optional<std::uint64_t> before;      // cursor: only versions with a smaller sequence (>= 1)
};

struct HistoryPage {
    std::vector<HistoryEntry> entries;       // sequence descending
    std::optional<std::uint64_t> next;       // cursor for the next page when more remain
    std::size_t examined = 0;                // entries read to answer the query
};

// Facts of one version: attribution from `meta`, touch facts from the identity diff of `parent` (nullptr: empty song)
// and `self`. Decisions are left empty (the index adds them). Pure; never fails.
HistoryEntry historyFacts(const RevisionMetadata& meta, const RevisionEnvelope* parent, const RevisionEnvelope& self);

class HistoryIndex {
public:
    // Indexes every retained version of one graph snapshot. Errors: ws.service.*, ws.store.*, ws.blob.*, ws.envelope.*.
    static Result<HistoryIndex> build(WorkspaceService& service);
    // Adds versions with a sequence above lastSequence() and refreshes branches and decisions of indexed versions.
    Status extend(WorkspaceService& service);
    // Errors: ws.search.query (invalid filter, window, limit or cursor), ws.service.branch (unknown branch).
    Result<HistoryPage> query(const HistoryQuery& q) const;

    std::size_t size() const { return entries_.size(); }
    std::uint64_t lastSequence() const { return last_; }
    const std::vector<HistoryEntry>& entries() const { return entries_; }  // ascending sequence
    const std::vector<BranchRecord>& branches() const { return branches_; }

private:
    void file(const HistoryEntry& e);
    const HistoryEntry* bySequence(std::uint64_t seq) const;

    std::vector<HistoryEntry> entries_;
    std::vector<BranchRecord> branches_;
    std::map<std::string, std::vector<std::uint64_t>> lists_;          // "category\x1fvalue" -> ascending sequences
    std::vector<std::pair<std::int64_t, std::uint64_t>> times_;        // (time ms, sequence), sorted
    std::uint64_t last_ = 0;
};

// MG-1642: how a search result names a branch: "<name>", "<name> (archived)", or "<id> (removed)" when the song no
// longer has the branch (removed by history cleanup).
std::string branchLabel(const std::vector<BranchRecord>& branches, const BranchId& id);

// Reference scan: tests every entry against the query directly (no lookup lists). Same validation and errors as query.
Result<HistoryPage> scanHistory(const std::vector<HistoryEntry>& entries, const std::vector<BranchRecord>& branches,
                                const HistoryQuery& q);

}  // namespace mg::ws
