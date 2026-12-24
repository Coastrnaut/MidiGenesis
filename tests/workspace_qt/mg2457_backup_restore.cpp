// MG-2457 (extends MG-347): backup and restore prove the restored song is the same song, on real SQLite workspace files.
// ac03: after backup + restore as a new workspace, every version's content identity and every assistant suggestion's
//       linkage (base version, task, proposal and status, stored content bytes and hash) equal the original's; a twin
//       built with the same fixed ids whose one suggestion content differs has equal versions and heads but is caught.
// ac04: a named backup (reason named, label) is listed and verified; after restore every branch head, every named version
//       and the per-track digest equal the original's; a twin whose last main version differs in one note's velocity has
//       equal counts but the digest names the track.
// ac05: with an edit transaction open, a backup is refused (ws.store.busy) and leaves nothing under the root; after each
//       acknowledged edit the backup holds the live heads and every acknowledged version; a backup with one changed byte
//       is refused by verification (ws.backup.hash) and by restore (no target left); a restore into an existing folder is
//       refused (ws.restore.exists) and leaves it unchanged; deleting a backup leaves the live summary unchanged.
// Every restore leaves the backup verifying with the same file hash and the original's summary unchanged (FR-010).
// Contract: specs/2457-mg-2457-extends-mg-347-backup-creation/contracts/backup-restore-check.md. Offline; test-time only.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_OK(r) do { if (!(r).ok()) { std::fprintf(stderr, "CHECK failed: %s.ok(): %s %s (%s:%d)\n", #r, (r).error().code.c_str(), (r).error().message.c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace {

constexpr std::int64_t kEpochMs = 1764460800000;
const char* kAlt = "Darker";
const char* kVersionName = "before mix";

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
    c.title = "Backup check";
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

mg::Result<CommitResult> edit(WorkspaceService& svc, const std::string& branch, int track, int note, int pitch, int velocity = 90) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return head.error();
    mg::Composition s = head->envelope.score.tracks.empty() ? song() : head->envelope.score;
    if (track >= 0) {
        auto& n = s.tracks[static_cast<std::size_t>(track)].notes[static_cast<std::size_t>(note)];
        n.pitch = pitch;
        n.velocity = velocity;
    }
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    auto env = envelopeFromScore(std::move(s));
    if (!env.ok()) return env.error();
    r.proposed = std::move(env).take();
    r.reason = "edit";
    return svc.commit(r, Actor::user());
}

struct Twin {
    std::string suggestionContent = "{\"suggestion\":\"darker bass\"}";
    int lastVelocity = 90;
};

// Original (or twin) workspace with fixed ids and times: main song + edit, Darker + edit, main edit, a pending and a
// rejected suggestion, a named version, and a last main edit.
mg::Result<Open> buildWorkspace(const std::string& path, const Twin& twin = {}) {
    auto st = SqliteWorkspaceStore::open(path);
    if (!st.ok()) return st.error();
    Open o;
    o.det = std::make_unique<Deterministic>();
    o.store = std::move(st).take();
    auto svc = WorkspaceService::create(*o.store, "Backup check", o.det->ids, Deterministic::clock());
    if (!svc.ok()) return svc.error();
    o.service.emplace(std::move(svc).take());
    auto& s = *o.service;
    if (auto r = edit(s, "main", -1, 0, 0); !r.ok()) return r.error();
    auto e1 = edit(s, "main", 0, 1, 45);
    if (!e1.ok()) return e1.error();
    if (auto b = s.createBranch(kAlt, BranchKind::Alternative, "main", Actor::user()); !b.ok()) return b.error();
    if (auto r = edit(s, kAlt, 0, 2, 38); !r.ok()) return r.error();
    if (auto r = edit(s, "main", 1, 3, 70); !r.ok()) return r.error();
    {
        auto head = s.snapshot("main");
        if (!head.ok()) return head.error();
        auto tx = o.store->write();
        if (!tx.ok()) return tx.error();
        auto& w = *tx.value();
        const UtcTime t{kEpochMs + 2000000};
        const WorkspaceSessionRecord ses{o.det->ids.next<IdKind::Session>().value(), head->branch.id, SessionMode::Guided, std::nullopt, "{}",
                                         SessionStatus::Active, t, t};
        const TaskRecord task{o.det->ids.next<IdKind::Task>().value(), ses.id, "bassist", "bass line", e1->revision, "[]", "[\"score\"]",
                              "native", 3, 1, TaskStatus::WaitingReview, "", t, t};
        if (auto r = w.insertSession(ses); !r.ok()) return r.error();
        if (auto r = w.insertTask(task); !r.ok()) return r.error();
        const std::vector<std::pair<std::string, ProposalStatus>> suggestions = {
            {twin.suggestionContent, ProposalStatus::Pending}, {"{\"suggestion\":\"brighter lead\"}", ProposalStatus::Rejected}};
        for (const auto& [content, status] : suggestions) {
            auto blob = w.writeBlobs().put(BlobKind::Candidate, content);
            if (!blob.ok()) return blob.error();
            const CandidateRecord c{o.det->ids.next<IdKind::Candidate>().value(), task.id, std::nullopt, e1->revision, blob->ref.hash,
                                    std::nullopt, CandidateValidation::Valid, "{}", "{\"provider\":\"native\"}", t};
            const ProposalRecord p{o.det->ids.next<IdKind::Proposal>().value(), c.id, status, t, t};
            if (auto r = w.insertCandidate(c); !r.ok()) return r.error();
            if (auto r = w.insertProposal(p); !r.ok()) return r.error();
        }
        if (auto r = w.commit(); !r.ok()) return r.error();
    }
    {
        auto head = s.snapshot("main");
        if (!head.ok()) return head.error();
        if (auto n = s.nameVersion(head->revision.id.str(), kVersionName, Actor::user()); !n.ok()) return n.error();
    }
    if (auto r = edit(s, "main", 1, 4, 72, twin.lastVelocity); !r.ok()) return r.error();
    return o;
}

// ---------------- comparison lists (data-model.md) ----------------

struct Lists {
    std::vector<std::string> versions, suggestions, heads, named, tracks;
    std::size_t trackCount = 0, noteCount = 0;
};

mg::Result<Lists> lists(Open& o) {
    Lists l;
    auto& svc = *o.service;
    std::vector<std::string> branchNames;
    {
        auto rd = o.store->read();
        if (!rd.ok()) return rd.error();
        auto bs = rd.value()->branches();
        if (!bs.ok()) return bs.error();
        for (const auto& b : bs.value()) branchNames.push_back(b.name);
        auto ps = rd.value()->proposals(std::nullopt, 1000);
        if (!ps.ok()) return ps.error();
        for (const auto& p : ps.value()) {
            auto c = rd.value()->candidate(p.candidate);
            if (!c.ok()) return c.error();
            if (!c.value()) {
                l.suggestions.push_back("suggestion " + p.candidate.str() + " missing");
                continue;
            }
            const auto& cr = *c.value();
            auto bytes = rd.value()->blobs().get(cr.resultHash, BlobKind::Candidate);
            l.suggestions.push_back("suggestion " + cr.id.str() + " task " + cr.task.str() + " base " + cr.baseRevision.str() + " proposal " +
                                    p.id.str() + " " + std::string(proposalStatusName(p.status)) + " hash " + cr.resultHash + " bytes " +
                                    (bytes.ok() ? bytes.value() : "<missing>"));
        }
    }
    std::sort(branchNames.begin(), branchNames.end());
    std::set<std::string> seen;
    for (const auto& b : branchNames) {
        auto head = svc.snapshot(b);
        if (!head.ok()) return head.error();
        l.heads.push_back("head " + b + " " + head->revision.id.str() + " " + head->token.contentHash);
        l.tracks.push_back("branch " + b);
        for (const auto& t : head->envelope.score.tracks) {
            ++l.trackCount;
            l.tracks.push_back("track " + std::to_string(t.id) + " " + t.name);
            for (const auto& n : t.notes) {
                ++l.noteCount;
                l.tracks.push_back("note " + std::to_string(n.id) + " " + std::to_string(n.start) + " " + std::to_string(n.duration) + " " +
                                   std::to_string(n.pitch) + " " + std::to_string(n.velocity) + " (track " + t.name + ")");
            }
        }
        auto h = svc.history(b, 1000);
        if (!h.ok()) return h.error();
        for (const auto& v : h.value())
            if (seen.insert(v.record.id.str()).second)
                l.versions.push_back("version " + v.record.id.str() + " " + std::to_string(v.token.sequence) + " " + v.token.contentHash);
    }
    std::sort(l.versions.begin(), l.versions.end());
    std::sort(l.suggestions.begin(), l.suggestions.end());
    auto nv = svc.findVersionName(kVersionName);
    if (nv.ok()) l.named.push_back("named " + nv->name + " " + nv->revision.str() + " " + nv->envelopeHash);
    else l.named.push_back("named " + std::string(kVersionName) + " missing");
    return l;
}

// First difference of two lists, or empty when equal.
std::string firstDifference(const std::vector<std::string>& a, const std::vector<std::string>& b) {
    for (std::size_t i = 0; i < std::max(a.size(), b.size()); ++i) {
        const std::string x = i < a.size() ? a[i] : "<none>", y = i < b.size() ? b[i] : "<none>";
        if (x != y) return "'" + x + "' vs '" + y + "'";
    }
    return {};
}

bool same(const char* what, const std::vector<std::string>& a, const std::vector<std::string>& b) {
    const auto d = firstDifference(a, b);
    if (!d.empty()) std::fprintf(stderr, "%s differ: %s\n", what, d.c_str());
    return d.empty();
}

mg::Result<SnapshotSummary> summary(Open& o) {
    auto rd = o.store->read();
    if (!rd.ok()) return rd.error();
    return summarizeSnapshot(*rd.value());
}

// Backup, then restore as a new workspace; checks FR-010 (backup verifies with the same hash, original unchanged).
struct Restored {
    BackupInfo backup;
    std::string target;
};
mg::Result<Restored> backupAndRestore(Open& live, const QString& root, const QString& name, BackupReason reason = BackupReason::Manual,
                                      const std::string& label = {}) {
    auto before = summary(live);
    if (!before.ok()) return before.error();
    BackupRequest req;
    req.root = utf8(QDir(root).filePath(name + QStringLiteral("-backups")));
    req.reason = reason;
    req.label = label;
    auto b = createBackup(*live.store, req, sqliteStoreOpener());
    if (!b.ok()) return b.error();
    Restored out;
    out.backup = std::move(b).take();
    out.target = utf8(QDir(root).filePath(name + QStringLiteral("-restored")));
    auto r = restoreBackupAsNewWorkspace(out.backup.directory, out.target, "workspace.sqlite", sqliteStoreOpener());
    if (!r.ok()) return r.error();
    auto again = verifyBackupFolder(out.backup.directory, sqliteStoreOpener());
    if (!again.ok()) return again.error();
    if (again->fileSha256 != out.backup.manifest.fileSha256) return mg::Error{"fixture.backup_written", "the backup changed"};
    auto after = summary(live);
    if (!after.ok()) return after.error();
    if (!(after.value() == before.value())) return mg::Error{"fixture.original_written", "the original changed"};
    return out;
}

std::string dbPath(const std::string& dir) { return utf8(QDir(QString::fromStdString(dir)).filePath(QStringLiteral("workspace.sqlite"))); }

std::string fresh(const QString& root, const QString& name) {
    QDir(root).mkpath(name);
    return utf8(QDir(root).filePath(name + QStringLiteral("/workspace.sqlite")));
}

// ---------------- cases ----------------

int caseAc03(const QString& root) {
    auto orig = buildWorkspace(fresh(root, QStringLiteral("orig")));
    CHECK_OK(orig);
    auto ol = lists(orig.value());
    CHECK_OK(ol);
    CHECK(ol->suggestions.size() == 2 && ol->versions.size() >= 6);
    auto rest = backupAndRestore(orig.value(), root, QStringLiteral("orig"));
    CHECK_OK(rest);
    auto ro = openFile(dbPath(rest->target));
    CHECK_OK(ro);
    auto rl = lists(ro.value());
    CHECK_OK(rl);
    CHECK(same("versions", ol->versions, rl->versions));
    CHECK(same("suggestions", ol->suggestions, rl->suggestions));
    // Planted: a twin whose one suggestion content differs; history and heads equal, suggestion linkage not.
    Twin t;
    t.suggestionContent = "{\"suggestion\":\"darker bass, changed\"}";
    auto twin = buildWorkspace(fresh(root, QStringLiteral("twin")), t);
    CHECK_OK(twin);
    auto trest = backupAndRestore(twin.value(), root, QStringLiteral("twin"));
    CHECK_OK(trest);
    auto tro = openFile(dbPath(trest->target));
    CHECK_OK(tro);
    auto tl = lists(tro.value());
    CHECK_OK(tl);
    CHECK(firstDifference(ol->versions, tl->versions).empty());
    CHECK(firstDifference(ol->heads, tl->heads).empty());
    CHECK(tl->suggestions.size() == ol->suggestions.size());
    std::size_t differing = 0;
    for (std::size_t i = 0; i < ol->suggestions.size(); ++i)
        if (ol->suggestions[i] != tl->suggestions[i]) {
            ++differing;
            CHECK(tl->suggestions[i].find("changed") != std::string::npos);
        }
    CHECK(differing == 1);
    std::printf("mg2457_backup_restore ac03: OK %zu versions and %zu suggestions equal after restore; planted suggestion caught\n",
                ol->versions.size(), ol->suggestions.size());
    return 0;
}

int caseAc04(const QString& root) {
    auto orig = buildWorkspace(fresh(root, QStringLiteral("orig")));
    CHECK_OK(orig);
    auto ol = lists(orig.value());
    CHECK_OK(ol);
    CHECK(ol->named.front().find("missing") == std::string::npos);
    auto rest = backupAndRestore(orig.value(), root, QStringLiteral("orig"), BackupReason::Named, kVersionName);
    CHECK_OK(rest);
    auto listed = listBackups(utf8(QDir(root).filePath(QStringLiteral("orig-backups"))));
    CHECK_OK(listed);
    CHECK(listed->size() == 1 && listed->front().manifest && !listed->front().problem);
    CHECK(listed->front().manifest->reason == BackupReason::Named && listed->front().manifest->label == kVersionName);
    CHECK(verifyBackupFolder(listed->front().directory, sqliteStoreOpener()).ok());
    auto ro = openFile(dbPath(rest->target));
    CHECK_OK(ro);
    auto rl = lists(ro.value());
    CHECK_OK(rl);
    CHECK(same("heads", ol->heads, rl->heads));
    CHECK(same("named versions", ol->named, rl->named));
    CHECK(same("track digest", ol->tracks, rl->tracks));
    // Planted: one note's velocity differs on the last main version; counts equal, the digest names the track.
    Twin t;
    t.lastVelocity = 91;
    auto twin = buildWorkspace(fresh(root, QStringLiteral("twin")), t);
    CHECK_OK(twin);
    auto trest = backupAndRestore(twin.value(), root, QStringLiteral("twin"), BackupReason::Named, kVersionName);
    CHECK_OK(trest);
    auto tro = openFile(dbPath(trest->target));
    CHECK_OK(tro);
    auto tl = lists(tro.value());
    CHECK_OK(tl);
    CHECK(tl->versions.size() == ol->versions.size() && tl->trackCount == ol->trackCount && tl->noteCount == ol->noteCount);
    const auto d = firstDifference(ol->tracks, tl->tracks);
    CHECK(!d.empty() && d.find("(track Lead)") != std::string::npos);
    std::printf("mg2457_backup_restore ac04: OK named backup listed and verified; %zu heads, named version and %zu digest lines equal; "
                "planted note caught\n",
                ol->heads.size(), ol->tracks.size());
    return 0;
}

int caseAc05(const QString& root) {
    auto live = buildWorkspace(fresh(root, QStringLiteral("live")));
    CHECK_OK(live);
    auto& svc = *live->service;
    const QString backupRoot = QDir(root).filePath(QStringLiteral("live-backups"));
    BackupRequest req;
    req.root = utf8(backupRoot);
    // 1. An edit transaction is open: the backup is refused with a typed busy error and leaves nothing.
    {
        auto tx = live->store->write();
        CHECK_OK(tx);
        auto b = createBackup(*live->store, req, sqliteStoreOpener());
        CHECK(!b.ok() && b.error().code == "ws.store.busy");
    }
    CHECK(QDir(backupRoot).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden).isEmpty());
    // 1b. A backup that fails after its staging folder exists (a store that cannot write a snapshot file) is refused
    // with the store's code and leaves nothing either: the staging folder is removed.
    {
        MemoryWorkspaceStore mem;
        auto msvc = WorkspaceService::create(mem, "No file");
        CHECK_OK(msvc);
        auto b = createBackup(mem, req, sqliteStoreOpener());
        CHECK(!b.ok() && b.error().code == "ws.store.not_supported");
    }
    CHECK(QDir(backupRoot).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden).isEmpty());
    // 2. After every acknowledged edit the backup holds the live heads and every acknowledged version.
    std::vector<std::string> acknowledged;
    std::vector<std::string> backups;
    const std::vector<std::pair<std::string, int>> edits = {{"main", 0}, {"main", 1}, {kAlt, 2}, {"main", 3}};
    for (const auto& [branch, k] : edits) {
        auto c = edit(svc, branch, 0, 5, 50 + k);
        CHECK_OK(c);
        acknowledged.push_back(c->revision.str());
        auto liveSum = summary(live.value());
        CHECK_OK(liveSum);
        auto b = createBackup(*live->store, req, sqliteStoreOpener());
        CHECK_OK(b);
        backups.push_back(b->directory);
        CHECK(b->manifest.snapshot.branches == liveSum->branches);
        for (const auto& id : acknowledged)
            CHECK(std::find(b->manifest.snapshot.revisions.begin(), b->manifest.snapshot.revisions.end(), id) !=
                  b->manifest.snapshot.revisions.end());
    }
    // 3. One changed byte: verification and restore refuse with typed errors; no target is left.
    {
        const QString file = QDir(QString::fromStdString(backups.front())).filePath(QString::fromLatin1(kBackupDatabaseFile));
        QFile f(file);
        CHECK(f.open(QIODevice::ReadWrite));
        const qint64 at = f.size() / 2;
        CHECK(f.seek(at));
        char byte = 0;
        CHECK(f.getChar(&byte));
        CHECK(f.seek(at));
        CHECK(f.putChar(static_cast<char>(byte ^ 0x5A)));
        f.close();
        auto v = verifyBackupFolder(backups.front(), sqliteStoreOpener());
        CHECK(!v.ok() && v.error().code == "ws.backup.hash");
        const std::string target = utf8(QDir(root).filePath(QStringLiteral("damaged-restored")));
        auto r = restoreBackupAsNewWorkspace(backups.front(), target, "workspace.sqlite", sqliteStoreOpener());
        CHECK(!r.ok() && (r.error().code.rfind("ws.backup.", 0) == 0 || r.error().code.rfind("ws.restore.", 0) == 0));
        CHECK(!QDir(QString::fromStdString(target)).exists());
    }
    // 4. A restore into an existing folder is refused and leaves it unchanged.
    {
        const QString target = QDir(root).filePath(QStringLiteral("existing"));
        QDir(root).mkpath(QStringLiteral("existing"));
        QFile marker(QDir(target).filePath(QStringLiteral("marker.txt")));
        CHECK(marker.open(QIODevice::WriteOnly));
        marker.write("keep me");
        marker.close();
        auto r = restoreBackupAsNewWorkspace(backups.back(), utf8(target), "workspace.sqlite", sqliteStoreOpener());
        CHECK(!r.ok() && r.error().code == "ws.restore.exists");
        const QStringList entries = QDir(target).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
        CHECK(entries.size() == 1 && entries.front() == QStringLiteral("marker.txt"));
        CHECK(marker.open(QIODevice::ReadOnly) && marker.readAll() == QByteArray("keep me"));
    }
    // 5. Deleting a backup never removes musical work.
    {
        auto before = summary(live.value());
        CHECK_OK(before);
        CHECK(QDir(QString::fromStdString(backups[1])).removeRecursively());
        auto after = summary(live.value());
        CHECK_OK(after);
        CHECK(after.value() == before.value());
    }
    std::printf("mg2457_backup_restore ac05: OK busy refused with nothing left; %zu acknowledged versions in their backups; damaged "
                "backup and existing target refused; deleting a backup kept the song\n",
                acknowledged.size());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2457_backup_restore, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg2457_backup_restore ac03|ac04|ac05\n");
        return 2;
    }
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    const std::string c = argv[1];
    if (c == "ac03") return caseAc03(dir.path());
    if (c == "ac04") return caseAc04(dir.path());
    if (c == "ac05") return caseAc05(dir.path());
    std::fprintf(stderr, "unknown case %s\n", c.c_str());
    return 2;
}
