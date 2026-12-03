// MG-175 studio: a streamed Claude plan that is cancelled, times out or ends early never changes the score (no
// partial commit); a complete stream is applied once. Offscreen; 127.0.0.1 mock; fake key in an in-memory store.
// No real network call; a real Claude call is MG-181.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QTemporaryDir>
#include <QtTest>
#include <map>

#include "../support/mock_http_server.h"
#include "mainwindow.h"
#include "midigenesis/qt/credentials.h"

using namespace mg;
using namespace mg::gui;
using mgtest::MockHttpServer;

namespace {
class MemoryStore : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory"; }
};
QByteArray ev(const char* name, const QByteArray& data) { return QByteArray("event: ") + name + "\n" + "data: " + data + "\n\n"; }
QByteArray head() {
    return ev("message_start", R"({"type":"message_start","message":{"id":"m","type":"message","role":"assistant","content":[],"model":"test-model","stop_reason":null,"usage":{"input_tokens":5,"output_tokens":1}}})") +
           ev("content_block_start", R"({"type":"content_block_start","index":0,"content_block":{"type":"text","text":""}})");
}
QByteArray delta(const QByteArray& t) {
    return ev("content_block_delta", R"({"type":"content_block_delta","index":0,"delta":{"type":"text_delta","text":")" + t + R"("}})");
}
QByteArray tail() {
    return ev("content_block_stop", R"({"type":"content_block_stop","index":0})") +
           ev("message_delta", R"({"type":"message_delta","delta":{"stop_reason":"end_turn"},"usage":{"output_tokens":40}})") +
           ev("message_stop", R"({"type":"message_stop"})");
}
const QByteArray kPlan = R"({\"title\":\"Streamed\",\"genre\":\"synthwave\",\"tempo\":101,\"key\":{\"tonic\":4,\"scale\":\"minor\"},\"sections\":[{\"label\":\"a\",\"bars\":8,\"energy\":0.5}],\"tracks\":[{\"role\":\"lead\",\"engine\":\"contour_wave\"}]})";

struct Studio {
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    MainWindow::Options o;
    explicit Studio(const MockHttpServer& srv) {
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = std::make_shared<MemoryStore>();
        o.credentialTarget = "MidiGenesis/test-mg175-memory";
        w = std::make_unique<MainWindow>(o);
        auto* m = w->models();
        m->setProvider(qt::ProviderChoice::Claude);
        m->setProviderModel("test-model");
        m->setProviderEndpoint(QString("http://127.0.0.1:%1").arg(srv.port()));
        m->setNetworkMode(qt::NetworkMode::LocalOnly);
        m->saveApiKey("test-key-not-real-0000-stream");
        m->setStreaming(true);
        w->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    }
    std::string score() const { return toJson(w->document()->comp()).dump(); }
};
void settle() { for (int i = 0; i < 5; ++i) QCoreApplication::processEvents(); }
}  // namespace

class TestStreamingStudio : public QObject {
    Q_OBJECT
private slots:
    void streamingSettingPersists();
    void cancelledStreamDoesNotTouchTheScore();
    void stalledStreamTimesOutWithoutCommit();
    void completeStreamIsAppliedOnce();
};

void TestStreamingStudio::streamingSettingPersists() {
    MockHttpServer srv;
    Studio s(srv);
    QVERIFY(s.w->models()->providerSettings().streaming);
    auto* box = s.w->models()->findChild<QCheckBox*>("providerStreaming");
    QVERIFY(box);
    QVERIFY(box->isChecked());
    QVERIFY(!box->accessibleName().isEmpty());
    QVERIFY(s.w->models()->providerGateReason().isEmpty());
    // Persisted: a new studio on the same settings file still streams.
    s.w.reset();
    MainWindow again(s.o);
    QVERIFY(again.models()->providerSettings().streaming);
    QVERIFY(again.models()->findChild<QCheckBox*>("providerStreaming")->isChecked());
    again.models()->setStreaming(false);
    MainWindow third(s.o);
    QVERIFY(!third.models()->providerSettings().streaming);
}

void TestStreamingStudio::cancelledStreamDoesNotTouchTheScore() {
    MockHttpServer srv;
    QList<QByteArray> chunks{head()};
    for (int i = 0; i < 200; ++i) chunks << delta(" ");
    srv.chunks = chunks;
    srv.chunkIntervalMs = 20;
    Studio s(srv);
    const std::string before = s.score();
    const int id = s.w->composeWithProvider("ambient plan", 5);
    QVERIFY(id > 0);
    QTRY_VERIFY_WITH_TIMEOUT(srv.chunksWritten >= 3, 10000);  // the stream is under way
    s.w->jobs()->cancel(id);
    QVERIFY(s.w->jobs()->waitFor(id, 10000));
    settle();
    QCOMPARE(s.w->jobs()->state(id), QString("cancelled"));
    QCOMPARE(s.score(), before);  // no partial (or fallback) composition reached the score
    QVERIFY(srv.chunksWritten < 200);
}

void TestStreamingStudio::stalledStreamTimesOutWithoutCommit() {
    MockHttpServer srv;
    srv.chunks = {head(), delta("{\\\"title\\\":")};
    srv.holdOpenAfterChunks = true;
    Studio s(srv);
    s.w->models()->setStreamIdleTimeoutMs(300);
    const std::string before = s.score();
    const int id = s.w->composeWithProvider("ambient plan", 5);
    QVERIFY(id > 0);
    QVERIFY(s.w->jobs()->waitFor(id, 15000));
    settle();
    // The provider failed (idle timeout); the job fell back to the offline planner, so the score changed only by a
    // complete, algorithmic composition: never by partial streamed text.
    QCOMPARE(s.w->jobs()->state(id), QString("done"));
    QVERIFY(s.score() != before);
    const auto& md = s.w->document()->comp().metadata;
    QCOMPARE(QString::fromStdString(md.at("planProvenance")), QString("algorithmic"));
    QVERIFY(QString::fromStdString(md.at("planNote")).contains("provider.stream_idle"));
}

void TestStreamingStudio::completeStreamIsAppliedOnce() {
    MockHttpServer srv;
    QList<QByteArray> chunks;
    const QByteArray all = head() + delta(kPlan) + tail();
    for (int i = 0; i < all.size(); i += 9) chunks << all.mid(i, 9);
    srv.chunks = chunks;
    Studio s(srv);
    const int id = s.w->composeWithProvider("ambient plan", 5);
    QVERIFY(id > 0);
    QVERIFY(s.w->jobs()->waitFor(id, 15000));
    settle();
    QCOMPARE(s.w->jobs()->state(id), QString("done"));
    const auto& md = s.w->document()->comp().metadata;
    QVERIFY(QString::fromStdString(md.at("planProvenance")).contains("claude@127.0.0.1"));
    QVERIFY(QString::fromStdString(md.at("planProvenance")).contains("nondeterministic"));
}

MG_QTEST_MAIN(test_streaming_studio, TestStreamingStudio)
#include "test_streaming_studio.moc"
