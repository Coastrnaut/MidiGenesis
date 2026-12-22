// Workspace library index (MG-334). See include/midigenesis/workspace/library_index.h and
// specs/334-mg-334-library-integration/contracts/library.md.
#include "midigenesis/workspace/library_index.h"

#include <algorithm>
#include <filesystem>
#include <map>
#include <set>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/plan_bridge.h"

namespace mg::ws {

namespace {

Json timeOrNull(const std::optional<UtcTime>& t) { return t ? Json(formatUtc(*t)) : Json(); }

std::optional<UtcTime> timeFrom(const Json& j) {
    if (!j.isString()) return std::nullopt;
    auto t = parseUtc(j.asString());
    if (!t.ok()) return std::nullopt;
    return t.value();
}

void sortEntries(std::vector<LibraryEntry>& entries) {
    std::sort(entries.begin(), entries.end(), [](const LibraryEntry& a, const LibraryEntry& b) {
        if (a.title != b.title) return a.title < b.title;
        return a.id.str() < b.id.str();
    });
}

LibraryEntry* findMutable(LibraryIndex& idx, const WorkspaceId& id) {
    for (auto& e : idx.entries)
        if (e.id == id) return &e;
    return nullptr;
}

void applySighting(LibraryEntry& e, const WorkspaceSighting& s) {
    e.id = s.id;
    e.title = s.title;
    e.headSequence = s.headSequence;
    e.versions = s.versions;
    e.branches = s.branches;
    e.lastCommit = s.lastCommit.ms > 0 ? std::optional<UtcTime>(s.lastCommit) : std::nullopt;
    e.interrupted = s.interrupted;
    e.interruptedReason = s.interruptedReason;
}

template <class T>
Result<T> schemaFail(const std::string& what) {
    return Result<T>::fail("ws.library.schema", "not a " + std::string(kLibrarySchema) + " document: " + what);
}

}  // namespace

std::string_view entryStateName(EntryState s) {
    switch (s) {
        case EntryState::Ok: return "ok";
        case EntryState::Missing: return "missing";
        case EntryState::Ambiguous: return "ambiguous";
    }
    return "ok";
}

std::string_view resolveKindName(ResolveKind k) {
    switch (k) {
        case ResolveKind::Found: return "found";
        case ResolveKind::Moved: return "moved";
        case ResolveKind::Ambiguous: return "ambiguous";
        case ResolveKind::Missing: return "missing";
        case ResolveKind::Unknown: return "unknown";
    }
    return "unknown";
}

const LibraryEntry* LibraryIndex::find(const WorkspaceId& id) const {
    for (const auto& e : entries)
        if (e.id == id) return &e;
    return nullptr;
}

Json libraryToJson(const LibraryIndex& idx) {
    Json j = Json::object();
    j["schema"] = kLibrarySchema;
    j["builtAt"] = formatUtc(idx.builtAt);
    Json es = Json::array();
    for (const auto& e : idx.entries) {
        Json x = Json::object();
        x["id"] = e.id.str();
        x["title"] = e.title;
        x["path"] = e.path;
        Json others = Json::array();
        for (const auto& p : e.otherPaths) others.push(p);
        x["otherPaths"] = others;
        x["state"] = std::string(entryStateName(e.state));
        x["headSequence"] = Json(e.headSequence);
        x["versions"] = Json(static_cast<std::uint64_t>(e.versions));
        x["branches"] = Json(static_cast<std::uint64_t>(e.branches));
        x["lastCommit"] = timeOrNull(e.lastCommit);
        x["lastOpened"] = timeOrNull(e.lastOpened);
        x["interrupted"] = e.interrupted;
        x["interruptedReason"] = e.interruptedReason;
        if (!e.locations.empty()) {  // MG-2214: optional; entries without it keep their exact bytes
            Json ls = Json::array();
            for (const auto& l : e.locations) {
                Json y = Json::object();
                y["path"] = l.path;
                y["headSequence"] = Json(l.headSequence);
                y["versions"] = Json(static_cast<std::uint64_t>(l.versions));
                y["branches"] = Json(static_cast<std::uint64_t>(l.branches));
                y["lastCommit"] = timeOrNull(l.lastCommit);
                y["interrupted"] = l.interrupted;
                y["interruptedReason"] = l.interruptedReason;
                ls.push(y);
            }
            x["locations"] = ls;
        }
        es.push(x);
    }
    j["entries"] = es;
    Json us = Json::array();
    for (const auto& u : idx.unreadable) {
        Json x = Json::object();
        x["path"] = u.path;
        x["error"] = u.error;
        us.push(x);
    }
    j["unreadable"] = us;
    return j;
}

Result<LibraryIndex> libraryFromJson(const Json& j) {
    using R = Result<LibraryIndex>;
    if (!j.isObject() || j["schema"].asString() != kLibrarySchema) return schemaFail<LibraryIndex>("schema");
    LibraryIndex idx;
    auto built = timeFrom(j["builtAt"]);
    if (!built) return schemaFail<LibraryIndex>("builtAt");
    idx.builtAt = *built;
    if (!j["entries"].isArray() || !j["unreadable"].isArray()) return schemaFail<LibraryIndex>("lists");
    std::set<std::string> seen;
    for (const auto& x : j["entries"].asArray()) {
        if (!x.isObject()) return schemaFail<LibraryIndex>("entry");
        LibraryEntry e;
        auto id = WorkspaceId::parse(x["id"].asString());
        if (!id.ok() || !seen.insert(x["id"].asString()).second) return schemaFail<LibraryIndex>("entry id");
        e.id = id.value();
        e.title = x["title"].asString();
        e.path = x["path"].asString();
        if (!x["otherPaths"].isArray()) return schemaFail<LibraryIndex>("otherPaths");
        for (const auto& p : x["otherPaths"].asArray()) e.otherPaths.push_back(p.asString());
        const std::string state = x["state"].asString();
        if (state == "ok") e.state = EntryState::Ok;
        else if (state == "missing") e.state = EntryState::Missing;
        else if (state == "ambiguous") e.state = EntryState::Ambiguous;
        else return schemaFail<LibraryIndex>("state");
        if (!x["headSequence"].isInt() || !x["versions"].isInt() || !x["branches"].isInt()) return schemaFail<LibraryIndex>("counts");
        e.headSequence = static_cast<std::uint64_t>(x["headSequence"].asInt());
        e.versions = static_cast<std::size_t>(x["versions"].asInt());
        e.branches = static_cast<std::size_t>(x["branches"].asInt());
        e.lastCommit = timeFrom(x["lastCommit"]);
        e.lastOpened = timeFrom(x["lastOpened"]);
        e.interrupted = x["interrupted"].asBool();
        e.interruptedReason = x["interruptedReason"].asString();
        if (x.contains("locations")) {
            if (!x["locations"].isArray()) return schemaFail<LibraryIndex>("locations");
            for (const auto& y : x["locations"].asArray()) {
                if (!y.isObject() || !y["path"].isString() || !y["headSequence"].isInt() || !y["versions"].isInt() ||
                    !y["branches"].isInt())
                    return schemaFail<LibraryIndex>("locations");
                LocationFacts l;
                l.path = y["path"].asString();
                l.headSequence = static_cast<std::uint64_t>(y["headSequence"].asInt());
                l.versions = static_cast<std::size_t>(y["versions"].asInt());
                l.branches = static_cast<std::size_t>(y["branches"].asInt());
                l.lastCommit = timeFrom(y["lastCommit"]);
                l.interrupted = y["interrupted"].asBool();
                l.interruptedReason = y["interruptedReason"].asString();
                e.locations.push_back(std::move(l));
            }
        }
        idx.entries.push_back(std::move(e));
    }
    for (const auto& x : j["unreadable"].asArray()) idx.unreadable.push_back({x["path"].asString(), x["error"].asString()});
    sortEntries(idx.entries);
    return R(std::move(idx));
}

Result<LibraryIndex> loadLibrary(const std::string& path) {
    using R = Result<LibraryIndex>;
    std::error_code ec;
    if (!std::filesystem::exists(pathFromUtf8(path), ec))
        return R::fail("ws.library.missing", "no library file yet; run library rebuild");
    auto text = readText(path, kMaxLibraryBytes);
    if (!text.ok()) return R::fail("ws.library.corrupt", "the library file cannot be read (" + text.error().message + "); run library rebuild");
    auto j = Json::parse(text.value());
    if (!j.ok()) return R::fail("ws.library.corrupt", "the library file is damaged; run library rebuild (songs are not affected)");
    auto idx = libraryFromJson(j.value());
    if (!idx.ok()) return R::fail("ws.library.corrupt", idx.error().message + "; run library rebuild (songs are not affected)");
    return idx;
}

Status saveLibrary(const std::string& path, const LibraryIndex& idx) {
    return writeTextAtomic(path, libraryToJson(idx).dump(1) + "\n", false);
}

Result<std::string> keepDamagedLibrary(const std::string& path, UtcTime now) {
    namespace fs = std::filesystem;
    using R = Result<std::string>;
    const std::string t = formatUtc(now);  // 2026-12-13T05:06:24.000Z
    const std::string base = path + ".damaged-" + t.substr(0, 4) + t.substr(5, 2) + t.substr(8, 2) + "-" + t.substr(11, 2) + t.substr(14, 2) +
                             t.substr(17, 2);
    const fs::path from = pathFromUtf8(path);
    for (int n = 1; n <= 99; ++n) {
        const std::string copy = n == 1 ? base : base + "-" + std::to_string(n);
        const fs::path to = pathFromUtf8(copy);
        std::error_code ec;
        if (fs::exists(to, ec)) continue;
        // Without an overwrite option the copy fails when the name is taken in the meantime.
        if (!fs::copy_file(from, to, fs::copy_options::none, ec) || ec) {
            if (ec == std::errc::file_exists) continue;
            return R::fail("ws.library.keep_failed", "the damaged library file could not be copied (" + ec.message() + "); it was not changed");
        }
        std::error_code fromError, toError;
        const auto wanted = fs::file_size(from, fromError), copied = fs::file_size(to, toError);
        if (!fromError && !toError && wanted == copied) return R(copy);
        fs::remove(to, ec);
        return R::fail("ws.library.keep_failed", "the copy of the damaged library file is not complete; the library file was not changed");
    }
    return R::fail("ws.library.keep_failed", "there are already 99 copies of this second; the library file was not changed");
}

LibraryIndex rebuildLibrary(const std::vector<WorkspaceSighting>& sightings, const std::vector<UnreadableLocation>& unreadable,
                            const std::optional<LibraryIndex>& previous, UtcTime now) {
    LibraryIndex idx;
    idx.builtAt = now;
    idx.unreadable = unreadable;
    std::map<std::string, std::vector<const WorkspaceSighting*>> byId;
    for (const auto& s : sightings) byId[s.id.str()].push_back(&s);
    for (const auto& [key, list] : byId) {
        // The sighting with the newest version supplies the data; every location is listed when there are several.
        const WorkspaceSighting* best = list.front();
        for (const auto* s : list)
            if (s->headSequence > best->headSequence) best = s;
        LibraryEntry e;
        applySighting(e, *best);
        std::set<std::string> paths;
        for (const auto* s : list) paths.insert(s->path);
        if (paths.size() == 1) {
            e.path = *paths.begin();
            e.state = EntryState::Ok;
        } else {
            e.state = EntryState::Ambiguous;
            e.otherPaths.assign(paths.begin(), paths.end());
            // MG-2214: keep each location's own facts (the newest sighting per path), sorted by path.
            std::map<std::string, const WorkspaceSighting*> perPath;
            for (const auto* s : list) {
                auto& slot = perPath[s->path];
                if (!slot || s->headSequence > slot->headSequence) slot = s;
            }
            for (const auto& [p, s] : perPath) {
                LocationFacts l;
                l.path = p;
                l.headSequence = s->headSequence;
                l.versions = s->versions;
                l.branches = s->branches;
                l.lastCommit = s->lastCommit.ms > 0 ? std::optional<UtcTime>(s->lastCommit) : std::nullopt;
                l.interrupted = s->interrupted;
                l.interruptedReason = s->interruptedReason;
                e.locations.push_back(std::move(l));
            }
        }
        if (previous)
            if (const auto* old = previous->find(e.id)) e.lastOpened = old->lastOpened;
        idx.entries.push_back(std::move(e));
    }
    if (previous) {
        for (const auto& old : previous->entries) {
            if (byId.count(old.id.str())) continue;
            LibraryEntry e = old;  // kept, with its last known data, until the musician forgets it
            e.state = EntryState::Missing;
            if (e.path.empty() && !e.otherPaths.empty()) e.path = e.otherPaths.front();
            e.otherPaths.clear();
            idx.entries.push_back(std::move(e));
        }
    }
    sortEntries(idx.entries);
    return idx;
}

LibraryResolution resolveWorkspace(LibraryIndex& idx, const WorkspaceId& id, const IdAtPath& idAtPath, const std::vector<WorkspaceSighting>& sightings) {
    LibraryResolution r;
    LibraryEntry* e = findMutable(idx, id);
    if (!e) {
        r.kind = ResolveKind::Unknown;
        r.message = "this song is not in the library; run library rebuild";
        return r;
    }
    if (!e->path.empty()) {
        const auto at = idAtPath(e->path);
        if (at && *at == id) {
            r.kind = ResolveKind::Found;
            r.path = e->path;
            e->state = EntryState::Ok;
            e->otherPaths.clear();
            e->locations.clear();
            r.message = "found at its remembered location";
            for (const auto& s : sightings)
                if (s.id == id && s.path != e->path && std::find(r.candidates.begin(), r.candidates.end(), s.path) == r.candidates.end())
                    r.candidates.push_back(s.path);  // copies elsewhere are listed, never chosen
            if (!r.candidates.empty()) r.message += "; " + std::to_string(r.candidates.size()) + " other copy(ies) of this song exist";
            return r;
        }
        if (at) r.oldPathRejected = true;  // another song now lives there: never opened in its place
    }
    std::set<std::string> found;
    for (const auto& s : sightings)
        if (s.id == id) found.insert(s.path);
    if (found.size() == 1) {
        r.kind = ResolveKind::Moved;
        r.path = *found.begin();
        e->path = r.path;
        e->state = EntryState::Ok;
        e->otherPaths.clear();
        e->locations.clear();
        for (const auto& s : sightings)
            if (s.id == id) applySighting(*e, s);
        r.message = "the song moved; the library now points to its new location";
    } else if (found.size() > 1) {
        r.kind = ResolveKind::Ambiguous;
        r.candidates.assign(found.begin(), found.end());
        r.message = "the same song exists in " + std::to_string(found.size()) +
                    " places (copies); choose one yourself, the library does not guess";
    } else {
        r.kind = ResolveKind::Missing;
        e->state = EntryState::Missing;
        r.message = "the song was not found under the given folders";
    }
    if (r.oldPathRejected) r.message += "; the remembered location now holds a different song and was not used";
    return r;
}

void recordOpened(LibraryIndex& idx, const WorkspaceSighting& s, UtcTime when) {
    LibraryEntry* e = findMutable(idx, s.id);
    if (!e) {
        idx.entries.push_back(LibraryEntry{});
        e = &idx.entries.back();
    }
    applySighting(*e, s);
    e->path = s.path;
    e->otherPaths.clear();
    e->locations.clear();
    e->state = EntryState::Ok;
    e->lastOpened = when;
    sortEntries(idx.entries);
}

std::vector<LibraryEntry> recentEntries(const LibraryIndex& idx, std::size_t limit) {
    std::vector<LibraryEntry> out;
    for (const auto& e : idx.entries)
        if (e.lastOpened) out.push_back(e);
    std::sort(out.begin(), out.end(), [](const LibraryEntry& a, const LibraryEntry& b) { return a.lastOpened->ms > b.lastOpened->ms; });
    if (out.size() > limit) out.resize(limit);
    return out;
}

bool forgetEntry(LibraryIndex& idx, const WorkspaceId& id) {
    const auto before = idx.entries.size();
    idx.entries.erase(std::remove_if(idx.entries.begin(), idx.entries.end(), [&](const LibraryEntry& e) { return e.id == id; }),
                      idx.entries.end());
    return idx.entries.size() != before;
}

SessionAttention sessionAttention(const SessionRecord& r) {
    std::size_t tasks = 0, proposals = 0;
    for (const auto& t : r.tasks)
        if (t.status == "queued" || t.status == "running" || t.status == "interrupted") ++tasks;
    for (const auto& p : r.proposals)
        if (p.status == "staged" || p.status == "restaged") ++proposals;
    SessionAttention a;
    a.needed = tasks > 0 || proposals > 0;
    if (a.needed)
        a.reason = "composer session unfinished: " + std::to_string(tasks) + " task(s) not finished, " + std::to_string(proposals) +
                   " proposal(s) waiting for a decision";
    return a;
}

Result<WorkspaceSighting> sightWorkspace(WorkspaceService& svc, std::string path) {
    WorkspaceSighting s;
    s.path = std::move(path);
    s.id = svc.info().id;
    s.title = svc.info().title;
    auto branches = svc.branches();
    if (!branches.ok()) return branches.error();
    s.branches = branches->size();
    std::set<std::string> versions;
    for (const auto& b : branches.value()) {
        if (!b.head) continue;
        auto h = svc.history(b.id.str(), kMaxHistoryLimit);
        if (!h.ok()) return h.error();
        for (const auto& r : h.value()) {
            versions.insert(r.record.id.str());
            s.headSequence = std::max(s.headSequence, r.record.sequence);
            if (r.record.createdAt > s.lastCommit) s.lastCommit = r.record.createdAt;
        }
    }
    s.versions = versions.size();
    auto drafts = latestDrafts(svc, "main");
    if (drafts.ok()) {
        if (auto text = drafts->get(kSessionDraftKey)) {
            auto rec = parseSessionRecord(*text);
            if (rec.ok()) {
                const auto a = sessionAttention(rec.value());
                s.interrupted = a.needed;
                s.interruptedReason = a.reason;
            }
        }
    }
    return s;
}

}  // namespace mg::ws
