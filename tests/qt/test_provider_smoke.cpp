// MG-181 provider smoke guard rails, proven on 127.0.0.1 mock servers only (protocol tests: a mock reply is never a
// real model result; the single real run is done with tests/tools/provider_smoke inside the owner-approved scope).
// The key file below holds fake keys and fake addresses; the tests prove that the tool never sends more than the
// approved requests, never uses a model outside the approved scope, never talks to a non-HTTPS or non-allowlisted
// host and never writes key text or the account e-mail into any evidence file.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QFileInfo>
#include <QProcess>
#include <QTcpServer>
#include <QUrl>
#include <QDateTime>
#include <QtTest/QtTest>
#include <algorithm>
#include <functional>
#include <vector>

#include "../support/mock_http_server.h"
#include "../tools/provider_smoke_lib.h"
#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/ai/structured.h"

using mgtest::MockHttpServer;

namespace {

const QByteArray kFakeKey1 = "sk-ant-api03-FAKE-TEST-KEY-ONE-0000000000";
const QByteArray kFakeKey2 = "sk-ant-api03-FAKE-TEST-KEY-TWO-1111111111";
const QByteArray kEmail1 = "first.account@example.com";
const QByteArray kEmail2 = "second.account@example.com";
const QByteArray kReasoningMarker = "PRIVATE-REASONING-MARKER-181";

MockHttpServer::Reply reply(int status, const QByteArray& body, const QByteArray& headers = {}) {
    return {status, status == 200 ? QByteArray("OK") : QByteArray("ERR"), body, headers};
}

MockHttpServer::Reply claudeModels(const QStringList& ids) {
    QJsonArray data;
    for (const auto& id : ids) data.append(QJsonObject{{"id", id}, {"type", "model"}, {"display_name", id}});
    return reply(200, QJsonDocument(QJsonObject{{"data", data}, {"has_more", false}, {"first_id", ids.value(0)}, {"last_id", ids.value(ids.size() - 1)}})
                          .toJson(QJsonDocument::Compact),
                 "request-id: req_models_1\r\n");
}

MockHttpServer::Reply claudeMessage(const QString& text, const QString& stop = "end_turn", const QByteArray& requestId = "req_plan_1") {
    QJsonObject o{{"id", "msg_01"},
                  {"type", "message"},
                  {"role", "assistant"},
                  {"model", mgsmoke::kApprovedClaudeModel},
                  {"content", QJsonArray{QJsonObject{{"type", "thinking"}, {"thinking", QString(kReasoningMarker)}, {"signature", "sig"}},
                                         QJsonObject{{"type", "text"}, {"text", text}}}},
                  {"stop_reason", stop},
                  {"stop_sequence", QJsonValue::Null},
                  {"usage", QJsonObject{{"input_tokens", 1200}, {"output_tokens", 700}, {"cache_creation_input_tokens", 0}, {"cache_read_input_tokens", 0}}}};
    return reply(200, QJsonDocument(o).toJson(QJsonDocument::Compact), "request-id: " + requestId + "\r\n");
}

MockHttpServer::Reply localModels(const QStringList& ids) {
    QJsonArray data;
    for (const auto& id : ids) data.append(QJsonObject{{"id", id}, {"object", "model"}});
    return reply(200, QJsonDocument(QJsonObject{{"object", "list"}, {"data", data}}).toJson(QJsonDocument::Compact));
}

MockHttpServer::Reply localChat(const QString& content) {
    return reply(200, QJsonDocument(QJsonObject{{"id", "chatcmpl-1"},
                                                {"model", mgsmoke::kApprovedLocalModel},
                                                {"choices", QJsonArray{QJsonObject{{"index", 0},
                                                                                   {"message", QJsonObject{{"role", "assistant"}, {"content", content}, {"reasoning_content", QString(kReasoningMarker)}}},
                                                                                   {"finish_reason", "stop"}}}},
                                                {"usage", QJsonObject{{"prompt_tokens", 900}, {"completion_tokens", 800}, {"completion_tokens_details", QJsonObject{{"reasoning_tokens", 500}}}}}})
                          .toJson(QJsonDocument::Compact));
}

// A schema- and semantically-valid plan for the smoke brief: the offline plan with every engine taken from the
// catalogue for that brief (independent oracle: the app's own planner and catalogue, no model).
QString validPlanText() {
    const auto b = mgsmoke::smokeBrief();
    auto plan = mg::ai::planWithStructuredFallback(nullptr, b.text.toStdString(), b.seed).value();
    const auto catalog = mg::ai::planEngineCatalog(b.text.toStdString());
    for (auto& t : plan.tracks) {
        const auto& ids = catalog.forRole(t.role);
        if (!ids.empty() && std::find(ids.begin(), ids.end(), t.engine) == ids.end()) t.engine = ids.front();
    }
    plan.title = "Smoke test plan";
    return QString::fromStdString(mg::ai::planToJson(plan).dump());
}

QString writeKeyFile(const QTemporaryDir& dir) {
    const QString path = dir.filePath("claude-api.txt");
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return {};
    f.write("# test accounts (fake)\n" + kEmail1 + "\n" + kFakeKey1 + "\n\n" + kEmail2 + "\n" + kFakeKey2 + "\n");
    f.close();
    return path;
}

QByteArray readAll(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

// Every file under dir, concatenated, for content scans.
QByteArray allFiles(const QString& dir) {
    QByteArray all;
    QDirIterator it(dir, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) all += readAll(it.next());
    return all;
}

// An invented approval record (mg.auth/1), valid around now; `edit` changes a field.
QString writeApproval(const QString& path, const std::function<void(QJsonObject&)>& edit = {}) {
    const QDateTime now = QDateTime::currentDateTimeUtc();
    auto utc = [&](int hours) { return now.addSecs(hours * 3600).toString("yyyy-MM-dd'T'HH:mm:ss'Z'"); };
    QJsonObject o{{"schema", "mg.auth/1"}, {"authorization_id", "auth-fake-smoke"}, {"mode", "paid"}, {"provider", "claude"},
                  {"model", mgsmoke::kApprovedClaudeModel}, {"share", "engineering"}, {"cap_usd", "0.50"},
                  {"commands", QJsonArray{mgsmoke::kSmokeCommand}}, {"not_before_utc", utc(-1)}, {"not_after_utc", utc(1)},
                  {"approved_by", "owner"}, {"approval_quote", "FAKE quote for a test"}, {"approved_utc", utc(-2)}};
    if (edit) edit(o);
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) f.write(QJsonDocument(o).toJson());
    return path;
}

mgsmoke::SmokeConfig configFor(const MockHttpServer& claude, const MockHttpServer* local, const QString& keyFile) {
    mgsmoke::SmokeConfig c;
    c.keyFilePath = keyFile;
    c.authorizationFile = writeApproval(QFileInfo(keyFile).dir().filePath("approval.json"));
    c.share = "engineering";
    c.usedDir = QFileInfo(keyFile).dir().filePath("used-approvals");  // never the person's own folder
    c.claudeBase = QString("http://127.0.0.1:%1").arg(claude.port());
    c.allowLoopbackClaudeForTests = true;
    c.claudeTimeoutSeconds = 30;
    c.revision = "test-revision";
    c.runLocal = local != nullptr;
    if (local) {
        c.localEndpoint = local->url();
        c.localTimeoutSeconds = 30;
    }
    return c;
}

// The barrier of this test: a start that names a server which is not on this computer, or LM Studio's port, or the machine's own
// folder of used approvals ends here, whatever the tool's checks let through. The tool itself has no way to the machine's key store.
int smokesStopped = 0;
mg::Result<mgsmoke::SmokeOutput> runLocalSmoke(const mgsmoke::SmokeConfig& c, const QString& root) {
    auto here = [](const QString& url) { const QUrl u(url); return u.host() == "127.0.0.1" && u.port() > 0 && u.port() != 1234; };
    if (here(c.claudeBase) && (!c.runLocal || here(c.localEndpoint)) && (c.usedDir.isEmpty() || c.usedDir.startsWith(QDir::tempPath())))
        return mgsmoke::runSmoke(c, root);
    ++smokesStopped;
    return mg::Result<mgsmoke::SmokeOutput>::fail("test.stopped_at_barrier", "this start names something outside the test");
}

int topLevelDirs(const QString& root) { return QDir(root).entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(); }

// Counts sends; used to prove the scoped provider refuses before the inner provider.
class CountingProvider : public mg::ai::ModelProvider {
public:
    int calls = 0;
    std::string name() const override { return "counting"; }
    bool isMock() const override { return true; }
    mg::ai::ProviderCapabilities capabilities() const override { return {}; }
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest&) override {
        ++calls;
        mg::ai::StructuredResponse r;
        r.ok = true;
        r.text = "{}";
        return r;
    }
};

}  // namespace

class TestProviderSmoke : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QVERIFY2(mg::ai::noLiveCalls(), "run this test through CTest: MG_NO_LIVE_CALLS=1 is not set"); }
    void cleanupTestCase() { QCOMPARE(smokesStopped, 0); }
    void approvedModelIds();
    void noFittingApprovalNothingIsReadOrSent();
    void anotherSnapshotIsNotTheApprovedModel();
    void anApprovalIsGoodForOneStart();
    void thePracticeOptionsOfTheOtherToolAreRefused();
    void endpointGateRefusesBeforeAnyRequest();
    void modelOutsideScopeIsRefused();
    void scopeGuardRefusesExtraRequests();
    void acceptedRunIsWithinScopeAndKeyFree();
    void authFailureIsRecordedWithoutRetryOrAccountSwitch();
    void unlistedApprovedModelBlocksBeforePlanRequest();
    void repairTurnIsTheLastRequest();
    void localOutageOnlyBlocksLocal();
    void evidenceWriterRefusesSecrets();
};

void TestProviderSmoke::approvedModelIds() {
    QVERIFY(mgsmoke::isApprovedClaudeModelId("claude-opus-5-5"));
    QVERIFY(mgsmoke::isApprovedClaudeModelId("claude-opus-5-5-20261015"));
    for (const char* bad : {"claude-opus-5", "claude-opus-5-5-latest", "claude-sonnet-5-5", "claude-opus-5-5 ", "CLAUDE-OPUS-5-5", "claude-opus-5-50",
                            "claude-opus-5-5-2026101", "claude-fable-5-2", ""})
        QVERIFY2(!mgsmoke::isApprovedClaudeModelId(bad), bad);
    const auto b = mgsmoke::smokeBrief();
    QCOMPARE(b.text, QString("uplifting orchestral cue in C major, 90 seconds"));
    QVERIFY(b.seed != 0);
}

// MG-4538: both servers count what reaches them. The key file does not exist, so a run that got past the check would say so.
void TestProviderSmoke::noFittingApprovalNothingIsReadOrSent() {
    MockHttpServer claude, local;
    QTemporaryDir keys, root;
    struct Case { const char* name; QString record; const char* code; bool claude = true; };
    auto with = [&](const char* name, const std::function<void(QJsonObject&)>& edit) { return writeApproval(keys.filePath(QString(name) + ".json"), edit); };
    auto localRecord = [](QJsonObject& o) {
        o["mode"] = "local_model";
        o["provider"] = "local";
        o["model"] = mgsmoke::kApprovedLocalModel;
        o["share"] = "none";
        o["cap_usd"] = "0";
    };
    const std::vector<Case> cases = {
        {"none", QString(), "auth.missing"},
        {"unreadable", keys.filePath("no-such-record.json"), "auth.malformed"},
        {"local", with("local", localRecord), "auth.mismatch"},
        {"model", with("model", [](QJsonObject& o) { o["model"] = "claude-sonnet-5-5"; }), "auth.mismatch"},
        {"share", with("share", [](QJsonObject& o) { o["share"] = "research"; }), "auth.mismatch"},
        {"command", with("command", [](QJsonObject& o) { o["commands"] = QJsonArray{"production"}; }), "auth.mismatch"},
        {"expired", with("expired", [](QJsonObject& o) { o["not_before_utc"] = "2026-12-01T00:00:00Z"; o["not_after_utc"] = "2026-12-02T00:00:00Z"; }), "auth.expired"},
        {"cap", with("cap", [](QJsonObject& o) { o["cap_usd"] = "0.49"; }), "auth.cap_too_low"},
        {"local-only without a record", QString(), "auth.missing", false},
        {"local-only with the paid record", with("paid", {}), "auth.mismatch", false}};
    for (const auto& c : cases) {
        auto cfg = configFor(claude, &local, keys.filePath("no-such-key-file.txt"));
        cfg.authorizationFile = c.record;
        cfg.runClaude = c.claude;
        const auto r = runLocalSmoke(cfg, root.path());
        QVERIFY2(!r.ok(), c.name);
        QVERIFY2(r.error().code == c.code, (std::string(c.name) + ": " + r.error().code).c_str());
        QVERIFY2(claude.requests.isEmpty() && local.requests.isEmpty(), c.name);
        QCOMPARE(topLevelDirs(root.path()), 0);
    }
}

void TestProviderSmoke::anotherSnapshotIsNotTheApprovedModel() {
    MockHttpServer claude;
    claude.script = {claudeModels({"claude-opus-5-5-20261015"}), claudeMessage(validPlanText())};
    QTemporaryDir keys, root;
    const auto r = runLocalSmoke(configFor(claude, nullptr, writeKeyFile(keys)), root.path());
    QVERIFY(r.ok());
    QCOMPARE(r.value().evidence.claude.status, QString("blocked"));
    QCOMPARE(claude.requests.size(), 1);  // the model list only, no plan request
}

void TestProviderSmoke::thePracticeOptionsOfTheOtherToolAreRefused() {
    // The program itself, started with an approval and a key file that do not exist: a word that looks like a practice run is
    // refused in every spelling. The local address is a server of this test; nobody connects.
    QTemporaryDir dir;
    QTcpServer server;
    QVERIFY(dir.isValid() && server.listen(QHostAddress::LocalHost));
    const QString out = dir.filePath("out");
    for (const char* option : {"--dry-run", "--mock", "--preflight", "--variant"})
        for (const char* word : {"yes", "Yes", "YES", "true", "1", "", "maybe", "offline"}) {
            QProcess p;
            p.start(QStringLiteral(MG_QT_TESTS_EXE), {"provider_smoke", "--authorization", dir.filePath("none.json"), "--share", "engineering", "--key-file",
                                                      dir.filePath("none.txt"), "--out-root", out, "--local-endpoint",
                                                      QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort()), option, word});
            const QString name = QString("%1 '%2'").arg(option, word);
            QVERIFY2(p.waitForFinished(60000) && p.exitStatus() == QProcess::NormalExit, qPrintable(name));
            QVERIFY2(p.exitCode() == 2 && p.readAllStandardError().contains("usage: provider_smoke"), qPrintable(name));
            QVERIFY2(!server.waitForNewConnection(0) && !QFileInfo::exists(out), qPrintable(name));
        }
    // "--revision --skip-claude" would take the safe option as its value, and Claude would be asked.
    for (const char* option : {"--revision", "--out-root", "--share"}) {
        QProcess p;
        p.start(QStringLiteral(MG_QT_TESTS_EXE), {"provider_smoke", "--authorization", dir.filePath("none.json"), "--key-file", dir.filePath("none.txt"),
                                                  "--local-endpoint", QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort()), option, "--skip-claude"});
        QVERIFY2(p.waitForFinished(60000) && p.exitStatus() == QProcess::NormalExit, option);
        QVERIFY2(p.exitCode() == 2 && p.readAllStandardError().contains("usage: provider_smoke") && !server.waitForNewConnection(0), option);
    }
}

void TestProviderSmoke::anApprovalIsGoodForOneStart() {
    MockHttpServer claude;
    claude.script = {claudeModels({"claude-sonnet-5-5"}), claudeModels({"claude-sonnet-5-5"})};  // the approved model is not listed: one request a start
    QTemporaryDir keys, root;
    const auto cfg = configFor(claude, nullptr, writeKeyFile(keys));
    QVERIFY(runLocalSmoke(cfg, root.path()).ok());
    QCOMPARE(claude.requests.size(), 1);
    const int dirs = topLevelDirs(root.path());
    const auto again = runLocalSmoke(cfg, root.path());
    QVERIFY(!again.ok());
    QVERIFY2(again.error().code == "auth.already_used", again.error().code.c_str());
    QCOMPARE(claude.requests.size(), 1);
    QCOMPARE(topLevelDirs(root.path()), dirs);
    // A copy under another name is the same approval.
    auto copied = cfg;
    copied.authorizationFile = keys.filePath("copy-of-the-approval.json");
    QVERIFY(QFile::copy(cfg.authorizationFile, copied.authorizationFile));
    const auto copy = runLocalSmoke(copied, root.path());
    QVERIFY(!copy.ok() && copy.error().code == "auth.already_used");
    // Without a folder that remembers, nothing is sent.
    copied.usedDir.clear();
    const auto noFolder = runLocalSmoke(copied, root.path());
    QVERIFY(!noFolder.ok() && noFolder.error().code == "auth.used_folder");
    QCOMPARE(claude.requests.size(), 1);
}

void TestProviderSmoke::endpointGateRefusesBeforeAnyRequest() {
    // Straight to the tool: this test names foreign hosts on purpose, and the tool must refuse them itself.
    QVERIFY(mgsmoke::validateClaudeBase("https://api.anthropic.com", false).ok());
    QVERIFY(mgsmoke::validateClaudeBase("https://api.anthropic.com/", false).ok());
    for (const char* bad : {"http://api.anthropic.com", "https://evil.example.com", "https://api.anthropic.com:8443", "https://user@api.anthropic.com",
                            "https://api.anthropic.com.evil.example.com", "https://api.anthropic.com/v1", "http://127.0.0.1:1234", "ftp://api.anthropic.com", ""})
        QVERIFY2(!mgsmoke::validateClaudeBase(bad, false).ok(), bad);
    QVERIFY(mgsmoke::validateClaudeBase("http://127.0.0.1:5555", true).ok());
    QVERIFY(!mgsmoke::validateClaudeBase("http://192.168.1.4:5555", true).ok());

    // The network settings admit exactly the official host over HTTPS.
    const auto net = mgsmoke::claudeNetworkSettings();
    QCOMPARE(net.mode, mg::qt::NetworkMode::ApprovedRemote);
    QCOMPARE(net.allowlist.size(), std::size_t(1));
    QVERIFY(mg::qt::evaluateEndpoint("https://api.anthropic.com/v1/messages", net).allowed);
    QVERIFY(!mg::qt::evaluateEndpoint("http://api.anthropic.com/v1/messages", net).allowed);
    QVERIFY(!mg::qt::evaluateEndpoint("https://evil.example.com/v1/messages", net).allowed);

    // runSmoke refuses before creating anything or contacting the (loopback) server.
    MockHttpServer srv;
    srv.script = {claudeModels({"claude-opus-5-5"})};
    QTemporaryDir keys, root;
    auto cfg = configFor(srv, nullptr, writeKeyFile(keys));
    cfg.allowLoopbackClaudeForTests = false;  // a loopback mock is not the official host
    auto r = mgsmoke::runSmoke(cfg, root.path());
    QVERIFY(!r.ok());
    QCOMPARE(QString::fromStdString(r.error().code), QString("smoke.endpoint"));
    cfg.claudeBase = "https://evil.example.com";
    r = mgsmoke::runSmoke(cfg, root.path());
    QCOMPARE(QString::fromStdString(r.error().code), QString("smoke.endpoint"));
    QCOMPARE(srv.requests.size(), 0);
    QCOMPARE(topLevelDirs(root.path()), 0);
}

void TestProviderSmoke::modelOutsideScopeIsRefused() {
    MockHttpServer srv;
    srv.script = {claudeModels({"claude-sonnet-5-5", "claude-opus-5-5"})};
    QTemporaryDir keys, root;
    auto cfg = configFor(srv, nullptr, writeKeyFile(keys));
    const QString opusRecord = cfg.authorizationFile;
    cfg.claudeModel = "claude-sonnet-5-5";
    // MG-4538: the approval is checked first, and this record names another model.
    auto r = runLocalSmoke(cfg, root.path());
    QVERIFY(!r.ok());
    QCOMPARE(QString::fromStdString(r.error().code), QString("auth.mismatch"));
    // Even a record for that model does not widen the tool's own scope.
    cfg.authorizationFile = writeApproval(keys.filePath("sonnet.json"), [](QJsonObject& o) { o["model"] = "claude-sonnet-5-5"; });
    r = runLocalSmoke(cfg, root.path());
    QVERIFY(!r.ok());
    QCOMPARE(QString::fromStdString(r.error().code), QString("smoke.model_scope"));
    cfg.authorizationFile = opusRecord;
    cfg.claudeModel = mgsmoke::kApprovedClaudeModel;
    cfg.claudeMaxOutputTokens = 4096;
    r = runLocalSmoke(cfg, root.path());
    QCOMPARE(QString::fromStdString(r.error().code), QString("smoke.output_cap"));
    QCOMPARE(srv.requests.size(), 0);
    QCOMPARE(topLevelDirs(root.path()), 0);
}

void TestProviderSmoke::scopeGuardRefusesExtraRequests() {
    mgsmoke::ScopeGuard g;
    QVERIFY(g.takeListing());
    QVERIFY(!g.takeListing());
    QVERIFY(g.takePlanRequest());
    QVERIFY(g.takePlanRequest());
    QVERIFY(!g.takePlanRequest());
    QCOMPARE(g.listings(), 1);
    QCOMPARE(g.planRequests(), 2);
    QCOMPARE(g.refusals(), 2);

    mgsmoke::ScopeGuard g2;
    CountingProvider inner;
    mgsmoke::ScopedProvider p(inner, g2, mgsmoke::kMaxOutputTokensPerRequest);
    mg::ai::StructuredRequest req;
    req.turns = {{"user", "x"}};
    req.maxTokens = 4096;
    auto over = p.send(req);
    QVERIFY(!over.ok);
    QCOMPARE(QString::fromStdString(over.failure.code), QString("smoke.output_cap"));
    QCOMPARE(inner.calls, 0);
    req.maxTokens = 2048;
    QVERIFY(p.send(req).ok);
    QVERIFY(p.send(req).ok);
    auto third = p.send(req);
    QVERIFY(!third.ok);
    QCOMPARE(QString::fromStdString(third.failure.code), QString("smoke.scope_exhausted"));
    QCOMPARE(inner.calls, 2);
    mgsmoke::ScopeGuard g3;
    mgsmoke::ScopedProvider p3(inner, g3, mgsmoke::kMaxOutputTokensPerRequest);
    g3.close();
    QVERIFY(!p3.send(req).ok);
    QCOMPARE(inner.calls, 2);

    // A spent guard refuses the listing before anything is sent.
    MockHttpServer srv;
    srv.script = {claudeModels({"claude-opus-5-5"}), claudeModels({"claude-opus-5-5"})};
    mgsmoke::ScopeGuard lg;
    std::atomic<bool> cancel{false};
    mg::qt::NetworkSettings net;
    net.mode = mg::qt::NetworkMode::LocalOnly;
    const QString base = QString("http://127.0.0.1:%1").arg(srv.port());
    auto first = mgsmoke::listClaudeModels(base, net, QString::fromLatin1(kFakeKey1), lg, cancel);
    QVERIFY2(first.ok, qPrintable(first.failure));
    QCOMPARE(first.ids, QStringList({"claude-opus-5-5"}));
    QCOMPARE(first.requestId, QString("req_models_1"));
    QVERIFY(srv.requests[0].startsWith("GET /v1/models?limit=100 "));
    QCOMPARE(srv.lastHeader("authorization"), "Bearer " + kFakeKey1);
    QCOMPARE(srv.lastHeader("anthropic-version"), QByteArray("2026-10-21"));
    auto second = mgsmoke::listClaudeModels(base, net, QString::fromLatin1(kFakeKey1), lg, cancel);
    QVERIFY(!second.attempted);
    QVERIFY(!second.ok);
    QCOMPARE(srv.requests.size(), 1);
}

void TestProviderSmoke::acceptedRunIsWithinScopeAndKeyFree() {
    MockHttpServer claude, local;
    const QString plan = validPlanText();
    claude.script = {claudeModels({"claude-sonnet-5-5", "claude-opus-5-5"}), claudeMessage(plan)};
    local.script = {localModels({mgsmoke::kApprovedLocalModel, "text-embedding-x"}), localChat(plan)};
    QTemporaryDir keys, root;
    auto r = runLocalSmoke(configFor(claude, &local, writeKeyFile(keys)), root.path());
    QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
    const auto& e = r.value().evidence;

    // Exactly the approved requests reached the Claude host, in order, with the first account's key.
    QCOMPARE(claude.requests.size(), 2);
    QVERIFY(claude.requests[0].startsWith("GET /v1/models?limit=100 "));
    QVERIFY(claude.requests[1].startsWith("POST /v1/messages "));
    QVERIFY(claude.requests[1].contains("authorization: Bearer " + kFakeKey1) || claude.requests[1].contains("Authorization: Bearer " + kFakeKey1));
    QVERIFY(!claude.requests[1].contains(kFakeKey2));
    const auto body = QJsonDocument::fromJson(claude.lastBody()).object();
    QCOMPARE(body["model"].toString(), QString("claude-opus-5-5"));
    QCOMPARE(body["max_tokens"].toInt(), 2048);
    QCOMPARE(body["output_config"].toObject()["effort"].toString(), QString("low"));
    QVERIFY(body["system"].toString().contains("Allowed engine ids by role:"));

    QCOMPARE(e.claude.status, QString("completed"));
    QCOMPARE(e.claude.account, QString("account 1"));
    QCOMPARE(e.claude.model, QString("claude-opus-5-5"));
    QCOMPARE(e.claude.listedIds, QStringList({"claude-sonnet-5-5", "claude-opus-5-5"}));
    QCOMPARE(e.claude.listingRequestId, QString("req_models_1"));
    QCOMPARE(e.claude.outcome, QString("accepted"));
    QVERIFY(e.claude.outputValidated);
    QCOMPARE(e.claude.listingsSent, 1);
    QCOMPARE(e.claude.planRequestsSent, 1);
    QCOMPARE(e.claude.sends.size(), std::size_t(1));
    const auto& s = e.claude.sends[0];
    QCOMPARE(s.responseModel, QString("claude-opus-5-5"));
    QVERIFY(s.responseModelApproved);
    QCOMPARE(s.requestId, QString("req_plan_1"));
    QCOMPARE(s.inputTokens, 1200);
    QCOMPARE(s.outputTokens, 700);
    QCOMPARE(s.stopReasonRaw, QString("end_turn"));
    QCOMPARE(e.claude.cost, QString("price not configured"));
    QVERIFY(e.claude.arm.notes > 0);
    QVERIFY(!e.claude.arm.midiSha256.isEmpty());
    QVERIFY(e.claude.replayChecked);
    QVERIFY(e.claude.replayReproduced);
    QVERIFY(!e.claude.auditSha256.isEmpty());
    QCOMPARE(e.claude.approvals.value(0), QString("Approval record: auth-fake-smoke"));  // the record used, no older approval
    QCOMPARE(e.local.approvals.value(0), QString("Approval record: auth-fake-smoke"));

    QCOMPARE(e.local.status, QString("completed"));
    QCOMPARE(e.local.outcome, QString("accepted"));
    QCOMPARE(e.local.model, QString(mgsmoke::kApprovedLocalModel));
    QCOMPARE(e.local.sends.at(0).reasoningTokens, 500);
    QVERIFY(e.local.sends.at(0).reasoningReported);
    QVERIFY(!e.claude.sends.at(0).reasoningReported);  // the Messages API reports no separate reasoning count
    QCOMPARE(e.local.listingsSent, 1);
    QCOMPARE(local.requests.size(), 2);
    QVERIFY(e.baseline.notes > 0);
    QCOMPARE(e.keyMaterialScan, QString("clean"));

    // No key, no e-mail, no reasoning text and no system prompt in any evidence file.
    const QByteArray all = allFiles(r.value().runDir);
    QVERIFY(!all.isEmpty());
    for (const QByteArray& banned : {kFakeKey1, kFakeKey2, kEmail1, kEmail2, kReasoningMarker, QByteArray("sk-ant-"), QByteArray("Allowed engine ids by role:")})
        QVERIFY2(!all.contains(banned), banned.constData());
    QVERIFY(mgsmoke::scanForSecrets(r.value().runDir, {QString::fromLatin1(kFakeKey1), QString::fromLatin1(kEmail1)}).isEmpty());
    const auto doc = QJsonDocument::fromJson(readAll(QDir(r.value().runDir).filePath("evidence.json"))).object();
    QCOMPARE(doc["feature"].toString(), QString("MG-181"));
    QCOMPARE(doc["claude"].toObject()["account"].toString(), QString("account 1"));
    QVERIFY(QFile::exists(QDir(r.value().runDir).filePath("summary.md")));
}

void TestProviderSmoke::authFailureIsRecordedWithoutRetryOrAccountSwitch() {
    MockHttpServer claude;
    // The error echoes the key and the e-mail: neither may reach the evidence.
    const QByteArray err = R"({"type":"error","error":{"type":"authentication_error","message":"invalid x-api-key )" + kFakeKey1 + " for " + kEmail1 +
                           R"("},"request_id":"req_err_1"})";
    claude.script = {claudeModels({"claude-opus-5-5"}), reply(401, err, "request-id: req_err_1\r\n"), claudeMessage(validPlanText())};
    QTemporaryDir keys, root;
    auto r = runLocalSmoke(configFor(claude, nullptr, writeKeyFile(keys)), root.path());
    QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
    const auto& e = r.value().evidence;
    QCOMPARE(claude.requests.size(), 2);  // listing + one plan request; no retry, no second account
    QVERIFY(!claude.requests[1].contains(kFakeKey2));
    QCOMPARE(e.claude.outcome, QString("fallback"));
    QVERIFY(!e.claude.outputValidated);
    QCOMPARE(e.claude.sends.size(), std::size_t(1));
    QCOMPARE(e.claude.sends[0].failureKind, QString("authentication"));
    QCOMPARE(e.claude.sends[0].failureStatus, 401);
    QCOMPARE(e.claude.sends[0].requestId, QString("req_err_1"));
    QCOMPARE(e.local.status, QString("skipped"));
    const QByteArray all = allFiles(r.value().runDir);
    for (const QByteArray& banned : {kFakeKey1, kFakeKey2, kEmail1, kEmail2, QByteArray("sk-ant-")}) QVERIFY2(!all.contains(banned), banned.constData());
    QCOMPARE(e.keyMaterialScan, QString("clean"));
}

void TestProviderSmoke::unlistedApprovedModelBlocksBeforePlanRequest() {
    MockHttpServer claude;
    claude.script = {claudeModels({"claude-sonnet-5-5", "claude-opus-5"}), claudeMessage(validPlanText())};
    QTemporaryDir keys, root;
    auto r = runLocalSmoke(configFor(claude, nullptr, writeKeyFile(keys)), root.path());
    QVERIFY(r.ok());
    const auto& e = r.value().evidence;
    QCOMPARE(e.claude.status, QString("blocked"));
    QVERIFY(e.claude.blockedReason.contains("not listed"));
    QCOMPARE(e.claude.outcome, QString("not-run"));
    QCOMPARE(claude.requests.size(), 1);
    QCOMPARE(e.claude.listedIds, QStringList({"claude-sonnet-5-5", "claude-opus-5"}));
    QVERIFY(QFile::exists(QDir(r.value().runDir).filePath("evidence.json")));
}

void TestProviderSmoke::repairTurnIsTheLastRequest() {
    MockHttpServer claude;
    claude.script = {claudeModels({"claude-opus-5-5"}), claudeMessage("not json at all", "end_turn", "req_a"), claudeMessage(R"({"title":"x"})", "end_turn", "req_b"),
                     claudeMessage(validPlanText(), "end_turn", "req_c")};
    QTemporaryDir keys, root;
    auto r = runLocalSmoke(configFor(claude, nullptr, writeKeyFile(keys)), root.path());
    QVERIFY(r.ok());
    const auto& e = r.value().evidence;
    QCOMPARE(claude.requests.size(), 3);  // listing + plan + one repair turn; the third plan reply is never requested
    QCOMPARE(e.claude.planRequestsSent, 2);
    QCOMPARE(e.claude.attempts, 2);
    QVERIFY(e.claude.repairNeeded);
    QCOMPARE(e.claude.outcome, QString("fallback"));
    QCOMPARE(e.claude.sends.size(), std::size_t(2));
    QCOMPARE(e.claude.sends[1].requestId, QString("req_b"));
    QCOMPARE(e.claude.arm.midiSha256, e.baseline.midiSha256);  // honest fallback: the offline plan
}

void TestProviderSmoke::localOutageOnlyBlocksLocal() {
    MockHttpServer claude;
    claude.script = {claudeModels({"claude-opus-5-5"}), claudeMessage(validPlanText())};
    QString deadEndpoint;
    {
        MockHttpServer gone;
        deadEndpoint = gone.url();
    }
    QTemporaryDir keys, root;
    auto cfg = configFor(claude, nullptr, writeKeyFile(keys));
    cfg.runLocal = true;
    cfg.localEndpoint = deadEndpoint;
    cfg.localTimeoutSeconds = 5;
    auto r = runLocalSmoke(cfg, root.path());
    QVERIFY(r.ok());
    const auto& e = r.value().evidence;
    QCOMPARE(e.claude.outcome, QString("accepted"));
    QCOMPARE(e.local.status, QString("blocked"));
    QVERIFY(!e.local.blockedReason.isEmpty());
}

void TestProviderSmoke::evidenceWriterRefusesSecrets() {
    QTemporaryDir dir;
    mgsmoke::SmokeEvidence e;
    e.revision = "rev";
    e.claude.blockedReason = "echo " + QString::fromLatin1(kFakeKey1);
    auto st = mgsmoke::writeEvidence(e, dir.path(), {QString::fromLatin1(kFakeKey1)});
    QVERIFY(!st.ok());
    QCOMPARE(QString::fromStdString(st.error().code), QString("smoke.secret_in_evidence"));
    QVERIFY(QDir(dir.path()).entryList(QDir::Files).isEmpty());
    e.claude.blockedReason = "contact " + QString::fromLatin1(kEmail1);
    QVERIFY(!mgsmoke::writeEvidence(e, dir.path(), {QString::fromLatin1(kEmail1)}).ok());
    e.claude.blockedReason = "nothing secret";
    QVERIFY(mgsmoke::writeEvidence(e, dir.path(), {QString::fromLatin1(kFakeKey1), QString::fromLatin1(kEmail1)}).ok());
    QVERIFY(mgsmoke::scanForSecrets(dir.path(), {QString::fromLatin1(kFakeKey1)}).isEmpty());
    QFile f(QDir(dir.path()).filePath("leak.txt"));
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write("a sk-ant-api03-fakezzzzzzzzzzzzzzzzzzzz b");  // fake key-shaped fixture
    f.close();
    QCOMPARE(mgsmoke::scanForSecrets(dir.path(), {}), QStringList({"leak.txt"}));
}

MG_QTEST_MAIN(test_provider_smoke, TestProviderSmoke)
#include "test_provider_smoke.moc"
