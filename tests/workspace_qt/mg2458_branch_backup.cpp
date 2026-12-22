// MG-2458 (extends MG-348): scheduled backups keep an unpromoted edit branch, and restoring a snapshot keeps the live edit,
// on real SQLite workspace files.
// ac01: three due ticks (1 h apart) after an edit on the draft branch "idea" each write a backup listing "idea" with the
//       live head and every "idea" version so far; a tick that is not due writes none; a restore keeps the "idea" head and
//       content; the rotation plan (keep count 2) keeps the oldest backup when it alone holds an "idea" version, while the
//       planted control (that version still live) removes it.
// ac02: after a backup at main head hS and a later edit E, restore as a new workspace leaves the live song unchanged and
//       gives hS; restoring hS inside the live song adds one version equal to hS, keeps E in the history and the "idea"
//       head, and one undo brings E's content back.
// Contract: specs/2458-mg-2458-extends-mg-348-backup-scheduling/contracts/branch-backup-check.md. Offline; test-time only.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QTemporaryDir>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/backup_schedule.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace/revision_restore.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_OK(r) do { if (!(r).ok()) { std::fprintf(stderr, "CHECK failed: %s.ok(): %s %s (%s:%d)\n", #r, (r).error().code.c_str(), (r).error().message.c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace {

constexpr std::int64_t kEpochMs = 1764460800000;
constexpr std::int64_t kHourMs = 3600000;
const char* kIdea = "idea";

struct Deterministic {
    std::int64_t clockMs = kEpochMs;
    std::uint64_t lcg = 0x9E3779B97F4A7C15ull;
    IdGenerator ids{[this] { return clockMs += 1; },
                    [this](std::uint8_t* out, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            lcg = lcg * 6364136223846793005ull + 1442695040888963407ull;
                            out[i] = static_cast<std::uint8_t>(lcg >> 56);
                        }
                        return true;
                    }};
    static WorkspaceService::Clock clock() {
        return [] { return UtcTime{kEpochMs + 1000000}; };
    }
};

struct Open {
    std::unique_ptr<Deterministic> det;  // the service keeps a reference to its id generator
    std::unique_ptr<SqliteWorkspaceStore> store;
    std::optional<WorkspaceService> service;
};

std::string utf8(const QString& s) { return s.toUtf8().toStdString(); }

mg::Result<Open> openFile(const std::string& path) {
    auto st = SqliteWorkspaceStore::open(path);
    if (!st.ok()) return st.error();
    Open o;
    o.store = std::move(st).take();
    auto svc = WorkspaceService::open(*o.store);
    if (!svc.ok()) return svc.error();
    o.service.emplace(std::move(svc).take());
    return o;
}

mg::Composition song() {
    mg::Composition c;
    c.title = "Branch backup check";
    for (int k = 0; k < 2; ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Bass" : "Lead";
        for (int i = 0; i < 6; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 480;
            n.pitch = (k == 0 ? 40 : 64) + i;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

// track < 0: commit the starting song.
mg::Result<CommitResult> edit(WorkspaceService& svc, const std::string& branch, int track, int note, int pitch) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return head.error();
    mg::Composition s = head->envelope.score.tracks.empty() ? song() : head->envelope.score;
    if (track >= 0) s.tracks[static_cast<std::size_t>(track)].notes[static_cast<std::size_t>(note)].pitch = pitch;
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    auto env = envelopeFromScore(std::move(s));
    if (!env.ok()) return env.error();
    r.proposed = std::move(env).take();
    r.reason = "edit";
    return svc.commit(r, Actor::user());
}

// Live song: starting song and one edit on main, then the draft branch "idea".
mg::Result<Open> buildWorkspace(const std::string& path) {
    auto st = SqliteWorkspaceStore::open(path);
    if (!st.ok()) return st.error();
    Open o;
    o.det = std::make_unique<Deterministic>();
    o.store = std::move(st).take();
    auto svc = WorkspaceService::create(*o.store, "Branch backup check", o.det->ids, Deterministic::clock());
    if (!svc.ok()) return svc.error();
    o.service.emplace(std::move(svc).take());
    if (auto r = edit(*o.service, "main", -1, 0, 0); !r.ok()) return r.error();
    if (auto r = edit(*o.service, "main", 0, 1, 45); !r.ok()) return r.error();
    if (auto b = o.service->createBranch(kIdea, BranchKind::Draft, "main", Actor::user()); !b.ok()) return b.error();
    return o;
}

struct BranchView {
    std::string head, contentHash;
    std::set<std::string> versions;
};

mg::Result<BranchView> branchView(WorkspaceService& svc, const std::string& branch) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return head.error();
    BranchView v;
    v.head = head->revision.id.str();
    v.contentHash = head->token.contentHash;
    auto h = svc.history(branch, 1000);
    if (!h.ok()) return h.error();
    for (const auto& s : h.value()) v.versions.insert(s.record.id.str());
    return v;
}

mg::Result<SnapshotSummary> summary(Open& o) {
    auto rd = o.store->read();
    if (!rd.ok()) return rd.error();
    return summarizeSnapshot(*rd.value());
}

std::string fresh(const QString& root, const QString& name) {
    QDir(root).mkpath(name);
    return utf8(QDir(root).filePath(name + QStringLiteral("/workspace.sqlite")));
}

std::string dbPath(const std::string& dir) { return utf8(QDir(QString::fromStdString(dir)).filePath(QStringLiteral("workspace.sqlite"))); }

bool contains(const std::vector<std::string>& xs, const std::string& x) { return std::find(xs.begin(), xs.end(), x) != xs.end(); }

// ---------------- cases ----------------

int caseAc01(const QString& root) {
    auto live = buildWorkspace(fresh(root, QStringLiteral("live")));
    CHECK_OK(live);
    auto& svc = *live->service;
    const std::string backupRoot = utf8(QDir(root).filePath(QStringLiteral("backups")));
    BackupPolicy policy;
    policy.intervalHours = 1;
    policy.root = backupRoot;
    auto sched = BackupScheduler::create(*live->store, sqliteStoreOpener(), policy);
    CHECK_OK(sched);
    std::vector<std::string> ideaVersions;  // versions made on "idea", in order
    std::vector<BackupInfo> backups;
    for (int k = 0; k < 3; ++k) {
        auto c = edit(svc, kIdea, 1, k, 70 + k);
        CHECK_OK(c);
        ideaVersions.push_back(c->revision.str());
        auto view = branchView(svc, kIdea);
        CHECK_OK(view);
        auto t = sched.value().tick(UtcTime{kEpochMs + 10 * kHourMs + k * kHourMs});
        CHECK_OK(t);
        CHECK(t.value().has_value());
        const auto& m = t.value()->manifest;
        CHECK(m.reason == BackupReason::Scheduled);
        auto listed = std::find_if(m.snapshot.branches.begin(), m.snapshot.branches.end(), [](const BackupBranch& b) { return b.name == kIdea; });
        CHECK(listed != m.snapshot.branches.end() && listed->head == view->head);
        for (const auto& id : view->versions) CHECK(contains(m.snapshot.revisions, id));
        for (const auto& id : ideaVersions) CHECK(contains(m.snapshot.revisions, id));
        backups.push_back(*t.value());
    }
    {
        auto t = sched.value().tick(UtcTime{kEpochMs + 12 * kHourMs + 60000});
        CHECK_OK(t);
        CHECK(!t.value().has_value());
        auto listed = listBackups(backupRoot);
        CHECK_OK(listed);
        CHECK(listed->size() == 3);
    }
    // Restore keeps the unpromoted branch.
    {
        const std::string target = utf8(QDir(root).filePath(QStringLiteral("restored")));
        auto r = restoreBackupAsNewWorkspace(backups.back().directory, target, "workspace.sqlite", sqliteStoreOpener());
        CHECK_OK(r);
        auto ro = openFile(dbPath(target));
        CHECK_OK(ro);
        auto rv = branchView(*ro->service, kIdea);
        CHECK_OK(rv);
        auto lv = branchView(svc, kIdea);
        CHECK_OK(lv);
        CHECK(rv->head == lv->head && rv->contentHash == lv->contentHash && rv->versions == lv->versions);
    }
    // Rotation guard (keep count 2). Control: the first "idea" version is still live -> the oldest backup goes.
    auto listed = listBackups(backupRoot);
    CHECK_OK(listed);
    CHECK(listed->size() == 3 && listed->front().directory == backups.front().directory);
    auto liveSum = summary(live.value());
    CHECK_OK(liveSum);
    RotationInput control;
    control.backups = listed.value();
    for (const auto& b : control.backups) control.folderBytes[b.directory] = b.manifest ? b.manifest->fileBytes : 0;
    control.liveRevisions.insert(liveSum->revisions.begin(), liveSum->revisions.end());
    control.policy = policy;
    control.policy.keepScheduled = 2;
    control.now = UtcTime{kEpochMs + 13 * kHourMs};
    const auto controlPlan = planRotation(control);
    CHECK(controlPlan.remove.size() == 1 && controlPlan.remove.front() == backups.front().directory && controlPlan.keptUnique == 0);
    // Guarded: only the oldest backup holds the first "idea" version (left out of the live song and the newer listings).
    RotationInput guarded = control;
    const std::string onlyOld = ideaVersions.front();
    guarded.liveRevisions.erase(onlyOld);
    for (std::size_t i = 1; i < guarded.backups.size(); ++i) {
        auto& revs = guarded.backups[i].manifest->snapshot.revisions;
        revs.erase(std::remove(revs.begin(), revs.end(), onlyOld), revs.end());
    }
    const auto guardedPlan = planRotation(guarded);
    CHECK(!contains(guardedPlan.remove, backups.front().directory) && guardedPlan.keptUnique >= 1);
    std::printf("mg2458_branch_backup ac01: OK 3 scheduled backups hold \"idea\" (head and %zu versions); not-due tick wrote none; "
                "restore kept the branch; guard kept the only holder, control removed it\n",
                ideaVersions.size());
    return 0;
}

int caseAc02(const QString& root) {
    auto live = buildWorkspace(fresh(root, QStringLiteral("live")));
    CHECK_OK(live);
    auto& svc = *live->service;
    auto ideaEdit = edit(svc, kIdea, 1, 2, 75);
    CHECK_OK(ideaEdit);
    auto ideaBefore = branchView(svc, kIdea);
    CHECK_OK(ideaBefore);
    auto s = svc.snapshot("main");
    CHECK_OK(s);
    const std::string hS = s->revision.id.str(), hashS = s->token.contentHash;
    BackupRequest req;
    req.root = utf8(QDir(root).filePath(QStringLiteral("backups")));
    req.now = UtcTime{kEpochMs + 10 * kHourMs};
    auto b = createBackup(*live->store, req, sqliteStoreOpener());
    CHECK_OK(b);
    auto e = edit(svc, "main", 0, 3, 52);
    CHECK_OK(e);
    auto eHead = svc.snapshot("main");
    CHECK_OK(eHead);
    const std::string hE = eHead->revision.id.str(), hashE = eHead->token.contentHash;
    CHECK(hashE != hashS);
    // 1. Restore as a new workspace: the live song (with E) is unchanged; the restored main is S.
    {
        auto before = summary(live.value());
        CHECK_OK(before);
        const std::string target = utf8(QDir(root).filePath(QStringLiteral("restored")));
        auto r = restoreBackupAsNewWorkspace(b->directory, target, "workspace.sqlite", sqliteStoreOpener());
        CHECK_OK(r);
        auto after = summary(live.value());
        CHECK_OK(after);
        CHECK(after.value() == before.value());
        auto head = svc.snapshot("main");
        CHECK_OK(head);
        CHECK(head->revision.id.str() == hE);
        auto ro = openFile(dbPath(target));
        CHECK_OK(ro);
        auto rh = ro->service->snapshot("main");
        CHECK_OK(rh);
        CHECK(rh->revision.id.str() == hS && rh->token.contentHash == hashS);
    }
    // 2. Restore S inside the live song: one new version equal to S; E stays; "idea" unchanged.
    auto mainBefore = branchView(svc, "main");
    CHECK_OK(mainBefore);
    auto bridge = DocumentBridge::attach(svc, "main");
    CHECK_OK(bridge);
    auto restored = restoreVersion(bridge.value(), hS, "restore before mix");
    CHECK_OK(restored);
    auto mainAfter = branchView(svc, "main");
    CHECK_OK(mainAfter);
    CHECK(mainAfter->versions.size() == mainBefore->versions.size() + 1);
    CHECK(mainAfter->contentHash == hashS && mainAfter->head != hS && mainAfter->head != hE);
    CHECK(mainAfter->versions.count(hE) == 1 && mainAfter->versions.count(hS) == 1);
    auto ideaAfter = branchView(svc, kIdea);
    CHECK_OK(ideaAfter);
    CHECK(ideaAfter->head == ideaBefore->head && ideaAfter->contentHash == ideaBefore->contentHash);
    // 3. One undo brings E's content back.
    CHECK(bridge.value().canUndo());
    auto u = bridge.value().undo();
    CHECK_OK(u);
    auto undone = svc.snapshot("main");
    CHECK_OK(undone);
    CHECK(undone->token.contentHash == hashE);
    std::printf("mg2458_branch_backup ac02: OK restore as new workspace left the live edit; in-song restore added 1 version equal "
                "to the snapshot and kept the edit in history; one undo brought the edit back\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2458_branch_backup, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg2458_branch_backup ac01|ac02\n");
        return 2;
    }
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    const std::string c = argv[1];
    if (c == "ac01") return caseAc01(dir.path());
    if (c == "ac02") return caseAc02(dir.path());
    std::fprintf(stderr, "unknown case %s\n", c.c_str());
    return 2;
}
