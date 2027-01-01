// MG-4084 (extends MG-347, MG-348): a backup of a very long history stays readable, and no good copy is lost for one
// that cannot be read. On real SQLite workspace files; the 64 MiB crossing point is stood in for by a small test limit.
// ac01:        20 kB test limit, 100 versions: the backup is written without the history description, says so, is
//              listed, verifies and restores every version; with a 2 kB limit it is refused (ws.backup.manifest) and
//              the backup location holds no folder.
// ac01b:       the manifest is read back from the staging folder before publishing: a manifest changed right after
//              it was written is refused and no folder is left.
// ac01c_clock: a failing scheduled backup next to an unreadable folder: 10 checks one minute apart make at most 1
//              attempt, and the next due time is 1 hour later; an unreadable folder named a minute ago holds the
//              schedule for an hour.
// ac01c_ahead: a damaged folder and a readable scheduled backup, each dated a year ahead of the clock: the next check makes
//              a backup, it stays (also with keep = 1), the ten checks after it make none; a failed try from the time when
//              the clock was ahead doesn't hold the next one.
// ac01c_space: two readable scheduled backups and one large unreadable folder, together over the space limit: both
//              readable backups stay; the status names the unreadable folders with their size.
// ac02:        a valid backup manifest of 70 MiB is listed, verified and checked for restore; one over 256 MiB is
//              refused.
// staging_kill: a process ended during the copy leaves only a .staging- folder, which is never listed or counted.
// disk_full:   a full disk during the copy is refused with the store's code and the staging folder is removed.
// Contract: specs/4084-mg-4084-backup-manifest-too-large/contracts/backup-manifest-limits.md. Offline; test-time only.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QProcess>
#include <QTemporaryDir>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/backup_schedule.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;
namespace fs = std::filesystem;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_OK(r) do { if (!(r).ok()) { std::fprintf(stderr, "CHECK failed: %s.ok(): %s %s (%s:%d)\n", #r, (r).error().code.c_str(), (r).error().message.c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace {

constexpr std::int64_t kMinuteMs = 60000;
constexpr std::int64_t kHourMs = 3600000;

std::string utf8(const QString& s) { return s.toUtf8().toStdString(); }

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Manifest size";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 48 + (i + offset) % 36;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

// A song workspace at `db` with `versions` committed versions on main.
mg::Result<std::unique_ptr<SqliteWorkspaceStore>> songWith(const std::string& db, int versions) {
    auto st = SqliteWorkspaceStore::open(db);
    if (!st.ok()) return st.error();
    auto store = std::move(st).take();
    auto svc = WorkspaceService::create(*store, "song");
    if (!svc.ok()) return svc.error();
    for (int i = 0; i < versions; ++i) {
        auto head = svc->snapshot("main");
        if (!head.ok()) return head.error();
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = head->token.str();
        auto env = envelopeFromScore(scoreWith(i));
        if (!env.ok()) return env.error();
        r.proposed = std::move(env).take();
        r.reason = "edit " + std::to_string(i);
        if (auto c = svc->commit(r, Actor::user()); !c.ok()) return c.error();
    }
    return store;
}

std::size_t entriesIn(const std::string& dir) {
    std::size_t n = 0;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(mg::pathFromUtf8(dir), ec)) {
        (void)e;
        ++n;
    }
    return n;
}

std::uintmax_t fileBytes(const std::string& path) {
    std::error_code ec;
    return fs::file_size(mg::pathFromUtf8(path), ec);
}

bool writeFile(const std::string& path, const std::string& bytes) {
    std::ofstream out(mg::pathFromUtf8(path), std::ios::binary | std::ios::trunc);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);
}

std::string readFile(const std::string& path) {
    std::ifstream in(mg::pathFromUtf8(path), std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

std::string manifestPath(const std::string& backupDir) { return mg::pathToUtf8(mg::pathFromUtf8(backupDir) / kBackupManifestFile); }

int caseAc01(const QString& tmp) {
    const std::string db = utf8(tmp + "/song.sqlite");
    auto store = songWith(db, 100);
    CHECK_OK(store);
    // Precondition: with its history description the manifest is larger than the 20 kB test limit.
    BackupRequest full;
    full.root = utf8(tmp + "/full");
    auto withHistory = createBackup(*store.value(), full, sqliteStoreOpener());
    CHECK_OK(withHistory);
    CHECK(!withHistory->historyLeftOut);
    CHECK(withHistory->manifest.snapshot.history.has_value());
    const auto fullBytes = fileBytes(manifestPath(withHistory->directory));
    CHECK(fullBytes > 20000);

    BackupRequest small;
    small.root = utf8(tmp + "/small");
    small.manifestLimit = 20000;
    auto info = createBackup(*store.value(), small, sqliteStoreOpener());
    CHECK_OK(info);
    CHECK(info->historyLeftOut);
    CHECK(!info->manifest.snapshot.history.has_value());
    const auto smallBytes = fileBytes(manifestPath(info->directory));
    CHECK(smallBytes <= 20000);
    auto listed = listBackups(small.root);
    CHECK_OK(listed);
    CHECK(listed->size() == 1 && listed->front().manifest && !listed->front().problem);
    auto verified = verifyBackupFolder(info->directory, sqliteStoreOpener());
    CHECK_OK(verified);
    const std::size_t versions = info->manifest.snapshot.revisions.size();
    CHECK(versions >= 100);
    auto restored = restoreBackupAsNewWorkspace(info->directory, utf8(tmp + "/restored"), "workspace.sqlite", sqliteStoreOpener());
    CHECK_OK(restored);
    CHECK(restored->versionsChecked == versions);
    BackupStatus st;
    st.lastSuccessAt = info->manifest.createdAt;
    st.lastHistoryLeftOut = info->historyLeftOut;
    const std::string sentence = describeBackupStatus(st, info->manifest.createdAt);
    CHECK(sentence.find("(history description left out: too large)") != std::string::npos);

    // Too large even without the history description: refused before the copy, nothing left.
    BackupRequest tiny;
    tiny.root = utf8(tmp + "/tiny");
    tiny.manifestLimit = 2000;
    bool copied = false;
    tiny.faultForTest = [&](std::string_view step, const std::string&) -> std::optional<mg::Error> {
        if (step == "copied") copied = true;
        return std::nullopt;
    };
    auto refused = createBackup(*store.value(), tiny, sqliteStoreOpener());
    CHECK(!refused.ok());
    CHECK(refused.error().code == "ws.backup.manifest");
    CHECK(!copied);
    CHECK(entriesIn(tiny.root) == 0);
    std::printf("mg4084_backup_manifest ac01: OK with history %llu bytes > 20000; written without it (%llu bytes), \"%s\", "
                "listed, verified, %zu versions restored; 2 kB limit refused (%s: %s) before the copy, 0 folders\n",
                static_cast<unsigned long long>(fullBytes), static_cast<unsigned long long>(smallBytes), kHistoryLeftOutNote,
                versions, refused.error().code.c_str(), refused.error().message.c_str());
    return 0;
}

int caseAc01b(const QString& tmp) {
    auto store = songWith(utf8(tmp + "/song.sqlite"), 3);
    CHECK_OK(store);
    BackupRequest req;
    req.root = utf8(tmp + "/backups");
    req.faultForTest = [](std::string_view step, const std::string& staging) -> std::optional<mg::Error> {
        if (step == "written") (void)writeFile(manifestPath(staging), "{}\n");  // the written manifest no longer reads
        return std::nullopt;
    };
    auto r = createBackup(*store.value(), req, sqliteStoreOpener());
    CHECK(!r.ok());
    CHECK(r.error().code == "ws.backup.manifest");
    CHECK(entriesIn(req.root) == 0);
    // Without the change the same backup is published.
    req.faultForTest = {};
    auto ok = createBackup(*store.value(), req, sqliteStoreOpener());
    CHECK_OK(ok);
    CHECK(entriesIn(req.root) == 1);
    std::printf("mg4084_backup_manifest ac01b: OK a manifest that does not read back is refused (%s: %s), 0 folders; "
                "unchanged it is published\n", r.error().code.c_str(), r.error().message.c_str());
    return 0;
}

int caseAc01cClock(const QString& tmp) {
    auto store = songWith(utf8(tmp + "/song.sqlite"), 2);
    CHECK_OK(store);
    const UtcTime t0{1798761600000};  // 2027-01-01 00:00 UTC
    // An unreadable backup folder from an earlier program, made long before.
    const std::string root = utf8(tmp + "/backups");
    const std::string old = utf8(tmp + "/backups/") + backupFolderName(UtcTime{t0.ms - 48 * kHourMs}, 0xdeadbeefu);
    CHECK(QDir().mkpath(QString::fromStdString(old)));
    CHECK(writeFile(manifestPath(old), "{ not a manifest"));
    BackupPolicy policy;
    policy.root = root;
    // An opener that always fails: every scheduled attempt copies, then fails its check.
    StoreOpener failing = [](const std::string&, bool) -> mg::Result<std::unique_ptr<WorkspaceStore>> {
        return mg::Result<std::unique_ptr<WorkspaceStore>>::fail("ws.store.io", "test: the copy cannot be opened");
    };
    auto sched = BackupScheduler::create(*store.value(), failing, policy);
    CHECK_OK(sched);
    int attempts = 0;
    for (int i = 0; i < 10; ++i) {
        auto r = sched->tick(UtcTime{t0.ms + i * kMinuteMs});
        if (!r.ok()) ++attempts;
        else CHECK(!r.value().has_value());
    }
    CHECK(attempts <= 1);
    CHECK(sched->status().nextDue && sched->status().nextDue->ms >= t0.ms + kHourMs);
    CHECK(sched->status().invalid == 1);

    // An unreadable folder named a minute ago holds the schedule for an hour (a working opener).
    const std::string root2 = utf8(tmp + "/backups2");
    const std::string recent = utf8(tmp + "/backups2/") + backupFolderName(t0, 0x0badf00du);
    CHECK(QDir().mkpath(QString::fromStdString(recent)));
    CHECK(writeFile(manifestPath(recent), "{ not a manifest"));
    policy.root = root2;
    auto sched2 = BackupScheduler::create(*store.value(), sqliteStoreOpener(), policy);
    CHECK_OK(sched2);
    int made = 0;
    for (int i = 1; i <= 10; ++i) {
        auto r = sched2->tick(UtcTime{t0.ms + i * kMinuteMs});
        CHECK_OK(r);
        if (r.value()) ++made;
    }
    CHECK(made == 0);
    CHECK(sched2->status().nextDue && sched2->status().nextDue->ms == t0.ms + kHourMs);
    auto later = sched2->tick(UtcTime{t0.ms + kHourMs});
    CHECK_OK(later);
    CHECK(later.value().has_value());  // one hour later the schedule goes on
    std::printf("mg4084_backup_manifest ac01c_clock: OK failing backup: %d attempt(s) in 10 checks one minute apart, next due "
                "+1 h; unreadable folder named a minute ago: 0 backups in 10 checks, 1 at +1 h\n", attempts);
    return 0;
}

int caseAc01cAhead(const QString& tmp) {
    auto store = songWith(utf8(tmp + "/song.sqlite"), 2);
    CHECK_OK(store);
    const UtcTime t0{1798761600000};  // 2027-01-01 00:00 UTC
    const UtcTime ahead{t0.ms + 365 * 24 * kHourMs};
    BackupPolicy policy;
    policy.keepScheduled = 1;
    // One backup at the first check, none in the ten checks after it, and the one made is still there.
    const auto oneBackup = [&]() -> int {
        auto sched = BackupScheduler::create(*store.value(), sqliteStoreOpener(), policy);
        CHECK_OK(sched);
        auto first = sched->tick(t0);
        CHECK_OK(first);
        CHECK(first.value().has_value());
        for (int i = 1; i <= 10; ++i) {
            auto r = sched->tick(UtcTime{t0.ms + i * kMinuteMs});
            CHECK_OK(r);
            CHECK(!r.value().has_value());
        }
        CHECK(!sched->status().lastFailure);
        CHECK(sched->status().nextDue && sched->status().nextDue->ms == t0.ms + 24 * kHourMs);
        auto listed = listBackups(policy.root);
        CHECK_OK(listed);
        bool there = false;
        for (const auto& l : listed.value()) there = there || (l.manifest && l.manifest->backupId == first.value()->manifest.backupId);
        CHECK(there);
        // After a restart the status names the backup just made, not the one dated a year ahead.
        auto again = BackupScheduler::create(*store.value(), sqliteStoreOpener(), policy);
        CHECK_OK(again);
        CHECK_OK(again->refresh(UtcTime{t0.ms + kHourMs}));
        CHECK(again->status().lastSuccessAt && again->status().lastSuccessAt->ms == t0.ms);
        return 0;
    };

    policy.root = utf8(tmp + "/damaged");
    const std::string damaged = policy.root + "/" + backupFolderName(ahead, 0xdeadbeefu);
    CHECK(QDir().mkpath(QString::fromStdString(damaged)));
    CHECK(writeFile(manifestPath(damaged), "{ not a manifest"));
    if (oneBackup() != 0) return 1;
    CHECK(fs::exists(mg::pathFromUtf8(damaged)));  // never removed

    policy.root = utf8(tmp + "/readable");
    {
        auto then = BackupScheduler::create(*store.value(), sqliteStoreOpener(), policy);
        CHECK_OK(then);
        auto r = then->tick(ahead);  // made while the clock was a year ahead
        CHECK_OK(r);
        CHECK(r.value().has_value());
    }
    if (oneBackup() != 0) return 1;

    // The same with retention tiers: both dates fall into one interval, and the backup just made stays.
    RotationInput in;
    in.policy.tiers = {{48, 48}};
    in.now = UtcTime{(t0.ms / (48 * kHourMs)) * 48 * kHourMs + kHourMs};
    in.liveRevisions = {"v1"};
    for (const auto& [dir, ms] : {std::pair{"r/now", in.now.ms}, std::pair{"r/ahead", in.now.ms + kHourMs}}) {
        BackupListing l;
        l.directory = dir;
        l.manifest.emplace();
        l.manifest->createdAt = UtcTime{ms};
        l.manifest->reason = BackupReason::Scheduled;
        l.manifest->snapshot.revisions = {"v1"};
        in.backups.push_back(l);
    }
    CHECK(planRotation(in).remove == std::vector<std::string>{"r/ahead"});

    // A try that failed while the clock was ahead, then the clock is set right in the same program.
    policy.root = utf8(tmp + "/failed");
    bool fail = true;
    StoreOpener opener = [&](const std::string& path, bool readOnly) -> mg::Result<std::unique_ptr<WorkspaceStore>> {
        if (fail) return mg::Result<std::unique_ptr<WorkspaceStore>>::fail("ws.store.io", "test: the copy cannot be opened");
        return sqliteStoreOpener()(path, readOnly);
    };
    auto sched = BackupScheduler::create(*store.value(), opener, policy);
    CHECK_OK(sched);
    CHECK(!sched->tick(ahead).ok());
    fail = false;
    auto right = sched->tick(t0);
    CHECK_OK(right);
    CHECK(right.value().has_value());
    std::printf("mg4084_backup_manifest ac01c_ahead: OK dated a year ahead, damaged and readable: 1 backup at the next check, "
                "0 in the 10 checks after it, kept with keep = 1; a failed try from that time holds nothing\n");
    return 0;
}

BackupListing readableScheduled(const std::string& dir, std::int64_t ms, const std::string& rev) {
    BackupListing l;
    l.directory = dir;
    BackupManifest m;
    m.backupId = mg::pathToUtf8(mg::pathFromUtf8(dir).filename());
    m.createdAt = UtcTime{ms};
    m.reason = BackupReason::Scheduled;
    m.snapshot.revisions = {rev};
    l.manifest = m;
    return l;
}

int caseAc01cSpace(const QString& tmp) {
    RotationInput in;
    in.policy.root = utf8(tmp);
    in.policy.keepScheduled = 7;
    in.policy.quotaBytes = 1ull << 30;  // 1 GiB
    const std::int64_t t0 = 1798761600000;
    in.backups.push_back(readableScheduled("r/20270101T000000000Z-00000001", t0, "v1"));
    in.backups.push_back(readableScheduled("r/20270102T000000000Z-00000002", t0 + 24 * kHourMs, "v1"));
    BackupListing bad;
    bad.directory = "r/20270103T000000000Z-00000003";
    bad.problem = mg::Error{"ws.backup.manifest", "the backup manifest is too large"};
    in.backups.push_back(bad);
    in.folderBytes[in.backups[0].directory] = 10ull << 20;
    in.folderBytes[in.backups[1].directory] = 10ull << 20;
    in.folderBytes[bad.directory] = 2ull << 30;  // 2 GiB unreadable
    in.liveRevisions = {"v1"};
    in.now = UtcTime{t0 + 48 * kHourMs};
    const RotationPlan plan = planRotation(in);
    CHECK(plan.remove.empty());

    // The status names unreadable folders with their size (a real folder of 3 MiB).
    const std::string root = utf8(tmp + "/backups");
    const std::string unreadable = utf8(tmp + "/backups/") + backupFolderName(UtcTime{t0}, 0x00c0ffeeu);
    CHECK(QDir().mkpath(QString::fromStdString(unreadable)));
    CHECK(writeFile(manifestPath(unreadable), std::string(3u << 20, ' ')));
    auto store = songWith(utf8(tmp + "/song.sqlite"), 1);
    CHECK_OK(store);
    BackupPolicy policy;
    policy.root = root;
    auto sched = BackupScheduler::create(*store.value(), sqliteStoreOpener(), policy);
    CHECK_OK(sched);
    CHECK_OK(sched->refresh(UtcTime{t0}));
    const std::string sentence = describeBackupStatus(sched->status(), UtcTime{t0});
    CHECK(sentence.find("1 unreadable backup folder(s) (3 MB) are kept untouched.") != std::string::npos);
    std::printf("mg4084_backup_manifest ac01c_space: OK 2 readable + 1 unreadable (2 GiB) over 1 GiB: %zu removed; status: %s\n",
                plan.remove.size(), sentence.c_str());
    return 0;
}

int caseAc02(const QString& tmp) {
    auto store = songWith(utf8(tmp + "/song.sqlite"), 3);
    CHECK_OK(store);
    BackupRequest req;
    req.root = utf8(tmp + "/backups");
    auto info = createBackup(*store.value(), req, sqliteStoreOpener());
    CHECK_OK(info);
    const std::string mp = manifestPath(info->directory);
    const std::string text = readFile(mp);
    CHECK(!text.empty() && text.front() == '{');
    // The same manifest content in 70 MiB (whitespace between tokens), as an earlier program could have written.
    const std::size_t pad = (70u << 20) - text.size();
    CHECK(writeFile(mp, "{" + std::string(pad, ' ') + text.substr(1)));
    CHECK(fileBytes(mp) > kMaxManifestBytes && fileBytes(mp) < kMaxFolderManifestBytes);
    auto listed = listBackups(req.root);
    CHECK_OK(listed);
    CHECK(listed->size() == 1);
    if (!listed->front().manifest) {
        std::fprintf(stderr, "listed as unreadable: %s %s\n", listed->front().problem->code.c_str(), listed->front().problem->message.c_str());
        return 1;
    }
    auto verified = verifyBackupFolder(info->directory, sqliteStoreOpener());
    CHECK_OK(verified);
    auto check = verifyBackupForRestore(info->directory, sqliteStoreOpener());
    CHECK_OK(check);
    CHECK(check->versionsChecked == info->manifest.snapshot.revisions.size());
    // Over 256 MiB: refused.
    CHECK(writeFile(mp, "{" + std::string(kMaxFolderManifestBytes, ' ') + text.substr(1)));
    auto over = verifyBackupFolder(info->directory, sqliteStoreOpener());
    CHECK(!over.ok() && over.error().code == "ws.backup.manifest");
    std::printf("mg4084_backup_manifest ac02: OK a 70 MiB manifest is listed, verified and restore-checked (%zu versions); "
                "over 256 MiB refused (%s: %s)\n", check->versionsChecked, over.error().code.c_str(), over.error().message.c_str());
    return 0;
}

// Child: a backup of `db` into `root` that ends the process right after the database copy.
int childKill(const std::string& db, const std::string& root) {
    auto st = SqliteWorkspaceStore::open(db);
    if (!st.ok()) return 3;
    BackupRequest req;
    req.root = root;
    req.faultForTest = [](std::string_view step, const std::string&) -> std::optional<mg::Error> {
        if (step == "copied") {
            std::fflush(stdout);
            std::_Exit(7);
        }
        return std::nullopt;
    };
    (void)createBackup(*st.value(), req, sqliteStoreOpener());
    return 4;  // not reached
}

int caseStagingKill(const QString& tmp) {
    const std::string db = utf8(tmp + "/song.sqlite");
    {
        auto store = songWith(db, 3);
        CHECK_OK(store);
    }
    const std::string root = utf8(tmp + "/backups");
    QProcess p;
    p.start(QStringLiteral(MG4084_PROBE), {QStringLiteral("mg4084_backup_manifest"), QStringLiteral("child_kill"),
                                           QString::fromStdString(db), QString::fromStdString(root)});
    CHECK(p.waitForFinished(120000));
    CHECK(p.exitCode() == 7);
    std::size_t staging = 0, other = 0;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(mg::pathFromUtf8(root), ec)) {
        if (mg::pathToUtf8(e.path().filename()).rfind(".staging-", 0) == 0) ++staging;
        else ++other;
    }
    CHECK(staging == 1 && other == 0);
    auto listed = listBackups(root);
    CHECK_OK(listed);
    CHECK(listed->empty());
    auto store = SqliteWorkspaceStore::open(db);
    CHECK_OK(store);
    BackupPolicy policy;
    policy.root = root;
    auto sched = BackupScheduler::create(*store.value(), sqliteStoreOpener(), policy);
    CHECK_OK(sched);
    CHECK_OK(sched->refresh(UtcTime{1798761600000}));
    CHECK(sched->status().backups == 0 && sched->status().invalid == 0);
    std::printf("mg4084_backup_manifest staging_kill: OK the process ended after the copy (exit %d): 1 .staging- folder, "
                "0 listed, 0 counted\n", p.exitCode());
    return 0;
}

int caseDiskFull(const QString& tmp) {
    auto store = songWith(utf8(tmp + "/song.sqlite"), 3);
    CHECK_OK(store);
    BackupRequest req;
    req.root = utf8(tmp + "/backups");
    req.faultForTest = [](std::string_view step, const std::string&) -> std::optional<mg::Error> {
        if (step == "copied") return mg::Error{"ws.store.disk_full", "database or disk is full"};
        return std::nullopt;
    };
    auto r = createBackup(*store.value(), req, sqliteStoreOpener());
    CHECK(!r.ok());
    CHECK(r.error().code == "ws.store.disk_full");
    CHECK(entriesIn(req.root) == 0);
    std::printf("mg4084_backup_manifest disk_full: OK refused (%s), 0 folders left\n", r.error().code.c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4084_backup_manifest, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg4084_backup_manifest ac01|ac01b|ac01c_clock|ac01c_ahead|ac01c_space|ac02|staging_kill|disk_full\n");
        return 2;
    }
    const std::string c = argv[1];
    if (c == "child_kill" && argc == 4) return childKill(argv[2], argv[3]);
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    if (c == "ac01") return caseAc01(dir.path());
    if (c == "ac01b") return caseAc01b(dir.path());
    if (c == "ac01c_clock") return caseAc01cClock(dir.path());
    if (c == "ac01c_ahead") return caseAc01cAhead(dir.path());
    if (c == "ac01c_space") return caseAc01cSpace(dir.path());
    if (c == "ac02") return caseAc02(dir.path());
    if (c == "staging_kill") return caseStagingKill(dir.path());
    if (c == "disk_full") return caseDiskFull(dir.path());
    std::fprintf(stderr, "unknown case %s\n", c.c_str());
    return 2;
}
