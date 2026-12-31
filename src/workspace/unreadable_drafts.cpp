// MG-4743. See include/midigenesis/workspace/unreadable_drafts.h.
#include "midigenesis/workspace/unreadable_drafts.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <set>

#include "midigenesis/workspace/damage_context.h"

namespace mg::ws {

namespace {

// Every record of the branch that holds a draft, newest first.
Result<std::vector<CheckpointRecord>> draftRecords(WorkspaceService& service, std::string_view branch) {
    for (std::size_t limit = 64;; limit *= 8) {
        auto list = service.draftCheckpoints(branch, limit);
        if (!list.ok() || list.value().size() < limit) return list;
    }
}

// For each draft (by its content) the first record of the branch that holds it.
std::map<std::string, CheckpointRecord> firstOf(const std::vector<CheckpointRecord>& newestFirst) {
    std::map<std::string, CheckpointRecord> first;
    for (const auto& r : newestFirst) first.insert_or_assign(*r.draftHash, r);
    return first;
}

// `known` itself when a second look at the branch no longer finds its draft.
const CheckpointRecord& firstRecord(const std::map<std::string, CheckpointRecord>& first, const CheckpointRecord& known) {
    const auto it = first.find(*known.draftHash);
    return it == first.end() ? known : it->second;
}

UnreadableDraftNote noteOf(const CheckpointRecord& first, const BranchRecord& branch, bool damaged) {
    UnreadableDraftNote n;
    n.record = first;
    n.branch = branch.name;
    n.archived = branch.archived;
    n.damaged = damaged;
    return n;
}

}  // namespace

Result<std::vector<UnreadableDraftNote>> unreadableDrafts(WorkspaceService& service, std::string_view branch, const RestoredTexts& restored) {
    std::vector<UnreadableDraftNote> out;
    if (restored.unreadable.empty()) return out;
    auto branches = service.branches();
    if (!branches.ok()) return branches.error();
    const BranchId id = restored.unreadable.front().record.branch;
    const auto at = std::find_if(branches->begin(), branches->end(), [&](const BranchRecord& b) { return b.id == id; });
    if (at == branches->end()) return Error{"ws.service.branch", "the branch of the drafts is not in the song"};
    auto records = draftRecords(service, branch);
    if (!records.ok()) return records.error();
    const auto first = firstOf(records.value());
    std::set<std::string> told;
    for (const auto& u : restored.unreadable) {
        if (!told.insert(*u.record.draftHash).second) continue;
        out.push_back(noteOf(firstRecord(first, u.record), *at, isDamageCode(u.why.code)));
        if (restored.older) out.back().older = restored.older->createdAt;
    }
    return out;
}

Result<std::vector<UnreadableDraftNote>> damagedDrafts(WorkspaceService& service) {
    std::vector<UnreadableDraftNote> out;
    auto branches = service.branches();
    if (!branches.ok()) return branches.error();
    for (const auto& b : branches.value()) {
        auto records = draftRecords(service, b.id.str());
        if (!records.ok()) return records.error();
        auto offered = storedDrafts(service, b.id.str());
        if (!offered.ok()) return offered.error();
        std::set<std::string> newer;  // than the draft that the branch offers
        if (offered->first && typedText(offered->bundle))
            for (const auto& u : offered->unreadable) newer.insert(*u.record.draftHash);
        const auto first = firstOf(records.value());
        std::set<std::string> looked;
        for (const auto& r : records.value()) {
            if (!looked.insert(*r.draftHash).second) continue;
            auto text = service.draftOf(r);
            if (text.ok()) continue;
            if (!isDamageCode(text.error().code)) return text.error();
            out.push_back(noteOf(firstRecord(first, r), b, true));
            if (newer.count(*r.draftHash)) out.back().older = offered->first->createdAt;
        }
    }
    std::stable_sort(out.begin(), out.end(),
                     [](const UnreadableDraftNote& a, const UnreadableDraftNote& b) { return a.record.createdAt.ms > b.record.createdAt.ms; });
    return out;
}

std::string unreadableDraftsText(const std::vector<UnreadableDraftNote>& drafts, std::string_view shownBranch, std::uint64_t sequence) {
    std::string text;
    if (drafts.empty()) return text;
    for (std::size_t i = 0; i < drafts.size() && i < kUnreadableDraftsNamed; ++i) {
        const UnreadableDraftNote& d = drafts[i];
        text += "The saved draft of branch '" + d.branch + "' of " + utcWords(d.record.createdAt) +
                " could not be read and was not restored. It can hold the song text, the brief and the composer session. What is stored of it "
                "is kept in the song folder (" + d.record.id.str() + "). ";
        if (!d.older) continue;
        text += "An older saved draft of that branch, of " + utcWords(*d.older) + ", ";
        text += d.branch == shownBranch ? "is shown instead. " : d.archived ? "can be read. " : "can be read; it is shown when you switch to that branch. ";
    }
    if (drafts.size() > kUnreadableDraftsNamed) {
        const std::size_t more = drafts.size() - kUnreadableDraftsNamed;
        text += std::to_string(more) + (more == 1 ? " more saved draft" : " more saved drafts") + " could not be read. ";
    }
    return text + "The song you hear is version #" + std::to_string(sequence) + " of branch '" + std::string(shownBranch) + "'.";
}

std::string unreadableDraftsStatus(const std::vector<UnreadableDraftNote>& drafts) {
    if (drafts.empty()) return {};
    if (drafts.size() == 1) return "A saved draft of branch '" + drafts.front().branch + "' could not be read; what is stored of it is kept.";
    return std::to_string(drafts.size()) + " saved drafts could not be read; what is stored of them is kept.";
}

std::string uncheckedDraftsText(const std::string& reason, std::uint64_t sequence) {
    return "The saved drafts of this branch could not be checked (" + reason +
           "). What is stored of them is kept in the song folder. The song you hear is version #" + std::to_string(sequence) + ".";
}

std::string uncheckedDraftsStatus() { return "The saved drafts of this branch could not be checked."; }

}  // namespace mg::ws
