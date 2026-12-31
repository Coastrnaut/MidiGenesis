// MG-3798 (R8-347, AC-2): after a connection check the provider window names the model that answered and the model that
// was asked for ("pinned" only when the person pinned it). The provider is a loopback stand-in with planted answers.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>
#include <map>

#include "../support/mock_http_server.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/providersettings.h"
#include "provider_studio.h"

using namespace mg;
using namespace mg::gui;

namespace {
class MemoryStore : public qt::CredentialStore {  // never the machine's credential store
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override { return items[t] = s, true; }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory"; }
};

// The provider window's status after one check of "model-a" answered by a stand-in that names `served` ("" = no name).
QString statusAfter(const QByteArray& served, bool pinned) {
    QTemporaryDir dir;
    mgtest::MockHttpServer server;
    server.body = R"({"id":"m","type":"message","role":"assistant",)" + (served.isEmpty() ? QByteArray() : "\"model\":\"" + served + "\",") +
                  R"("content":[{"type":"text","text":"OK"}],"stop_reason":"end_turn","usage":{"input_tokens":10,"output_tokens":2}})";
    if (pinned) {
        QSettings s(dir.filePath("settings.ini"), QSettings::IniFormat);
        auto p = qt::loadProviderSettings(s);
        p.claudePinnedModel = "model-a";
        qt::saveProviderSettings(s, p);
    }
    MainWindow::Options o;
    o.settingsFile = dir.filePath("settings.ini");
    o.journalPath = dir.filePath("recovery.mgj");
    o.libraryPath = dir.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.credentialStore = std::make_shared<MemoryStore>();
    o.credentialTarget = "MidiGenesis/test-mg3798-memory";
    MainWindow window(o);
    if (!window.document()->attachWorkspace(dir.filePath("song"), "Song").ok()) return "no song folder";  // MG-4707 ruling 369: a Claude request needs a song with a folder
    auto* m = window.models();
    auto* studio = window.providerStudio();
    studio->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    m->setProvider(qt::ProviderChoice::Claude);
    m->setProviderEndpoint(QString("http://127.0.0.1:%1").arg(server.port()));
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    if (!m->setProviderModel("model-a") || !m->saveApiKey("test-key-not-real-0000-served-model") || !studio->setPrices("model-a", "3", "15", "USD"))
        return "setup failed";
    if (studio->checkStatus() != ProviderStudio::Outcome::Done) return "check failed: " + studio->lastCheckText();
    return studio->lastCheckText();
}
}  // namespace

class TestServedModelText : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void text_data() {
        QTest::addColumn<QByteArray>("served");
        QTest::addColumn<bool>("pinned");
        QTest::addColumn<QString>("wanted");
        QTest::newRow("the pinned model answered") << QByteArray("model-a") << true << "served model 'model-a', pinned model 'model-a',";
        QTest::newRow("another model answered") << QByteArray("model-b") << true << "pinned to model-a; the answer came from model-b and was not used";  // MG-1329
        QTest::newRow("no name in the answer") << QByteArray() << true << "pinned to model-a; the answer did not name its model and was not used";
        QTest::newRow("nothing pinned") << QByteArray("model-b") << false << "served model 'model-b', requested model 'model-a': they differ,";
    }
    void text() {
        QFETCH(QByteArray, served);
        QFETCH(bool, pinned);
        QFETCH(QString, wanted);
        const QString said = statusAfter(served, pinned);
        QVERIFY2(said.contains(wanted), qPrintable(said));
        QVERIFY2(pinned || !said.contains("pinned"), qPrintable(said));
    }
};

MG_QTEST_MAIN(test_served_model_text, TestServedModelText)
#include "test_served_model_text.moc"
