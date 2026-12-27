// MG-4114: a damage message names the version and its date (specs/4114-mg-4114-damage-names-version-and-date). A song
// committed as A, B, A, B, A (A's music used by three versions), the newest named "Chorus"; one changed byte in A's stored
// music (an outside edit of the database). `validate` (text and JSON), a refused `export` of the newest version and the
// `studio` command on `--project` (the path the MCP studio tools share) keep code, exit and text and add the newest version
// using it, its date, name, part and the count. Planted: hash only (no words); these checks fail.
#include "mg_test_main.h"
#include <QDir>
#include <QProcess>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/damage_context.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

#ifdef Q_MOC_RUN  // the raw strings of the server tests make moc miss the test class; it needs only the names of the slots
#undef MG_WS_MCP_EXE
#endif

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

Out runWs(const std::vector<std::string>& args, const std::string& input = {}) {
    std::ostringstream o, e;
    std::istringstream in(input);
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
    std::string music, locks, token, revision, date;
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
    return Made{head.revision.scoreHash, head.revision.lockHash, head.token.str(), head.revision.id.str(), t.substr(0, 10) + " " + t.substr(11, 8), head.revision.sequence};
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

#ifdef MG_WS_MCP_EXE
struct ServerRun {
    bool finished = false;
    int exitCode = -1;
    std::string out, err;
};

constexpr const char* kSongRead = R"({"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"song.read","arguments":{}}})";

// The real server on the song: initialize, then `calls` (ids from 2), then the end of the input.
ServerRun askServer(const std::string& dir, const QStringList& flags, const std::vector<std::string>& calls = {kSongRead}) {
    QProcess p;
    p.start(QStringLiteral(MG_WS_MCP_EXE), QStringList{QStringLiteral("--workspace"), QString::fromStdString(dir)} + flags);
    ServerRun r;
    if (!p.waitForStarted(20000)) {
        r.err = p.errorString().toStdString();
        return r;
    }
    for (const char* line : {R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-11-25","capabilities":{},"clientInfo":{"name":"t","version":"1"}}})",
                             R"({"jsonrpc":"2.0","method":"notifications/initialized"})"})
        p.write(QByteArray(line) + "\n");
    for (const std::string& call : calls) p.write(QByteArray::fromStdString(call) + "\n");
    p.closeWriteChannel();
    r.finished = (p.waitForFinished(60000) || p.state() == QProcess::NotRunning) && p.exitStatus() == QProcess::NormalExit;
    r.exitCode = p.exitCode();
    r.out = p.readAllStandardOutput().toStdString();
    r.err = p.readAllStandardError().toStdString();
    return r;
}

// The text of each tool answer, by request id.
std::map<std::int64_t, std::string> answers(const std::string& out) {
    std::map<std::int64_t, std::string> texts;
    for (const QByteArray& line : QByteArray::fromStdString(out).split('\n')) {
        const auto j = Json::parse(line.trimmed().toStdString());
        if (!j.ok() || !j.value().contains("id")) continue;
        const Json content = j.value()["result"]["content"];
        if (content.isArray() && !content.asArray().empty()) texts[j.value()["id"].asInt()] = content.asArray()[0]["text"].asString();
    }
    return texts;
}
#endif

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

    // AC-1: the `studio` command family on a stored song (the command line; the MCP server is mcpServerNamesVersion).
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

    // FR-001: `midigenesis_ws command` answers with the contract document; a refused read carries the same words.
    void commandRouteNamesVersion() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        QVERIFY(damageBlob(dir, m->music));
        const Out r = runWs({"command", dir, "--request", "-"},
                            R"({"schema":"mg.workspace.command/1","command":"snapshot.read","params":{"branch":"main"}})");
        QVERIFY2(r.code != 0, r.out.c_str());
        const Json er = r.json()["error"];
        QVERIFY2(er["code"].asString().rfind("ws.blob.", 0) == 0, r.out.c_str());
        QVERIFY2(er["message"].asString().find(m->music) != std::string::npos && er["message"].asString().find("; " + words(*m)) != std::string::npos,
                 r.out.c_str());
    }

    // AC-1 (MCP): the real `midigenesis_ws_mcp --workspace DIR` server on a song whose newest version is damaged. It does not
    // start (MG-4036 FR-008): nothing is served, and the refusal names the version with the code, the hash and the same words.
    void mcpServerNamesVersion() {
#ifndef MG_WS_MCP_EXE
        QSKIP("midigenesis_ws_mcp is not built");
#else
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        QVERIFY(damageBlob(dir, m->music));
        const ServerRun r = askServer(dir, {});
        QVERIFY2(r.finished, r.err.c_str());
        QCOMPARE(r.exitCode, 2);
        QVERIFY2(r.out.empty(), r.out.c_str());
        const auto code = r.err.find("; ws.blob.");
        QVERIFY2(code != std::string::npos, r.err.c_str());
        const std::string named = r.err.substr(code);
        QVERIFY2(named.find(m->music) != std::string::npos && named.find("; " + words(*m)) != std::string::npos, r.err.c_str());
#endif
    }

    // AC-1 (MCP) after the person's confirmation: the server starts. Private marks that cannot be read count as private
    // (MG-4303), so song.read tells the client only that the song isn't available; the person's log names the damaged version
    // with the code, the hash and the same words (specs/4114-*/amendments/001.md). No provider; no network.
    void mcpToolNamesVersion() {
#ifndef MG_WS_MCP_EXE
        QSKIP("midigenesis_ws_mcp is not built");
#else
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        QVERIFY(damageBlob(dir, m->music));
        const ServerRun r = askServer(dir, {QStringLiteral("--send-rights-confirmed")});
        QVERIFY2(r.finished, r.err.c_str());
        std::map<std::int64_t, Json> replies;
        for (const QByteArray& line : QByteArray::fromStdString(r.out).split('\n')) {
            auto j = Json::parse(line.trimmed().toStdString());
            if (j.ok() && j.value().contains("id")) replies[j.value()["id"].asInt()] = j.value();
        }
        QVERIFY2(replies.count(2), r.err.c_str());
        const Json reply = replies[2];
        QVERIFY2(reply["result"]["isError"].asBool(false), reply.dump().c_str());
        const Json content = reply["result"]["content"];  // kept alive for the reads below
        const std::string text = content.asArray().empty() ? std::string() : content.asArray()[0]["text"].asString();
        QCOMPARE(text, "private.refused: This isn't available for this song. " + ws::damagedSongAdvice());  // damaged, nothing written, the steps
        // Nothing of the damage reaches the client, in any answer: not the code, the object, or the person's version name.
        QVERIFY2(r.out.find("ws.blob.") == std::string::npos && r.out.find(m->music) == std::string::npos && r.out.find(words(*m)) == std::string::npos,
                 r.out.c_str());
        const auto code = r.err.find("; ws.blob.");
        QVERIFY2(code != std::string::npos, r.err.c_str());
        const std::string named = r.err.substr(code);
        QVERIFY2(named.find(m->music) != std::string::npos && named.find("; " + words(*m)) != std::string::npos, r.err.c_str());
#endif
    }

    // Amendment 001 where the marks themselves can still be read: the newest version's music is whole and its lock list is
    // damaged, so the request passes the private marks and the tools meet the damage. Every tool that reads the version
    // answers private.refused, a storing tool says that saving is stopped, and no answer holds the code, the object, the
    // version or its name. The person's log names all of it.
    void mcpToolsWithholdDamage() {
#ifndef MG_WS_MCP_EXE
        QSKIP("midigenesis_ws_mcp is not built");
#else
        QTemporaryDir d;
        const std::string dir = d.filePath("song").toStdString();
        const auto m = makeSong(dir);
        QVERIFY(m);
        QVERIFY(damageBlob(dir, m->locks));
        const auto call = [](int id, const std::string& tool, const std::string& args) {
            return R"({"jsonrpc":"2.0","id":)" + std::to_string(id) + R"(,"method":"tools/call","params":{"name":")" + tool + R"(","arguments":)" + args + "}}";
        };
        const ServerRun r = askServer(dir, {QStringLiteral("--send-rights-confirmed"), QStringLiteral("--grant-propose")},
                                      {kSongRead, call(3, "chart.from_score", R"({"project_id":"any"})"), call(4, "song.info", "{}"),
                                       call(5, "song.propose", R"({"base_revision":")" + m->token + R"(","score":"{}","reason":"check"})")});
        QVERIFY2(r.finished, r.err.c_str());
        const auto texts = answers(r.out);
        for (int id : {2, 3}) {
            QVERIFY2(texts.count(id), r.out.c_str());
            QCOMPARE(texts.at(id), "private.refused: This isn't available for this song. " + ws::damagedSongAdvice());
        }
        QVERIFY2(texts.count(4) && texts.at(4).find("saving_stopped") != std::string::npos, r.out.c_str());
        QVERIFY2(texts.count(5) && texts.at(5).rfind("ws.health.corrupt: ", 0) == 0 && texts.at(5).ends_with("Nothing was run. Do not send this call again until the person has repaired the song.") &&
                     texts.at(5).find("restore a backup into a new folder") != std::string::npos, r.out.c_str());
        for (int id : {2, 3, 4, 5})
            for (const std::string& secret : {std::string("ws.blob."), std::string("ws.envelope."), m->locks, std::string("Chorus"), std::string("version #")})
                QVERIFY2(texts.at(id).find(secret) == std::string::npos, (secret + " in: " + texts.at(id)).c_str());
        // The person's log: the held-back answers and the refused write name the object, the version and its name.
        for (const char* start : {"the answer of song.read was held back", "the answer of chart.from_score was held back", "saving stopped: ws.health.corrupt"}) {
            const auto at = r.err.find(start);
            QVERIFY2(at != std::string::npos, r.err.c_str());
            const std::string line = r.err.substr(at, r.err.find('\n', at) - at);
            QVERIFY2(line.find(m->locks) != std::string::npos && line.find("named 'Chorus'") != std::string::npos, line.c_str());
        }
#endif
    }
};

MG_QTEST_GUILESS_MAIN(mg4114_damage_cli, TestMg4114DamageCli)
#include "test_mg4114_damage_cli.moc"
