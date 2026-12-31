// Prompt history (MG-450). Contract: specs/450-mg-450-prompt-history/contracts/prompt-history.md.
#include "midigenesis/composer/prompt_history.h"

#include <algorithm>
#include <cctype>

#include "midigenesis/mgl/ast.h"

namespace mg::composer {

namespace {

Error err(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

std::string lowerAscii(std::string_view s) {
    std::string o(s);
    for (char& c : o) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return o;
}

bool contains(std::string_view hay, const std::string& lowerNeedle) { return lowerAscii(hay).find(lowerNeedle) != std::string::npos; }

PromptEntry entryOf(const ws::PromptRecord& r) {
    PromptEntry e;
    e.seq = r.seq;
    e.source = r.source;
    e.branch = r.branch;
    e.revision = r.revision;
    e.createdAt = r.createdAt;
    e.erasedAt = r.erasedAt;
    if (!r.erasedAt) {
        auto b = parseBrief(r.briefJson);
        if (b.ok()) e.brief = std::move(b).take();
    }
    return e;
}

Result<std::vector<ws::PromptRecord>> allRecords(ws::WorkspaceService& service) {
    auto reader = service.store().read();
    if (!reader.ok()) return reader.error();
    return reader.value()->promptHistory();
}

}  // namespace

Result<std::int64_t> recordPrompt(ws::WorkspaceService& service, std::string_view branch, const SongBrief& b, std::string_view source,
                                  std::size_t maxEntries) {
    if (source != "plan" && source != "quick_start" && source != "reuse")
        return err("composer.history.source", "the history source must be plan, quick_start or reuse");
    if (auto st = validateBrief(b); !st.ok()) return st.error();
    if (service.readOnly()) return err("ws.service.read_only", "this song is open read-only; the request was not recorded");
    auto snap = service.snapshot(branch);
    if (!snap.ok()) return snap.error();
    auto tx = service.store().write();
    if (!tx.ok()) return tx.error();
    auto existing = tx.value()->promptHistory();
    if (!existing.ok()) return existing.error();
    // MG-4806: a deleted entry is only a marker; it makes room, as the text below says.
    if (static_cast<std::size_t>(std::count_if(existing.value().begin(), existing.value().end(), [](const ws::PromptRecord& r) { return !r.erasedAt; })) >= maxEntries)
        return err("composer.history.full", "The prompt history is full (" + std::to_string(maxEntries) +
                                                " entries); delete entries you no longer need. Nothing was started.");
    ws::PromptRecord r;
    r.branch = snap.value().branch.id;
    r.revision = snap.value().revision.id;
    r.source = std::string(source);
    r.promptText = b.prompt;
    r.briefJson = canonicalBriefText(b);
    r.createdAt = ws::utcNow();
    auto seq = tx.value()->insertPrompt(r);
    if (!seq.ok()) return seq.error();
    if (auto c = tx.value()->commit(); !c.ok()) return c.error();
    return seq.value();
}

Result<std::vector<PromptEntry>> listPrompts(ws::WorkspaceService& service) {
    auto all = allRecords(service);
    if (!all.ok()) return all.error();
    std::vector<PromptEntry> out;
    const auto& records = all.value();
    for (auto it = records.rbegin(); it != records.rend(); ++it) out.push_back(entryOf(*it));
    return out;
}

bool promptMatches(const SongBrief& b, std::string_view query) {
    const std::string q = lowerAscii(query);
    if (q.empty()) return true;
    if (contains(b.prompt, q)) return true;
    if (b.genre && contains(*b.genre, q)) return true;
    if (b.mood && contains(*b.mood, q)) return true;
    for (const auto& s : b.instruments)
        if (contains(s, q)) return true;
    for (const auto& s : b.constraints)
        if (contains(s, q)) return true;
    return false;
}

Result<std::vector<PromptEntry>> searchPrompts(ws::WorkspaceService& service, std::string_view query) {
    if (query.size() > kMaxHistoryQueryBytes || !mgl::isValidUtf8(query))
        return err("composer.history.query", "The search text must be at most 200 characters.");
    for (unsigned char c : query)
        if (c < 0x20 || c == 0x7F) return err("composer.history.query", "The search text may not contain control characters.");
    auto all = listPrompts(service);
    if (!all.ok()) return all.error();
    std::vector<PromptEntry> out;
    for (auto& e : all.value())
        if (!e.erased() && e.brief && promptMatches(*e.brief, query)) out.push_back(std::move(e));
    return out;
}

Result<SongBrief> reusePrompt(ws::WorkspaceService& service, std::int64_t seq) {
    auto reader = service.store().read();
    if (!reader.ok()) return reader.error();
    auto r = reader.value()->promptEntry(seq);
    if (!r.ok()) return r.error();
    if (!r.value()) return err("composer.history.unknown", "That history entry does not exist.");
    if (r.value()->erasedAt) return err("composer.history.erased", "That history entry was deleted; its text is no longer stored.");
    auto b = parseBrief(r.value()->briefJson);
    if (!b.ok()) return err("composer.history.unreadable", "That history entry cannot be read (" + b.error().code + ").");
    return std::move(b).take();
}

Result<std::string> erasePrompt(ws::WorkspaceService& service, std::int64_t seq, const ws::Actor& who) {
    if (who.kind != ws::ActorKind::User) return err("composer.history.not_permitted", "Only the person can delete history entries.");
    if (service.readOnly()) return err("ws.service.read_only", "This song is open read-only; nothing was deleted.");
    auto tx = service.store().write();
    if (!tx.ok()) return tx.error();
    auto r = tx.value()->promptEntry(seq);
    if (!r.ok()) return r.error();
    if (!r.value()) return err("composer.history.unknown", "That history entry does not exist.");
    if (r.value()->erasedAt) return err("composer.history.erased", "That history entry was already deleted.");
    if (auto st = tx.value()->erasePrompt(seq, ws::utcNow()); !st.ok()) return st.error();
    if (auto c = tx.value()->commit(); !c.ok()) return c.error();
    return std::string(
        "The words of this entry were deleted from the song's history. They can still stand in other entries of the list, in the "
        "brief, in saved song plans, in composer sessions, and in a title or folder name made from them. MidiGenesis can't erase "
        "them there: plans and sessions are records that are only added to. Saved drafts and backups can hold them too, and so can "
        "archives, also those you make later.");
}

Result<BriefTicket> saveForDispatchAndRecord(ws::WorkspaceService& service, std::string_view branch, const SongBrief& b,
                                             std::string_view source) {
    auto ticket = saveForDispatch(service, branch, b);
    if (!ticket.ok()) return ticket.error();
    auto rec = recordPrompt(service, branch, b, source);
    if (!rec.ok() && rec.error().code == "composer.history.full")  // MG-5256: the owner's words
        return err(rec.error().code, "The brief is saved as a draft, but the history is full (" + std::to_string(kMaxPromptHistory) +
                                         " entries): delete entries you no longer need, then ask again.");
    if (!rec.ok())
        return err(rec.error().code, "The brief is saved as a draft, but it could not be listed in the history: " + rec.error().message);
    return ticket;
}

}  // namespace mg::composer
