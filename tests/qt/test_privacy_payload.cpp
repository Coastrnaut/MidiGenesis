// MG-179: what leaves the machine. Seeded private strings never reach a 127.0.0.1 mock; the payload preview is
// byte-identical to what is sent; local-only mode refuses remote providers with zero connections; local transcript
// retention is off by default, purges and deletes; and no component other than the guarded transport contains
// network client code (no telemetry). Fake keys and synthetic strings only.
#include "mg_test_main.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTimeZone>
#include <QtTest>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/transcripts.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
const char* kKey = "sk-ant-api03-test-key-not-real-000000";
const QByteArray kClaudeOk = R"({"type":"message","role":"assistant","model":"claude-test-model","content":[{"type":"text","text":"ok"}],"stop_reason":"end_turn"})";
const QByteArray kLocalOk = R"({"id":"c1","model":"test-model","choices":[{"index":0,"message":{"role":"assistant","content":"ok"},"finish_reason":"stop"}]})";

PrivacyPolicy testPolicy() {
    PrivacyPolicy p;
    p.personalTerms = {"Alexandra", "STUDIO-PC-7"};
    return p;
}
ClaudeConfig claudeFor(const MockHttpServer& s, int* credentialReads = nullptr) {
    ClaudeConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1").arg(s.port());
    c.model = "claude-test-model";
    c.timeoutMs = 5000;
    c.network.mode = NetworkMode::LocalOnly;
    c.credential = [credentialReads] {
        if (credentialReads) ++*credentialReads;
        return std::optional<QString>(QString(kKey));
    };
    c.consent = [] { return true; };
    return c;
}
LlmEndpointConfig localFor(const MockHttpServer& s) {
    LlmEndpointConfig c;
    c.baseUrl = s.url();
    c.model = "test-model";
    c.timeoutMs = 5000;
    c.network.mode = NetworkMode::LocalOnly;
    return c;
}
Composition privateScore() {
    Composition c;
    c.title = "Alexandra private demo";
    c.metadata["source"] = R"(C:\)" R"(Users\alexandra\Music\demo.mid)";
    c.metadata["owner"] = "alexandra@example.com";
    Section s;
    s.label = "intro";
    s.type = "intro";
    s.bars = 4;
    c.sections.push_back(s);
    Track t;
    t.name = "Alexandra lead";
    t.role = TrackRole::Lead;
    t.notes = {Note{0, 480, 62, 90}};
    c.tracks.push_back(t);
    return c;
}
StructuredRequest seededRequest() {
    StructuredRequest r;
    r.system = "You help with music.";
    r.turns = {{"user", "Context:\n" + minimalScoreContext(privateScore(), testPolicy()) +
                            "\nRequest from Alexandra on STUDIO-PC-7: see \\\\server\\share\\notes.txt and C:\\Users\\alexandra\\Music\\demo.mid, "
                            "mail alexandra@example.com, key " + std::string(kKey)}};
    r.maxTokens = 64;
    return r;
}
const char* kSeeded[] = {"Alexandra", "alexandra", "STUDIO-PC-7", "server\\share", "Users", "example.com", "sk-ant", "demo.mid", "private demo"};
}  // namespace

class TestPrivacyPayload : public QObject {
    Q_OBJECT
private slots:
    void noSeededStringReachesTheServer();
    void claudePreviewEqualsSentBody();
    void compatiblePreviewEqualsSentBody();
    void previewDestinations();
    void localOnlyRefusesRemoteWithZeroConnections();
    void defaultPolicyAddsUserAndComputer();
    void defaultPolicyReadsPosixUserNames();
    void transcriptRetentionOffByDefault();
    void transcriptPurgeAndDelete();
    void transcriptRejectsUnsafeIdsAndUnwritableDirs();
    void noTelemetrySurface();
};

void TestPrivacyPayload::noSeededStringReachesTheServer() {
    MockHttpServer srv;
    srv.body = kClaudeOk;
    ClaudeMessagesProvider claude(claudeFor(srv));
    PrivacyFilteredProvider filtered(claude, testPolicy());
    QVERIFY(filtered.send(seededRequest()).ok);
    const QByteArray body = srv.lastBody();
    for (const char* s : kSeeded) QVERIFY2(!body.contains(s), (QByteArray(s) + " reached the server").constData());
    QVERIFY(body.contains("[path]") && body.contains("[email]") && body.contains("[personal]") && body.contains("[secret]"));
    QVERIFY(body.contains("intro"));  // the music still arrives
    QVERIFY(filtered.lastReport().total() >= 6);
}

void TestPrivacyPayload::claudePreviewEqualsSentBody() {
    MockHttpServer srv;
    srv.body = kClaudeOk;
    int reads = 0;
    const auto cfg = claudeFor(srv, &reads);
    const auto preview = previewClaudePayload(cfg, seededRequest(), testPolicy());
    QCOMPARE(reads, 0);  // a preview never reads the credential
    ClaudeMessagesProvider claude(cfg);
    PrivacyFilteredProvider filtered(claude, testPolicy());
    QVERIFY(filtered.send(seededRequest()).ok);
    QCOMPARE(preview.body, srv.lastBody());
    bool sawAuth = false;
    for (const auto& [n, v] : preview.headers) {
        QVERIFY(!v.contains(kKey));
        if (n == "authorization") {
            sawAuth = true;
            QCOMPARE(v, QByteArray("Bearer [REDACTED]"));
        }
    }
    QVERIFY(sawAuth);
    QVERIFY(!preview.body.contains("sk-ant"));
    QVERIFY(preview.decision.allowed);
    QCOMPARE(preview.report.total(), filtered.lastReport().total());
}

void TestPrivacyPayload::compatiblePreviewEqualsSentBody() {
    MockHttpServer srv;
    srv.body = kLocalOk;
    auto cfg = localFor(srv);
    cfg.apiToken = [] { return std::optional<QString>(QStringLiteral("local-token-test-123456")); };
    auto req = seededRequest();
    req.outputSchema = Json::parse(R"({"type":"object"})").value();
    const auto preview = previewCompatiblePayload(cfg, req, testPolicy());
    OpenAiCompatibleProvider p(cfg);
    PrivacyFilteredProvider filtered(p, testPolicy());
    QVERIFY(filtered.send(req).ok);
    QCOMPARE(preview.body, srv.lastBody());
    for (const auto& [n, v] : preview.headers) QVERIFY(!v.contains("local-token-test"));
}

void TestPrivacyPayload::previewDestinations() {
    MockHttpServer srv;
    const auto local = previewCompatiblePayload(localFor(srv), seededRequest(), testPolicy());
    QVERIFY(!local.leavesComputer);
    QVERIFY(local.destination.contains("this computer"));
    QVERIFY(!local.retention.leavesComputer);
    ClaudeConfig remote;
    remote.model = "claude-test-model";
    remote.network.mode = NetworkMode::ApprovedRemote;
    remote.network.allowlist = {knownProviderEntries().front()};
    const auto r = previewClaudePayload(remote, seededRequest(), testPolicy());
    QVERIFY(r.leavesComputer);
    QVERIFY(r.destination.contains("api.anthropic.com"));
    QCOMPARE(QString::fromStdString(r.retention.checkedOn), QString("2026-11-30"));
}

void TestPrivacyPayload::localOnlyRefusesRemoteWithZeroConnections() {
    ClaudeConfig remote;  // the official endpoint, never contacted in tests
    remote.model = "claude-test-model";
    remote.network.mode = NetworkMode::LocalOnly;
    remote.credential = [] { return std::optional<QString>(QString(kKey)); };
    remote.consent = [] { return true; };
    const auto preview = previewClaudePayload(remote, seededRequest(), testPolicy());
    QVERIFY(!preview.decision.allowed);
    QCOMPARE(preview.decision.code, QString("net.local_only"));
    ClaudeMessagesProvider claude(remote);
    const auto r = claude.send(seededRequest());
    QCOMPARE(r.failure.kind, FailureKind::PolicyRefused);
    QCOMPARE(r.failure.code, std::string("net.local_only"));  // refused before any network object exists
    MockHttpServer srv;  // the loopback server works in the same mode
    srv.body = kLocalOk;
    QVERIFY(OpenAiCompatibleProvider(localFor(srv)).send(seededRequest()).ok);
    QCOMPARE(srv.connections, 1);
}

void TestPrivacyPayload::defaultPolicyAddsUserAndComputer() {
    const auto p = defaultPrivacyPolicy();
    const QString user = qEnvironmentVariable("USERNAME");
    const QString host = qEnvironmentVariable("COMPUTERNAME");
    auto has = [&](const QString& v) {
        for (const auto& t : p.personalTerms) if (QString::fromStdString(t).compare(v, Qt::CaseInsensitive) == 0) return true;
        return false;
    };
    if (user.size() >= 3) QVERIFY(has(user));
    if (host.size() >= 3) QVERIFY(has(host));
    QVERIFY(!p.shareTitle);
    QVERIFY(!p.shareTrackNames);
}

// MG-1196: the account name is in USER or LOGNAME on macOS and Linux. Planted names are replaced; a general account name is
// not added, so music text such as "root note" stays as written.
void TestPrivacyPayload::defaultPolicyReadsPosixUserNames() {
    struct EnvGuard {
        const char* name;
        bool set;
        QByteArray before;
        explicit EnvGuard(const char* n) : name(n), set(qEnvironmentVariableIsSet(n)), before(qgetenv(n)) {}
        ~EnvGuard() {
            if (set) qputenv(name, before);
            else qunsetenv(name);
        }
    } windowsUser("USERNAME"), user("USER"), logname("LOGNAME");
    const std::string text = "by Plantedlogin and Plantedalias: the root note moves for the user";
    qunsetenv("USERNAME");
    qputenv("USER", "plantedlogin");
    qputenv("LOGNAME", "plantedalias");
    const std::string redacted = mg::ai::redactText(text, defaultPrivacyPolicy());
    QCOMPARE(redacted, std::string("by [personal] and [personal]: the root note moves for the user"));
    qputenv("USER", "root");
    qputenv("LOGNAME", "User");
    QCOMPARE(mg::ai::redactText(text, defaultPrivacyPolicy()), text);
}

void TestPrivacyPayload::transcriptRetentionOffByDefault() {
    QTemporaryDir d;
    TranscriptStore store(d.path(), 0, testPolicy());
    const auto r = store.append({"s1", QDateTime::currentDateTimeUtc(), "claude@x", "m", "request", "response"});
    QVERIFY(r.ok());
    QVERIFY(!r.value());  // nothing stored
    QVERIFY(QDir(d.path()).entryList(QDir::Files).isEmpty());
}

void TestPrivacyPayload::transcriptPurgeAndDelete() {
    QTemporaryDir d;
    TranscriptStore store(d.path(), 7, testPolicy());
    const QDateTime now = QDateTime(QDate(2026, 11, 30), QTime(12, 0), QTimeZone::utc());
    QVERIFY(store.append({"old", now.addDays(-8), "claude@x", "m", "from C:\\Users\\alexandra\\a.mid", "ok"}).value());
    QVERIFY(store.append({"new", now.addDays(-1), "claude@x", "m", "Alexandra asked; key " + QString(kKey), "ok"}).value());
    QCOMPARE(store.sessions().size(), 2);
    for (const auto& f : QDir(d.path()).entryList(QDir::Files)) {
        QFile file(d.filePath(f));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray text = file.readAll();
        QVERIFY2(!text.contains("Users") && !text.contains("Alexandra") && !text.contains("sk-ant"), text.constData());
    }
    QCOMPARE(store.purgeExpired(now), 1);
    QCOMPARE(store.sessions(), QStringList{"new"});
    QCOMPARE(store.load("new").size(), size_t(1));
    QVERIFY(store.append({"other", now, "local@x", "m", "q", "a"}).value());
    QVERIFY(store.deleteSession("other"));
    QCOMPARE(store.deleteAll(), 1);
    QVERIFY(QDir(d.path()).entryList(QDir::Files).isEmpty());
}

void TestPrivacyPayload::transcriptRejectsUnsafeIdsAndUnwritableDirs() {
    QTemporaryDir d;
    TranscriptStore store(d.path(), 7, testPolicy());
    const auto bad = store.append({"..\\escape", QDateTime::currentDateTimeUtc(), "p", "m", "q", "a"});
    QVERIFY(!bad.ok());
    QCOMPARE(bad.error().code, std::string("transcript.bad_session"));
    QFile blocker(d.filePath("not-a-dir"));
    QVERIFY(blocker.open(QIODevice::WriteOnly));
    blocker.close();
    TranscriptStore blocked(d.filePath("not-a-dir/sub"), 7, testPolicy());
    const auto io = blocked.append({"s1", QDateTime::currentDateTimeUtc(), "p", "m", "q", "a"});
    QVERIFY(!io.ok());
    QCOMPARE(io.error().code, std::string("transcript.io"));
    QVERIFY(retentionDaysValid(365) && retentionDaysValid(0) && !retentionDaysValid(366) && !retentionDaysValid(-1));
}

void TestPrivacyPayload::noTelemetrySurface() {
    // FR-008: network client code exists only in the guarded provider transport (src/qt/llm.cpp).
    const QDir src(QStringLiteral(MG_FIXTURE_DIR "/../../src"));
    QVERIFY2(src.exists(), qPrintable(src.absolutePath()));
    const QStringList needles = {"QNetworkAccessManager", "QTcpSocket", "QUdpSocket", "QSslSocket", "QWebSocket", "QNetworkRequest",
                                 "WinHttpOpen", "InternetOpen", "URLDownloadToFile", "WSAStartup", "curl_easy"};
    QStringList offenders;
    QDirIterator it(src.absolutePath(), {"*.cpp", "*.h"}, QDir::Files, QDirIterator::Subdirectories);
    int scanned = 0;
    while (it.hasNext()) {
        const QString path = it.next();
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QString text = QString::fromUtf8(f.readAll());
        ++scanned;
        for (const auto& n : needles)
            if (text.contains(n) && !path.endsWith("src/qt/llm.cpp")) offenders << src.relativeFilePath(path) + ": " + n;
    }
    QVERIFY(scanned > 50);
    QVERIFY2(offenders.isEmpty(), qPrintable(offenders.join("; ")));
}

MG_QTEST_GUILESS_MAIN(test_privacy_payload, TestPrivacyPayload)
#include "test_privacy_payload.moc"
