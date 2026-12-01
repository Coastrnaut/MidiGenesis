#pragma once
// MG-444 agent overlay (Qt-free, module `arrange`). Contract: specs/444-mg-444-agent-overlay/contracts/agent-overlay.md.
//
// A read model of AI work on the song, laid over the track x section grid of the arrangement timeline. Every item is a
// real stored record: a task or proposal of the durable composer-session record (MG-330, workspace checkpoint draft
// "composer.session"), or an agent-authored candidate version on a draft branch (MG-329/330/331: workbench, composer
// session, MCP assistant). Cells are derived by comparing each candidate's stored score with the base song: a note is
// counted in the cell of its track (stable id) and the section containing its onset bar. Statuses are the stored status
// words (queued, running, waiting_review, staged, approved, rejected, interrupted, ...), never a percentage or an
// estimate; counts are exact. Tasks only record their role, so a task's coverage is the cells of the proposals of the
// same role; a task without such proposals is listed as "scope not recorded". Nothing here writes anything.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/session_record.h"

namespace mg::arrange {

enum class OverlayItemKind { Task, Proposal, Candidate };
std::string_view overlayItemKindName(OverlayItemKind k);  // task | proposal | candidate

struct OverlayItem {
    OverlayItemKind kind = OverlayItemKind::Candidate;
    std::string id;           // task: "task:<index>"; proposal: the coordinator proposal id; candidate: branch name
    std::string role;
    std::string status;       // stored status word; candidates on a draft branch outside a session: "candidate"
    std::string summary;
    std::string branch;       // draft branch holding the candidate ("" for tasks and proposals without a candidate)
    std::optional<ws::RevisionId> revision;  // the stored candidate revision
    std::string author;       // revision author ("agent:<role>")
    int added = 0, removed = 0, changed = 0;  // notes versus the base song
    bool harmonyChanged = false;              // chords or key changes differ
    bool stale = false;                       // the candidate was prepared against an older base token
    std::string note;                         // e.g. "candidate not found", "scope not recorded"
};

struct OverlayCell {
    int track = -1;    // index into the base song's tracks; -1 = harmony row (chords, key changes); -2 = tracks the base lacks
    int section = -1;  // index into the base song's sections; -1 = outside every section
    std::vector<std::size_t> items;  // indices into AgentOverlay::items (proposals/candidates touching the cell, then tasks)
    int added = 0, removed = 0, changed = 0;
};

struct AgentOverlay {
    std::string baseToken;
    std::vector<OverlayItem> items;
    std::vector<OverlayCell> cells;  // only cells with at least one item, ordered by track then section
    std::vector<std::size_t> unscoped;  // items without any cell (tasks without proposals, empty candidates)
    const OverlayCell* cellAt(int track, int section) const;
    std::string cellText(const OverlayCell& c) const;  // e.g. "2 changes pending: proposal p3 (staged) +4 -1 ~2; ..."
    std::string text() const;                          // full readable listing
};

// Pure: overlay of the given session record and candidate scores over `base`.
struct CandidateInput {
    std::string branch, author, baseToken;
    ws::RevisionId revision;
    Composition score;
};
AgentOverlay buildAgentOverlay(const Composition& base, const std::string& baseToken, const std::optional<ws::SessionRecord>& session,
                               const std::vector<CandidateInput>& candidates);
// Reads the head of `branch`, the composer-session record of its latest checkpoint and every non-archived draft branch
// whose head revision was authored by an agent, then builds the overlay. Errors: service/store errors (a malformed
// session record is reported as an unscoped note, not an error).
Result<AgentOverlay> agentOverlayFor(ws::WorkspaceService& service, std::string_view branch = "main");

}  // namespace mg::arrange
