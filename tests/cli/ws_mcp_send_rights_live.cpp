// MG-4036 cli.ws_mcp_send_rights_live (reader findings 2026-12-22): the workspace MCP host checks the song's heads
// before every request, not only at its start, and covers the versions it writes itself. Offline, stdio only, 0 USD.
//   A. The person's own song, the host read-only (the test holds the song open for writing, as the studio does): an
//      imported version committed by another program while the host runs refuses the next request with
//      send.rights_unconfirmed. Planted: a check only at start would serve it.
//   B. A song imported with `midigenesis_ws import` (no import mark), the host started with --send-rights-confirmed
//      --grant-propose: two song.propose calls in a row, each storing a changed score, and the next request is served.
//      Planted: today's rule (only the exact score confirmed at start) would refuse it.
//   C. The same imported song, the host read-only with --send-rights-confirmed: another program commits a changed
//      imported version; the next request is refused, naming a version this host did not write. Planted: "every later
//      version is covered" would serve it.
//   D. The imported song, the host started with --send-rights-confirmed --grant-propose --grant-merge main: its own
//      proposal promoted into main by the host itself (song.promote, applied); the next request is served. Planted: a
//      host that covers only its proposals (not its merges or promotions) would refuse it.
//   E. The person's own song, the host read-only with --send-rights-confirmed: another program commits a version whose
//      stored content is then damaged; the next request is refused (a branch that can no longer be read). Planted: the
//      rule before the reader's finding (an unreadable head refused only without the flag) would serve it.
//   ws_mcp_send_rights_live <midigenesis_ws> <midigenesis_ws_mcp> <MIDI file> <scratch dir>
// MG-3591 cli.ws_mcp_lanes (SC-003, tool server): the 32-lane song (two empty lanes, two locked) is edited through the
// server, merged into main, read by a server started anew and exported by midigenesis_ws: every lane keeps its id, name,
// place, emptiness and lock. The client can neither lock a lane nor change a locked one.
//   ws_mcp_send_rights_live <midigenesis_ws> <midigenesis_ws_mcp> <mg_core_tests> <scratch dir> lanes
#include "mg_test_main.h"

#include <QCoreApplication>
#include <QProcess>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariant>

#include <cstdio>
#include <filesystem>
#include <set>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace fs = std::filesystem;
namespace ws = mg::ws;
using mg::Json;

namespace {
int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::fprintf(stderr, "FAIL: %s\n", what.c_str());
    }
}

// One MCP host over stdio: request() writes one JSON-RPC message and returns the reply line with that id ("" = none).
struct Host {
    QProcess p;
    std::string buffer;
    int nextId = 1;
    bool start(const QString& exe, const QStringList& args) {
        p.start(exe, args);
        if (!p.waitForStarted(30000)) return false;
        const std::string init = request("initialize", R"({"protocolVersion":"2025-11-25","capabilities":{},"clientInfo":{"name":"t","version":"1"}})");
        p.write("{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}\n");
        return init.find("protocolVersion") != std::string::npos;
    }
    std::string request(const std::string& method, const std::string& params = {}) {
        const std::string id = std::to_string(nextId++);
        std::string msg = "{\"jsonrpc\":\"2.0\",\"id\":" + id + ",\"method\":\"" + method + "\"";
        if (!params.empty()) msg += ",\"params\":" + params;
        p.write((msg + "}\n").c_str());
        const std::string needle = "\"id\":" + id;
        for (int i = 0; i < 600; ++i) {
            for (std::size_t nl; (nl = buffer.find('\n')) != std::string::npos;) {
                const std::string line = buffer.substr(0, nl);
                buffer.erase(0, nl + 1);
                if (line.find(needle + ",") != std::string::npos || line.find(needle + "}") != std::string::npos) return line;
            }
            if (p.state() != QProcess::Running && p.bytesAvailable() == 0) return {};
            p.waitForReadyRead(100);
            buffer += p.readAllStandardOutput().toStdString();
        }
        return {};
    }
    Json tool(const std::string& name, const Json& arguments) {
        Json params = Json::object();
        params["name"] = Json(name);
        params["arguments"] = arguments;
        const auto reply = Json::parse(request("tools/call", params.dump()));
        return reply.ok() ? reply.value() : Json();
    }
    std::string stop() {
        p.closeWriteChannel();
        if (!p.waitForFinished(60000)) p.kill();
        return p.readAllStandardError().toStdString();
    }
};
bool served(const std::string& reply) { return reply.find("\"result\"") != std::string::npos && reply.find("send.rights_unconfirmed") == std::string::npos; }
bool refused(const std::string& reply) { return reply.find("\"error\"") != std::string::npos && reply.find("send.rights_unconfirmed") != std::string::npos; }

// The other program's write: a changed imported version of the song held open for writing.
bool commitImported(ws::WorkspaceService& svc, int velocity) {
    auto bridge = ws::DocumentBridge::attach(svc);
    if (!bridge.ok()) return false;
    mg::Composition c = bridge.value().score();
    c.metadata[mg::kSourceKey] = "smf-import";
    for (auto& t : c.tracks)
        if (!t.notes.empty()) {
            t.notes.front().velocity = velocity;
            break;
        }
    return bridge.value().edit(c, "Import MIDI").ok();
}

// The hashes of the stored blobs (read through a second connection while the song is open).
std::set<QString> blobHashes(const fs::path& db, const QString& connection) {
    std::set<QString> out;
    {
        QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connection);
        c.setDatabaseName(QString::fromStdString(mg::pathToUtf8(db)));
        if (c.open()) {
            QSqlQuery q(c);
            if (q.exec(QStringLiteral("SELECT hash FROM blobs")))
                while (q.next()) out.insert(q.value(0).toString());
            q.finish();
            c.close();
        }
    }
    QSqlDatabase::removeDatabase(connection);
    return out;
}
// Flips the last byte of each blob not in `keep` (the same length): those versions can no longer be read.
int damageNewBlobs(const fs::path& db, const std::set<QString>& keep) {
    int damaged = 0;
    const auto now = blobHashes(db, QStringLiteral("wmsrl_list"));
    {
        QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("wmsrl_damage"));
        c.setDatabaseName(QString::fromStdString(mg::pathToUtf8(db)));
        if (c.open()) {
            for (const auto& h : now) {
                if (keep.count(h)) continue;
                QSqlQuery get(c);
                if (!get.exec(QStringLiteral("SELECT data FROM blobs WHERE hash = '%1'").arg(h)) || !get.next()) continue;
                QByteArray data = get.value(0).toByteArray();
                get.finish();
                if (data.isEmpty()) continue;
                data[data.size() - 1] = static_cast<char>(data[data.size() - 1] ^ 0x01);
                QSqlQuery put(c);
                put.prepare(QStringLiteral("UPDATE blobs SET data = ? WHERE hash = ?"));
                put.addBindValue(data);
                put.addBindValue(h);
                if (put.exec()) ++damaged;
                put.finish();
            }
            c.close();
        }
    }
    QSqlDatabase::removeDatabase(QStringLiteral("wmsrl_damage"));
    return damaged;
}

bool runWs(const QString& exe, const QStringList& args) {
    QProcess p;
    p.start(exe, args);
    return p.waitForFinished(120000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0;
}
QString q(const fs::path& p) { return QString::fromStdString(mg::pathToUtf8(p)); }

// MG-3591: `got` has the lanes of `want`, one by one.
void expectSameLanes(const mg::Composition& want, const mg::Composition& got, const std::string& when) {
    expect(got.tracks.size() == want.tracks.size(), when + ": " + std::to_string(got.tracks.size()) + " lanes");
    for (std::size_t i = 0; i < want.tracks.size() && i < got.tracks.size(); ++i) {
        const auto &a = want.tracks[i], &b = got.tracks[i];
        expect(a.id == b.id && a.name == b.name && a.locked == b.locked && a.notes.size() == b.notes.size(),
               when + ": lane " + std::to_string(i + 1) + " '" + a.name + "' came back as '" + b.name + "', id " + std::to_string(b.id) +
                   ", notes " + std::to_string(b.notes.size()) + (b.locked ? ", locked" : ", not locked"));
    }
}

int lanesThroughServer(const QString& wsExe, const QString& mcpExe, const QString& writer, const fs::path& root) {
    const fs::path file = root / "lanes32.mgproj", song = root / "song", out = root / "out.mgproj";
    expect(runWs(writer, {"export_planned_check", "--write-lanes32", q(file)}), "write the 32-lane project");
    const auto original = mg::loadProject(mg::pathToUtf8(file));
    expect(original.ok() && original.value().tracks.size() == 32, "the project has 32 lanes");
    expect(runWs(wsExe, {"import", q(file), "--into", q(song), "--json"}), "import the project");
    if (g_failures) return 1;
    const QStringList args{"--workspace", q(song), "--send-rights-confirmed", "--grant-propose", "--grant-merge", "main"};
    Json whole = Json::object();
    whole["include_score"] = Json(true);
    const auto scoreOf = [&](Host& host, std::string& token) {
        const Json r = host.tool("song.read", whole)["result"]["structuredContent"];
        token = r["revision_token"].asString();
        const auto j = Json::parse(r["score"].asString());
        return j.ok() ? mg::compositionFromJson(j.value()) : mg::Result<mg::Composition>::fail("t", "no score");
    };
    mg::Composition edited;
    {
        Host host;
        expect(host.start(mcpExe, args), "the server starts");
        std::string token;
        const auto read = scoreOf(host, token);
        expect(read.ok(), "the server gives the song");
        if (!read.ok()) return 1;
        expectSameLanes(original.value(), read.value(), "after the import");
        const auto propose = [&](const mg::Composition& c) {
            Json a = Json::object();
            a["base_revision"] = Json(token);
            a["score"] = Json(mg::toJson(c).dump());
            return host.tool("song.propose", a)["result"];
        };
        mg::Composition locks = read.value(), lockedNote = read.value();
        locks.tracks[3].locked = true;
        lockedNote.tracks[1].notes.front().pitch += 1;
        expect(propose(locks)["isError"].asBool(false), "a client that locks a lane is refused");
        expect(propose(lockedNote)["isError"].asBool(false), "a client that changes a locked lane is refused");
        edited = read.value();
        edited.tracks[2].notes.front().pitch += 1;
        const Json stored = propose(edited);
        expect(stored["structuredContent"]["candidate_branch"].isString(), "the edit is stored: " + stored.dump().substr(0, 300));
        Json m = Json::object();
        m["from"] = stored["structuredContent"]["candidate_branch"];
        m["into"] = Json("main");
        m["base_revision"] = Json(token);
        m["apply"] = Json(true);
        const Json merged = host.tool("song.merge", m)["result"];
        expect(merged["structuredContent"]["applied"].asBool(false), "the edit is merged into main: " + merged.dump().substr(0, 300));
        host.stop();
    }
    {
        Host host;
        expect(host.start(mcpExe, args), "the server starts again");
        std::string token;
        const auto read = scoreOf(host, token);
        expect(read.ok(), "the server gives the song again");
        if (read.ok()) {
            expectSameLanes(edited, read.value(), "after the merge and a new start");
            const auto& notes = read.value().tracks.size() > 2 ? read.value().tracks[2].notes : edited.tracks[5].notes;
            expect(!notes.empty() && notes.front().pitch == edited.tracks[2].notes.front().pitch, "the edit is in the song");
        }
        host.stop();
    }
    expect(runWs(wsExe, {"export", q(song), "--out", q(out), "--json"}), "export the song");
    const auto exported = mg::loadProject(mg::pathToUtf8(out));
    expect(exported.ok(), "the exported project opens");
    if (exported.ok()) expectSameLanes(edited, exported.value(), "in the exported project");
    if (g_failures) return 1;
    std::printf("ws_mcp_lanes: OK\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(ws_mcp_send_rights_live, int argc, char** argv) {
    if (argc < 5) {
        std::fprintf(stderr, "usage: ws_mcp_send_rights_live <midigenesis_ws> <midigenesis_ws_mcp> <MIDI file> <scratch dir>\n");
        return 2;
    }
    int qargc = 1;
    char qname[] = "ws_mcp_send_rights_live";
    char* qargv[] = {qname, nullptr};
    QCoreApplication app(qargc, qargv);
    const QString wsExe = QString::fromLocal8Bit(argv[1]), mcpExe = QString::fromLocal8Bit(argv[2]), mid = QString::fromLocal8Bit(argv[3]);
    const fs::path root = mg::pathFromUtf8(argv[4]);
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root, ec);
    if (argc > 5 && std::string(argv[5]) == "lanes") return lanesThroughServer(wsExe, mcpExe, mid, root);

    // A. Own song, read-only host, an import by another program while it runs.
    {
        const fs::path song = root / "own";
        expect(runWs(wsExe, {"create", q(song), "--title", "Own song", "--json"}), "A: create the person's own song");
        auto opened = ws::openWorkspaceDirectory(mg::pathToUtf8(song), "ws_mcp_send_rights_live");
        expect(opened.ok() && !opened.value().readOnly, "A: open the song for writing");
        if (!opened.ok()) return 1;
        auto svc = ws::WorkspaceService::open(*opened.value().store);
        if (!svc.ok()) return 1;
        Host host;
        expect(host.start(mcpExe, {"--workspace", q(song)}), "A: the own song is served");
        expect(served(host.request("tools/list")), "A: tools/list answered before the import");
        expect(commitImported(svc.value(), 90), "A: commit the imported version");
        const bool caught = refused(host.request("tools/list"));
        expect(caught, "A: a request after the import is refused");
        std::printf("A planted fault (the host checks only at its start): %s\n", caught ? "caught" : "MISSED");
        expect(host.stop().find("send.rights_unconfirmed") != std::string::npos, "A: the host's log names the refusal");
    }

    // B and C: a song imported by the command line (no import mark).
    const fs::path imported = root / "imported";
    expect(runWs(wsExe, {"import", mid, "--into", q(imported), "--json"}), "import the MIDI file");
    // B. The host writes two proposals itself and stays served.
    {
        Host host;
        expect(host.start(mcpExe, {"--workspace", q(imported), "--send-rights-confirmed", "--grant-propose"}), "B: served with the flag");
        bool proposed = true;
        for (int velocity : {77, 78}) {
            Json readArgs = Json::object();
            readArgs["include_score"] = Json(true);
            const Json read = host.tool("song.read", readArgs)["result"]["structuredContent"];
            auto score = Json::parse(read["score"].asString());
            auto comp = score.ok() ? mg::compositionFromJson(score.value()) : mg::Result<mg::Composition>::fail("t", "no score");
            if (!comp.ok()) {
                proposed = false;
                break;
            }
            mg::Composition changed = comp.value();
            for (auto& t : changed.tracks)
                if (!t.notes.empty()) {
                    t.notes.front().velocity = velocity;
                    break;
                }
            Json args = Json::object();
            args["base_revision"] = read["revision_token"];
            args["score"] = Json(mg::toJson(changed).dump());
            args["reason"] = Json("velocity " + std::to_string(velocity));
            const Json out = host.tool("song.propose", args);
            proposed = proposed && out["result"]["structuredContent"]["candidate_revision"].isString();
        }
        expect(proposed, "B: two proposals stored");
        const bool ok = served(host.request("tools/list"));
        expect(ok, "B: the host's own proposals stay covered");
        std::printf("B planted fault (only the exact score confirmed at start is covered): %s\n", ok ? "caught" : "MISSED");
        host.stop();
    }
    // C. Read-only host with the flag; another program writes a changed imported version.
    {
        auto opened = ws::openWorkspaceDirectory(mg::pathToUtf8(imported), "ws_mcp_send_rights_live");
        expect(opened.ok() && !opened.value().readOnly, "C: open the song for writing");
        if (!opened.ok()) return 1;
        auto svc = ws::WorkspaceService::open(*opened.value().store);
        if (!svc.ok()) return 1;
        Host host;
        expect(host.start(mcpExe, {"--workspace", q(imported), "--send-rights-confirmed"}), "C: served with the flag");
        expect(commitImported(svc.value(), 66), "C: another program commits a changed imported version");
        const std::string reply = host.request("tools/list");
        const bool caught = refused(reply) && reply.find("did not write") != std::string::npos;
        expect(caught, "C: refused, naming a version this host did not write: " + reply.substr(0, 300));
        std::printf("C planted fault (every later version is covered): %s\n", caught ? "caught" : "MISSED");
        host.stop();
    }

    // D. The host promotes its own proposal into main.
    {
        const fs::path song = root / "promoted";
        expect(runWs(wsExe, {"import", mid, "--into", q(song), "--json"}), "D: import the MIDI file");
        Host host;
        expect(host.start(mcpExe, {"--workspace", q(song), "--send-rights-confirmed", "--grant-propose", "--grant-merge", "main"}),
               "D: served with the flag and the merge grant");
        Json readArgs = Json::object();
        readArgs["include_score"] = Json(true);
        const Json read = host.tool("song.read", readArgs)["result"]["structuredContent"];
        auto score = Json::parse(read["score"].asString());
        auto comp = score.ok() ? mg::compositionFromJson(score.value()) : mg::Result<mg::Composition>::fail("t", "no score");
        bool promoted = false;
        if (comp.ok()) {
            mg::Composition changed = comp.value();
            for (auto& t : changed.tracks)
                if (!t.notes.empty()) {
                    t.notes.front().velocity = 70;
                    break;
                }
            Json args = Json::object();
            args["base_revision"] = read["revision_token"];
            args["score"] = Json(mg::toJson(changed).dump());
            args["reason"] = Json("velocity 70");
            const Json cand = host.tool("song.propose", args)["result"]["structuredContent"];
            const Json now = host.tool("song.read", Json::object())["result"]["structuredContent"];
            Json p = Json::object();
            p["candidate_revision"] = cand["candidate_revision"];
            p["candidate_hash"] = cand["candidate_hash"];
            p["into"] = Json("main");
            p["base_revision"] = now["revision_token"];
            p["apply"] = Json(true);
            const Json out = host.tool("song.promote", p);
            promoted = out["result"].isObject() && !out["result"]["isError"].asBool(false);
            if (!promoted) std::fprintf(stderr, "D: promote reply %s\n", out.dump().substr(0, 400).c_str());
        }
        expect(promoted, "D: the host promoted its own proposal into main");
        const bool ok = served(host.request("tools/list"));
        expect(ok, "D: the host's own promotion stays covered");
        std::printf("D planted fault (only the host's proposals are covered, not its merges or promotions): %s\n", ok ? "caught" : "MISSED");
        host.stop();
    }
    // E. A branch that can no longer be read after the start, with the flag.
    {
        const fs::path song = root / "damaged";
        expect(runWs(wsExe, {"create", q(song), "--title", "Own song", "--json"}), "E: create the person's own song");
        auto opened = ws::openWorkspaceDirectory(mg::pathToUtf8(song), "ws_mcp_send_rights_live");
        expect(opened.ok() && !opened.value().readOnly, "E: open the song for writing");
        if (!opened.ok()) return 1;
        auto svc = ws::WorkspaceService::open(*opened.value().store);
        if (!svc.ok()) return 1;
        Host host;
        expect(host.start(mcpExe, {"--workspace", q(song), "--send-rights-confirmed"}), "E: served with the flag");
        expect(served(host.request("tools/list")), "E: served before the damage");
        const fs::path db = song / "workspace.sqlite";
        const auto before = blobHashes(db, QStringLiteral("wmsrl_before"));
        bool committed = false;
        if (auto bridge = ws::DocumentBridge::attach(svc.value()); bridge.ok()) {
            mg::Composition c = bridge.value().score();
            c.title = "Own song, changed";
            committed = bridge.value().edit(c, "another program's change").ok();
        }
        expect(committed, "E: another program commits a version");
        expect(damageNewBlobs(db, before) > 0, "E: the new version's stored content is damaged");
        const std::string reply = host.request("tools/list");
        const bool caught = refused(reply) && reply.find("can no longer be read") != std::string::npos;
        expect(caught, "E: refused, naming a branch that can no longer be read: " + reply.substr(0, 300));
        expect(reply.find("version #") == std::string::npos && reply.find("ws.blob.") == std::string::npos,
               "E: the client isn't told the damaged version (MG-4303): " + reply.substr(0, 600));
        std::printf("E planted fault (an unreadable head refused only without the flag): %s\n", caught ? "caught" : "MISSED");
        const std::string log = host.stop();
        expect(log.find("; version #") != std::string::npos, "E: the person's log names the damaged version (MG-4114): " + log.substr(0, 600));
    }

    if (g_failures) {
        std::fprintf(stderr, "ws_mcp_send_rights_live: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("ws_mcp_send_rights_live: OK\n");
    return 0;
}
