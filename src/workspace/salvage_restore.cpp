// MG-1641: salvage restore (see include/midigenesis/workspace/salvage_restore.h). Qt-free.
#include "midigenesis/workspace/salvage_restore.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <random>
#include <set>
#include <system_error>
#include <utility>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/storage_budget.h"

namespace mg::ws {

namespace fs = std::filesystem;

namespace {

bool manifestNamesOtherFile(const fs::path& db) {
    std::error_code ec;
    const fs::path manifest = db.parent_path() / kBackupManifestFile;
    if (!fs::is_regular_file(manifest, ec)) return false;
    std::ifstream in(manifest, std::ios::binary);
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto m = manifestFromJson(text);
    if (!m.ok()) return false;
    auto h = sha256File(pathToUtf8(db));
    return h.ok() && h->first != m->fileSha256;
}

constexpr std::size_t kLikelyGap = 16;  // so many numbers in a row can be free in a song of any size
constexpr std::size_t kItemsBytes = 12000;  // of one event; the store takes 16 KiB for the whole payload

Json item(const char* kind) {
    Json e = Json::object();
    e["kind"] = Json(kind);
    return e;
}

// Everything the report lists, one entry each: ids, numbers, codes and branch names.
std::vector<Json> reportItems(const SalvageReport& r) {
    std::vector<Json> out;
    for (const auto& l : r.lostVersions) {
        Json e = item("lost");
        e["id"] = l.sourceId;
        e["sequence"] = Json(l.sequence);
        e["branch"] = l.branch;
        e["created"] = Json(l.createdAt.ms);
        e["code"] = l.code;
        out.push_back(std::move(e));
    }
    for (const auto& v : r.sameAsBefore) {
        Json e = item("same");
        e["id"] = v.sourceId;
        e["sequence"] = Json(v.sequence);
        e["branch"] = v.branch;
        e["equals"] = v.equals;
        out.push_back(std::move(e));
    }
    for (const auto& f : r.reforks) {
        Json e = item("refork");
        e["branch"] = f.branch;
        e["source_fork"] = f.sourceFork;
        e["used_instead"] = f.usedInstead;
        out.push_back(std::move(e));
    }
    for (const auto& id : r.droppedMergeParents) {
        Json e = item("merge");
        e["id"] = id;
        out.push_back(std::move(e));
    }
    for (const auto& name : r.notCarried) {
        Json e = item("not_carried");
        e["name"] = name;
        out.push_back(std::move(e));
    }
    return out;
}

Status storeReport(WorkspaceStore& store, const SalvageReport& r, UtcTime at) {
    std::vector<Json> parts{Json::array()};
    std::size_t bytes = 0;
    for (Json& e : reportItems(r)) {
        const std::size_t size = e.dump().size() + 1;
        if (bytes > 0 && bytes + size > kItemsBytes) {
            parts.push_back(Json::array());
            bytes = 0;
        }
        bytes += size;
        parts.back().push(std::move(e));
    }
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    for (std::size_t i = 0; i < parts.size(); ++i) {
        Json p = Json::object();
        p["actor"] = Json("user");
        p["part"] = Json(static_cast<std::uint64_t>(i + 1));
        p["parts"] = Json(static_cast<std::uint64_t>(parts.size()));
        p["source"] = r.sourceWorkspace;
        p["total"] = Json(static_cast<std::uint64_t>(r.total));
        p["saved"] = Json(static_cast<std::uint64_t>(r.saved));
        p["lost"] = Json(static_cast<std::uint64_t>(r.lost));
        p["fingerprint_mismatch"] = Json(r.fingerprintMismatch);
        p["partly_read"] = Json(r.partlyRead);
        p["more_may_be_missing"] = Json(r.moreMayBeMissing);
        p["items"] = std::move(parts[i]);
        auto id = processIdGenerator().next<IdKind::Event>();
        if (!id.ok()) return id.error();
        if (auto s = tx.value()->appendEvent({id.value(), kSalvagedEventKind, r.newWorkspace, p.dump(), at}); !s.ok()) return s;
    }
    return tx.value()->commit();
}

struct SourceVersions {
    std::vector<RevisionRecord> records;        // the stored ones, ascending sequence
    std::vector<LostVersion> gone;              // without a row or with one that can't be read; `branch` holds the branch id
    std::map<std::string, std::string> before;  // a version -> the version before it, where its commit record says so
    std::vector<BranchRecord> branches;
    bool partlyRead = false, moreMayBeMissing = false;  // as in SalvageReport
};

// What the history says about the versions, from the records that can be read.
struct VersionRecords {
    std::map<std::string, LostVersion> commits;                       // number, branch and time, as far as the record tells
    std::map<std::string, std::vector<std::string>> madeFrom;         // a commit's versions before it, the one it was made on first
    std::set<std::string> named;                                      // by a name, a checkpoint, a new branch or a promotion
    std::set<std::string> removed;                                    // by a recorded cleanup
    std::set<std::uint64_t> removedNumbers;
    bool damaged = false;          // a record can't be read
    bool cleanupUnknown = false;   // one of a cleanup is among them, or may be
};

VersionRecords versionRecords(const ReadableHistory& history) {
    VersionRecords out;
    out.cleanupUnknown = !history.recordsToEnd;
    for (const auto& e : history.records) {
        const bool commit = e.kind == "revision.committed", created = e.kind == "workspace.created", cleanup = e.kind == kHistoryCleanupEvent;
        const char* field = e.kind == "branch.created" ? "from" : e.kind == "checkpoint.created" || e.kind == "version.named" ? "revision" : nullptr;
        if (e.kind == kCandidatePromotedEvent) out.named.insert(e.subject);
        if (!commit && !created && !cleanup && !field) continue;
        const auto p = Json::parse(e.payload);
        if (!p.ok() || !p->isObject() || (cleanup && !p.value()["revisions"].isArray())) {
            out.damaged = true;
            out.cleanupUnknown = out.cleanupUnknown || cleanup;
            if (commit && !e.subject.empty()) out.commits.emplace(e.subject, LostVersion{e.subject, 0, {}, e.createdAt, kMissingVersionCode});
            continue;
        }
        const Json& j = p.value();
        if (field) {
            if (j[field].isString()) out.named.insert(j[field].asString());
            continue;
        }
        if (cleanup) {
            for (const Json& r : j["revisions"].asArray()) {
                if (!r["id"].isString() || !r["sequence"].isInt()) out.damaged = out.cleanupUnknown = true;
                if (r["id"].isString()) out.removed.insert(r["id"].asString());
                if (r["sequence"].isInt() && r["sequence"].asInt() > 0) out.removedNumbers.insert(static_cast<std::uint64_t>(r["sequence"].asInt()));
            }
            continue;
        }
        const std::string id = j["revision"].isString() ? j["revision"].asString() : e.subject;
        if (id.empty()) continue;
        LostVersion v{id, 0, {}, e.createdAt, kMissingVersionCode};
        v.sequence = created ? 1 : j["sequence"].isInt() && j["sequence"].asInt() > 0 ? static_cast<std::uint64_t>(j["sequence"].asInt()) : 0;
        if (j["branch"].isString()) v.branch = j["branch"].asString();
        out.commits.insert_or_assign(id, std::move(v));
        auto& from = out.madeFrom[id];
        if (j["base_revision"].isString()) from.push_back(j["base_revision"].asString());
        if (j["merge_parents"].isArray())
            for (const Json& m : j["merge_parents"].asArray())
                if (m.isString()) from.push_back(m.asString());
    }
    return out;
}

// Every version the song holds or shows to have held. One damaged row or record costs only what it alone would tell.
Result<SourceVersions> sourceVersions(StoreReader& rd) {
    auto history = rd.readableHistory();
    if (!history.ok()) return history.error();
    SourceVersions out;
    out.branches = std::move(history->branches);
    const VersionRecords told = versionRecords(history.value());
    bool whole = history->whole && !told.damaged;
    std::map<std::string, ReadableHistory::VersionRow> stored;
    std::uint64_t highest = 0;
    for (auto& r : history->versions) {
        if (RevisionId::parse(r.id).ok()) {
            stored.emplace(r.id, r);
        } else {  // whatever else names the version doesn't find this row any more; its number still counts
            whole = false;
            highest = std::max(highest, r.sequence);
        }
    }
    // Read each version that anything names, as the list of rows may have broken off.
    std::map<std::string, RevisionRecord> rows;
    std::map<std::string, std::string> unread;  // id -> code
    std::set<std::string> asked;
    std::vector<std::string> ask;
    const auto also = [&](const std::string& id) {
        if (asked.insert(id).second) ask.push_back(id);
    };
    for (const auto& [id, r] : stored) also(id);
    for (const auto& [id, c] : told.commits) also(id);
    for (const auto& [id, from] : told.madeFrom)
        for (const auto& f : from) also(f);
    for (const auto& id : told.named) also(id);
    for (const auto& id : history->mentions) also(id.str());
    for (const auto& b : out.branches) {
        if (b.head) also(b.head->str());
        if (b.forkedFrom) also(b.forkedFrom->str());
    }
    while (!ask.empty()) {
        const auto id = RevisionId::parse(ask.back());
        ask.pop_back();
        if (!id.ok()) continue;
        auto r = rd.readableRevision(id.value(), whole);
        if (!r.ok()) {
            unread.emplace(id->str(), r.error().code);
        } else if (r.value()) {
            for (const auto& p : r.value()->parents) also(p.str());
            rows.emplace(id->str(), std::move(*r.value()));
        }
    }
    // A number that the row and the record tell differently is damaged in one of them. The smaller one above the version it was made
    // from is taken, so that no number claims versions that never were.
    std::set<std::uint64_t> used = told.removedNumbers;
    std::map<std::string, std::uint64_t> numbers;
    for (const auto& [id, r] : rows) {
        std::uint64_t n = r.sequence, over = 0;
        used.insert(n);
        if (const auto p = r.parents.empty() ? rows.end() : rows.find(r.parents.front().str()); p != rows.end()) over = p->second.sequence;
        if (const auto c = told.commits.find(id); c != told.commits.end() && c->second.sequence != 0 && c->second.sequence != n) {
            whole = false;
            used.insert(c->second.sequence);
            if (c->second.sequence > over && (n <= over || c->second.sequence < n)) n = c->second.sequence;
        }
        numbers[id] = n;
        highest = std::max(highest, n);
    }
    for (auto& [id, n] : numbers) rows.at(id).sequence = n;

    std::map<std::string, LostVersion> gone;
    std::map<std::string, std::uint64_t> below;  // a version's number is below that of each version made from it
    const auto lost = [&](const std::string& id, std::uint64_t by = 0, const std::string& branch = {}) {
        if (rows.count(id) || told.removed.count(id) || !RevisionId::parse(id).ok()) return;
        const auto [at, isNew] = gone.try_emplace(id, LostVersion{id, 0, {}, {}, kMissingVersionCode});
        LostVersion& v = at->second;
        if (isNew) {
            if (const auto c = told.commits.find(id); c != told.commits.end()) v = c->second;
            if (const auto r = stored.find(id); r != stored.end()) {
                if (r->second.sequence != 0 && (v.sequence == 0 || r->second.sequence < v.sequence)) v.sequence = r->second.sequence;
                if (v.branch.empty()) v.branch = r->second.branch;
                if (v.createdAt.ms == 0) v.createdAt = r->second.createdAt;
            }
            if (const auto u = unread.find(id); u != unread.end()) v.code = u->second;
        }
        if (v.branch.empty()) v.branch = branch;
        if (by == 0) return;
        const auto b = below.try_emplace(id, by).first;
        b->second = std::min(b->second, by);
    };
    for (const auto& [id, code] : unread) lost(id);
    for (const auto& [id, r] : rows)
        for (const auto& p : r.parents) lost(p.str(), r.sequence);
    for (const auto& b : out.branches) {
        if (b.head) lost(b.head->str(), 0, b.id.str());
        if (b.forkedFrom) lost(b.forkedFrom->str());
    }
    for (const auto& id : history->mentions) lost(id.str());
    if (!told.cleanupUnknown) {  // else a version that only the history names may be one that the person removed
        for (const auto& [id, c] : told.commits) lost(id);
        for (const auto& [id, from] : told.madeFrom) {
            const auto c = told.commits.find(id);
            const auto r = rows.find(id);
            for (const auto& f : from) lost(f, r != rows.end() ? r->second.sequence : c != told.commits.end() ? c->second.sequence : 0);
        }
        for (const auto& id : told.named) lost(id);
    }
    for (const auto& [id, from] : told.madeFrom)
        if (!from.empty()) out.before[id] = from.front();
    // Free numbers: each belonged to a version, unless a cleanup removed it. A gap far larger than the song is a damaged number.
    std::size_t unnumbered = 0;
    for (const auto& [id, v] : gone) {
        if (v.sequence == 0) ++unnumbered;
        if (v.sequence == 0 && !below.count(id)) out.moreMayBeMissing = true;  // how many versions came after the known ones?
        used.insert(v.sequence);
        highest = std::max(highest, v.sequence);
    }
    used.insert(highest + 1);
    std::set<std::uint64_t> free;
    std::uint64_t next = 1;
    for (const std::uint64_t s : used) {
        if (s > highest + 1) break;
        if (s > next && s - next > rows.size() + gone.size() + kLikelyGap) {
            out.moreMayBeMissing = true;
            break;
        }
        for (; next < s; ++next) free.insert(next);
        next = std::max(next, s + 1);
    }
    if (told.cleanupUnknown && !free.empty()) {
        out.moreMayBeMissing = true;
        free.clear();
    }
    // A gone version has a free number when only one can be its own.
    for (bool found = true; found;) {
        found = false;
        for (auto& [id, v] : gone) {
            const auto limit = below.find(id);
            if (v.sequence != 0 || limit == below.end() || free.empty() || *free.begin() >= limit->second) continue;
            if (const auto second = std::next(free.begin()); second != free.end() && *second < limit->second) continue;
            v.sequence = *free.begin();
            free.erase(free.begin());
            --unnumbered;
            found = true;
        }
    }
    for (auto& [id, v] : gone) out.gone.push_back(std::move(v));
    // The numbers left may be those of the versions without one, so only what goes beyond them is counted as well.
    std::size_t extra = free.size() > unnumbered ? free.size() - unnumbered : 0;
    for (const std::uint64_t s : free) {
        if (extra == 0) break;
        out.gone.push_back({{}, unnumbered == 0 ? s : 0, {}, {}, kMissingVersionCode});
        --extra;
    }
    out.partlyRead = !whole;
    for (auto& [id, r] : rows) out.records.push_back(std::move(r));
    std::sort(out.records.begin(), out.records.end(), [](const RevisionRecord& a, const RevisionRecord& b) {
        return a.sequence != b.sequence ? a.sequence < b.sequence : a.id < b.id;
    });
    return out;
}

std::uint64_t number(const Json& j) { return static_cast<std::uint64_t>(j.asInt()); }

}  // namespace

struct SalvageStep {
    static Result<CommitResult> store(WorkspaceService& song, const ChangeRequest& version, const Actor& person) {
        return song.commitStoredCopy(version, person);
    }
    static Result<RevisionEnvelope> content(StoreReader& reader, const RevisionRecord& version) { return WorkspaceService::envelopeAt(reader, version); }
};

Result<std::optional<SalvageReport>> storedSalvageReport(StoreReader& reader) {
    using R = Result<std::optional<SalvageReport>>;
    auto w = reader.workspace();
    if (!w.ok()) return w.error();
    if (!w.value()) return std::optional<SalvageReport>();
    auto events = reader.eventsFor(w.value()->id.str());
    if (!events.ok()) return events.error();
    SalvageReport r;
    std::uint64_t seen = 0, parts = 0;
    for (const auto& ev : events.value()) {
        if (ev.kind != kSalvagedEventKind) continue;
        auto p = Json::parse(ev.payload);
        if (!p.ok() || !p.value()["items"].isArray() || number(p.value()["part"]) != ++seen)
            return R::fail("ws.salvage.record", "the record of the salvage cannot be read");
        const Json& j = p.value();
        parts = number(j["parts"]);
        r.sourceWorkspace = j["source"].asString();
        r.newWorkspace = w.value()->id.str();
        r.total = static_cast<std::size_t>(number(j["total"]));
        r.saved = static_cast<std::size_t>(number(j["saved"]));
        r.lost = static_cast<std::size_t>(number(j["lost"]));
        r.fingerprintMismatch = j["fingerprint_mismatch"].asBool();
        r.partlyRead = j["partly_read"].asBool();
        r.moreMayBeMissing = j["more_may_be_missing"].asBool();
        for (const Json& e : j["items"].asArray()) {
            const std::string kind = e["kind"].asString();
            if (kind == "lost")
                r.lostVersions.push_back({e["id"].asString(), number(e["sequence"]), e["branch"].asString(), UtcTime{e["created"].asInt()}, e["code"].asString()});
            else if (kind == "same") r.sameAsBefore.push_back({e["id"].asString(), number(e["sequence"]), e["branch"].asString(), e["equals"].asString()});
            else if (kind == "refork") r.reforks.push_back({e["branch"].asString(), e["source_fork"].asString(), e["used_instead"].asString()});
            else if (kind == "merge") r.droppedMergeParents.push_back(e["id"].asString());
            else if (kind == "not_carried") r.notCarried.push_back(e["name"].asString());
        }
    }
    if (seen == 0) return std::optional<SalvageReport>();
    // A list that lost an entry must not read as the whole one.
    if (r.saved + r.sameAsBefore.size() + r.lost != r.total || r.lost != r.lostVersions.size() || seen != parts) return R::fail("ws.salvage.record", "the record of the salvage is not complete");
    return std::optional<SalvageReport>(std::move(r));
}

Result<SalvageReport> salvageAsNewWorkspace(const std::string& sourceDatabase, const std::string& targetDirectory, const std::string& databaseFileName,
                                            const StoreOpener& open, std::optional<UtcTime> now) {
    using R = Result<SalvageReport>;
    if (!open) return R::fail("ws.restore.target", "no store opener");
    if (databaseFileName.empty() || databaseFileName.find_first_of("/\\:") != std::string::npos)
        return R::fail("ws.restore.target", "the database name is not valid");
    std::error_code ec;
    if (auto st = checkRestoreTarget(pathToUtf8(fs::absolute(pathFromUtf8(sourceDatabase), ec).parent_path()), targetDirectory); !st.ok()) return st.error();
    const fs::path target = pathFromUtf8(targetDirectory).lexically_normal();
    const std::string name = pathToUtf8(target.filename());
    const fs::path parent = target.parent_path();
    if (!parent.empty() && !fs::is_directory(parent, ec)) return R::fail("ws.restore.target", "the target's parent folder does not exist");

    SalvageReport report;
    report.notCarried = {"sessions", "proposals", "named versions", "checkpoints"};
    report.fingerprintMismatch = manifestNamesOtherFile(pathFromUtf8(sourceDatabase));
    auto source = open(sourceDatabase, true);
    if (!source.ok()) return R::fail("ws.salvage.open", "the damaged song does not open (" + source.error().code + ")");
    auto src = WorkspaceService::open(*source.value());
    if (!src.ok()) return R::fail("ws.salvage.open", "the damaged song does not open as a song (" + src.error().code + ")");
    std::string title = "Salvaged song";
    {
        auto rd = source.value()->read();
        if (!rd.ok()) return rd.error();
        auto w = rd.value()->workspace();
        if (w.ok() && w.value()) {
            report.sourceWorkspace = w.value()->id.str();
            title = w.value()->title;
        }
    }
    auto damaged = source.value()->read();
    if (!damaged.ok()) return damaged.error();
    auto found = sourceVersions(*damaged.value());
    if (!found.ok()) return R::fail("ws.salvage.open", "the versions of the damaged song cannot be listed (" + found.error().code + ")");
    const SourceVersions versions = std::move(found).take();
    report.partlyRead = versions.partlyRead;
    report.moreMayBeMissing = versions.moreMayBeMissing;
    std::map<std::string, std::string> branchName;  // branch id -> name
    for (const auto& b : versions.branches) branchName[b.id.str()] = b.name;
    const std::vector<RevisionRecord>& records = versions.records;  // ascending sequence
    std::map<std::string, const RevisionRecord*> byId;
    std::map<std::string, RevisionEnvelope> intact;
    const auto lose = [&](const RevisionRecord& r, const std::string& code) {
        const auto b = branchName.find(r.branch.str());
        report.lostVersions.push_back({r.id.str(), r.sequence, b != branchName.end() ? b->second : r.branch.str(), r.createdAt, code});
    };
    for (const auto& r : records) {
        byId[r.id.str()] = &r;
        auto content = SalvageStep::content(*damaged.value(), r);
        if (content.ok()) intact.emplace(r.id.str(), std::move(content).take());
        else lose(r, content.error().code);
    }
    for (LostVersion v : versions.gone) {
        const auto b = branchName.find(v.branch);
        v.branch = b != branchName.end() ? b->second : std::string();
        report.lostVersions.push_back(std::move(v));
    }
    report.total = records.size() + versions.gone.size();
    if (intact.empty()) return R::fail("ws.salvage.nothing", "no version of the song can be read; nothing was made");

    std::random_device rnd;
    char suffix[16];
    std::snprintf(suffix, sizeof(suffix), "-%08x", static_cast<unsigned>(rnd()));
    const fs::path staging = (parent.empty() ? fs::path(".") : parent) / pathFromUtf8(".salvaging-" + name + suffix);
    if (!fs::create_directory(staging, ec) || ec) return R::fail("ws.restore.io", "the salvage staging folder cannot be created");

    auto run = [&]() -> Status {
        auto store = open(pathToUtf8(staging / pathFromUtf8(databaseFileName)), false);
        if (!store.ok()) return store.error();
        auto dst = WorkspaceService::create(*store.value(), title);
        if (!dst.ok()) return dst.error();
        const Actor actor = Actor::user();          // the person's salvage
        std::map<std::string, std::string> copyOf;  // source version id -> new version id
        std::map<std::string, std::string> sourceOf;  // new version id -> the source version stored there
        auto start = dst->snapshot("main");
        if (!start.ok()) return start.error();
        const std::string emptyStart = start->revision.id.str();
        // The kept versions of one branch, stored in sequence order on `into`.
        auto carry = [&](const std::string& sourceBranchId, const std::string& into) -> Status {
            for (const auto& r : records) {
                const std::string id = r.id.str();
                if (r.branch.str() != sourceBranchId || !intact.count(id)) continue;
                auto head = dst->snapshot(into);
                if (!head.ok()) return head.error();
                const std::string before = head->revision.id.str();
                if (head->revision.envelopeHash == r.envelopeHash) {  // notes, locks, plan and constraints are equal
                    copyOf[id] = before;
                    // The first version of the new song is the copy of the first one that equals it.
                    if (sourceOf.emplace(before, id).second) ++report.saved;
                    else report.sameAsBefore.push_back({id, r.sequence, into, sourceOf.at(before)});
                } else {
                    ChangeRequest req;
                    req.branch = into;
                    req.baseToken = head->token.str();
                    req.proposed = intact.at(id);
                    req.kind = ChangeKind::Restore;
                    req.reason = "Salvaged version #" + std::to_string(r.sequence) + " (" + id + ")";
                    auto c = SalvageStep::store(dst.value(), req, actor);
                    if (!c.ok() && c.error().code.rfind("ws.store.", 0) == 0) return c.error();  // the storage fails, not this version
                    if (!c.ok()) {
                        lose(r, c.error().code);
                        continue;
                    }
                    copyOf[id] = c->revision.str();
                    sourceOf[c->revision.str()] = id;
                    ++report.saved;
                }
                if (r.parents.size() > 1) report.droppedMergeParents.push_back(id);
            }
            return okStatus();
        };
        // main first, then the other branches by the sequence of their fork point.
        std::vector<const BranchRecord*> order;
        const BranchRecord* mainBranch = nullptr;
        for (const auto& b : versions.branches) {
            if (b.kind == BranchKind::Main) mainBranch = &b;
            else order.push_back(&b);
        }
        auto forkSeq = [&](const BranchRecord* b) -> std::uint64_t {
            if (!b->forkedFrom || !byId.count(b->forkedFrom->str())) return 0;
            return byId.at(b->forkedFrom->str())->sequence;
        };
        std::stable_sort(order.begin(), order.end(), [&](const BranchRecord* a, const BranchRecord* b) { return forkSeq(a) < forkSeq(b); });
        if (mainBranch)
            if (auto s = carry(mainBranch->id.str(), "main"); !s.ok()) return s;
        for (const BranchRecord* b : order) {
            // The fork point, or the nearest intact first-parent ancestor that has a copy.
            std::string fork = b->forkedFrom ? b->forkedFrom->str() : std::string();
            std::string used = fork;
            std::set<std::string> passed;  // damaged records can lead in a circle
            while (!used.empty() && !copyOf.count(used)) {
                if (!passed.insert(used).second) {
                    used.clear();
                    break;
                }
                const auto it = byId.find(used);
                const auto recorded = versions.before.find(used);  // the row is gone, the commit record isn't
                if (it != byId.end()) used = it->second->parents.empty() ? std::string() : it->second->parents.front().str();
                else used = recorded != versions.before.end() ? recorded->second : std::string();
            }
            // Nothing before the fork is left: the branch starts from the empty first version, and the report says so.
            if (used.empty() || used != fork) report.reforks.push_back({b->name, fork, used});
            auto made = dst->createBranch(b->name, b->kind, used.empty() ? emptyStart : copyOf.at(used), actor);
            if (!made.ok()) return made.error();
            if (auto s = carry(b->id.str(), b->name); !s.ok()) return s;
        }
        for (const auto& r : records)  // a version of a branch that has no record is not hidden either
            if (intact.count(r.id.str()) && !branchName.count(r.branch.str())) lose(r, "ws.service.branch");
        const auto bySequence = [](const auto& a, const auto& b) { return a.sequence < b.sequence; };
        std::sort(report.lostVersions.begin(), report.lostVersions.end(), bySequence);
        std::sort(report.sameAsBefore.begin(), report.sameAsBefore.end(), bySequence);
        report.lost = report.lostVersions.size();
        if (report.saved == 0) return Status::fail("ws.salvage.nothing", "no version of the song can be stored; nothing was made");
        {
            auto rd = store.value()->read();
            if (!rd.ok()) return rd.error();
            auto w = rd.value()->workspace();
            if (!w.ok()) return w.error();
            if (w.value()) report.newWorkspace = w.value()->id.str();
        }
        return storeReport(*store.value(), report, now.value_or(utcNow()));
    };
    if (auto s = run(); !s.ok()) {
        fs::remove_all(staging, ec);
        return s.error();
    }
    fs::rename(staging, target, ec);
    if (ec) {
        fs::remove_all(staging, ec);
        return R::fail("ws.restore.io", "the salvaged song could not be published");
    }
    return report;
}

}  // namespace mg::ws
