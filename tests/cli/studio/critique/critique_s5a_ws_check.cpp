// MG-1196 T011: `studio critique s5a` on the released midigenesis_ws host, which reaches local:qwen through the Qt
// support library's guarded client (owner decision, option A). A loopback stand-in server (tests/support
// mock_http_server.h, 127.0.0.1 only) answers; its reply is never a model result; 0 USD. Consent comes from a scratch
// consent store (MIDIGENESIS_CONSENT_STORE), never the person's, and every run names the stand-in's own port, so a
// local model server on this machine is never contacted.
//   studio_critique_s5a_ws_check <midigenesis_ws> <dev fixture songs dir> <scratch dir>
// Cases: (1) no recorded consent: refused, zero connections; (2) a non-loopback host for local:qwen: refused before
// any connection; (3) success: one request, the three files, the S5a system text; (4) a redirect: refused, not
// followed, one request only, reported as sent; (5) a server error: never retried; (6) a truncated reply: marked; (7) a
// server that is not running: reported as not sent; (8) a plan with an e-mail address: replaced in the request, and the
// result says the sent text differs from prompt.json; (9) a grant given under the earlier consent text: asked for again;
// (10) MG-4227: Offline stored in the studio (a scratch settings file, MIDIGENESIS_STUDIO_SETTINGS): refused, not sent. Prints "studio_critique_s5a_ws_check: OK" on success.
#include "mg_test_main.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QProcess>
#include <QSettings>
#include <QTimer>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/call_identity.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/utc_time.h"
#include "mock_http_server.h"

namespace fs = std::filesystem;
using mg::Json;
namespace ws = mg::ws;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                       \
    do {                                                                         \
        if (!(cond)) {                                                           \
            ++g_failures;                                                        \
            std::fprintf(stderr, "FAIL: %s\n", std::string(what).c_str());     \
        }                                                                        \
    } while (0)

const char* kModel = "qwen/qwen3.8-27b";
QString g_studioSettings;  // MG-4227: the scratch studio settings file every run reads (never the person's)

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

struct Run {
    int code = -1;
    std::string out;
    Json env;
};

// Runs midigenesis_ws with the event loop turning, so the in-process stand-in server can answer.
Run runWs(const QString& exe, const QStringList& args, const fs::path& store) {
    QProcess p;
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(QString::fromUtf8(ws::kConsentStoreEnv), QString::fromStdString(mg::pathToUtf8(store)));
    env.insert(QStringLiteral("MIDIGENESIS_STUDIO_SETTINGS"), g_studioSettings);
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
std::string describe(const Run& r) { return "exit " + std::to_string(r.code) + " " + r.out.substr(0, 400); }

// The grant the studio window records for a local server under the current consent text.
bool grantLocal(const fs::path& storePath, const std::string& authority) {
    ws::ConsentStoreFile cs(storePath);
    return cs.recordProvider("openai-compatible@" + authority, "http://" + authority, kModel, "studio", ws::utcNow(), "recorded", {},
                             ws::kLocalConsentTextVersion).ok();
}

bool emptyDir(const fs::path& d) {
    std::error_code ec;
    return fs::is_directory(d, ec) && fs::is_empty(d, ec);
}

}  // namespace

MG_TEST_MAIN_ARGS(studio_critique_s5a_ws_check, int argc, char** argv) {
    if (argc != 4) {
        std::printf("usage: studio_critique_s5a_ws_check <midigenesis_ws> <songs dir> <scratch>\n");
        return 2;
    }
    const std::string wsExe = argv[1];
    if (wsExe == "none" || !fs::exists(mg::pathFromUtf8(wsExe))) {
        std::printf("skip: midigenesis_ws is not built in this configuration\nstudio_critique_s5a_ws_check: OK\n");
        return 0;
    }
    int qargc = 1;
    char qname[] = "studio_critique_s5a_ws_check";
    char* qargv[] = {qname, nullptr};
    std::unique_ptr<QCoreApplication> app;
    if (!QCoreApplication::instance()) app = std::make_unique<QCoreApplication>(qargc, qargv);

    const fs::path scratch = mg::pathFromUtf8(argv[3]);
    std::error_code ec;
    fs::remove_all(scratch, ec);
    fs::create_directories(scratch);
    fs::path song;
    for (const auto& e : fs::directory_iterator(mg::pathFromUtf8(argv[2])))
        if (e.path().extension() == ".mgl" && (song.empty() || e.path() < song)) song = e.path();
    EXPECT(!song.empty(), "a dev fixture song");
    // The song is longer than the privacy layer's default 20000-character turn cap (comment lines): nothing may be cut.
    {
        std::string text = readFile(song);
        for (int i = 0; i < 400; ++i) text += "\n// padding line " + std::to_string(i) + " for the long-plan case, plain words only, no music in it";
        song = scratch / "long-song.mgl";
        std::ofstream(song, std::ios::binary) << text << "\n";
        EXPECT(text.size() > 25000, "the long plan is over the default cap");
    }
    const fs::path store = scratch / "consent-store.json";
    g_studioSettings = QString::fromStdString(mg::pathToUtf8(scratch / "studio-settings.ini"));

    mgtest::MockHttpServer server;
    const int port = server.server.serverPort();
    const std::string origin = "http://127.0.0.1:" + std::to_string(port);
    server.body = R"({"id":"standin-1","model":"qwen/qwen3.8-27b","choices":[{"index":0,"message":{"role":"assistant","content":"{\"findings\":[]}"},"finish_reason":"stop"}],"usage":{"prompt_tokens":10,"completion_tokens":5}})";

    const QString exe = QString::fromStdString(wsExe);
    auto args = [&](const std::string& endpoint, const fs::path& out) {
        return QStringList{"studio", "critique", "s5a", "--song", QString::fromStdString(mg::pathToUtf8(song)), "--out",
                           QString::fromStdString(mg::pathToUtf8(out)), "--endpoint", QString::fromStdString(endpoint),
                           "--model", kModel, "--json"};
    };

    // (1) No recorded consent: refused before any connection; nothing written.
    {
        const fs::path out = scratch / "no-consent";
        fs::create_directories(out);
        const auto r = runWs(exe, args(origin, out), store);
        EXPECT(r.code == 8 && errCode(r) == "studio.consent.required", "no consent: exit 8 studio.consent.required " + describe(r));
        EXPECT(server.connections == 0 && emptyDir(out), "no consent: zero connections, nothing written");
    }

    // (2) A non-loopback host for local:qwen (TEST-NET-1, never routed): refused before any connection, even with a grant.
    {
        EXPECT(grantLocal(store, "192.0.2.1:" + std::to_string(port)), "grant for the non-loopback host");
        const fs::path out = scratch / "not-loopback";
        fs::create_directories(out);
        const auto r = runWs(exe, args("http://192.0.2.1:" + std::to_string(port), out), store);
        EXPECT(r.code == 7 && errCode(r) == "studio.provider.not_loopback", "non-loopback: exit 7 studio.provider.not_loopback " + describe(r));
        EXPECT(server.connections == 0 && emptyDir(out), "non-loopback: zero connections, nothing written");
    }

    // (9) A grant given under the earlier consent text does not cover the plan: refused before any connection.
    {
        ws::ConsentStoreFile cs(store);
        EXPECT(cs.recordProvider("openai-compatible@127.0.0.1:" + std::to_string(port), origin, kModel, "studio", ws::utcNow(), "recorded", {}, 2).ok(),
               "grant under the earlier text");
        const fs::path out = scratch / "old-consent";
        fs::create_directories(out);
        const auto r = runWs(exe, args(origin, out), store);
        EXPECT(r.code == 8 && errCode(r) == "studio.consent.required", "old consent text: exit 8 " + describe(r));
        EXPECT(server.connections == 0 && emptyDir(out), "old consent text: zero connections, nothing written");
    }

    // (3) Consent recorded for the stand-in: one request, the three files, the S5a system text byte for byte.
    {
        EXPECT(grantLocal(store, "127.0.0.1:" + std::to_string(port)), "grant for the stand-in");
        const fs::path out = scratch / "ok";
        fs::create_directories(out);
        const auto r = runWs(exe, args(origin, out), store);
        EXPECT(r.code == 0, "stand-in: exit 0 " + describe(r));
        EXPECT(server.requests.size() == 1 && server.lastRequest.startsWith("POST /v1/chat/completions "), "stand-in: one POST to /v1/chat/completions");
        const auto prompt = Json::parse(readFile(out / "prompt.json"));
        EXPECT(prompt.ok() && prompt.value()["system"].asString() == std::string(mg::orch::kS5aSystem), "prompt.json system text is the S5a text");
        const int at = static_cast<int>(server.lastRequest.indexOf("\r\n\r\n"));
        const auto sent = Json::parse(server.lastRequest.mid(at + 4).toStdString());
        EXPECT(sent.ok() && sent.value()["messages"].isArray() && sent.value()["messages"].asArray().size() == 2, "two messages sent");
        if (sent.ok() && sent.value()["messages"].isArray() && sent.value()["messages"].asArray().size() == 2 && prompt.ok()) {
            const auto& m = sent.value()["messages"].asArray();
            EXPECT(m[0]["content"].asString() == prompt.value()["system"].asString() && m[1]["content"].asString() == prompt.value()["user"].asString(),
                   "the sent system and user text equal prompt.json");
        }
        EXPECT(readFile(out / "reply.txt") == "{\"findings\":[]}", "reply.txt is the reply as received");
        const auto hashes = Json::parse(readFile(out / "hashes.json"));
        EXPECT(hashes.ok() && hashes.value()["reply.txt"].asString() == mg::sha256Hex(readFile(out / "reply.txt")) &&
                   hashes.value()["parsed"].asBool() && !hashes.value()["truncated"].asBool() && hashes.value()["build"].isObject(),
               "hashes.json matches the files and names the build");
        const std::string sentSha = mg::sha256Hex(server.lastBody().toStdString());
        EXPECT(r.env["result"]["sent"].asBool() && !r.env["result"]["redacted"].asBool() && r.env["result"]["request_sha256"].asString() == sentSha,
               "stand-in: sent unchanged, with the hash of the body the server got");
        EXPECT(hashes.ok() && hashes.value()["sent"].asBool() && !hashes.value()["redacted"].asBool() && hashes.value()["request_body"].asString() == sentSha,
               "hashes.json says the same");
        // MG-1228 T016: the one send left one call identity record, written before it, in provider-calls.jsonl beside the
        // consent store (the per-user folder; here the scratch store): local route, the model, max tokens, temperature and
        // top_p as sent, runtime unavailable with a reason; no plan text and no path. The refused cases (1), (2), (9) left none.
        const fs::path logFile = scratch / "provider-calls.jsonl";
        auto log = mg::ai::CallIdentityLog(logFile).readAll();
        EXPECT(log.ok() && log.value().records.size() == 1 && log.value().badLines.empty(), "stand-in: one call identity record");
        if (log.ok() && log.value().records.size() == 1) {
            const auto& rec = log.value().records.front();
            EXPECT(rec.call == 1 && rec.model == kModel && rec.maxTokens.requested && rec.temperature.requested && rec.topP.requested &&
                       !rec.topK.requested && !rec.seed.requested && !rec.weightsSha256.known && !rec.weightsSha256.reason.empty(),
                   "the record holds the model, the sampler values sent and an unavailable weights hash with its reason");
        }
        const std::string raw = readFile(logFile);
        EXPECT(raw.find("padding line") == std::string::npos && raw.find(std::string(mg::orch::kS5aSystem).substr(0, 40)) == std::string::npos &&
                   raw.find("127.0.0.1") == std::string::npos && raw.find(mg::pathToUtf8(scratch)) == std::string::npos,
               "the record holds no plan or system text, no address and no path");
    }

    // (4) A redirect is refused and never followed: still exactly one request in total for this run.
    {
        server.status = 302;
        server.reason = "Found";
        server.extraHeaders = "Location: http://192.0.2.1/v1/chat/completions\r\n";
        const int before = static_cast<int>(server.requests.size());
        const fs::path out = scratch / "redirect";
        fs::create_directories(out);
        const auto r = runWs(exe, args(origin, out), store);
        EXPECT(r.code == 7 && errCode(r) == "studio.provider.not_loopback", "redirect: exit 7 studio.provider.not_loopback " + describe(r));
        EXPECT(static_cast<int>(server.requests.size()) == before + 1, "redirect: one request, not followed or resent");
        EXPECT(fs::exists(out / "prompt.json") && !fs::exists(out / "reply.txt"), "redirect: prompt written, no reply");
        const auto h = Json::parse(readFile(out / "hashes.json"));
        EXPECT(r.env["result"]["sent"].asBool() && h.ok() && h.value()["sent"].asBool(), "redirect: the plan had been sent, and the result says so");
    }

    // (5) A server error: one request, no retry, the prompt and hashes stay, no reply.
    {
        server.status = 503;
        server.reason = "Service Unavailable";
        server.extraHeaders.clear();
        const int before = static_cast<int>(server.requests.size());
        const fs::path out = scratch / "server-error";
        fs::create_directories(out);
        const auto r = runWs(exe, args(origin, out), store);
        EXPECT(r.code != 0 && errCode(r).rfind("studio.provider.", 0) == 0, "server error: a provider error " + describe(r));
        EXPECT(static_cast<int>(server.requests.size()) == before + 1, "server error: one request, never retried");
        EXPECT(fs::exists(out / "hashes.json") && !fs::exists(out / "reply.txt"), "server error: hashes written, no reply");
    }

    // (6) A reply cut at the output limit is written as received and marked truncated.
    {
        server.status = 200;
        server.reason = "OK";
        server.body = R"({"model":"qwen/qwen3.8-27b","choices":[{"index":0,"message":{"role":"assistant","content":"{\"findings\":["},"finish_reason":"length"}]})";
        const fs::path out = scratch / "truncated";
        fs::create_directories(out);
        const auto r = runWs(exe, args(origin, out), store);
        EXPECT(r.code == 10 && errCode(r) == "studio.critique.reply_not_json", "truncated: reply_not_json " + describe(r));
        const auto h = Json::parse(readFile(out / "hashes.json"));
        EXPECT(h.ok() && h.value()["truncated"].asBool() && readFile(out / "reply.txt") == "{\"findings\":[", "truncated: marked, reply as received");
    }

    // (7) No server on the port: nothing left this program, and the result says so.
    {
        int closedPort = 0;
        for (quint16 p = 20000; p < 32000 && closedPort == 0; ++p) {  // below the range the OS hands to parallel tests
            QTcpServer probe;
            if (probe.listen(QHostAddress::LocalHost, p)) closedPort = p;
        }
        mg::ai::registerPlantedStandInPort(closedPort);  // MG-3774: a planted (refusing) stand-in, before the child starts
        const std::string authority = "127.0.0.1:" + std::to_string(closedPort);
        EXPECT(grantLocal(store, authority), "grant for the closed port");
        const fs::path out = scratch / "no-server";
        fs::create_directories(out);
        const auto r = runWs(exe, args("http://" + authority, out), store);
        EXPECT(r.code == 10 && errCode(r) == "studio.provider.failed", "no server: studio.provider.failed " + describe(r));
        const auto h = Json::parse(readFile(out / "hashes.json"));
        EXPECT(r.env["result"]["sent"].isBool() && !r.env["result"]["sent"].asBool() && r.env["result"]["request_sha256"].isNull(), "no server: not sent");
        EXPECT(h.ok() && h.value()["sent"].isBool() && !h.value()["sent"].asBool(), "no server: hashes.json says not sent");
    }

    // (8) An e-mail address in a comment is replaced before sending; prompt.json keeps the plan's own text.
    {
        server.status = 200;
        server.body = R"({"model":"qwen/qwen3.8-27b","choices":[{"index":0,"message":{"role":"assistant","content":"{\"findings\":[]}"},"finish_reason":"stop"}]})";
        const std::string address = "stand.in@example.org";
        std::ofstream(song, std::ios::binary | std::ios::app) << "// questions to " << address << "\n";
        const fs::path out = scratch / "redacted";
        fs::create_directories(out);
        const auto r = runWs(exe, args(origin, out), store);
        const std::string body = server.lastBody().toStdString();
        EXPECT(r.code == 0 && body.find(address) == std::string::npos, "redacted: the address is not in the request " + describe(r));
        EXPECT(readFile(out / "prompt.json").find(address) != std::string::npos, "redacted: prompt.json keeps the plan's own text");
        const auto h = Json::parse(readFile(out / "hashes.json"));
        EXPECT(r.env["result"]["redacted"].asBool() && h.ok() && h.value()["redacted"].asBool() && h.value()["request_body"].asString() == mg::sha256Hex(body),
               "redacted: recorded with the hash of the body sent");
    }

    // (11) MG-1228 T019: a call log that cannot be written (a folder in its place) refuses the request before any connection, and
    // the message names the command line's own folder, not the song library.
    {
        fs::remove(scratch / "provider-calls.jsonl");
        fs::create_directories(scratch / "provider-calls.jsonl");
        const int before = server.connections;
        const fs::path out = scratch / "no-call-log";
        fs::create_directories(out);
        const auto r = runWs(exe, args(origin, out), store);
        const std::string said = r.env["error"]["message"].isString() ? r.env["error"]["message"].asString() : std::string();
        EXPECT(r.code != 0 && said.find("identity.write_failed") != std::string::npos && said.find("in the MidiGenesis settings folder") != std::string::npos,
               "unwritable call log: refused, and the message names the settings folder " + describe(r));
        EXPECT(server.connections == before && !fs::exists(out / "reply.txt"), "unwritable call log: nothing was sent");
        fs::remove(scratch / "provider-calls.jsonl");
    }

    // (10) MG-4227: Offline stored in the studio refuses the request before any connection; the files say that nothing was sent.
    {
        {
            QSettings s(g_studioSettings, QSettings::IniFormat);
            s.setValue(QStringLiteral("network/mode"), QStringLiteral("offline"));
            s.sync();
        }
        const int before = server.connections;
        const fs::path out = scratch / "offline";
        fs::create_directories(out);
        const auto r = runWs(exe, args(origin, out), store);
        EXPECT(r.code == 7 && errCode(r) == "studio.provider.offline", "stored Offline: exit 7 studio.provider.offline " + describe(r));
        const auto h = Json::parse(readFile(out / "hashes.json"));
        EXPECT(server.connections == before && r.env["result"]["sent"].isBool() && !r.env["result"]["sent"].asBool() && h.ok() &&
                   !h.value()["sent"].asBool() && !fs::exists(out / "reply.txt"),
               "stored Offline: zero connections, not sent");
    }

    if (g_failures) {
        std::printf("studio_critique_s5a_ws_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("studio_critique_s5a_ws_check: OK\n");
    return 0;
}
