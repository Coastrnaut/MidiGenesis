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
// With `bypass` (MG-1331, CAP-0045 AC-2) cases 1 to 4, then (7): every endpoint that only looks like this computer, granted
// and aimed at the stand-in's port, ends in exit 7 with zero connections; and L1: the same addresses without the rule do
// reach the stand-in (address forms only: a name would be looked up outside this computer).
// Prints "studio_critique_local_ws_check: OK" (or "... OK bypass") on success.
#include "mg_test_main.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QProcess>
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

struct Run {
    int code = -1;
    std::string out;
    Json env;
};

// Runs midigenesis_ws with the event loop turning, so the in-process stand-in server can answer. `cloudKeys` plants
// cloud key variables with dummy values: the run must still never reach a remote provider.
Run runWs(const QString& exe, const QStringList& args, const fs::path& store, bool cloudKeys = false) {
    QProcess p;
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(QString::fromUtf8(ws::kConsentStoreEnv), QString::fromStdString(mg::pathToUtf8(store)));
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

    if (g_failures) {
        std::printf("studio_critique_local_ws_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("studio_critique_local_ws_check: OK\n");
    return 0;
}
