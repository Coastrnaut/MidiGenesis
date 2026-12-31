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

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace/revision_graph.h"
#include "midigenesis/workspace/service.h"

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
        p["items"] = std::move(parts[i]);
        auto id = processIdGenerator().next<IdKind::Event>();
        if (!id.ok()) return id.error();
        if (auto s = tx.value()->appendEvent({id.value(), kSalvagedEventKind, r.newWorkspace, p.dump(), at}); !s.ok()) return s;
    }
    return tx.value()->commit();
}

std::uint64_t number(const Json& j) { return static_cast<std::uint64_t>(j.asInt()); }

}  // namespace

struct SalvageStep {
    static Result<CommitResult> store(WorkspaceService& song, const ChangeRequest& version, const Actor& person) {
        return song.commitStoredCopy(version, person);
    }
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
    auto graph = src->graph();
    if (!graph.ok()) return R::fail("ws.salvage.open", "the versions of the damaged song cannot be read (" + graph.error().code + ")");
    auto branches = src->branches();
    if (!branches.ok()) return branches.error();
    std::map<std::string, std::string> branchName;  // branch id -> name
    for (const auto& b : branches.value()) branchName[b.id.str()] = b.name;
    const std::vector<RevisionRecord> records = graph->records();  // ascending sequence
    std::map<std::string, const RevisionRecord*> byId;
    std::map<std::string, RevisionEnvelope> intact;
    const auto lose = [&](const RevisionRecord& r, const std::string& code) {
        const auto b = branchName.find(r.branch.str());
        report.lostVersions.push_back({r.id.str(), r.sequence, b != branchName.end() ? b->second : r.branch.str(), r.createdAt, code});
    };
    for (const auto& r : records) {
        byId[r.id.str()] = &r;
        auto snap = src->snapshotAt(r.id.str());
        if (snap.ok()) {
            intact.emplace(r.id.str(), snap->envelope);
        } else {
            lose(r, snap.error().code);
        }
    }
    report.total = records.size();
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
        for (const auto& b : branches.value()) {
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
            while (!used.empty() && !copyOf.count(used)) {
                auto it = byId.find(used);
                used = it != byId.end() && !it->second->parents.empty() ? it->second->parents.front().str() : std::string();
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
