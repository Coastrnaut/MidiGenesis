// MG-2459 (extends MG-350): storage faults during saves, on real SQLite workspace files with the MG-350 fault oracle
// (engine disk-full through the page limit, a statement hook at COMMIT). No real disk is filled or damaged.
// ac01: after a disk-full save failure the header names the last committed version as safe (never "Saved"), paid work
//       pauses and the stored song is unchanged; a second lock attempt on the same project folder is refused; three
//       writer-queue saves with a failing first COMMIT run one at a time in order and the head moves only to versions
//       of the saves that succeeded; once space is back one retry stores the change once and an export loads back.
// ac02: the recovery copy written while saving fails holds the unsaved notes themselves; for six fault kinds whose
//       store messages carry a path, the fault texts, the header (text, tooltip, spoken name, drafts) and the autosave
//       badge show no path.
// ac03: a child process killed inside the COMMIT of a save (after a stage checkpoint of the change's draft) leaves the
//       prior version intact and readable; the recovery scan is not clean and still holds the unresolved draft.
// Contract: specs/2459-mg-2459-extends-mg-350-disk-failure-handling/contracts/fault-text.md. Offline; test-time only.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QProcess>
#include <QTemporaryDir>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/shell/project_header.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/disk_fault.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/startup_recovery.h"
#include "midigenesis/workspace/writer_queue.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_OK(r) do { if (!(r).ok()) { std::fprintf(stderr, "CHECK failed: %s.ok(): %s %s (%s:%d)\n", #r, (r).error().code.c_str(), (r).error().message.c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace {

const char* kDraftKey = "studio.unsaved";

mg::Composition score(int offset, int notes) {
    mg::Composition c;
    c.title = "Faults";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < notes; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 120;
        n.duration = 120;
        n.pitch = 36 + (i * 7 + offset) % 60;
        n.velocity = 40 + (i + offset) % 80;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

std::string canon(const mg::Composition& c) { return mg::toJson(c).dump(); }

// The notes as (track, pitch, start, duration, velocity) rows: what the person hears.
std::vector<std::string> noteRows(const mg::Composition& c) {
    std::vector<std::string> rows;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            rows.push_back(t.name + ":" + std::to_string(n.pitch) + ":" + std::to_string(n.start) + ":" +
                           std::to_string(n.duration) + ":" + std::to_string(n.velocity));
    return rows;
}

struct Stored {
    std::string head;
    std::uint64_t sequence = 0;
    std::size_t versions = 0, problems = 999;
    std::string music;
    bool operator==(const Stored&) const = default;
};

// Independent oracle: a fresh read-only connection.
Stored stored(const std::string& db) {
    Stored s;
    SqliteOptions o;
    o.readOnly = true;
    auto store = SqliteWorkspaceStore::open(db, o);
    if (!store.ok()) return s;
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return s;
    auto snap = svc.value().snapshot("main");
    if (snap.ok()) {
        s.head = snap.value().revision.id.str();
        s.sequence = snap.value().token.sequence;
        s.music = canon(snap.value().envelope.score);
    }
    auto h = svc.value().history("main", kMaxHistoryLimit);
    if (h.ok()) s.versions = h.value().size();
    auto p = store.value()->integrityProblems();
    s.problems = p.ok() ? p.value().size() : 999;
    return s;
}

struct Song {
    std::unique_ptr<SqliteWorkspaceStore> store;
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> bridge;
    SaveTracker tracker;
    std::optional<EditAutosave> autosave;
    bool open(const std::string& db) {
        auto s = SqliteWorkspaceStore::open(db, SqliteOptions{});
        if (!s.ok()) return false;
        store = std::move(s).take();
        auto v = WorkspaceService::open(*store);
        if (!v.ok()) v = WorkspaceService::create(*store, "song");
        if (!v.ok()) return false;
        svc.emplace(std::move(v).take());
        auto b = DocumentBridge::attach(*svc);
        if (!b.ok()) return false;
        bridge.emplace(std::move(b).take());
        auto a = EditAutosave::create(*bridge, tracker, AutosaveOptions{0, 0});
        if (!a.ok()) return false;
        autosave.emplace(std::move(a).take());
        return true;
    }
    void close() {
        autosave.reset();
        bridge.reset();
        svc.reset();
        store.reset();
    }
};

// <root>/song/workspace.sqlite with one stored version of 64 notes.
std::string prepare(const QString& root) {
    QDir().mkpath(root + "/song");
    const std::string db = (root + "/song/" + kDatabaseFileName).toStdString();
    Song s;
    if (!s.open(db)) return {};
    (void)s.autosave->completed(score(0, 64), "seed", 0);
    s.close();
    return db;
}

mg::shell::HeaderView header(const Song& s, std::optional<CheckpointView> cv = std::nullopt) {
    mg::shell::HeaderInput in;
    in.songTitle = "Faults";
    in.mode = mg::shell::StorageMode::Attached;
    in.revisionToken = s.bridge->token();
    in.save = s.tracker.view();
    in.checkpoint = std::move(cv);
    return mg::shell::buildProjectHeader(in);
}

int caseAc01(const QString& root) {
    const std::string db = prepare(root);
    CHECK(!db.empty());
    const Stored before = stored(db);
    CHECK(before.versions >= 2 && before.problems == 0);
    const std::string folder = (root + "/song").toStdString();

    auto first = ProjectLock::tryAcquire(folder, "test");
    CHECK_OK(first);
    CHECK(first.value().diagnosis.status == LockStatus::Acquired && first.value().lock);

    Song s;
    CHECK(s.open(db));
    CHECK_OK(s.store->limitPagesForTest(0));  // the engine itself reports the disk as full
    const mg::Composition edited = score(3, 4000);
    (void)s.autosave->completed(edited, "big edit", 0);
    const SaveView failed = s.tracker.view();
    CHECK(failed.state == SaveState::Failed && failed.error && failed.error->code == "ws.store.disk_full");
    CHECK(!s.tracker.criticalPersistenceAvailable());  // paid work pauses
    const auto h = header(s);
    CHECK(h.save == mg::shell::HeaderSave::SaveFailed);
    CHECK(!h.savedRevision);
    CHECK(h.safeRevision && *h.safeRevision == before.sequence);  // the last committed version, named as safe
    CHECK(h.retryOffered);
    CHECK(h.saveState.text.find("revision " + std::to_string(before.sequence) + " is safe") != std::string::npos);
    CHECK(stored(db) == before);
    // A retry while the disk is still full fails again and changes nothing.
    (void)s.autosave->retry();
    CHECK(s.tracker.view().state == SaveState::Failed);
    CHECK(stored(db) == before);

    // The per-project lock holds during the fault: a second writer of the same project is refused.
    auto second = ProjectLock::tryAcquire(folder, "test");
    CHECK_OK(second);
    CHECK(second.value().diagnosis.status == LockStatus::HeldByOther && !second.value().lock);
    CHECK(!containsRawPath(second.value().diagnosis.message));
    CHECK(first.value().lock->held());

    // Writer queue on the same file: three saves, the first COMMIT fails; one at a time, in order.
    {
        SqliteWorkspaceStore* raw = nullptr;
        std::atomic<int> commitsSeen{0};
        auto q = WriterQueue::start([&]() -> mg::Result<std::shared_ptr<WorkspaceStore>> {
            auto st = SqliteWorkspaceStore::open(db, SqliteOptions{});
            if (!st.ok()) return st.error();
            std::shared_ptr<SqliteWorkspaceStore> shared(std::move(st).take().release());
            raw = shared.get();
            shared->setStatementHookForTest([&](const StatementInfo& i) -> std::optional<mg::Error> {
                if (i.phase == StatementPhase::Before && i.sql == "COMMIT" && commitsSeen++ == 0)
                    return mg::Error{"ws.store.io", "simulated I/O error at the commit statement"};
                return std::nullopt;
            });
            return std::shared_ptr<WorkspaceStore>(shared);
        });
        CHECK_OK(q);
        CHECK(raw != nullptr);
        std::mutex m;
        std::vector<std::string> trace;
        int inside = 0, maxInside = 0;
        std::vector<std::future<mg::Result<std::string>>> futures;
        for (int k = 0; k < 3; ++k) {
            futures.push_back(q.value()->submit<std::string>([&, k](WorkspaceService& svc) -> mg::Result<std::string> {
                {
                    std::lock_guard<std::mutex> g(m);
                    trace.push_back("enter" + std::to_string(k));
                    maxInside = std::max(maxInside, ++inside);
                }
                auto snap = svc.snapshot("main");
                if (!snap.ok()) return snap.error();
                auto env = applyManualEdit(snap.value().envelope, score(100 + k, 32), "queued edit");
                if (!env.ok()) return env.error();
                ChangeRequest r;
                r.branch = "main";
                r.baseToken = snap.value().token.str();
                r.proposed = std::move(env).take();
                r.reason = "queued edit";
                auto c = svc.commit(r, Actor::user());
                {
                    std::lock_guard<std::mutex> g(m);
                    --inside;
                    trace.push_back("leave" + std::to_string(k));
                }
                if (!c.ok()) return c.error();
                return c.value().revision.str();
            }));
        }
        std::vector<mg::Result<std::string>> results;
        for (auto& f : futures) results.push_back(f.get());
        q.value()->stop();
        CHECK(maxInside == 1);
        CHECK((trace == std::vector<std::string>{"enter0", "leave0", "enter1", "leave1", "enter2", "leave2"}));
        CHECK(!results[0].ok() && results[0].error().code == "ws.store.io");
        CHECK(results[1].ok() && results[2].ok());
        const Stored afterQueue = stored(db);
        CHECK(afterQueue.head == results[2].value());  // only a successful save's version is the head
        CHECK(afterQueue.versions == before.versions + 2);
        CHECK(afterQueue.music == canon(score(102, 32)));
        CHECK(afterQueue.problems == 0);
    }

    // Space is back: the open song's retry is now stale (the queue moved the head), so the person's edit is refused
    // without a write; the document is re-attached and the edit saved once.
    CHECK_OK(s.store->limitPagesForTest(1073741823));
    s.close();
    const Stored mid = stored(db);
    Song again;
    CHECK(again.open(db));
    (void)again.autosave->completed(edited, "big edit", 0);
    CHECK(again.tracker.view().state == SaveState::Saved);
    CHECK(again.tracker.criticalPersistenceAvailable());
    const auto saved = header(again);
    CHECK(saved.save == mg::shell::HeaderSave::Saved && saved.savedRevision);
    again.close();
    const Stored after = stored(db);
    CHECK(after.versions == mid.versions + 1);
    CHECK(*saved.savedRevision == after.sequence);
    CHECK(after.music == canon(edited) && after.problems == 0);
    // Export once writable: the stored song as a project file in another folder.
    QDir().mkpath(root + "/export");
    const std::string out = (root + "/export/song.mgproj").toStdString();
    {
        SqliteOptions o;
        o.readOnly = true;
        auto st = SqliteWorkspaceStore::open(db, o);
        CHECK_OK(st);
        auto svc = WorkspaceService::open(*st.value());
        CHECK_OK(svc);
        auto snap = svc.value().snapshot("main");
        CHECK_OK(snap);
        CHECK_OK(mg::saveProject(out, snap.value().envelope.score));
    }
    auto loaded = mg::loadProject(out);
    CHECK_OK(loaded);
    CHECK(canon(loaded.value()) == canon(edited));
    CHECK_OK(first.value().lock->release());
    std::printf("mg2459_disk_failure ac01: OK disk full kept revision %llu safe (header save_failed, retry offered, paid work "
                "paused, stored song unchanged); second lock refused; writer queue ran 3 saves one at a time in order "
                "(first failed, head moved only to successful versions); retry stored once; export loads back\n",
                static_cast<unsigned long long>(before.sequence));
    return 0;
}

int caseAc02(const QString& root) {
    const std::string db = prepare(root);
    CHECK(!db.empty());
    const Stored before = stored(db);
    Song s;
    CHECK(s.open(db));
    // An edit that adds 8 notes, while the disk is full.
    mg::Composition edited = s.bridge->score();
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = edited.allocateId();
        n.start = 64 * 120 + i * 60;
        n.duration = 60;
        n.pitch = 72 + i;
        n.velocity = 90;
        edited.tracks[0].notes.push_back(n);
    }
    CHECK_OK(s.store->limitPagesForTest(0));
    // Large enough that the page limit refuses it.
    mg::Composition big = edited;
    for (int i = 0; i < 3000; ++i) {
        mg::Note n;
        n.id = big.allocateId();
        n.start = 100000 + i * 30;
        n.duration = 30;
        n.pitch = 40 + i % 40;
        n.velocity = 50 + i % 60;
        big.tracks[0].notes.push_back(n);
    }
    (void)s.autosave->completed(big, "add notes", 0);
    CHECK(s.tracker.view().state == SaveState::Failed);
    CHECK(stored(db) == before);
    QDir().mkpath(root + "/elsewhere");
    auto copy = writeRecoveryCopy((root + "/elsewhere").toStdString(), big, utcNow(), (root + "/song").toStdString());
    CHECK_OK(copy);
    auto loaded = mg::loadProject(copy.value());
    CHECK_OK(loaded);
    const auto rows = noteRows(loaded.value());
    CHECK(rows == noteRows(big));  // every unsaved note, not just a file
    CHECK(rows.size() == 64 + 8 + 3000);
    {
        SqliteOptions o;
        o.readOnly = true;
        auto st = SqliteWorkspaceStore::open(db, o);
        CHECK_OK(st);
        auto svc = WorkspaceService::open(*st.value());
        CHECK_OK(svc);
        CHECK(noteRows(svc.value().snapshot("main").value().envelope.score) != rows);
    }
    for (const auto& r : noteRows(edited)) CHECK(std::find(rows.begin(), rows.end(), r) != rows.end());

    // Path oracle: what a store error can carry.
    const std::string dbPath = db;
    const std::string folderPath = (root + "/song").toStdString();
    const std::string nativePath = QDir::toNativeSeparators(QString::fromStdString(db)).toStdString();
    for (const std::string& p : {dbPath, folderPath, nativePath, std::string("workspace.sqlite-wal"),
                                 std::string("C:\\Users\\someone\\Music\\song.mgproj"), std::string("/home/someone/song")})
        CHECK(containsRawPath("unable to open database file " + p));
    for (const char* plain : {"The disk is full, so the change could not be saved.", "checkpoint write failed", "disk I/O error",
                              "simulated I/O error at the commit statement", "database or disk is full"})
        CHECK(!containsRawPath(plain));
    std::size_t kinds = 0;
    for (const char* code : {"ws.store.disk_full", "ws.store.permission", "ws.store.busy", "ws.store.io", "ws.store.corrupt",
                             "ws.store.other"}) {
        const mg::Error e{code, "unable to open database file " + nativePath + " (" + dbPath + ")"};
        const DiskFault f = classifyStoreFailure(e);
        CHECK(!containsRawPath(f.message) && !containsRawPath(f.action));
        CHECK(!containsRawPath(personFaultText(e)) && !personFaultText(e).empty());
        // Header and badge built from a failed save carrying this error.
        SaveTracker t;
        t.markPending();
        t.beginSave();
        t.failed(e);
        mg::shell::HeaderInput in;
        in.songTitle = "Faults";
        in.mode = mg::shell::StorageMode::Attached;
        in.revisionToken = s.bridge->token();
        in.save = t.view();
        CheckpointView cv;
        cv.error = e;
        in.checkpoint = cv;
        const auto hv = mg::shell::buildProjectHeader(in);
        CHECK(hv.save == mg::shell::HeaderSave::SaveFailed);
        for (const std::string& text : {hv.saveState.text, hv.saveState.tooltip, hv.saveState.accessibleName, hv.drafts.text,
                                        hv.drafts.tooltip, hv.drafts.accessibleName}) {
            if (containsRawPath(text)) std::fprintf(stderr, "path in header text: %s\n", text.c_str());
            CHECK(!containsRawPath(text));
            CHECK(text.find(dbPath) == std::string::npos && text.find(nativePath) == std::string::npos);
        }
        const SaveBadge b = saveBadge(t.view());
        CHECK(b.state == BadgeState::Failed && b.text.rfind("Save failed: ", 0) == 0);
        CHECK(!containsRawPath(b.text));
        ++kinds;
    }
    CHECK(kinds == 6);
    // A message without a path is still shown as it is (existing wording unchanged).
    CHECK(personFaultText(mg::Error{"ws.checkpoint.write", "checkpoint write failed"}) == "checkpoint write failed");
    s.close();
    std::printf("mg2459_disk_failure ac02: OK recovery copy holds all %zu notes of the unsaved music (8 added notes "
                "included); 6 of 6 fault kinds with path-carrying store messages show no path in fault texts, header "
                "(text, tooltip, spoken name, drafts) or badge\n",
                rows.size());
    return 0;
}

// Child: open the song, checkpoint the change's draft at a stage, then save the change; block inside its COMMIT.
int child(const std::string& db) {
    Song s;
    if (!s.open(db)) return 3;
    auto sched = CheckpointScheduler::create(*s.svc, "main", &s.tracker, CheckpointOptions{}, 0);
    if (!sched.ok()) return 4;
    const mg::Composition change = score(21, 64);
    if (!sched.value().setDraft(kDraftKey, canon(change)).ok()) return 5;
    if (!sched.value().stage(1000).ok()) return 6;
    s.store->setStatementHookForTest([&](const StatementInfo& i) -> std::optional<mg::Error> {
        if (i.phase == StatementPhase::Before && i.sql == "COMMIT") {
            std::printf("READY commit\n");
            std::fflush(stdout);
            std::string line;
            for (;;) std::getline(std::cin, line);  // blocks until killed
        }
        return std::nullopt;
    });
    (void)s.autosave->completed(change, "edit", 2000);
    return 7;  // never reached: the parent kills the process inside the commit
}

int caseAc03(const QString& root, const QString& self) {
    const std::string db = prepare(root);
    CHECK(!db.empty());
    const Stored before = stored(db);
    QProcess p;
    p.setProgram(self);
    p.setArguments({QStringLiteral("mg2459_disk_failure"), QStringLiteral("child"), QString::fromStdString(db)});
    p.start();
    CHECK(p.waitForStarted(30000));
    QByteArray out;
    for (int i = 0; i < 600 && !out.contains("READY commit"); ++i) {
        p.waitForReadyRead(100);
        out += p.readAllStandardOutput();
        if (p.state() == QProcess::NotRunning) break;
    }
    if (!out.contains("READY commit")) std::fprintf(stderr, "child output: %s / %s\n", out.constData(), p.readAllStandardError().constData());
    CHECK(out.contains("READY commit"));
    p.kill();  // TerminateProcess: no destructor, no close, no rollback by the process itself
    CHECK(p.waitForFinished(30000));

    const Stored after = stored(db);
    CHECK(after.head == before.head && after.versions == before.versions);
    CHECK(after.music == before.music);  // the prior committed content reads back exactly
    CHECK(after.problems == 0);
    Song reopened;
    CHECK(reopened.open(db));
    CHECK(canon(reopened.bridge->score()) == before.music);
    auto scan = scanRecovery(*reopened.svc, "main");
    CHECK_OK(scan);
    CHECK(scan.value().condition != SessionCondition::Clean);  // the cut-off save is not reported as clean
    CHECK(scan.value().head.revision.id.str() == before.head);
    CHECK(scan.value().checkpoint && scan.value().checkpoint->draft);
    auto drafts = DraftBundle::parse(*scan.value().checkpoint->draft);
    CHECK_OK(drafts);
    const auto unresolved = drafts.value().get(kDraftKey);
    CHECK(unresolved && *unresolved == canon(score(21, 64)));  // the newest change is still retrievable
    CHECK(*unresolved != before.music);                          // and it is not the stored head
    CHECK(reopened.tracker.view().state != SaveState::Saved);   // never shown as saved
    const auto hv = header(reopened);
    CHECK(hv.save != mg::shell::HeaderSave::Saved);
    std::string reasons;
    for (const auto& r : scan.value().reasons) reasons += r + " ";
    CHECK(!containsRawPath(reasons));
    reopened.close();
    std::printf("mg2459_disk_failure ac03: OK child killed inside the commit; revision %llu intact and readable; scan %s "
                "with the unresolved draft kept (not saved, not dropped)\n",
                static_cast<unsigned long long>(before.sequence), std::string(sessionConditionName(scan.value().condition)).c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2459_disk_failure, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg2459_disk_failure ac01|ac02|ac03|child <db>\n");
        return 2;
    }
    const std::string c = argv[1];
    if (c == "child" && argc >= 3) return child(argv[2]);
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    if (c == "ac01") return caseAc01(dir.path());
    if (c == "ac02") return caseAc02(dir.path());
    if (c == "ac03") return caseAc03(dir.path(), QCoreApplication::applicationFilePath());
    std::fprintf(stderr, "unknown case %s\n", c.c_str());
    return 2;
}
