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
#include "midigenesis/workspace/lock_rule.h"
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

}  // namespace

Result<SalvageReport> salvageAsNewWorkspace(const std::string& sourceDatabase, const std::string& targetDirectory, const std::string& databaseFileName,
                                            const StoreOpener& open, std::optional<UtcTime> now) {
    using R = Result<SalvageReport>;
    if (!open) return R::fail("ws.restore.target", "no store opener");
    if (targetDirectory.empty() || databaseFileName.empty() || databaseFileName.find_first_of("/\\:") != std::string::npos)
        return R::fail("ws.restore.target", "the target folder or database name is not valid");
    const fs::path target = pathFromUtf8(targetDirectory).lexically_normal();
    std::error_code ec;
    if (fs::exists(target, ec) || fs::is_symlink(target, ec))
        return R::fail("ws.restore.exists", "the target folder already exists; a salvage never overwrites anything");
    const std::string name = pathToUtf8(target.filename());
    if (name.empty() || name.front() == '.') return R::fail("ws.restore.target", "the target folder name is not valid");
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
    for (const auto& r : records) {
        byId[r.id.str()] = &r;
        auto snap = src->snapshotAt(r.id.str());
        if (snap.ok()) {
            intact.emplace(r.id.str(), snap->envelope);
        } else {
            report.lostVersions.push_back({r.id.str(), r.sequence, branchName.count(r.branch.str()) ? branchName[r.branch.str()] : r.branch.str(), r.createdAt,
                                           snap.error().code});
        }
    }
    report.total = records.size();
    report.lost = report.lostVersions.size();
    report.saved = report.total - report.lost;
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
        const Actor actor = Actor::cli(true, CliDriver::Person);  // the person's salvage; locks are copied as stored
        std::map<std::string, std::string> copyOf;                 // source version id -> new version id
        // The kept versions of one branch, committed in sequence order onto `into`.
        auto carry = [&](const std::string& sourceBranchId, const std::string& into) -> Status {
            for (const auto& r : records) {
                if (r.branch.str() != sourceBranchId || !intact.count(r.id.str())) continue;
                if (r.parents.size() > 1) report.droppedMergeParents.push_back(r.id.str());
                auto head = dst->snapshot(into);
                if (!head.ok()) return head.error();
                const RevisionEnvelope& env = intact.at(r.id.str());
                if (head->revision.envelopeHash == r.envelopeHash || head->revision.scoreHash == r.scoreHash) {
                    // The same content as the branch's start (the creation version, or the fork point): its copy.
                    if (!copyOf.count(r.id.str())) copyOf[r.id.str()] = head->revision.id.str();
                    continue;
                }
                ChangeRequest req;
                req.branch = into;
                req.baseToken = head->token.str();
                req.proposed = env;
                // A version that set or cleared a lock is carried as a lock change, as it was made.
                req.kind = lockDelta(head->envelope.score, env.score).changed() ? ChangeKind::LockChange : ChangeKind::ManualEdit;
                req.reason = "Salvaged version #" + std::to_string(r.sequence) + " (" + r.id.str() + ")";
                auto c = dst->commit(req, actor);
                if (!c.ok()) return c.error();
                copyOf[r.id.str()] = c->revision.str();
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
            if (used.empty()) continue;  // nothing of this branch's history is left to start from
            if (used != fork) report.reforks.push_back({b->name, fork, used});
            auto made = dst->createBranch(b->name, b->kind, copyOf.at(used), actor);
            if (!made.ok()) return made.error();
            if (auto s = carry(b->id.str(), b->name); !s.ok()) return s;
        }
        // The event: ids and numbers only.
        auto rd = store.value()->read();
        if (!rd.ok()) return rd.error();
        auto w = rd.value()->workspace();
        if (!w.ok()) return w.error();
        if (w.value()) report.newWorkspace = w.value()->id.str();
        rd.value().reset();
        Json payload = Json::object();
        payload["actor"] = Json("user");
        payload["source"] = report.sourceWorkspace;
        payload["total"] = Json(static_cast<std::uint64_t>(report.total));
        payload["saved"] = Json(static_cast<std::uint64_t>(report.saved));
        payload["lost"] = Json(static_cast<std::uint64_t>(report.lost));
        Json lost = Json::array();
        for (const auto& l : report.lostVersions) {
            Json e = Json::object();
            e["id"] = l.sourceId;
            e["sequence"] = Json(static_cast<std::uint64_t>(l.sequence));
            e["branch"] = l.branch;
            e["code"] = l.code;
            lost.push(e);
        }
        payload["lostVersions"] = lost;
        Json reforks = Json::array();
        for (const auto& r : report.reforks) {
            Json e = Json::object();
            e["branch"] = r.branch;
            e["sourceFork"] = r.sourceFork;
            e["usedInstead"] = r.usedInstead;
            reforks.push(e);
        }
        payload["reforks"] = reforks;
        auto evt = processIdGenerator().next<IdKind::Event>();
        if (!evt.ok()) return evt.error();
        auto tx = store.value()->write();
        if (!tx.ok()) return tx.error();
        EventRecord ev{evt.value(), kSalvagedEventKind, report.newWorkspace.empty() ? std::optional<std::string>() : report.newWorkspace, payload.dump(),
                       now.value_or(utcNow())};
        if (auto s = tx.value()->appendEvent(ev); !s.ok()) return s;
        return tx.value()->commit();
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
