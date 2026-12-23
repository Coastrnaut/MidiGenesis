// MG-4114: a damage message names the version and its date (specs/4114-mg-4114-damage-names-version-and-date). A song
// committed as A, B, A, B, A (A's music used by three versions), the newest named "Chorus"; one changed byte in A's stored
// music (an outside edit of the database). `validate` (text and JSON), a refused `export` of the newest version and the
// `studio` command on `--project` (the path the MCP studio tools share) keep code, exit and text and add the newest version
// using it, its date, name, part and the count. Planted: hash only (no words); these checks fail.
#include "mg_test_main.h"
#include <QDir>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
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

Out runWs(const std::vector<std::string>& args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

QString dbPath(const std::string& dir) { return QDir(QString::fromStdString(dir)).filePath(QString::fromLatin1(ws::kDatabaseFileName)); }

Composition song(int pitch) {
    Composition c;
    c.title = "Damage";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int b = 0; b < 8; ++b) t.notes.push_back({c.allocateId(), b * 480, 400, pitch + b % 3, 90});
    c.tracks = {t};
    return c;
}

struct Made {
    std::string music, revision, date;
    std::uint64_t sequence = 0;
};

// A, B, A, B, A on main; the newest named "Chorus".
std::optional<Made> makeSong(const std::string& dir) {
    if (runWs({"create", dir, "--title", "Damage"}).code != 0) return std::nullopt;
    auto store = ws::sqliteStoreOpener()(dir + "/" + ws::kDatabaseFileName, false);
    if (!store.ok()) return std::nullopt;
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return std::nullopt;
    for (int pitch : {60, 67, 60, 67, 60}) {
        auto head = svc->snapshot("main").value();
        ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(song(pitch)).value(), ws::ChangeKind::ManualEdit, "edit", "edit", {}};
        if (!svc->commit(req, ws::Actor::user()).ok()) return std::nullopt;
    }
    auto head = svc->snapshot("main").value();
    if (!svc->nameVersion(head.revision.id.str(), "Chorus", ws::Actor::user()).ok()) return std::nullopt;
    const std::string t = ws::formatUtc(head.revision.createdAt);
    return Made{head.revision.scoreHash, head.revision.id.str(), t.substr(0, 10) + " " + t.substr(11, 8), head.revision.sequence};
}

// One changed byte in the stored object (an outside edit).
bool damageBlob(const std::string& dir, const std::string& hash) {
    static std::atomic<int> n{0};
    const QString name = QStringLiteral("mg4114_edit_%1").arg(n++);
    bool ok = false;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(dbPath(dir));
        if (db.open()) {
            QSqlQuery q(db);
            q.prepare(QStringLiteral("SELECT data FROM blobs WHERE hash = ?"));
            q.addBindValue(QString::fromStdString(hash));
            if (q.exec() && q.next()) {
                QByteArray data = q.value(0).toByteArray();
                data[data.size() - 1] = static_cast<char>(data[data.size() - 1] ^ 0x01);
                QSqlQuery u(db);
                u.prepare(QStringLiteral("UPDATE blobs SET data = ? WHERE hash = ?"));
                u.addBindValue(data);
                u.addBindValue(QString::fromStdString(hash));
                ok = u.exec() && u.numRowsAffected() == 1;
                if (!ok) qWarning() << u.lastError().text();
            }
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(name);
    return ok;
}

std::string words(const Made& m) {
    return "version #" + std::to_string(m.sequence) + " (" + m.revision + ") of " + m.date + " UTC, named 'Chorus', its music; 3 versions use it (newest named)";
}

}  // namespace

class TestMg4114DamageCli : public QObject {
    Q_OBJECT
private slots:
    // AC-1 (command line) and AC-2.
    void commandLineNamesVersion() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        QVERIFY(damageBlob(dir, m->music));
        const Out v = runWs({"validate", dir});
        QCOMPARE(v.code, 5);
        QVERIFY2(v.out.find("ws.blob.corrupt " + m->music + "; " + words(*m)) != std::string::npos, v.out.c_str());
        const Out vj = runWs({"validate", dir, "--json"});
        QCOMPARE(vj.code, 5);
        bool listed = false;
        const Json vjj = vj.json();  // kept alive: a range-for does not extend the temporary
        for (const Json& p : vjj["problems"].asArray()) listed = listed || p.asString() == "ws.blob.corrupt " + m->music + "; " + words(*m);
        QVERIFY2(listed, vj.out.c_str());
        const Out h = runWs({"health", dir});
        QVERIFY2(h.out.find(m->music + "; " + words(*m)) != std::string::npos, h.out.c_str());
    }

    // AC-3: a refused read keeps its code, exit and text; the words come after them.
    void codesAndExitsKept() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        QVERIFY(damageBlob(dir, m->music));
        const Out e = runWs({"export", dir, "--revision", m->revision, "--out", d.filePath("v.json").toStdString(), "--format", "json"});
        QCOMPARE(e.code, 5);
        QVERIFY2(e.err.rfind("error: ws.blob.corrupt: ", 0) == 0, e.err.c_str());
        QVERIFY2(e.err.find(m->music) != std::string::npos && e.err.find("; " + words(*m)) != std::string::npos, e.err.c_str());
        const Out ej = runWs({"export", dir, "--revision", m->revision, "--out", d.filePath("v2.json").toStdString(), "--format", "json", "--json"});
        QCOMPARE(ej.code, 5);
        QCOMPARE(QString::fromStdString(ej.json()["error"]["code"].asString()), QStringLiteral("ws.blob.corrupt"));
        QVERIFY2(ej.json()["error"]["message"].asString().find("; " + words(*m)) != std::string::npos, ej.out.c_str());
        // a refusal that is not damage is unchanged
        const Out u = runWs({"export", dir, "--revision", "rev_unknown", "--out", d.filePath("v3.json").toStdString(), "--format", "json"});
        QVERIFY2(u.err.find("version #") == std::string::npos, u.err.c_str());
    }

    // AC-1 (MCP): the `studio` command on a stored song, whose core the MCP studio tools share.
    void studioCommandNamesVersion() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        QVERIFY(damageBlob(dir, m->music));
        const Out s = runWs({"studio", "song", "sections", "--project", dir, "--json"});
        QVERIFY2(s.code != 0, s.out.c_str());
        const Json er = s.json()["error"];
        QVERIFY2(er["code"].asString().rfind("ws.blob.", 0) == 0, s.out.c_str());
        QVERIFY2(er["message"].asString().find(m->music) != std::string::npos && er["message"].asString().find("; " + words(*m)) != std::string::npos,
                 s.out.c_str());
    }
};

MG_QTEST_GUILESS_MAIN(mg4114_damage_cli, TestMg4114DamageCli)
#include "test_mg4114_damage_cli.moc"
