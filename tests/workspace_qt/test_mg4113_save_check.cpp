// MG-4113: a save's check does not grow with the song's history. The person's way: `midigenesis_ws studio edit apply`
// and `midigenesis_ws health` (run in-process through mg::wscli::run, as tests/cli/studio/edit/test_r6_studio_edit.cpp
// does) on song folders this test makes in a temporary directory. The write check's count is read by running the same
// check (ws::checkWriteScope) on the folder the command writes into (spec Clarification 1: no new envelope field).
// Nothing is contacted.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <fstream>
#include <sstream>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/health.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

using namespace mg;
using namespace mg::ws;

namespace {
std::string u8(const QString& s) { return s.toUtf8().toStdString(); }
std::string dbOf(const std::string& dir) { return dir + "/" + kDatabaseFileName; }

struct Out {
    int code = -1;
    std::string out, err;
    Json json() const {
        auto j = Json::parse(out);
        return j.ok() ? j.value() : Json();
    }
};
Out runWs(std::vector<std::string> args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

QByteArray dbHash(const std::string& dir) {
    QCryptographicHash h(QCryptographicHash::Sha256);
    for (const std::string& name : {dbOf(dir), dbOf(dir) + "-wal"}) {
        QFile f(QString::fromStdString(name));
        h.addData(QByteArray::fromStdString(name));
        if (f.open(QIODevice::ReadOnly)) h.addData(f.readAll());
    }
    return h.result();
}

Composition song(int pitch) {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    t.notes.push_back({c.allocateId(), 0, 480, pitch, 90});
    c.tracks.push_back(t);
    return c;
}

// A song folder with `edits` stored edits after the new workspace (pitches 40, 41, ... wrapping inside 40..99).
bool makeSong(const std::string& dir, int edits) {
    if (!QDir().mkpath(QString::fromStdString(dir))) return false;
    auto store = SqliteWorkspaceStore::open(dbOf(dir));
    if (!store.ok()) return false;
    auto svc = WorkspaceService::create(*store.value(), "mg4113");
    if (!svc.ok()) return false;
    auto bridge = DocumentBridge::attach(svc.value());
    if (!bridge.ok()) return false;
    Composition c = song(40);
    for (int i = 0; i < edits; ++i) {
        if (i > 0) c.tracks[0].notes[0].pitch = 40 + (i % 60);
        if (!bridge.value().edit(c, "edit " + std::to_string(i)).ok()) return false;
    }
    return true;
}

// Versions on main, newest first (read-only; nothing written).
std::vector<RevisionSummary> versions(const std::string& dir) {
    SqliteOptions ro;
    ro.readOnly = true;
    auto store = SqliteWorkspaceStore::open(dbOf(dir), ro);
    if (!store.ok()) return {};
    auto svc = WorkspaceService::open(*store.value());
    if (!svc.ok()) return {};
    auto h = svc.value().history("main", 1000);
    return h.ok() ? h.value() : std::vector<RevisionSummary>{};
}

// The write check the studio command line runs, on the same folder (read-only).
WriteScopeReport writeCheck(const std::string& dir) {
    SqliteOptions ro;
    ro.readOnly = true;
    auto store = SqliteWorkspaceStore::open(dbOf(dir), ro);
    if (!store.ok()) return {};
    auto r = checkWriteScope(*store.value());
    return r.ok() ? r.value() : WriteScopeReport{{"check failed: " + r.error().code}, 0, 0};
}

// One transpose of the newest version's first note through `midigenesis_ws studio edit apply`.
Out studioWrite(const std::string& dir, const std::string& opsFile) {
    const auto vs = versions(dir);
    if (vs.empty()) return {};
    SqliteOptions ro;
    ro.readOnly = true;
    std::int64_t note = 0;
    {
        auto store = SqliteWorkspaceStore::open(dbOf(dir), ro);
        if (!store.ok()) return {};
        auto svc = WorkspaceService::open(*store.value());
        if (!svc.ok()) return {};
        auto s = svc.value().snapshot("main");
        if (s.ok() && !s.value().envelope.score.tracks.empty() && !s.value().envelope.score.tracks[0].notes.empty())
            note = static_cast<std::int64_t>(s.value().envelope.score.tracks[0].notes[0].id);
    }
    {
        std::ofstream f(opsFile, std::ios::binary);
        f << "[{\"op\":\"transpose\",\"notes\":[" << note << "],\"semitones\":1}]";
    }
    return runWs({"studio", "edit", "apply", "--ops", opsFile, "--base-revision", vs.front().record.id.str(), "--project", dir, "--json"});
}

// Changes one byte of the stored music `scoreHash` through the test's own connection.
bool damage(const std::string& dir, const std::string& scoreHash) {
    bool updated = false;
    {
        QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4113_damage"));
        c.setDatabaseName(QString::fromStdString(dbOf(dir)));
        if (!c.open()) return false;
        QSqlQuery get(c);
        get.prepare(QStringLiteral("SELECT data FROM blobs WHERE hash = ?"));
        get.addBindValue(QString::fromStdString(scoreHash));
        if (get.exec() && get.next()) {
            QByteArray data = get.value(0).toByteArray();
            get.finish();
            data[data.size() / 2] = static_cast<char>(data[data.size() / 2] ^ 0x01);
            QSqlQuery q(c);
            q.prepare(QStringLiteral("UPDATE blobs SET data = ? WHERE hash = ?"));
            q.addBindValue(data);
            q.addBindValue(QString::fromStdString(scoreHash));
            updated = q.exec() && q.numRowsAffected() == 1;
            q.finish();
        }
        QSqlQuery ck(c);
        (void)ck.exec(QStringLiteral("PRAGMA wal_checkpoint(TRUNCATE)"));
        ck.finish();
        c.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg4113_damage"));
    return updated;
}
}  // namespace

class TestMg4113SaveCheck : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;
    std::string path(const char* name) { return u8(tmp_.path() + "/" + name); }

private slots:
    // AC-1: the write check after 200 versions reads at most 1.2 times the objects of the first; both writes stored.
    void checkDoesNotGrow() {
        const std::string one = path("one.mgworkspace"), many = path("many.mgworkspace");
        QVERIFY(makeSong(one, 1));
        QVERIFY(makeSong(many, 200));
        const std::size_t before1 = versions(one).size(), before200 = versions(many).size();
        QVERIFY(before200 >= 200);
        const WriteScopeReport c1 = writeCheck(one), c200 = writeCheck(many);
        // The message is evaluated even when the check passes, so it reads a problem only when there is one.
        const std::string firstProblem = !c1.problems.empty() ? c1.problems.front() : !c200.problems.empty() ? c200.problems.front() : std::string();
        QVERIFY2(c1.problems.empty() && c200.problems.empty(), firstProblem.c_str());
        QVERIFY(c1.objectsRead > 0);
        qInfo("mg4113 ac01: objects read %zu (1 edit) and %zu (200 edits), branches %zu", c1.objectsRead, c200.objectsRead,
              c200.branchesChecked);
        QVERIFY2(c200.objectsRead * 10 <= c1.objectsRead * 12, "the write check grows with the history");
        const Out w1 = studioWrite(one, path("ops1.json")), w200 = studioWrite(many, path("ops200.json"));
        QVERIFY2(w1.code == 0, w1.out.c_str());
        QVERIFY2(w200.code == 0, w200.out.c_str());
        QCOMPARE(versions(one).size(), before1 + 1);
        QCOMPARE(versions(many).size(), before200 + 1);
    }

    // AC-2: a damaged older version is still named by health; a write that builds on the intact newest one is stored.
    void damagedOlderStillNamed() {
        const std::string dir = path("older.mgworkspace");
        QVERIFY(makeSong(dir, 3));
        const auto vs = versions(dir);
        QVERIFY(vs.size() >= 3);
        QVERIFY(damage(dir, vs[vs.size() - 2].record.scoreHash));  // the first edit: an older version
        const Out h = runWs({"health", dir, "--json"});
        QCOMPARE(h.code, mg::wscli::kExitValidation);
        QVERIFY2(h.json()["problems"].size() >= 1, h.out.c_str());
        QVERIFY(!h.json()["writesAllowed"].asBool());
        const Out w = studioWrite(dir, path("ops-older.json"));
        QVERIFY2(w.code == 0, w.out.c_str());
        QCOMPARE(versions(dir).size(), vs.size() + 1);
        qInfo("mg4113 ac02: health problems %zu; the studio write was stored", h.json()["problems"].size());
    }

    // FR-003: a write that uses a damaged older version is refused before anything is stored: an undo reads that version, and an edit
    // that brings its music back would use its stored copy. The same two writes on an intact copy of the song are stored.
    void damagedOlderRefusesTheWriteThatUsesIt() {
        for (const bool broken : {false, true}) {
            const std::string dir = path(broken ? "used-broken.mgworkspace" : "used-intact.mgworkspace");
            QVERIFY(makeSong(dir, 3));  // pitches 40, 41, 42
            const auto vs = versions(dir);
            QVERIFY(vs.size() >= 3);
            const std::string older = vs[1].record.scoreHash;  // the version before the newest
            if (broken) QVERIFY(damage(dir, older));
            const std::size_t count = vs.size();
            for (const bool byUndo : {false, true}) {
                const auto was = versions(dir);
                QString code;
                {
                    auto store = SqliteWorkspaceStore::open(dbOf(dir));
                    QVERIFY(store.ok());
                    auto svc = WorkspaceService::open(*store.value());
                    QVERIFY(svc.ok());
                    auto bridge = DocumentBridge::attach(svc.value());
                    QVERIFY(bridge.ok());
                    Composition back = bridge.value().score();
                    back.tracks[0].notes[0].pitch = 41;
                    const auto r = byUndo ? bridge.value().undo() : bridge.value().edit(back, "the older music again");
                    if (!r.ok()) code = QString::fromStdString(r.error().code);
                }
                const auto now = versions(dir);
                if (broken) {
                    QCOMPARE(code, QStringLiteral("ws.blob.corrupt"));
                    QCOMPARE(now.size(), count);
                    QCOMPARE(now.front().record.id.str(), was.front().record.id.str());
                } else {
                    QCOMPARE(code, QString());
                    QCOMPARE(now.size(), was.size() + 1);
                    // The edit really used the stored copy of the older version, and the undo went back to the version before it.
                    QCOMPARE(now.front().record.scoreHash, byUndo ? vs.front().record.scoreHash : older);
                }
            }
        }
    }

    // AC-3: a damaged newest version refuses the write before anything is stored, naming it.
    void damagedNewestRefused() {
        const std::string dir = path("newest.mgworkspace");
        QVERIFY(makeSong(dir, 3));
        const auto vs = versions(dir);
        QVERIFY(!vs.empty());
        QVERIFY(damage(dir, vs.front().record.scoreHash));
        const WriteScopeReport c = writeCheck(dir);
        QCOMPARE(c.problems.size(), std::size_t(1));
        const QByteArray before = dbHash(dir);
        const std::string opsFile = path("ops-newest.json");
        {
            std::ofstream f(opsFile, std::ios::binary);
            f << "[{\"op\":\"transpose\",\"notes\":[1],\"semitones\":1}]";
        }
        const Out w = runWs({"studio", "edit", "apply", "--ops", opsFile, "--base-revision", vs.front().record.id.str(), "--project", dir, "--json"});
        QVERIFY2(w.code != 0, w.out.c_str());
        QCOMPARE(QString::fromStdString(w.json()["error"]["code"].asString()), QStringLiteral("ws.health.corrupt"));
        QVERIFY2(w.json()["error"]["message"].asString().find("first problem") != std::string::npos, w.out.c_str());
        QCOMPARE(dbHash(dir), before);
        qInfo("mg4113 ac03: exit %d, %s", w.code, w.json()["error"]["message"].asString().c_str());
    }
};

MG_QTEST_MAIN(test_mg4113_save_check, TestMg4113SaveCheck)
#include "test_mg4113_save_check.moc"
