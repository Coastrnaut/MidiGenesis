// MG-4036 cli.ws_mcp_send_rights_live (reader gap 2): the workspace MCP host checks the song's heads before every
// request, not only at its start. The test holds the song open for writing (as the studio window does), starts the host
// read-only on the person's own song, then commits an imported version (an import mark and a source, as the window's
// Import MIDI writes them): the next request is answered with send.rights_unconfirmed and nothing of the song. Offline,
// stdio only, 0 USD. Planted: a host that checks only at its start would answer the second request normally.
//   ws_mcp_send_rights_live <midigenesis_ws> <midigenesis_ws_mcp> <scratch dir>
#include "mg_test_main.h"

#include <QCoreApplication>
#include <QProcess>

#include <cstdio>
#include <filesystem>
#include <string>

#include "midigenesis/ai/send_rights.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

namespace fs = std::filesystem;
namespace ws = mg::ws;

namespace {
int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::fprintf(stderr, "FAIL: %s\n", what.c_str());
    }
}
// Reads stdout lines until one contains `needle` (or 60 s pass); returns that line or "".
std::string readUntil(QProcess& p, const std::string& needle, std::string& buffer) {
    for (int i = 0; i < 600; ++i) {
        for (std::size_t nl; (nl = buffer.find('\n')) != std::string::npos;) {
            const std::string line = buffer.substr(0, nl);
            buffer.erase(0, nl + 1);
            if (line.find(needle) != std::string::npos) return line;
        }
        if (p.state() != QProcess::Running && p.bytesAvailable() == 0) return {};
        p.waitForReadyRead(100);
        buffer += p.readAllStandardOutput().toStdString();
    }
    return {};
}
}  // namespace

MG_TEST_MAIN_ARGS(ws_mcp_send_rights_live, int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr, "usage: ws_mcp_send_rights_live <midigenesis_ws> <midigenesis_ws_mcp> <scratch dir>\n");
        return 2;
    }
    int qargc = 1;
    char qname[] = "ws_mcp_send_rights_live";
    char* qargv[] = {qname, nullptr};
    QCoreApplication app(qargc, qargv);
    const QString wsExe = QString::fromLocal8Bit(argv[1]), mcpExe = QString::fromLocal8Bit(argv[2]);
    const fs::path root = mg::pathFromUtf8(argv[3]);
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root, ec);
    const fs::path song = root / "own";
    const QString songArg = QString::fromStdString(mg::pathToUtf8(song));
    {
        QProcess create;
        create.start(wsExe, {"create", songArg, "--title", "Own song", "--json"});
        expect(create.waitForFinished(120000) && create.exitCode() == 0, "create the person's own song");
    }
    // The studio's side: the song open for writing.
    auto opened = ws::openWorkspaceDirectory(mg::pathToUtf8(song), "ws_mcp_send_rights_live");
    expect(opened.ok() && !opened.value().readOnly, "open the song for writing");
    if (!opened.ok()) return 1;
    auto svc = ws::WorkspaceService::open(*opened.value().store);
    expect(svc.ok(), "open the song service");
    if (!svc.ok()) return 1;

    QProcess host;
    host.start(mcpExe, {"--workspace", songArg});
    expect(host.waitForStarted(30000), "start the host");
    std::string buffer;
    host.write("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2024-11-05\",\"capabilities\":{},"
               "\"clientInfo\":{\"name\":\"t\",\"version\":\"1\"}}}\n");
    const std::string init = readUntil(host, "\"id\":1", buffer);
    expect(init.find("protocolVersion") != std::string::npos, "the own song is served: " + init);
    host.write("{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}\n");
    host.write("{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/list\"}\n");
    const std::string before = readUntil(host, "\"id\":2", buffer);
    expect(before.find("\"result\"") != std::string::npos, "tools/list answered before the import: " + before.substr(0, 200));

    // The window imports a MIDI file into the open song while the host runs.
    {
        auto bridge = ws::DocumentBridge::attach(svc.value());
        expect(bridge.ok(), "attach to the song");
        if (bridge.ok()) {
            mg::Composition imported = bridge.value().score();
            imported.metadata[mg::kSourceKey] = "smf-import";
            imported = mg::ai::sendrights::withNewImportMark(imported);
            expect(bridge.value().edit(imported, "Import MIDI").ok(), "commit the imported version");
        }
    }
    host.write("{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/list\"}\n");
    const std::string after = readUntil(host, "\"id\":3", buffer);
    const bool refused = after.find("\"error\"") != std::string::npos && after.find("send.rights_unconfirmed") != std::string::npos &&
                         after.find("\"result\"") == std::string::npos;
    expect(refused, "a request after the import is refused: " + after.substr(0, 300));
    std::printf("planted fault (the host checks only at its start): %s\n", refused ? "caught" : "MISSED");
    host.closeWriteChannel();
    if (!host.waitForFinished(60000)) host.kill();
    const std::string log = host.readAllStandardError().toStdString();
    expect(log.find("send.rights_unconfirmed") != std::string::npos, "the host's log names the refusal");

    if (g_failures) {
        std::fprintf(stderr, "ws_mcp_send_rights_live: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("ws_mcp_send_rights_live: OK\n");
    return 0;
}
