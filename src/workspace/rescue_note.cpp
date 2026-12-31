// MG-1624: see include/midigenesis/workspace/rescue_note.h.
#include "midigenesis/workspace/rescue_note.h"

#include <set>
#include <vector>

#include "midigenesis/workspace/draft_reopen.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/revision_graph.h"

namespace mg::ws {

namespace {
constexpr std::size_t kMaxPendingCounted = 10000;

std::string counted(std::size_t n, const char* one, const char* many) { return std::to_string(n) + ' ' + (n == 1 ? one : many); }

// The version every song starts with, when it holds no track.
bool isEmptyStart(WorkspaceService& service, const RevisionRecord& r) {
    if (!r.parents.empty()) return false;
    const auto shown = service.snapshotAt(r.id.str());
    return shown.ok() && shown->envelope.score.tracks.empty();
}

// "a, b and c" of the counts above zero; `total` gets their sum.
std::string countedList(const RescueNote& n, std::size_t versions, std::size_t& total) {
    std::vector<std::string> parts;
    const auto add = [&](std::size_t count, const char* one, const char* many) {
        total += count;
        if (count > 0) parts.push_back(counted(count, one, many));
    };
    add(versions, "other version", "other versions");
    add(n.otherBranches, "draft or other branch", "drafts or other branches");
    add(n.savedDrafts, "saved song-text draft", "saved song-text drafts");
    add(n.pendingProposals, "pending proposal", "pending proposals");
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) out += (i == 0 ? "" : i + 1 == parts.size() ? " and " : ", ") + parts[i];
    return out;
}
}  // namespace

Result<RescueNote> rescueNote(WorkspaceService& service, const std::optional<RevisionId>& exported) {
    RescueNote n;
    auto graph = service.graph();  // every stored version once, however long the history is
    if (!graph.ok()) return graph.error();
    std::set<std::string> versions, named;
    for (const auto& r : graph->records()) {
        versions.insert(r.id.str());
        for (const auto& p : r.parents) named.insert(p.str());
    }
    for (const auto& p : named)
        if (!versions.count(p)) n.complete = false;  // a version that others are made from can't be found
    if (exported) versions.erase(exported->str());
    n.otherVersions = versions.size();
    std::size_t toLose = n.otherVersions;
    if (toLose == 1)
        for (const auto& r : graph->records())
            if (versions.count(r.id.str()) && isEmptyStart(service, r)) toLose = 0;
    auto branches = service.branches();
    if (!branches.ok()) return branches.error();
    for (const auto& b : branches.value()) {
        if (!b.archived && b.name != "main") ++n.otherBranches;
        auto draft = draftReopenReport(service, b.id.str());
        if (!draft.ok()) {
            n.complete = false;
            continue;
        }
        if (draft->state == DraftReopenState::Broken || draft->state == DraftReopenState::Compiles) ++n.savedDrafts;
    }
    auto reader = service.store().read();
    if (!reader.ok()) return reader.error();
    // Drafts that can't be read, older ones too: the studio's start mark is newer than the draft it could not restore.
    if (auto stored = reader.value()->checkpointDrafts(); stored.ok()) {
        for (const auto& c : stored.value())
            if (auto text = reader.value()->blobs().get(*c.draftHash); !text.ok() || (!text->empty() && !DraftBundle::parse(text.value()).ok())) ++n.unreadableDrafts;
    } else {
        n.complete = false;
    }
    if (n.unreadableDrafts > 0) n.complete = false;
    auto pending = reader.value()->proposals(ProposalStatus::Pending, kMaxPendingCounted);
    if (!pending.ok()) return pending.error();
    n.pendingProposals = pending->size();
    if (n.pendingProposals == kMaxPendingCounted) n.complete = false;
    std::size_t total = 0;
    const std::string list = countedList(n, toLose, total);
    if (total == 0 && n.complete) {
        n.text = "This file holds this version's music. No other versions with music, saved song-text drafts or pending proposals were "
                 "found in the song workspace; anything else there (briefs, prompts, settings) is not in this file.";
        return n;
    }
    n.text = "This file holds only this version's music.";
    if (total > 0)
        n.text += " " + list + (total == 1 ? " stays" : " stay") + " only in the song workspace; export a whole-song archive (.mgarchive) to keep everything.";
    if (n.unreadableDrafts > 0) n.text += " " + counted(n.unreadableDrafts, "saved draft", "saved drafts") + " there could not be read.";
    if (!n.complete) n.text += " There may be more than was counted: keep the song workspace.";
    return n;
}

Json rescueNoteJson(const RescueNote& note) {
    Json j = Json::object();
    j["other_versions"] = Json(static_cast<std::uint64_t>(note.otherVersions));
    j["other_branches"] = Json(static_cast<std::uint64_t>(note.otherBranches));
    j["pending_proposals"] = Json(static_cast<std::uint64_t>(note.pendingProposals));
    j["saved_drafts"] = Json(static_cast<std::uint64_t>(note.savedDrafts));
    j["unreadable_drafts"] = Json(static_cast<std::uint64_t>(note.unreadableDrafts));
    j["complete"] = note.complete;
    j["text"] = note.text;
    return j;
}

std::string rescueNoteFailedText(const Error& error) { return "could not be built: " + error.message; }

Json rescueNoteResultJson(const Result<RescueNote>& note) {
    if (note.ok()) return rescueNoteJson(note.value());
    Json j = Json::object();
    j["error"] = note.error().code;
    j["text"] = rescueNoteFailedText(note.error());
    return j;
}

}  // namespace mg::ws
