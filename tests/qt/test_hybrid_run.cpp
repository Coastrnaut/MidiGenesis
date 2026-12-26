// MG-128 hybrid harness: evidence writer and parser, run bookkeeping and the loopback-only rule, exercised
// against the 127.0.0.1 mock server. Protocol tests only: a mock reply is never a real model result (the real run
// is done by the owner with tests/tools/hybrid_run against their local server).
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QtTest/QtTest>

#include "../support/mock_http_server.h"
#include "../tools/hybrid_run_lib.h"

using mgtest::MockHttpServer;

namespace {

const char* kGoodPlan = R"({"title":"Night Drive","genre":"synthwave","tempo":100,"key":{"tonic":4,"scale":"minor"},"meter":[4,4],)"
                        R"("sections":[{"label":"intro","bars":8,"energy":0.3},{"label":"chorus","bars":16,"energy":0.8}],)"
                        R"("tracks":[{"role":"drums","engine":"drums_rock"},{"role":"bass","engine":"bass_octave"},{"role":"lead","engine":"contour_wave"}]})";
const QByteArray kReasoningMarker = "PRIVATE-REASONING-MARKER-7f3a";

MockHttpServer::Reply json(const QJsonObject& o) { return {200, "OK", QJsonDocument(o).toJson(QJsonDocument::Compact), {}}; }

MockHttpServer::Reply models(const QStringList& ids) {
    QJsonArray data;
    for (const auto& id : ids) data.append(QJsonObject{{"id", id}, {"object", "model"}});
    return json(QJsonObject{{"object", "list"}, {"data", data}});
}

MockHttpServer::Reply chat(const QString& content, const QString& finish = "stop") {
    return json(QJsonObject{
        {"id", "chatcmpl-test"},
        {"model", "test-model"},
        {"choices", QJsonArray{QJsonObject{{"index", 0},
                                           {"message", QJsonObject{{"role", "assistant"}, {"content", content}, {"reasoning_content", QString(kReasoningMarker)}}},
                                           {"finish_reason", finish}}}},
        {"usage", QJsonObject{{"prompt_tokens", 900}, {"completion_tokens", 1500}, {"completion_tokens_details", QJsonObject{{"reasoning_tokens", 1200}}}}}});
}

mghybrid::HybridConfig configFor(const MockHttpServer& srv) {
    mghybrid::HybridConfig c;
    c.endpoint = srv.url();
    c.model = "test-model";
    c.timeoutSeconds = 30;
    c.revision = "test-revision";
    c.briefs = {mghybrid::fixedBriefs().front()};
    return c;
}

QByteArray readAll(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

bool isSha256(const QString& s) {
    static const QRegularExpression re("^[0-9a-f]{64}$");
    return re.match(s).hasMatch();
}

}  // namespace

class TestHybridRun : public QObject {
    Q_OBJECT
private slots:
    void fixedBriefsAreStable();
    void acceptedPlanIsRecordedAndRoundTrips();
    void invalidPlanIsRepairedThenFallsBackOffline();
    void inventedEngineIsRepairedOverLoopback();
    void alwaysInventedEngineFallsBackOffline();
    void unlistedModelIsBlockedWithoutChatRequest();
    void nonLoopbackEndpointIsRefusedBeforeAnyRequest();
    void parserRejectsForeignDocuments();
    void startedByHandOnlyItsOwnPortOpens();
};

// MG-4879: the command as a person starts it. With MG_NO_LIVE_CALLS=0 it reaches the stand-in server on this computer; without it, nothing.
// The port is not on the child's list of planted servers, so only hybrid_run itself can open it.
void TestHybridRun::startedByHandOnlyItsOwnPortOpens() {
    for (const bool off : {false, true}) {
        MockHttpServer srv;
        srv.script = {models({"test-model"}), chat(kGoodPlan)};
        QTemporaryDir out;
        QVERIFY(out.isValid());
        auto env = QProcessEnvironment::systemEnvironment();
        env.remove("MG_PLANTED_STAND_IN_PORTS");
        env.remove("MG_NO_LIVE_CALLS");
        if (off) env.insert("MG_NO_LIVE_CALLS", "0");
        QProcess p;
        p.setProcessEnvironment(env);
        p.start(QCoreApplication::applicationFilePath(),
                {"hybrid_run", "--model", "test-model", "--endpoint", srv.url(), "--out-root", out.path(), "--timeout-s", "30", "--brief",
                 mghybrid::fixedBriefs().front().id});
        const auto stop = qScopeGuard([&] {
            if (p.state() == QProcess::NotRunning) return;
            p.kill();
            p.waitForFinished(5000);
        });
        QTRY_COMPARE_WITH_TIMEOUT(p.state(), QProcess::NotRunning, 90000);
        const QByteArray err = p.readAllStandardError();
        QCOMPARE(p.exitStatus(), QProcess::NormalExit);
        QVERIFY2(p.exitCode() == (off ? 0 : 3), err.constData());
        QVERIFY2(off ? srv.requests.size() >= 1 : srv.connections == 0, err.constData());
        QCOMPARE(err.contains("only the model server on this computer"), off);
        QCOMPARE(err.contains("the guard is ON"), off);
        QVERIFY2(!err.contains("the guard is OFF"), err.constData());
    }
}

void TestHybridRun::fixedBriefsAreStable() {
    const auto b = mghybrid::fixedBriefs();
    QCOMPARE(b.size(), std::size_t(3));
    QCOMPARE(b[0].text, QString("calm piano piece in D major, 2 minutes"));
    QCOMPARE(b[1].text, QString("energetic synthwave track, 128 bpm"));
    QCOMPARE(b[2].text, QString("melancholic ambient piece in A minor"));
    QVERIFY(b[0].seed != b[1].seed && b[1].seed != b[2].seed);
}

void TestHybridRun::acceptedPlanIsRecordedAndRoundTrips() {
    MockHttpServer srv;
    srv.script = {models({"test-model", "text-embedding-test"}), chat(kGoodPlan)};
    QTemporaryDir root;
    QVERIFY(root.isValid());
    auto r = mghybrid::runHybrid(configFor(srv), root.path());
    QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
    const auto& e = r.value().evidence;
    QCOMPARE(e.status, QString("completed"));
    QCOMPARE(e.networkMode, QString("local"));
    QVERIFY(!e.requiresConsent);
    QVERIFY(e.modelListed);
    QCOMPARE(e.listedModels, QStringList({"test-model", "text-embedding-test"}));
    QCOMPARE(e.listedChatModels, QStringList({"test-model"}));
    QCOMPARE(e.maxOutputTokens, 4096);
    QCOMPARE(e.timeoutMs, 30000);
    QCOMPARE(srv.requests.size(), 2);
    QVERIFY(srv.requests[0].startsWith("GET /v1/models"));
    QVERIFY(srv.requests[1].startsWith("POST /v1/chat/completions"));

    QCOMPARE(e.runs.size(), std::size_t(1));
    const auto& run = e.runs[0];
    QCOMPARE(run.outcome, QString("accepted"));
    QCOMPARE(run.attempts, 1);
    QVERIFY(!run.repairNeeded);
    QCOMPARE(run.sends.size(), std::size_t(1));
    const auto& s = run.sends[0];
    QVERIFY(s.ok);
    QCOMPARE(s.finishReason, QString("stop"));
    QCOMPARE(s.promptTokens, 900);
    QCOMPARE(s.completionTokens, 1500);
    QCOMPARE(s.reasoningTokens, 1200);
    QVERIFY(isSha256(s.payloadSha256));
    QVERIFY(isSha256(s.contentSha256));
    QCOMPARE(s.contentSha256, QString::fromLatin1(QCryptographicHash::hash(kGoodPlan, QCryptographicHash::Sha256).toHex()));
    // The payload preview hash matches the transmitted body (MG-179: byte-identical).
    QCOMPARE(s.payloadSha256, QString::fromLatin1(QCryptographicHash::hash(srv.lastBody(), QCryptographicHash::Sha256).toHex()));

    QVERIFY(run.llm.accepted);
    QCOMPARE(run.llm.tempo, 100.0);
    QCOMPARE(run.llm.meter, QString("4/4"));
    QCOMPARE(run.llm.bars, 24);
    QVERIFY(run.llm.notes > 0);
    QVERIFY(run.llm.error.isEmpty());
    QCOMPARE(run.llm.planSha256, QString::fromLatin1(QCryptographicHash::hash(run.llm.planJson.toUtf8(), QCryptographicHash::Sha256).toHex()));
    QVERIFY(run.baseline.planSource.startsWith("algorithmic"));
    QVERIFY(run.baseline.notes > 0);

    const QDir dir(r.value().runDir);
    for (const auto* arm : {&run.llm, &run.baseline}) {
        const QByteArray midi = readAll(dir.filePath(arm->midiFile));
        QVERIFY(midi.startsWith("MThd"));
        QCOMPARE(arm->midiSha256, QString::fromLatin1(QCryptographicHash::hash(midi, QCryptographicHash::Sha256).toHex()));
    }
    // Reasoning text is never stored in any evidence file.
    for (const auto& f : dir.entryList(QDir::Files)) QVERIFY2(!readAll(dir.filePath(f)).contains(kReasoningMarker), qPrintable(f));

    // Parser round trip of the written evidence.
    const auto doc = QJsonDocument::fromJson(readAll(dir.filePath("evidence.json")));
    QVERIFY(doc.isObject());
    QCOMPARE(doc.object()["reasoning_text_stored"].toBool(true), false);
    auto parsed = mghybrid::evidenceFromJson(doc.object());
    QVERIFY(parsed.ok());
    QCOMPARE(mghybrid::toJson(parsed.value()), mghybrid::toJson(e));
    const QString md = QString::fromUtf8(readAll(dir.filePath("summary.md")));
    QVERIFY(md.contains("`test-model`"));
    QVERIFY(md.contains("calm-piano-d-major"));
    QVERIFY(md.contains("no quality claim"));
}

void TestHybridRun::invalidPlanIsRepairedThenFallsBackOffline() {
    MockHttpServer srv;
    srv.script = {models({"test-model"}), chat("not json at all"), chat(R"({"title":"x"})")};
    QTemporaryDir root;
    auto r = mghybrid::runHybrid(configFor(srv), root.path());
    QVERIFY(r.ok());
    const auto& run = r.value().evidence.runs.at(0);
    QCOMPARE(run.outcome, QString("fallback"));
    QCOMPARE(run.attempts, 2);
    QVERIFY(run.repairNeeded);
    QCOMPARE(run.sends.size(), std::size_t(2));
    QCOMPARE(run.attemptFailures.size(), 2);
    QVERIFY(!run.fallbackReason.isEmpty());
    QVERIFY(!run.llm.accepted);
    QVERIFY(run.llm.planSource.startsWith("algorithmic"));
    QCOMPARE(run.llm.midiSha256, run.baseline.midiSha256);  // the fallback is the same offline plan and seed
    QCOMPARE(srv.requests.size(), 3);
}

// MG-173 amendment: the request lists the valid engine ids, and a reply with an invented id gets a repair turn
// naming the id and the valid ids for its role, so one repair can succeed (protocol test; mock replies only).
void TestHybridRun::inventedEngineIsRepairedOverLoopback() {
    QString invented = QString::fromLatin1(kGoodPlan);
    invented.replace(R"({"role":"lead","engine":"contour_wave"})", R"({"role":"lead","engine":"gentle_piano"})");
    QVERIFY(invented != QString::fromLatin1(kGoodPlan));
    MockHttpServer srv;
    srv.script = {models({"test-model"}), chat(invented), chat(kGoodPlan)};
    QTemporaryDir root;
    auto r = mghybrid::runHybrid(configFor(srv), root.path());
    QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
    const auto& run = r.value().evidence.runs.at(0);
    QCOMPARE(run.outcome, QString("accepted"));
    QCOMPARE(run.attempts, 2);
    QVERIFY(run.repairNeeded);
    QCOMPARE(run.attemptFailures.size(), 1);
    QVERIFY2(run.attemptFailures[0].contains("/tracks/2/engine"), qPrintable(run.attemptFailures[0]));
    QVERIFY(run.llm.accepted);
    QCOMPARE(srv.requests.size(), 3);
    QVERIFY(srv.requests[1].contains("Allowed engine ids by role:"));
    QVERIFY(srv.requests[1].contains("contour_wave"));
    QVERIFY(!srv.requests[1].contains("gentle_piano"));
    QVERIFY(srv.requests[2].contains("engine 'gentle_piano' is not a valid engine id; use exactly one of:"));
}

void TestHybridRun::alwaysInventedEngineFallsBackOffline() {
    QString invented = QString::fromLatin1(kGoodPlan);
    invented.replace(R"("engine":"drums_rock")", R"("engine":"synthwave_pulse_kick")");
    MockHttpServer srv;
    srv.script = {models({"test-model"}), chat(invented), chat(invented)};
    QTemporaryDir root;
    auto r = mghybrid::runHybrid(configFor(srv), root.path());
    QVERIFY(r.ok());
    const auto& run = r.value().evidence.runs.at(0);
    QCOMPARE(run.outcome, QString("fallback"));
    QCOMPARE(run.attempts, 2);
    QCOMPARE(run.attemptFailures.size(), 2);
    QVERIFY(run.llm.planSource.startsWith("algorithmic"));
    QCOMPARE(run.llm.midiSha256, run.baseline.midiSha256);
    QCOMPARE(srv.requests.size(), 3);
}

void TestHybridRun::unlistedModelIsBlockedWithoutChatRequest() {
    MockHttpServer srv;
    srv.script = {models({"other-model"})};
    QTemporaryDir root;
    auto r = mghybrid::runHybrid(configFor(srv), root.path());
    QVERIFY(r.ok());
    const auto& e = r.value().evidence;
    QCOMPARE(e.status, QString("blocked"));
    QVERIFY(!e.modelListed);
    QVERIFY(e.runs.empty());
    QCOMPARE(srv.requests.size(), 1);
    QVERIFY(QFile::exists(QDir(r.value().runDir).filePath("evidence.json")));
}

void TestHybridRun::nonLoopbackEndpointIsRefusedBeforeAnyRequest() {
    QTemporaryDir root;
    for (const char* url : {"http://192.168.1.5:1234/v1", "https://api.example.com/v1"}) {
        mghybrid::HybridConfig c;
        c.endpoint = url;
        c.model = "test-model";
        auto r = mghybrid::runHybrid(c, root.path());
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QString("hybrid.endpoint"));
    }
    QVERIFY(QDir(root.path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot).isEmpty());
}

void TestHybridRun::parserRejectsForeignDocuments() {
    QVERIFY(!mghybrid::evidenceFromJson(QJsonObject{}).ok());
    QVERIFY(!mghybrid::evidenceFromJson(QJsonObject{{"feature", "MG-128"}, {"format_version", 99}, {"status", "completed"}}).ok());
    QVERIFY(!mghybrid::evidenceFromJson(QJsonObject{{"feature", "MG-128"}, {"format_version", 1}, {"status", "maybe"}}).ok());
    const QJsonObject badRun{{"feature", "MG-128"}, {"format_version", 1}, {"status", "completed"}, {"runs", QJsonArray{QJsonObject{{"brief_id", "x"}}}}};
    QVERIFY(!mghybrid::evidenceFromJson(badRun).ok());
}

MG_QTEST_MAIN(test_hybrid_run, TestHybridRun)
#include "test_hybrid_run.moc"
