// MG-4114: see include/midigenesis/workspace/damage_context.h.
#include "midigenesis/workspace/damage_context.h"

#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/utc_time.h"

#include <algorithm>
#include <set>

namespace mg::ws {

namespace {

bool isHexDigit(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }

// The part of one version that is the object, in the fixed order; empty when the version does not use it.
std::string partOf(const RevisionRecord& r, std::string_view hash) {
    if (r.envelopeHash == hash) return "whole version record";
    if (r.scoreHash == hash) return "music";
    if (r.planHash && *r.planHash == hash) return "plan";
    if (r.constraintHash == hash) return "intent constraints";
    if (r.lockHash == hash) return "locks";
    return {};
}

// The first record of each draft; a song whose records can't be read keeps the words "no version uses it".
std::map<std::string, std::pair<CheckpointRecord, std::string>> firstDraftRecords(StoreReader& r, const std::vector<BranchRecord>& branches) {
    std::map<std::string, std::pair<CheckpointRecord, std::string>> first;
    for (const auto& b : branches)
        for (std::size_t limit = 64;; limit *= 8) {
            auto records = r.draftCheckpoints(b.id, limit);
            if (records.ok() && records.value().size() >= limit) continue;
            if (records.ok())
                for (const auto& c : records.value()) {  // newest first
                    const auto known = first.find(*c.draftHash);
                    if (known == first.end() || c.createdAt.ms <= known->second.first.createdAt.ms) first.insert_or_assign(*c.draftHash, std::make_pair(c, b.name));
                }
            break;
        }
    return first;
}

}  // namespace

// From the exact UTC form "YYYY-MM-DDTHH:MM:SS(.mmm)Z".
std::string utcWords(UtcTime t) {
    const std::string s = formatUtc(t);
    if (s.size() < 19) return s + " UTC";
    return s.substr(0, 10) + " " + s.substr(11, 8) + " UTC";
}

bool isDamageCode(std::string_view code) { return code.rfind("ws.blob.", 0) == 0 || code.rfind("ws.envelope.", 0) == 0; }

bool tellsStoredDamage(std::string_view text) {
    for (const char* code : {"ws.blob.corrupt", "ws.blob.not_found", "ws.blob.kind", "ws.blob.bad_hash", "ws.blob.collision", "ws.envelope.corrupt",
                             "ws.envelope.missing", "ws.envelope.format", "ws.envelope.noncanonical", "ws.envelope.plan:",
                             "ws.envelope.plan_state: plan hash present", "ws.envelope.locks: stored lock summary"})
        if (text.find(code) != std::string_view::npos) return true;
    return false;
}

std::string damagedSongAdvice(std::string_view written) {
    return "The song is damaged: a stored part of it can't be read. " + std::string(written) +
           " Do not send this call again: it fails the same way until the person has repaired the song. The person can see what is damaged with "
           "midigenesis_ws health DIR, export an intact version, or restore a backup into a new folder.";
}

std::optional<std::string> firstContentHash(std::string_view text) {
    std::size_t run = 0;
    for (std::size_t i = 0; i <= text.size(); ++i) {
        if (i < text.size() && isHexDigit(text[i])) {
            ++run;
            continue;
        }
        if (run == 64) return std::string(text.substr(i - 64, 64));
        run = 0;
    }
    return std::nullopt;
}

DamageIndex DamageIndex::build(WorkspaceStore& store) {
    DamageIndex ix;
    auto rd = store.read();
    if (!rd.ok()) return ix;
    StoreReader& r = *rd.value();
    auto info = r.workspace();
    auto branches = r.branches();
    if (!info.ok() || !info.value() || !branches.ok()) return ix;
    std::vector<NamedVersion> named;
    if (auto n = versionNamesOf(r, info.value()->id); n.ok()) named = std::move(n).take();
    std::set<std::string> seen;
    std::vector<RevisionId> todo;
    for (const auto& b : branches.value())
        if (b.head) todo.push_back(*b.head);
    while (!todo.empty()) {
        const RevisionId id = todo.back();
        todo.pop_back();
        if (!seen.insert(id.str()).second) continue;
        auto rev = r.revision(id);
        if (!rev.ok() || !rev.value()) return ix;  // the history cannot be read, or a version is missing: listed stays false
        Entry e{*rev.value(), {}};
        for (const auto& n : named)
            if (n.revision.str() == id.str()) e.names.push_back(n.name);
        for (const auto& p : e.record.parents) todo.push_back(p);
        ix.entries_.push_back(std::move(e));
    }
    ix.drafts_ = firstDraftRecords(r, branches.value());
    ix.listed_ = true;
    return ix;
}

DamageContext DamageIndex::context(std::string_view hash) const {
    DamageContext c;
    c.hash = std::string(hash);
    c.listed = listed_;
    if (!listed_) return c;
    const Entry* newest = nullptr;
    for (const auto& e : entries_) {
        if (partOf(e.record, hash).empty()) continue;
        ++c.versions;
        if (!newest || e.record.sequence > newest->record.sequence) newest = &e;
    }
    if (newest) {
        c.newest = newest->record;
        c.names = newest->names;
        c.part = partOf(newest->record, hash);
    } else if (const auto d = drafts_.find(std::string(hash)); d != drafts_.end()) {
        c.draft = d->second.first;
        c.draftBranch = d->second.second;
    }
    return c;
}

DamageContext damageContext(WorkspaceStore& store, std::string_view hash) { return DamageIndex::build(store).context(hash); }

std::string damageWords(const DamageContext& c) {
    if (!c.listed) return "the versions using it could not be listed";
    if (c.draft)
        return "a saved draft of branch '" + c.draftBranch + "' of " + utcWords(c.draft->createdAt) + " (" + c.draft->id.str() +
               "), in no version; it can hold the song text, the brief and the composer session";
    if (!c.newest) return "no version uses it";
    std::string w = "version #" + std::to_string(c.newest->sequence) + " (" + c.newest->id.str() + ") of " + utcWords(c.newest->createdAt);
    for (std::size_t i = 0; i < c.names.size(); ++i) w += (i == 0 ? ", named '" : ", '") + c.names[i] + "'";
    w += ", its " + c.part;
    if (c.versions > 1) w += "; " + std::to_string(c.versions) + " versions use it (newest named)";
    return w;
}

std::string withDamageContext(const DamageIndex& index, std::string_view code, std::string message) {
    if (!isDamageCode(code)) return message;
    const auto hash = firstContentHash(message);
    if (!hash) return message;
    return message + "; " + damageWords(index.context(*hash));
}

std::string withDamageContext(WorkspaceStore& store, std::string_view code, std::string message) {
    if (!isDamageCode(code) || !firstContentHash(message)) return message;
    return withDamageContext(DamageIndex::build(store), code, std::move(message));
}

void nameDamageLines(WorkspaceStore& store, std::vector<std::string>& lines) {
    std::optional<DamageIndex> index;
    for (auto& line : lines) {
        for (const char* prefix : {"ws.blob.", "ws.envelope."}) {
            const auto at = line.find(prefix);
            if (at == std::string::npos) continue;
            if (!firstContentHash(line)) break;
            if (!index) index = DamageIndex::build(store);
            const auto end = line.find_first_of(" :", at);
            line = withDamageContext(*index, line.substr(at, end == std::string::npos ? std::string::npos : end - at), line);
            break;
        }
    }
}

static const std::set<std::string>& historyRemarkCodes() {
    static const std::set<std::string> remarks = {};
    return remarks;
}

std::string unreadableHistory(const Error& e) { return "history: " + e.code + ": the history cannot be read (" + e.message + ")"; }

std::vector<std::string> historyProblems(WorkspaceService& svc) {
    std::vector<std::string> out;
    auto rep = svc.verifyGraph(true);
    if (!rep.ok()) {
        out.push_back(unreadableHistory(rep.error()));
        return out;
    }
    for (const auto& f : rep.value().findings) {
        if (historyRemarkCodes().count(f.code)) continue;
        out.push_back("history: " + f.code + (f.subject.empty() ? std::string() : " " + f.subject) + (f.detail.empty() ? std::string() : ": " + f.detail));
    }
    return out;
}

}  // namespace mg::ws
