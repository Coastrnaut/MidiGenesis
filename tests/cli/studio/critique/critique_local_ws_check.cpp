// MG-1459 (AC-2): `studio critique run --provider local:qwen` on the released midigenesis_ws host, which reaches the
// local model through the Qt support library's guarded loopback client (Host::localModel, MG-1196). A planted loopback
// stand-in server (tests/support mock_http_server.h, 127.0.0.1 only, on its own port) answers; its reply is never a
// model result; 0 USD. Consent comes from a scratch consent store (MIDIGENESIS_CONSENT_STORE), never the person's, and
// every run names the stand-in's own port or a closed port, so a local model server on this machine is never contacted.
//   studio_critique_local_ws_check <midigenesis_ws> <scratch dir> [bypass]
// Cases: (1) no consent: exit 8, zero connections; (2) a non-loopback endpoint: exit 7, zero connections; (3) dry run:
// zero connections; (4) consent recorded: one request, exit 0, one staged critique naming the local provider; (5) no
// server on the port, with cloud key variables set: exit 7 studio.provider.unavailable, nothing recorded, the stand-in
// gets nothing; (6) a server error after sending: never retried, nothing recorded.
// (7) MG-4227: Offline stored in the studio (a scratch settings file, MIDIGENESIS_STUDIO_SETTINGS), or settings that cannot be
// read: exit 7 studio.provider.offline, zero connections; Local only, or no stored mode: as before.
// (8) MG-4227: Offline stored in the studio while the local model is still writing: the run ends long before its time limit,
// says that Offline stopped it after the request had been sent, and records nothing; one request.
// (9) MG-4036: an imported song without --send-rights-confirmed: exit 8 studio.consent.send_rights_unconfirmed, zero requests; with it one request and
// the confirmation named in the result (planted: the flag check removed would send the first run); (10) MG-4036 AC-4:
// the person's own song sends the same request bytes with and without --send-rights-confirmed and is never refused for
// send rights (planted: patch planted-4036-own-w4.patch in MidiGenesis-tmp/spec-handover refuses own songs on W4).
// With `bypass` (MG-1331, CAP-0045 AC-2) cases 1 to 4, then the endpoint checks: every endpoint that only looks like this computer, granted
// and aimed at the stand-in's port, ends in exit 7 with zero connections; and L1: the same addresses without the rule do
// reach the stand-in (address forms only: a name would be looked up outside this computer).
// Prints "studio_critique_local_ws_check: OK" (or "... OK bypass") on success.
#include "mg_test_main.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QProcess>
#include <QSettings>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/utc_time.h"
#include "mock_http_server.h"

namespace fs = std::filesystem;
using mg::Json;
namespace ws = mg::ws;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                   \
    do {                                                                     \
        if (!(cond)) {                                                       \
            ++g_failures;                                                    \
            std::fprintf(stderr, "FAIL: %s\n", std::string(what).c_str()); \
        }                                                                    \
    } while (0)

const char* kModel = "qwen/qwen3.8-27b";
QString g_studioSettings;  // MG-4227: the scratch studio settings file every run reads (never the person's)

// Stores the network mode as the studio does ("offline", "local" or "remote"; empty: no stored mode).
void storeStudioMode(const char* mode) {
    QDir(g_studioSettings).removeRecursively();
    QFile::remove(g_studioSettings);
    if (*mode == '\0') return;
    QSettings s(g_studioSettings, QSettings::IniFormat);
    s.setValue(QStringLiteral("network/mode"), QString::fromLatin1(mode));
    s.sync();
}

struct Run {
    int code = -1;
    std::string out;
    Json env;
};

// MG-4616: the lines of send-rights.jsonl (0 when it is missing), and its last line.
int rightsLines(const fs::path& file) {
    QFile f(QString::fromStdString(mg::pathToUtf8(file)));
    if (!f.open(QIODevice::ReadOnly)) return 0;
    return static_cast<int>(f.readAll().count('\n'));
}
std::string lastRightsLine(const fs::path& file) {
    QFile f(QString::fromStdString(mg::pathToUtf8(file)));
    if (!f.open(QIODevice::ReadOnly)) return "";
    const QList<QByteArray> lines = f.readAll().trimmed().split('\n');
    return lines.isEmpty() ? std::string() : lines.back().toStdString();
}

// Runs midigenesis_ws with the event loop turning, so the in-process stand-in server can answer. `cloudKeys` plants
// cloud key variables with dummy values: the run must still never reach a remote provider.
Run runWs(const QString& exe, const QStringList& args, const fs::path& store, bool cloudKeys = false) {
    QProcess p;
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(QString::fromUtf8(ws::kConsentStoreEnv), QString::fromStdString(mg::pathToUtf8(store)));
    env.insert(QStringLiteral("MIDIGENESIS_STUDIO_SETTINGS"), g_studioSettings);
    if (cloudKeys) {
        env.insert(QStringLiteral("ANTHROPIC_API_KEY"), QStringLiteral("planted-not-a-key"));
        env.insert(QStringLiteral("OPENAI_API_KEY"), QStringLiteral("planted-not-a-key"));
    }
    p.setProcessEnvironment(env);
    QEventLoop loop;
    QObject::connect(&p, &QProcess::finished, &loop, &QEventLoop::quit);
    QObject::connect(&p, &QProcess::errorOccurred, &loop, &QEventLoop::quit);
    QTimer::singleShot(120000, &loop, &QEventLoop::quit);
    p.start(exe, args);
    loop.exec();
    Run r;
    if (p.state() != QProcess::NotRunning) {
        p.kill();
        p.waitForFinished(5000);
        return r;
    }
    r.code = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -1;
    r.out = p.readAllStandardOutput().toStdString();
    auto j = Json::parse(r.out);
    if (j.ok()) r.env = j.value();
    return r;
}

std::string errCode(const Run& r) { return r.env["error"]["code"].isString() ? r.env["error"]["code"].asString() : std::string(); }
std::string describe(const Run& r) { return "exit " + std::to_string(r.code) + " " + r.out.substr(0, 500); }

bool grantLocal(const fs::path& storePath, const std::string& authority) {
    ws::ConsentStoreFile cs(storePath);
    return cs.recordProvider("openai-compatible@" + authority, "http://" + authority, kModel, "studio", ws::utcNow(), "recorded", {},
                             ws::kLocalConsentTextVersion).ok();
}

// Four bars of melody and bass, so the critic has notes to measure.
mg::Composition seedSong() {
    mg::Composition c;
    c.title = "Local critic check";
    mg::Track mel;
    mel.id = c.allocateId();
    mel.name = "Melody";
    mel.role = mg::TrackRole::Lead;
    mg::Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.role = mg::TrackRole::Bass;
    for (int bar = 0; bar < 8; ++bar) {
        for (int i = 0; i < 4; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = bar * 1920 + i * 480;
            n.duration = 480;
            n.pitch = 64 + ((bar * 3 + i * 2) % 7) + (bar == 5 ? 14 : 0);
            n.velocity = bar == 6 ? 120 : 80;
            mel.notes.push_back(n);
        }
        mg::Note b;
        b.id = c.allocateId();
        b.start = bar * 1920;
        b.duration = 1920;
        b.pitch = 40 + (bar % 4) * 2;
        bass.notes.push_back(b);
    }
    c.tracks.push_back(mel);
    c.tracks.push_back(bass);
    return c;
}

}  // namespace

MG_TEST_MAIN_ARGS(studio_critique_local_ws_check, int argc, char** argv) {
    const bool bypass = argc == 4 && std::string(argv[3]) == "bypass";
    if (argc != 3 && !bypass) {
        std::printf("usage: studio_critique_local_ws_check <midigenesis_ws> <scratch> [bypass]\n");
        return 2;
    }
    const std::string wsExe = argv[1];
    if (wsExe == "none" || !fs::exists(mg::pathFromUtf8(wsExe))) {
        std::printf("skip: midigenesis_ws is not built in this configuration\nstudio_critique_local_ws_check: OK%s\n", bypass ? " bypass" : "");
        return 0;
    }
    int qargc = 1;
    char qname[] = "studio_critique_local_ws_check";
    char* qargv[] = {qname, nullptr};
    std::unique_ptr<QCoreApplication> app;
    if (!QCoreApplication::instance()) app = std::make_unique<QCoreApplication>(qargc, qargv);

    const fs::path scratch = mg::pathFromUtf8(argv[2]);
    std::error_code ec;
    fs::remove_all(scratch, ec);
    fs::create_directories(scratch);
    const fs::path store = scratch / "consent-store.json";
    const QString exe = QString::fromStdString(wsExe);
    g_studioSettings = QString::fromStdString(mg::pathToUtf8(scratch / "studio-settings.ini"));

    // The song project.
    const fs::path songFile = scratch / "seed.mgproj";
    const fs::path project = scratch / "song";
    EXPECT(mg::saveProject(mg::pathToUtf8(songFile), seedSong()).ok(), "write the seed song");
    const auto imp = runWs(exe, {"import", QString::fromStdString(mg::pathToUtf8(songFile)), "--into", QString::fromStdString(mg::pathToUtf8(project)),
                                 "--format", "mgproj", "--title", "local critic"},
                           store);
    EXPECT(imp.code == 0, "import the seed song " + describe(imp));
    const QString pj = QString::fromStdString(mg::pathToUtf8(project));
    auto critiques = [&] { return runWs(exe, {"studio", "critique", "list", "--project", pj, "--json"}, store).env["result"]["count"].asInt(); };

    mgtest::MockHttpServer server;
    const int port = server.server.serverPort();
    const std::string authority = "127.0.0.1:" + std::to_string(port);
    const std::string origin = "http://" + authority;
    server.body = R"({"id":"standin-1","model":"qwen/qwen3.8-27b","choices":[{"index":0,"message":{"role":"assistant","content":"{\"commentary\":\"Bar 6 is the loudest bar.\"}"},"finish_reason":"stop"}],"usage":{"prompt_tokens":10,"completion_tokens":5}})";
    auto args = [&](const std::string& endpoint, QStringList extra = {}) {
        QStringList a{"studio", "critique", "run", "--provider", "local:qwen", "--endpoint", QString::fromStdString(endpoint), "--model", kModel,
                      "--project", pj, "--json"};
        return a + extra;
    };

    // (1) No consent: refused before any connection.
    {
        const auto r = runWs(exe, args(origin), store);
        EXPECT(r.code == 8 && errCode(r) == "studio.consent.required", "no consent: exit 8 " + describe(r));
        EXPECT(server.connections == 0, "no consent: zero connections");
    }
    // (2) A non-loopback endpoint (TEST-NET-1, never routed), even with a grant: refused before any connection.
    {
        EXPECT(grantLocal(store, "192.0.2.1:" + std::to_string(port)), "grant the non-loopback host");
        const auto r = runWs(exe, args("http://192.0.2.1:" + std::to_string(port)), store);
        EXPECT(r.code == 7 && errCode(r) == "studio.provider.not_loopback", "non-loopback: exit 7 " + describe(r));
        EXPECT(server.connections == 0, "non-loopback: zero connections");
    }
    // (3) Dry run with consent: every check, nothing sent or recorded.
    EXPECT(grantLocal(store, authority), "grant the stand-in");
    {
        const auto r = runWs(exe, args(origin, {"--dry-run"}), store);
        EXPECT(r.code == 0 && !r.env["result"]["recorded"].asBool(), "dry run: exit 0, not recorded " + describe(r));
        EXPECT(server.connections == 0 && critiques() == 0, "dry run: zero connections, nothing recorded");
    }
    // (4) Consent recorded: one request to the stand-in, a staged critique naming the local provider.
    {
        const auto r = runWs(exe, args(origin), store);
        EXPECT(r.code == 0, "stand-in: exit 0 " + describe(r));
        EXPECT(server.requests.size() == 1 && server.lastRequest.startsWith("POST /v1/chat/completions "), "stand-in: one POST to /v1/chat/completions");
        const Json& res = r.env["result"];
        const Json& pv = res["provenance"];
        EXPECT(res["critic"].asString() == "role" && res["state"].asString() == "staged" && res["recorded"].asBool(), "stand-in: staged role critique");
        EXPECT(pv["provider_class"].asString() == "local" && !pv["remote"].asBool() && !pv["is_mock"].asBool() && pv["sent"].asBool() &&
                   pv["endpoint"].asString() == origin && pv["model"].asString() == kModel && pv["calls"].asInt() == 1,
               "stand-in: provenance names the local provider " + pv.dump());
        EXPECT(critiques() == 1, "stand-in: one critique recorded");
    }
    if (bypass) {
        // (7) Refused before any connection, also with a grant for exactly that form.
        const int before = server.connections;
        for (const std::string form : {"localhost.", "127.1", "2130706433", "0.0.0.0", "[::ffff:127.0.0.1]", "127.0.0.1.example.test"}) {
            const std::string at = form + ":" + std::to_string(port);
            EXPECT(grantLocal(store, at), "grant " + form);
            const auto r = runWs(exe, args("http://" + at), store);
            EXPECT(r.code == 7 && errCode(r) == "studio.provider.not_loopback", form + ": exit 7 " + describe(r));
            EXPECT(server.connections == before && critiques() == 1, form + ": zero connections, nothing recorded");
        }
        // L1: a build without the rule would have connected.
        int reached = 0;
        for (const char* form : {"127.1", "2130706433", "0.0.0.0", "::ffff:127.0.0.1"}) {
            const QHostAddress address{QString::fromLatin1(form)};
            if (address.isNull()) continue;
            QTcpSocket s;
            s.connectToHost(address, static_cast<quint16>(port));
            if (s.waitForConnected(5000)) ++reached;
            s.abort();
        }
        EXPECT(reached >= 1, "no bypass form reaches this machine on this platform; extend the list of forms");
        if (g_failures == 0) std::printf("planted L1: refused\nstudio_critique_local_ws_check: OK bypass\n");
        return g_failures == 0 ? 0 : 1;
    }
    // (5) No server on the port, with cloud key variables set: unavailable (7), nothing recorded, nothing else reached.
    {
        int closedPort = 0;
        for (quint16 p = 20000; p < 32000 && closedPort == 0; ++p) {  // below the range the OS hands to parallel tests
            QTcpServer probe;
            if (probe.listen(QHostAddress::LocalHost, p)) closedPort = p;
        }
        const std::string closed = "127.0.0.1:" + std::to_string(closedPort);
        // MG-3774: the closed port is a planted stand-in too, so the guard lets the host try it and the connection fails.
        EXPECT(mg::ai::registerPlantedStandInPort(closedPort), "register the closed port as planted");
        EXPECT(grantLocal(store, closed), "grant the closed port");
        const int before = static_cast<int>(server.requests.size());
        const auto r = runWs(exe, args("http://" + closed), store, true);
        EXPECT(r.code == 7 && errCode(r) == "studio.provider.unavailable", "unreachable: exit 7 studio.provider.unavailable " + describe(r));
        EXPECT(r.env["result"]["provenance"]["provider_class"].asString() == "local" && !r.env["result"]["provenance"]["sent"].asBool() &&
                   !r.env["result"]["provenance"]["remote"].asBool(),
               "unreachable: the local provider, not sent, not remote " + describe(r));
        EXPECT(static_cast<int>(server.requests.size()) == before && critiques() == 1, "unreachable: nothing else reached, nothing recorded");
    }
    // (6) A server error after sending: one request, never retried, nothing recorded.
    {
        server.status = 503;
        server.reason = "Service Unavailable";
        const int before = static_cast<int>(server.requests.size());
        const auto r = runWs(exe, args(origin), store);
        EXPECT(r.code == 10 && errCode(r).rfind("studio.provider.", 0) == 0, "server error: a provider error " + describe(r));
        EXPECT(static_cast<int>(server.requests.size()) == before + 1 && critiques() == 1, "server error: one request, nothing recorded");
    }
    // (7) MG-4227: the studio's stored Offline, or settings that cannot be read, refuse the run before any connection.
    {
        server.status = 200;
        server.reason = "OK";
        const int before = server.connections;
        for (const bool unreadable : {false, true}) {
            storeStudioMode(unreadable ? "" : "offline");
            if (unreadable) EXPECT(QDir().mkpath(g_studioSettings), "a folder in place of the settings file");
            const auto r = runWs(exe, args(origin), store);
            const std::string what = unreadable ? "unreadable settings: " : "stored Offline: ";
            EXPECT(r.code == 7 && errCode(r) == "studio.provider.offline", what + "exit 7 studio.provider.offline " + describe(r));
            EXPECT(!r.env["result"]["provenance"]["sent"].asBool(), what + "not sent");
            EXPECT(server.connections == before && critiques() == 1, what + "zero connections, nothing recorded");
        }
        // MG-4379: a mode was chosen in the studio and its line is lost. Before that repair this counted as "never chosen" and was sent.
        storeStudioMode("");
        {
            QSettings s(g_studioSettings, QSettings::IniFormat);
            s.setValue(QStringLiteral("network/modeChosen"), true);
        }
        QFile kept(g_studioSettings);
        EXPECT(kept.open(QIODevice::ReadOnly), "the scratch settings can be read");
        const QByteArray bytes = kept.readAll();
        kept.close();
        const auto lost = runWs(exe, args(origin), store);
        EXPECT(lost.code == 7 && errCode(lost) == "studio.provider.offline", "lost mode: exit 7 studio.provider.offline " + describe(lost));
        const std::string why = lost.env["error"]["message"].isString() ? lost.env["error"]["message"].asString() : std::string();
        EXPECT(why.find("stored network mode cannot be read") != std::string::npos, "lost mode: the message names the setting: " + why);
        EXPECT(server.connections == before && critiques() == 1, "lost mode: zero connections, nothing recorded");
        EXPECT(kept.open(QIODevice::ReadOnly) && kept.readAll() == bytes, "lost mode: the command line only reads the studio's settings");
        kept.close();
        storeStudioMode("local");
        const auto r = runWs(exe, args(origin), store);
        EXPECT(r.code == 0 && server.connections == before + 1 && critiques() == 2, "stored Local only: sent as before " + describe(r));
        storeStudioMode("");
    }
    // (8) MG-4227: Offline stored while the critique runs ends it.
    {
        storeStudioMode("local");
        server.silent = true;  // the stand-in takes the request and never answers
        const auto before = server.requests.size();
        bool stored = false;
        QElapsedTimer sinceOffline;
        QTimer watch;
        QObject::connect(&watch, &QTimer::timeout, &watch, [&] {
            if (stored || server.requests.size() == before) return;
            stored = true;
            storeStudioMode("offline");
            sinceOffline.start();
        });
        watch.start(20);
        const auto r = runWs(exe, args(origin), store);
        watch.stop();
        EXPECT(stored && sinceOffline.elapsed() < 20000, "Offline while running: the run ended by it, not by its time limit " + describe(r));
        EXPECT(r.code == 10 && errCode(r) == "studio.provider.failed", "Offline while running: a provider error " + describe(r));
        const std::string said = r.env["error"]["message"].isString() ? r.env["error"]["message"].asString() : std::string();
        EXPECT(said.find("net.offline") != std::string::npos && said.find("may be charged") != std::string::npos, "Offline while running: said so: " + said);
        EXPECT(r.env["result"]["provenance"]["sent"].asBool(), "Offline while running: recorded as sent " + describe(r));
        EXPECT(server.requests.size() == before + 1 && critiques() == 2, "Offline while running: one request, nothing recorded");
        server.silent = false;
        storeStudioMode("");
    }

    int ownSongLines = 0;  // MG-4616: the send-rights lines before case 10
    // (9) MG-4036: an imported song asks for the person's rights first.
    {
        server.status = 200;
        server.reason = "OK";
        mg::Composition imported = seedSong();
        imported.metadata["source"] = "smf-import";
        const fs::path importedFile = scratch / "imported.mgproj";
        const fs::path project2 = scratch / "imported-song";
        EXPECT(mg::saveProject(mg::pathToUtf8(importedFile), imported).ok(), "write the imported song");
        const auto imp2 = runWs(exe, {"import", QString::fromStdString(mg::pathToUtf8(importedFile)), "--into",
                                      QString::fromStdString(mg::pathToUtf8(project2)), "--format", "mgproj", "--title", "imported"},
                                store);
        EXPECT(imp2.code == 0, "import the imported song " + describe(imp2));
        const QString pj2 = QString::fromStdString(mg::pathToUtf8(project2));
        auto args2 = [&](QStringList extra = {}) {
            QStringList a{"studio", "critique", "run", "--provider", "local:qwen", "--endpoint", QString::fromStdString(origin), "--model", kModel,
                          "--project", pj2, "--json"};
            return a + extra;
        };
        const int before = static_cast<int>(server.requests.size());
        const auto refused = runWs(exe, args2(), store);
        EXPECT(refused.code == 8 && errCode(refused) == "studio.consent.send_rights_unconfirmed", "imported, no flag: exit 8 " + describe(refused));
        EXPECT(static_cast<int>(server.requests.size()) == before, "imported, no flag: zero requests");
        // MG-4616 FR-001, SC-001: the send-rights record is in send-rights.jsonl beside the consent store when the request
        // arrives (read at the stand-in's newConnection), not only after the run.
        const fs::path rightsFile = store.parent_path() / "send-rights.jsonl";
        const int linesBefore = rightsLines(rightsFile);
        int linesAtRequest = -1;
        auto seen = QObject::connect(&server.server, &QTcpServer::newConnection, [&] {
            if (linesAtRequest < 0) linesAtRequest = rightsLines(rightsFile);
        });
        const auto sent = runWs(exe, args2({"--send-rights-confirmed"}), store);
        EXPECT(sent.code == 0, "imported, with the flag: sent " + describe(sent));
        EXPECT(static_cast<int>(server.requests.size()) == before + 1, "imported, with the flag: one request");
        EXPECT(sent.env["result"]["provenance"]["send_rights"]["origin"].asString() == "smf-import", "the result names the confirmation");
        std::printf("planted fault (the flag check removed): %s\n",
                    refused.code == 8 && static_cast<int>(server.requests.size()) == before + 1 ? "caught" : "MISSED");
        QObject::disconnect(seen);
        EXPECT(linesAtRequest == linesBefore + 1, "MG-4616: one send-rights line is kept before the request arrives (at the request: " +
                                                      std::to_string(linesAtRequest - linesBefore) + ")");
        const std::string last = lastRightsLine(rightsFile);
        EXPECT(last.find("\"route\":\"local:qwen\"") != std::string::npos && last.find("\"song_key\"") != std::string::npos,
               "MG-4616: the line names this song and the route local:qwen: " + last);
        // MG-4616 FR-003: a dry run writes no line; a second confirmed run writes a second line
        const auto dry = runWs(exe, args2({"--send-rights-confirmed", "--dry-run"}), store);
        EXPECT(rightsLines(rightsFile) == linesBefore + 1, "MG-4616: a dry run writes no send-rights line " + describe(dry));
        const auto again = runWs(exe, args2({"--send-rights-confirmed"}), store);
        EXPECT(again.code == 0 && rightsLines(rightsFile) == linesBefore + 2, "MG-4616: two confirmed runs give two lines " + describe(again));
        // MG-4616 FR-002, SC-002: the record cannot be written (a folder of that name): send.rights_record_failed, nothing sent
        {
            const fs::path aside = store.parent_path() / "send-rights.jsonl.aside";
            std::error_code moveEc;
            fs::rename(rightsFile, aside, moveEc);
            fs::create_directories(rightsFile, moveEc);
            const int requests = static_cast<int>(server.requests.size()), conns = server.connections;
            const auto blocked = runWs(exe, args2({"--send-rights-confirmed"}), store);
            EXPECT(errCode(blocked) == "send.rights_record_failed" && blocked.code == 8, "MG-4616: a failed record refuses with exit 8 " + describe(blocked));
            EXPECT(static_cast<int>(server.requests.size()) == requests && server.connections == conns, "MG-4616: zero requests and connections");
            EXPECT(!blocked.env["result"]["provenance"]["send_rights"].isObject(), "MG-4616: no send_rights in the result");
            std::printf("MG-4616 failed record: exit %d\n", blocked.code);
            fs::remove_all(rightsFile, moveEc);
            fs::rename(aside, rightsFile, moveEc);
        }
        ownSongLines = rightsLines(rightsFile);
    }
    // (10) MG-4036 AC-4: the person's own song (no import mark). The flag is for imported songs only: the request body
    // with it is the body without it, byte for byte, and neither run is refused for send rights.
    {
        server.status = 200;
        server.reason = "OK";
        auto bodyOf = [](const QByteArray& raw) {
            const int at = raw.indexOf("\r\n\r\n");
            return at < 0 ? raw : raw.mid(at + 4);
        };
        const int before = static_cast<int>(server.requests.size());
        const auto plain = runWs(exe, args(origin), store);
        EXPECT(plain.code == 0 && errCode(plain) != "studio.consent.send_rights_unconfirmed", "own song, no flag: sent " + describe(plain));
        const auto flagged = runWs(exe, args(origin, {"--send-rights-confirmed"}), store);
        EXPECT(flagged.code == 0, "own song, with the flag: sent " + describe(flagged));
        EXPECT(static_cast<int>(server.requests.size()) == before + 2, "own song: one request per run");
        if (static_cast<int>(server.requests.size()) == before + 2) {
            const QByteArray a = bodyOf(server.requests[before]);
            const QByteArray b = bodyOf(server.requests[before + 1]);
            EXPECT(!a.isEmpty() && a == b, "own song: the same request bytes with and without the flag (changed requests: " +
                                               std::to_string(a == b ? 0 : 1) + ")");
        }
        EXPECT(!plain.env["result"]["provenance"]["send_rights"].isObject(), "own song: no send-rights confirmation is named");
        std::printf("W4 own song: 0 changed requests, never refused for send rights\n");
        EXPECT(rightsLines(store.parent_path() / "send-rights.jsonl") == ownSongLines, "MG-4616: the person's own song writes no send-rights line");
    }

    if (g_failures) {
        std::printf("studio_critique_local_ws_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("studio_critique_local_ws_check: OK\n");
    return 0;
}
