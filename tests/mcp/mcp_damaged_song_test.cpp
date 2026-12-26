// MG-4384 (specs/4384-mg-4384-mcp-server-refuses-damaged-song): the real midigenesis_ws_mcp with --grant-propose or
// --grant-merge on a damaged song (one changed byte in a stored object of an older version) refuses every song-writing
// tool with the code and words midigenesis_ws gives before a write, plus "Nothing was run."; the damaged part itself is named
// only in the server's log (MG-4114 amendment 001). Reading still works and song.info says that saving is stopped; the database file keeps every byte. Damage that appears while the server runs is caught at
// the next writing call; an intact song is unchanged. Offline: local stdio programs only, no provider, no network; stops
// only the processes it started.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <optional>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;
using mg::Json;

namespace {
constexpr int kBoundMs = 30000;

mg::Composition song(int secondPitch) {  // ids 1..3 every time, so a changed copy keeps them
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 2; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 960;
        n.duration = 960;
        n.pitch = i == 0 ? 60 : secondPitch;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct Made {
    std::string olderHash;  // the score object of the first version (damaged by the tests)
    std::string headToken;  // the newest version's token
};

// A song with two versions on main; the second version's score differs, so the first one's object is not read by
// song.read of the head.
std::optional<Made> makeSong(const std::string& dir) {
    QDir().mkpath(QString::fromStdString(dir));
    auto opened = openWorkspaceDirectory(dir, "test-mg4384");
    if (!opened.ok() || opened->readOnly) return std::nullopt;
    auto svc = WorkspaceService::create(*opened->store, "mg4384 song");
    if (!svc.ok()) return std::nullopt;
    Made m;
    for (int pitch : {62, 64}) {
        auto head = svc->snapshot("main");
        if (!head.ok()) return std::nullopt;
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = head->token.str();
        r.proposed = envelopeFromScore(song(pitch)).value();
        r.kind = ChangeKind::ManualEdit;
        r.reason = "MG-4384 fixture";
        if (!svc->commit(r, Actor::user()).ok()) return std::nullopt;
        auto now = svc->snapshot("main");
        if (!now.ok()) return std::nullopt;
        if (pitch == 62) m.olderHash = now->revision.scoreHash;
        m.headToken = now->token.str();
    }
    return m;
}

QString dbPath(const std::string& dir) { return QDir(QString::fromStdString(dir)).filePath(QString::fromLatin1(kDatabaseFileName)); }

QByteArray fileHash(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex();
}

// One changed byte in a stored object, through a separate connection (an outside edit; no program of ours holds it).
bool damageBlob(const std::string& dir, const std::string& hash) {
    static std::atomic<int> n{0};
    const QString name = QStringLiteral("mg4384_edit_%1").arg(n++);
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

// The MG-4050 kind of damage: the newest commit record of a version with a base names a field the history does not know,
// so the history check fails while the database itself is sound (the same edit as test_mg4050_history_damage.cpp).
bool damageCommitRecord(const std::string& dir) {
    static std::atomic<int> n{0};
    const QString name = QStringLiteral("mg4384_record_%1").arg(n++);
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

// What midigenesis_ws says before a write on this song: the text after "error: " of `merge --apply` (code: words).
std::string wsRefusal(const std::string& dir, const std::string& token) {
    QProcess p;
    p.start(QStringLiteral(MG_WS_EXE), {"merge", QString::fromStdString(dir), "--from", "main", "--into", "main", "--base",
                                         QString::fromStdString(token), "--apply"});
    if (!p.waitForStarted(kBoundMs) || !p.waitForFinished(kBoundMs)) {
        p.kill();
        p.waitForFinished(5000);
        return {};
    }
    const QByteArray err = p.readAllStandardError();
    const int at = err.indexOf("error: ");
    if (at < 0) return {};
    QByteArray line = err.mid(at + 7);
    const int end = line.indexOf('\n');
    if (end >= 0) line = line.left(end);
    return line.trimmed().toStdString();
}

constexpr const char* kNothingRun = ". Nothing was run. Do not send this call again until the person has repaired the song.";

// What the client reads (MG-4114 amendment 001): the same code and words without the damaged object, version, date and names.
std::string clientWords(const std::string& refusal) {
    const auto at = refusal.find("first problem: ");
    const auto end = refusal.rfind(" problem(s) in all.");
    if (at == std::string::npos || end == std::string::npos) return "no first problem in: " + refusal;
    const auto count = refusal.rfind("; ", end);
    return refusal.substr(0, at) + "the damaged part is named only in this server's own log" + refusal.substr(count);
}

// One running midigenesis_ws_mcp; each call writes one request line and waits for the reply line with its id.
class Server {
public:
    bool start(const std::string& dir, const QStringList& grants) {
        QStringList args{"--workspace", QString::fromStdString(dir)};
        args += grants;
        p_.start(QStringLiteral(MG_WS_MCP_EXE), args);
        if (!p_.waitForStarted(kBoundMs)) return false;
        return request("initialize", Json::parse(R"({"protocolVersion":"2025-11-25","capabilities":{},"clientInfo":{"name":"t","version":"1"}})").value())
                   .contains("result") &&
               notify();
    }
    Json call(const std::string& tool, const Json& args) {
        Json params = Json::object();
        params["name"] = Json(tool);
        params["arguments"] = args;
        return request("tools/call", params);
    }
    // The text of a tool result and whether it is an error.
    static std::string text(const Json& reply) {
        const Json content = reply["result"]["content"];
        return content.asArray().empty() ? std::string() : content.asArray()[0]["text"].asString();
    }
    static bool isError(const Json& reply) { return reply["result"]["isError"].asBool(false); }
    QByteArray stop() {  // closes the input; the server ends at end of input
        p_.closeWriteChannel();
        if (!p_.waitForFinished(kBoundMs)) {
            p_.kill();
            p_.waitForFinished(5000);
        }
        return err_ + p_.readAllStandardError();
    }
    ~Server() {
        if (p_.state() != QProcess::NotRunning) stop();
    }

private:
    bool notify() {
        p_.write(QByteArray(R"({"jsonrpc":"2.0","method":"notifications/initialized"})") + "\n");
        return p_.waitForBytesWritten(kBoundMs);
    }
    Json request(const std::string& method, const Json& params) {
        Json r = Json::object();
        r["jsonrpc"] = Json("2.0");
        r["id"] = Json(static_cast<std::int64_t>(++id_));
        r["method"] = Json(method);
        r["params"] = params;
        p_.write(QByteArray::fromStdString(r.dump()) + "\n");
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < kBoundMs) {
            while (p_.canReadLine()) {
                auto j = Json::parse(p_.readLine().trimmed().toStdString());
                if (j.ok() && j.value().contains("id") && j.value()["id"].asInt() == id_) return j.value();
            }
            err_ += p_.readAllStandardError();
            if (!p_.waitForReadyRead(1000) && p_.state() == QProcess::NotRunning) break;
        }
        return Json::object();
    }
    QProcess p_;
    QByteArray err_;
    std::int64_t id_ = 0;
};

Json noArgs() { return Json::object(); }

Json proposeArgs(const std::string& token, int pitch) {
    Json a = Json::object();
    a["base_revision"] = Json(token);
    a["score"] = Json(mg::toJson(song(pitch)).dump());
    a["reason"] = Json("MG-4384 check");
    return a;
}

std::string headToken(Server& s) { return s.call("song.read", noArgs())["result"]["structuredContent"]["revision_token"].asString(); }
}  // namespace

class TestMcpDamagedSong : public QObject {
    Q_OBJECT

    // AC-1, AC-3 (FR-001, FR-002, FR-006, FR-008, SC-001, SC-002, SC-004): --grant-propose on a damaged song.
private slots:
    void proposeRefused() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        QVERIFY(damageBlob(dir, m->olderHash));
        const QByteArray before = fileHash(dbPath(dir));
        const std::string refusal = wsRefusal(dir, m->headToken);
        QVERIFY2(refusal.rfind("ws.health.", 0) == 0, refusal.c_str());
        Server s;
        QVERIFY(s.start(dir, {"--grant-propose"}));
        const Json reply = s.call("song.propose", proposeArgs(m->headToken, 67));
        QVERIFY2(Server::isError(reply), reply.dump().c_str());
        QCOMPARE(Server::text(reply), clientWords(refusal) + kNothingRun);
        const Json draft = s.call("song.compose_draft", noArgs());  // refused the same way, before its arguments are read
        QCOMPARE(Server::text(draft), clientWords(refusal) + kNothingRun);
        const QByteArray err = s.stop();
        QVERIFY2(err.contains(QByteArray::fromStdString("read-only (saving stopped: " + refusal + ")")), err.constData());
        QCOMPARE(fileHash(dbPath(dir)), before);
        qInfo("mcp_damaged_song: OK propose (song.propose and song.compose_draft refused as midigenesis_ws, bytes kept)");
    }

    // AC-2 (US1 scenario 2): --grant-merge main; song.merge and song.promote refused with the same words, nothing merged.
    void mergeRefused() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        QVERIFY(damageBlob(dir, m->olderHash));
        const QByteArray before = fileHash(dbPath(dir));
        const std::string refusal = wsRefusal(dir, m->headToken);
        QVERIFY2(refusal.rfind("ws.health.", 0) == 0, refusal.c_str());
        Server s;
        QVERIFY(s.start(dir, {"--grant-merge", "main"}));
        Json merge = Json::object();
        merge["from"] = Json("main");
        merge["into"] = Json("main");
        merge["base_revision"] = Json(m->headToken);
        merge["apply"] = Json(true);
        const Json r1 = s.call("song.merge", merge);
        QVERIFY2(Server::isError(r1), r1.dump().c_str());
        QCOMPARE(Server::text(r1), clientWords(refusal) + kNothingRun);
        Json promote = Json::object();
        promote["candidate_revision"] = Json("rev_00000000-0000-0000-0000-000000000000");
        promote["candidate_hash"] = Json(std::string(64, '0'));
        promote["into"] = Json("main");
        const Json r2 = s.call("song.promote", promote);
        QCOMPARE(Server::text(r2), clientWords(refusal) + kNothingRun);
        QCOMPARE(headToken(s), m->headToken);
        const QByteArray err = s.stop();  // US1 scenario 3 with the merge grant
        QVERIFY2(err.contains(QByteArray::fromStdString("read-only (saving stopped: " + refusal + ")")), err.constData());
        QCOMPARE(fileHash(dbPath(dir)), before);
        qInfo("mcp_damaged_song: OK merge (song.merge and song.promote refused as midigenesis_ws, bytes kept)");
    }

    // US2 (FR-004, FR-005, SC-003): reading works on a damaged song and song.info names it, with and without a grant.
    void readingNamesDamage() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        QVERIFY(damageBlob(dir, m->olderHash));
        const QByteArray before = fileHash(dbPath(dir));
        const std::string refusal = wsRefusal(dir, m->headToken);
        QVERIFY2(refusal.rfind("ws.health.", 0) == 0, refusal.c_str());
        for (const QStringList& grants : {QStringList{"--grant-propose"}, QStringList{}}) {
            Server s;
            QVERIFY(s.start(dir, grants));
            const Json info = s.call("song.info", noArgs());
            QVERIFY2(!Server::isError(info), info.dump().c_str());
            const Json stopped = info["result"]["structuredContent"]["saving_stopped"];
            QVERIFY2(stopped.isObject(), info.dump().c_str());
            QCOMPARE(stopped["code"].asString() + ": " + stopped["message"].asString(), clientWords(refusal));
            const Json read = s.call("song.read", noArgs());
            QVERIFY2(!Server::isError(read), read.dump().c_str());
            QCOMPARE(read["result"]["structuredContent"]["revision_token"].asString(), m->headToken);
            const Json history = s.call("song.history", noArgs());
            QVERIFY2(!Server::isError(history), history.dump().c_str());
            // song.export runs as without damage: this song has no approved candidate, so it gives its own refusal
            // (not ws.health.*), never the damage check's.
            Json exp = Json::object();
            exp["candidate_revision"] = Json("rev_00000000-0000-0000-0000-000000000000");
            exp["candidate_hash"] = Json(std::string(64, '0'));
            const std::string exported = Server::text(s.call("song.export", exp));
            QVERIFY2(!exported.empty() && exported.rfind("ws.health.", 0) != 0 && exported.find("Nothing was run.") == std::string::npos,
                     exported.c_str());
            s.stop();
        }
        QCOMPARE(fileHash(dbPath(dir)), before);
        qInfo("mcp_damaged_song: OK reading (song.info names the damage with and without a grant; read, history and export answer)");
    }

    // FR-001 after T019: damage in the history (a commit record), with a sound database, is refused with the same words
    // as midigenesis_ws, which since MG-4050 name the first problem.
    void historyDamageRefused() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        QVERIFY(damageCommitRecord(dir));
        const QByteArray before = fileHash(dbPath(dir));
        const std::string refusal = wsRefusal(dir, m->headToken);
        QVERIFY2(refusal.rfind("ws.health.corrupt: ", 0) == 0 && refusal.find("first problem: history: ") != std::string::npos, refusal.c_str());
        Server s;
        QVERIFY(s.start(dir, {"--grant-propose"}));
        const Json reply = s.call("song.propose", proposeArgs(m->headToken, 67));
        QVERIFY2(Server::isError(reply), reply.dump().c_str());
        QCOMPARE(Server::text(reply), clientWords(refusal) + kNothingRun);
        s.stop();
        QCOMPARE(fileHash(dbPath(dir)), before);
        qInfo("mcp_damaged_song: OK history (a damaged commit record refused as midigenesis_ws, bytes kept)");
    }

    // FR-003: damage that appears while the server runs is caught at the next writing call.
    void recheckBeforeWrite() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        Server s;
        QVERIFY(s.start(dir, {"--grant-propose"}));
        const Json first = s.call("song.propose", proposeArgs(headToken(s), 67));
        QVERIFY2(!Server::isError(first), first.dump().c_str());
        QVERIFY(damageBlob(dir, m->olderHash));  // the server holds the lock; the outside edit goes to the database itself
        const Json second = s.call("song.propose", proposeArgs(headToken(s), 69));
        QVERIFY2(Server::isError(second), second.dump().c_str());
        const std::string text = Server::text(second);
        QVERIFY2(text.rfind("ws.health.", 0) == 0 && text.find(". Nothing was run.") != std::string::npos, text.c_str());
        QVERIFY2(text.find(m->olderHash) == std::string::npos && text.find("version #") == std::string::npos, text.c_str());
        const QByteArray err = s.stop();  // the person's log names it at the refused call, not only at the start
        QVERIFY2(err.contains("saving stopped: ws.health.corrupt") && err.contains(QByteArray::fromStdString(m->olderHash)), err.constData());
        qInfo("mcp_damaged_song: OK recheck (damage after start refused at the next song.propose)");
    }

    // FR-007 (US2 scenario 3): an intact song with both grants works as before and nothing new is said.
    void undamagedUnchanged() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        Server s;
        QVERIFY(s.start(dir, {"--grant-propose", "--grant-merge", "main"}));
        const Json info = s.call("song.info", noArgs());
        QVERIFY2(!info["result"]["structuredContent"].contains("saving_stopped"), info.dump().c_str());
        const Json p = s.call("song.propose", proposeArgs(headToken(s), 67));
        QVERIFY2(!Server::isError(p), p.dump().c_str());
        const QByteArray err = s.stop();
        QVERIFY2(!err.contains("saving stopped") && err.contains("proposals granted"), err.constData());
        qInfo("mcp_damaged_song: OK intact (propose works, no saving_stopped, start-up line unchanged)");
    }
};

MG_QTEST_GUILESS_MAIN(mcp_damaged_song, TestMcpDamagedSong)
#include "mcp_damaged_song_test.moc"
