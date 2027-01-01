// MG-4339, route 12: a connected assistant gets nothing of a song with a private mark. The real servers run over stdio, one request at a
// time. r12_song: midigenesis_ws_mcp on a stored song; a mark is set through a second connection while the server runs; then every tool
// of the server's own list and every page of its list is asked for. r12_files: midigenesis_mcp on a folder with plan files; one was
// written from a song with private parts. Local programs only: no provider, no network.
#include "mg_test_main.h"
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>
#include <set>
#include <string>

#include "../core_standalone/private_canary.h"
#include "../core_standalone/private_closed_copy.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/private_marks.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using mg::Json;
namespace ws = mg::ws;
namespace pc = private_canary;

namespace {

const char* const kRefused = "private.refused: This isn't available for this song.";
// The only tools that answer while the song is marked: they look up MidiGenesis itself. Written out here on purpose.
const std::set<std::string> kNoSong{"arrangement.templates", "engines.search", "evolve.operators", "generator.describe", "metrics.catalog",
                                    "workspace.close_session", "workspace.list_projects", "workspace.open_session"};

struct Server {
    QProcess p;
    int id = 0;
    std::string stderrText;
    bool start(const QString& program, const QStringList& args) {
        p.start(program, args);
        if (!p.waitForStarted(20000)) return false;
        const Json r = ask("initialize", R"({"protocolVersion":"2025-11-25","capabilities":{},"clientInfo":{"name":"private","version":"1"}})");
        p.write("{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}\n");
        return r["result"]["serverInfo"]["name"].isString();
    }
    ~Server() {
        p.closeWriteChannel();
        if (p.state() != QProcess::NotRunning && !p.waitForFinished(15000)) p.kill();
    }
    Json ask(const std::string& method, const std::string& params) {
        const std::string line = "{\"jsonrpc\":\"2.0\",\"id\":" + std::to_string(++id) + ",\"method\":\"" + method + "\",\"params\":" + params + "}\n";
        p.write(line.data(), static_cast<qint64>(line.size()));
        QElapsedTimer t;
        t.start();
        while (!p.canReadLine() && t.elapsed() < 30000 && p.state() == QProcess::Running) p.waitForReadyRead(200);
        stderrText += p.readAllStandardError().toStdString();
        auto j = Json::parse(p.readLine().toStdString());
        return j.ok() ? j.value() : Json();
    }
    Json tool(const std::string& name, Json args = Json::object()) {
        Json params = Json::object();
        params["name"] = Json(name);
        params["arguments"] = std::move(args);
        return ask("tools/call", params.dump());
    }
    std::set<std::string> list(const char* method, const char* array, const char* key) {
        std::set<std::string> out;
        const Json r = ask(method, "{}");
        for (const auto& e : r["result"][array].asArray()) out.insert(e[key].asString());
        return out;
    }
};

std::string textOf(const Json& r) { return r["result"]["content"].isArray() && !r["result"]["content"].asArray().empty() ? r["result"]["content"].asArray()[0]["text"].asString() : std::string(); }
bool refused(const Json& r) { return r["result"]["isError"].asBool() && textOf(r) == kRefused && !r["result"].contains("structuredContent"); }

bool store(const std::string& dir, const mg::Composition& c) {
    if (!QDir().mkpath(QString::fromStdString(dir))) return false;
    auto opened = ws::openWorkspaceDirectory(dir, "test-private-mcp");
    if (!opened.ok() || opened->readOnly) return false;
    auto made = ws::WorkspaceService::create(*opened->store, "Voliere");
    if (!made.ok()) return false;
    ws::ChangeRequest r;
    r.branch = "main";
    r.baseToken = made->snapshot("main").value().token.str();
    r.proposed = ws::envelopeFromScore(c).value();
    r.kind = ws::ChangeKind::ManualEdit;
    r.reason = "zwitschern";
    return made->commit(r, ws::Actor::user()).ok();
}
bool change(const std::string& dir, bool mark) {
    auto opened = ws::openWorkspaceDirectory(dir, "test-private-mcp-2");
    if (!opened.ok() || opened->readOnly) return false;
    auto svc = ws::WorkspaceService::open(*opened->store);
    if (!svc.ok()) return false;
    ws::PrivateMarksChange c;
    c.branch = "main";
    if (mark) c.add = pc::trackMark(svc->snapshot("main").value().envelope.score, 2);
    else
        for (const auto& m : svc->presentPrivateMarks().marks.marks) c.remove.push_back(m.id);
    return svc->changePrivateMarks(c, ws::Actor::user()).ok();
}
bool write(const QString& path, const std::string& text) {
    QFile f(path);
    return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(text.data(), static_cast<qint64>(text.size())) == static_cast<qint64>(text.size());
}

}  // namespace

class PrivateMarksMcp : public QObject {
    Q_OBJECT
private slots:
    void r12_song() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song.mgworkspace").toStdString();
        QVERIFY(store(dir, pc::song()));
        Server s;
        QVERIFY2(s.start(MG_WS_MCP_EXE, {"--workspace", QString::fromStdString(dir)}), s.p.readAllStandardError());
        const auto tools = s.list("tools/list", "tools", "name");
        QVERIFY(tools.size() > 20 && tools.count("song.read"));
        // Without a mark the song is read as before.
        const Json open = s.tool("song.read", [] { Json a = Json::object(); a["include_score"] = Json(true); return a; }());
        QVERIFY2(!open["result"]["isError"].asBool() && open["result"]["structuredContent"]["summary"]["notes"].asInt() > 0, open.dump().substr(0, 400).c_str());
        const Json history = s.tool("song.history");
        QVERIFY2(!refused(history), history.dump().substr(0, 400).c_str());
        // MG-3953: the song is also listed as a project of a session, with its title, and can be opened there.
        Json inSession = Json::object();
        inSession["session_id"] = s.tool("workspace.open_session")["result"]["structuredContent"]["session_id"];
        const Json listed = s.tool("workspace.list_projects", inSession);
        QVERIFY2(listed.dump().find("\"root_id\":\"song\"") != std::string::npos, listed.dump().substr(0, 400).c_str());
        Json project = inSession;
        project["project_id"] = listed["result"]["structuredContent"]["projects"].asArray().at(0)["project_id"];
        QVERIFY(!s.tool("workspace.open_project", project)["result"]["isError"].asBool());
        // The mark is set while the assistant is connected: it counts from the next call on.
        QVERIFY(change(dir, true));
        QVERIFY(refused(s.tool("workspace.list_projects", inSession)));
        QVERIFY(refused(s.tool("workspace.open_project", project)));
        QVERIFY(refused(s.tool("score.summary", project)));
        for (const auto& t : tools) {
            const Json r = s.tool(t);
            if (kNoSong.count(t) && t != "workspace.list_projects") QVERIFY2(!refused(r), t.c_str());
            else QVERIFY2(refused(r), (t + ": " + r.dump().substr(0, 300)).c_str());
        }
        for (const char* hidden : {"song.propose", "song.merge", "song.promote"})  // known but not granted or not listed: the same answer or "unknown"
            QVERIFY2(!s.tool(hidden)["result"].contains("structuredContent"), hidden);
        for (const auto& uri : s.list("resources/list", "resources", "uri")) {
            Json p = Json::object();
            p["uri"] = Json(uri);
            QVERIFY2(pc::foundIn(s.ask("resources/read", p.dump()).dump()).empty(), uri.c_str());
        }
        // A prompt is a text of the program and of what the client sends: it is given as before and holds nothing of the song,
        // also when it names the song's session and project.
        const auto prompts = s.list("prompts/list", "prompts", "name");
        QVERIFY(!prompts.empty());
        for (const auto& name : prompts) {
            Json p = Json::object();
            p["name"] = Json(name);
            p["arguments"] = Json::object();
            if (name == "compose_with_midigenesis") p["arguments"]["goal"] = Json("a brighter chorus");
            if (name == "review_candidate") {
                p["arguments"] = project;
                p["arguments"]["candidate_id"] = Json("c_" + std::string(32, '0'));
            }
            const Json r = s.ask("prompts/get", p.dump());
            QVERIFY2(!r["result"]["messages"].asArray().empty(), (name + ": " + r.dump().substr(0, 300)).c_str());
            QVERIFY2(pc::foundIn(r.dump()).empty(), name.c_str());
        }
        QVERIFY(s.stderrText.find("private.part") != std::string::npos);  // the person's own record has the real reason
        QVERIFY(pc::foundIn(s.stderrText).empty());
        // The person removes the mark: the assistant can work again.
        QVERIFY(change(dir, false));
        QVERIFY(!s.tool("song.read")["result"]["isError"].asBool());
    }

    void r12_song_states() {
        for (const auto& song : {pc::whole(), pc::unreadable()}) {
            QTemporaryDir d;
            const std::string dir = d.filePath("song.mgworkspace").toStdString();
            QVERIFY(store(dir, song));
            Server s;
            QVERIFY(s.start(MG_WS_MCP_EXE, {"--workspace", QString::fromStdString(dir)}));
            for (const char* t : {"song.read", "song.history", "score.summary"}) QVERIFY2(refused(s.tool(t)), t);
        }
    }

    // A restored copy that nobody compared with its original: every tool and page of the song is refused, though it has no mark.
    void r12_closed_copy() {
        QTemporaryDir d;
        const std::string dir = d.filePath("song.mgworkspace").toStdString();
        QVERIFY(store(dir, pc::song()));
        {
            auto opened = ws::openWorkspaceDirectory(dir, "test-private-mcp-3");
            QVERIFY(opened.ok() && !opened->readOnly && pc::closeAsRestoredCopy(*opened->store));
        }
        Server s;
        QVERIFY(s.start(MG_WS_MCP_EXE, {"--workspace", QString::fromStdString(dir)}));
        const auto tools = s.list("tools/list", "tools", "name");
        QVERIFY(tools.size() > 20 && tools.count("song.read"));
        for (const auto& t : tools)
            if (!kNoSong.count(t)) QVERIFY2(refused(s.tool(t)), t.c_str());
        for (const auto& uri : s.list("resources/list", "resources", "uri")) {
            const Json page = s.ask("resources/read", "{\"uri\":\"" + uri + "\"}");
            // MG-4339: the fixed pages about MidiGenesis (catalogs, guides) hold no song, as the tools of kNoSong; a session's page is refused.
            if (uri.rfind("midigenesis://session/", 0) != 0) QVERIFY2(page["result"]["contents"].isArray() && pc::foundIn(page.dump()).empty(), uri.c_str());
            else QVERIFY2(!page["result"]["contents"].isArray(), uri.c_str());
        }
    }

    void r12_files() {
        QTemporaryDir d;
        QFile sample(QStringLiteral(MG_PRIVATE_PLAN));
        QVERIFY(sample.open(QIODevice::ReadOnly));
        const std::string text = sample.readAll().toStdString();
        QVERIFY(write(d.filePath("open.mgl"), text));
        QVERIFY(write(d.filePath("later.mgl"), text));
        QVERIFY(write(d.filePath("Voliere.mgl"), mg::withPrivateLine(text)));
        Server s;
        QVERIFY(s.start(MG_MCP_EXE, {"--root", d.path()}));
        const std::string session = s.tool("workspace.open_session")["result"]["structuredContent"]["session_id"].asString();
        QVERIFY(!session.empty());
        Json a = Json::object();
        a["session_id"] = Json(session);
        const Json list = s.tool("workspace.list_projects", a);
        const std::string listed = list.dump();
        QVERIFY2(listed.find("open") != std::string::npos && listed.find("later") != std::string::npos, listed.c_str());
        QVERIFY2(listed.find("Voliere") == std::string::npos, listed.c_str());
        std::string openId, laterId;
        for (const auto& p : list["result"]["structuredContent"]["projects"].asArray())
            (p["name"].asString().find("later") != std::string::npos ? laterId : openId) = p["project_id"].asString();
        QVERIFY(!openId.empty() && !laterId.empty());
        const auto openProject = [&](const std::string& id) {
            Json o = a;
            o["project_id"] = Json(id);
            return s.tool("workspace.open_project", o);
        };
        const Json opened = openProject(openId);
        QVERIFY2(!opened["result"]["isError"].asBool(), opened.dump().substr(0, 400).c_str());
        // The file gets the line after it was listed: it isn't opened.
        QVERIFY(write(d.filePath("later.mgl"), mg::withPrivateLine(text)));
        const Json later = openProject(laterId);
        QVERIFY2(later["result"]["isError"].asBool() && textOf(later) == kRefused, later.dump().c_str());
        // A file that is open gets the line: nothing of the session is given out any more.
        const std::string uri = "midigenesis://session/" + session + "/project/" + openId + "/summary";
        QVERIFY(s.ask("resources/read", "{\"uri\":\"" + uri + "\"}")["result"]["contents"].isArray());
        QVERIFY(write(d.filePath("open.mgl"), mg::withPrivateLine(text)));
        Json o = a;
        o["project_id"] = Json(openId);
        for (const auto& t : s.list("tools/list", "tools", "name")) {
            if (kNoSong.count(t)) continue;
            const Json r = s.tool(t, o);
            QVERIFY2(refused(r), (t + ": " + r.dump().substr(0, 300)).c_str());
        }
        const Json page = s.ask("resources/read", "{\"uri\":\"" + uri + "\"}");
        QCOMPARE(QString::fromStdString(page["error"]["message"].asString()), QString("This isn't available for this song."));
    }
};

MG_QTEST_GUILESS_MAIN(private_marks_mcp, PrivateMarksMcp)
#include "private_marks_mcp_check.moc"
