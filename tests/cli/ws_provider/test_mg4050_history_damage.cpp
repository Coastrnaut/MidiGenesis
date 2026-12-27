// MG-4050: `midigenesis_ws validate`, `health` and the write guard report damage in the history graph
// (specs/4050-mg-4050-validate-checks-history-graph). One letter of "base_revision" in a version's commit record is
// changed so that the JSON stays valid (an outside edit of the database, as MG-564's check plants it): validate and
// health end 5 and name ws.graph.commit_record; a writing command is refused with ws.health.corrupt, names the problem
// and the ways out, and leaves the database byte-identical; read-only commands still work; a clean song is unchanged.
// In process through the command line's entry. Planted: the history check not called; these checks fail.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "midigenesis/workspace_qt/write_check.h"
#include "ws_cli.h"

using namespace mg;

namespace {

struct Out {
    int code = -1;
    std::string out, err;
    Json json() const {
        auto j = Json::parse(out);
        return j.ok() ? j.value() : Json();
    }
};

Out runWs(const std::vector<std::string>& args, const std::string& stdinText = {}) {
    std::ostringstream o, e;
    std::istringstream in(stdinText);
    Out r;
    r.code = wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

QString dbPath(const std::string& dir) { return QDir(QString::fromStdString(dir)).filePath(QString::fromLatin1(ws::kDatabaseFileName)); }

QByteArray dbHash(const std::string& dir) {
    QFile f(dbPath(dir));
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
}

// A song with two versions after the first (two edits on main).
bool makeSong(const std::string& dir) {
    if (runWs({"create", dir, "--title", "History"}).code != 0) return false;
    auto store = ws::sqliteStoreOpener()(dir + "/" + ws::kDatabaseFileName, false);
    if (!store.ok()) return false;
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return false;
    for (int k = 0; k < 2; ++k) {
        Composition c;
        c.title = "History";
        Track t;
        t.id = c.allocateId();
        t.name = "Lead";
        for (int b = 0; b < 4 + k; ++b) t.notes.push_back({c.allocateId(), b * 480, 400, 60 + b, 90});
        c.tracks = {t};
        auto head = svc->snapshot("main").value();
        ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::ManualEdit, "edit", "edit", {}};
        if (!svc->commit(req, ws::Actor::user()).ok()) return false;
    }
    return true;
}

// One letter of "base_revision" in the newest revision.committed record, the JSON still valid (an outside edit).
bool damageCommitRecord(const std::string& dir) {
    static std::atomic<int> n{0};
    const QString name = QStringLiteral("mg4050_edit_%1").arg(n++);
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(dbPath(dir));
        if (db.open()) {
            QSqlQuery q(db);
            ok = q.exec(QStringLiteral("UPDATE events SET payload = replace(payload, '\"base_revision\"', '\"base_revisiom\"') "
                                       "WHERE seq = (SELECT max(seq) FROM events WHERE kind = 'revision.committed' AND payload LIKE '%\"base_revision\"%')")) &&
                 q.numRowsAffected() == 1;
            if (!ok) qWarning() << q.lastError().text();
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(name);
    return ok;
}

// Reader W (2026-12-23): the song's own record holds a creation time of the right length that is no time, so the history
// cannot be opened at all (WorkspaceService::open refuses), while the database itself is sound.
bool damageWorkspaceRecord(const std::string& dir) {
    static std::atomic<int> n{0};
    const QString name = QStringLiteral("mg4050_ws_%1").arg(n++);
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(dbPath(dir));
        if (db.open()) {
            QSqlQuery q(db);
            ok = q.exec(QStringLiteral("UPDATE workspace SET created_at = 'xxxxxxxxxxxxxxxxxxxxxxxx' WHERE singleton = 1")) && q.numRowsAffected() == 1;
            if (!ok) qWarning() << q.lastError().text();
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(name);
    return ok;
}

// MG-4050 T016 (research R305): one character further on in the event id of the revision.committed record of an older
// version (not the newest), so the table's own checks still take it; with `alsoBase` one letter of base_revision as well
// (the second damage hid the first).
bool damageEventId(const std::string& dir, bool alsoBase) {
    static std::atomic<int> n{0};
    const QString name = QStringLiteral("mg4050_id_%1").arg(n++);
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(dbPath(dir));
        if (db.open()) {
            QSqlQuery q(db);
            const QString older = QStringLiteral(
                "(SELECT max(seq) FROM events WHERE kind = 'revision.committed' AND payload LIKE '%\"base_revision\"%' AND seq < "
                "(SELECT max(seq) FROM events WHERE kind = 'revision.committed'))");
            ok = q.exec(QStringLiteral("UPDATE events SET id = substr(id, 1, 9) || (CASE substr(id, 10, 1) WHEN '0' THEN '1' ELSE '0' END) || "
                                       "substr(id, 11) WHERE seq = ") + older) &&
                 q.numRowsAffected() == 1;
            if (ok && alsoBase)
                ok = q.exec(QStringLiteral("UPDATE events SET payload = replace(payload, '\"base_revision\"', '\"base_revisiom\"') WHERE seq = ") +
                            older) &&
                     q.numRowsAffected() == 1;
            if (!ok) qWarning() << q.lastError().text();
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(name);
    return ok;
}

const char* kWrite = R"({"schema":"mg.workspace.command/1","command":"branch.create","params":{"name":"idea","kind":"draft","from":"main"}})";

bool mentionsHistory(const std::string& text) { return text.find("history: ws.graph.commit_record rev_") != std::string::npos; }

}  // namespace

class TestMg4050HistoryDamage : public QObject {
    Q_OBJECT
private slots:
    void validateAndHealthNameHistory() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        QVERIFY(makeSong(dir));
        QCOMPARE(runWs({"validate", dir}).code, 0);
        QCOMPARE(runWs({"health", dir}).code, 0);
        QVERIFY(damageCommitRecord(dir));
        const Out v = runWs({"validate", dir});
        QVERIFY2(v.code == 5 && mentionsHistory(v.out), (v.out + v.err).c_str());
        const Out vj = runWs({"validate", dir, "--json"});
        QCOMPARE(vj.code, 5);
        bool listed = false;
        const Json vjj = vj.json();  // kept alive: a range-for does not extend the temporary
        for (const Json& p : vjj["problems"].asArray()) listed = listed || mentionsHistory(p.asString());
        QVERIFY2(listed, vj.out.c_str());
        const Out h = runWs({"health", dir});
        QVERIFY2(h.code == 5 && mentionsHistory(h.out), (h.out + h.err).c_str());
        QVERIFY(h.out.find("integrity  problems") != std::string::npos && h.out.find("can save   no") != std::string::npos);
    }

    // MG-4050 T016 (research R305): a changed character of an older version's event id, alone or with a changed
    // base_revision, is named by validate and health (it passed as "no problems found" and "integrity ok").
    void eventIdDamageNamed() {
        for (const bool alsoBase : {false, true}) {
            QTemporaryDir d;
            const std::string dir = d.filePath("song").toStdString();
            QVERIFY(makeSong(dir));
            QVERIFY(damageEventId(dir, alsoBase));
            const Out v = runWs({"validate", dir});
            QVERIFY2(v.code == 5 && mentionsHistory(v.out), (v.out + v.err).c_str());
            const Out h = runWs({"health", dir});
            QVERIFY2(h.code == 5 && h.out.find("can save   no") != std::string::npos, (h.out + h.err).c_str());
        }
    }

    // Reader W: `health` never says ok when the history cannot be opened; it names the problem and saving stops.
    void healthHistoryUnreadable() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        QVERIFY(makeSong(dir));
        QVERIFY(damageWorkspaceRecord(dir));
        const QByteArray before = dbHash(dir);
        const Out h = runWs({"health", dir});
        QVERIFY2(h.code == 5 && h.out.find("history: ws.store.corrupt: the history cannot be read") != std::string::npos, (h.out + h.err).c_str());
        QVERIFY2(h.out.find("integrity  problems") != std::string::npos && h.out.find("can save   no") != std::string::npos, h.out.c_str());
        const Out hj = runWs({"health", dir, "--json"});
        QVERIFY2(hj.code == 5 && hj.out.find("the history cannot be read") != std::string::npos, hj.out.c_str());
        QCOMPARE(dbHash(dir), before);
    }

    // T015: `validate` says it in the same words, and the write guard refuses instead of passing a history it could not check.
    void validateHistoryUnreadable() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        QVERIFY(makeSong(dir));
        QVERIFY(damageWorkspaceRecord(dir));
        const QByteArray before = dbHash(dir);
        const std::string words = "history: ws.store.corrupt: the history cannot be read (";
        const Out v = runWs({"validate", dir});
        QVERIFY2(v.code == 5 && v.out.find(words) != std::string::npos, (v.out + v.err).c_str());
        const Out vj = runWs({"validate", dir, "--json"});
        bool listed = false;
        const Json vjj = vj.json();  // kept alive: a range-for does not extend the temporary
        for (const Json& p : vjj["problems"].asArray()) listed = listed || p.asString().rfind(words, 0) == 0;
        QVERIFY2(vj.code == 5 && listed, vj.out.c_str());
        {
            auto store = ws::sqliteStoreOpener()(dir + "/" + ws::kDatabaseFileName, true);
            QVERIFY(store.ok());
            auto* sqlite = dynamic_cast<ws::SqliteWorkspaceStore*>(store.value().get());
            QVERIFY(sqlite);
            ws::HealthGuardedStore guard(*sqlite, nullptr);
            // The unusable time is also a problem of the database itself, and the refusal names the first problem only,
            // database problems before the history (FR-004): both are counted, and the history one is in the guard's list.
            const ws::WriteCheckFacts facts = ws::writeCheckFacts(*sqlite);
            QCOMPARE(facts.problems.size(), std::size_t(2));
            QVERIFY2(facts.problems[1].rfind(words, 0) == 0, facts.problems[1].c_str());
            const Status refused = ws::recheckBeforeWrite(guard, *sqlite);
            QVERIFY2(!refused.ok() && refused.error().code == "ws.health.corrupt" &&
                         refused.error().message.find("first problem: " + facts.problems[0] + "; 2 problem(s) in all") != std::string::npos,
                     refused.ok() ? "the guard passed" : refused.error().message.c_str());
        }
        QCOMPARE(dbHash(dir), before);
    }

    // T014 (FR-005, SC-002): every committed song fixture, restored or imported into a folder of its own, is sound to the
    // history check and is written as before.
    void fixturesStayHealthy() {
        const QString fixtures = QStringLiteral(MG_FIXTURES_DIR);
        struct Made { QString name, file; std::vector<std::string> args; };
        std::vector<Made> songs;
        const auto addAll = [&](const QString& folder, const QString& filter, const std::vector<std::string>& args) {
            const QDir at(fixtures + folder);
            for (const QString& f : at.entryList({filter}, QDir::Files, QDir::Name)) songs.push_back({f, at.filePath(f), args});
        };
        addAll("/r6/archive", "*.mgarchive", {"restore"});
        QCOMPARE(songs.size(), std::size_t(2));
        addAll("/musicxml", "tempo_key_changes.mgproj", {"import", "--format", "mgproj"});
        addAll("/r6_export", "planted.mgproj", {"import", "--format", "mgproj"});
        QCOMPARE(songs.size(), std::size_t(4));
        addAll("/r6/main/songs", "main-*.mgl", {"import", "--format", "mgl"});
        QCOMPARE(songs.size(), std::size_t(28));
        QTemporaryDir d;
        for (const Made& s : songs) {
            const std::string dir = d.filePath(s.name + "-song").toStdString();
            std::vector<std::string> args{s.args[0], s.file.toStdString(), "--into", dir};
            args.insert(args.end(), s.args.begin() + 1, s.args.end());
            const Out in = runWs(args);
            QVERIFY2(in.code == 0, (s.name.toStdString() + ": " + in.out + in.err).c_str());
            const Out v = runWs({"validate", dir});
            QVERIFY2(v.code == 0 && v.out.find("history: ") == std::string::npos, (s.name.toStdString() + ": " + v.out + v.err).c_str());
            const Out w = runWs({"command", dir, "--request", "-"}, kWrite);
            QVERIFY2(w.code == 0, (s.name.toStdString() + ": " + w.out + w.err).c_str());
        }
        qInfo("mg4050_history_damage: OK %d fixtures sound and written", static_cast<int>(songs.size()));
    }

    void guardRefusesHistoryDamage() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        QVERIFY(makeSong(dir));
        QVERIFY(damageCommitRecord(dir));
        const QByteArray before = dbHash(dir);
        const Out w = runWs({"command", dir, "--request", "-"}, kWrite);
        QVERIFY2(w.code != 0, w.out.c_str());
        const std::string all = w.out + w.err;
        QVERIFY2(all.find("ws.health.corrupt") != std::string::npos && mentionsHistory(all), all.c_str());
        QVERIFY2(all.find("1 problem(s) in all") != std::string::npos && all.find("opens read-only") != std::string::npos &&
                     all.find("export an intact version") != std::string::npos && all.find("restore a backup into a new folder") != std::string::npos,
                 all.c_str());
        QCOMPARE(dbHash(dir), before);  // nothing written
        // read-only use still works
        QCOMPARE(runWs({"info", dir}).code, 0);
        const Out hist = runWs({"history", dir, "--json"});
        QCOMPARE(hist.code, 0);
        const std::string oldest = hist.json()["revisions"].asArray().back()["id"].asString();
        QCOMPARE(runWs({"export", dir, "--revision", oldest, "--out", d.filePath("old.json").toStdString(), "--format", "json"}).code, 0);
        const std::string archive = d.filePath("song.mgarchive").toStdString();
        QCOMPARE(runWs({"export", dir, "--out", archive}).code, 0);
        // check-archive is not blocked: it runs and gives its own report (the archive carries the damaged record, which its
        // own check already names), not the write guard's refusal
        const Out ca = runWs({"check-archive", archive});
        QVERIFY2(ca.out.find("commit record") != std::string::npos && (ca.out + ca.err).find("ws.health.corrupt") == std::string::npos,
                 (ca.out + ca.err).c_str());
        QCOMPARE(dbHash(dir), before);

        // a clean song saves as before
        const std::string clean = d.filePath("clean").toStdString();
        QVERIFY(makeSong(clean));
        const Out ok = runWs({"command", clean, "--request", "-"}, kWrite);
        QVERIFY2(ok.code == 0, (ok.out + ok.err).c_str());
    }

    // FR-003: the `studio` command family has its own opening for writes; it runs the same history check once there and
    // refuses with the same words, the database byte-identical; a clean song is written as before.
    void studioWriteRefused() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        QVERIFY(makeSong(dir));
        QVERIFY(damageCommitRecord(dir));
        const QByteArray before = dbHash(dir);
        const Out w = runWs({"studio", "branch", "create", "--name", "idea", "--project", dir, "--json"});
        QVERIFY2(w.code != 0, w.out.c_str());
        const std::string all = w.out + w.err;
        QVERIFY2(all.find("ws.health.corrupt") != std::string::npos && mentionsHistory(all), all.c_str());
        QVERIFY2(all.find("restore a backup into a new folder") != std::string::npos, all.c_str());
        QCOMPARE(dbHash(dir), before);  // nothing written
        const std::string clean = d.filePath("clean").toStdString();
        QVERIFY(makeSong(clean));
        const Out ok = runWs({"studio", "branch", "create", "--name", "idea", "--project", clean, "--json"});
        QVERIFY2(ok.code == 0, (ok.out + ok.err).c_str());
    }
};

MG_QTEST_GUILESS_MAIN(mg4050_history_damage, TestMg4050HistoryDamage)
#include "test_mg4050_history_damage.moc"
