// MG-3799 (R8-350, AC-4, US3 scenario 5): the provider window says that no request was prepared, and after a check it shows
// the three figures of the route in words. The provider is a loopback stand-in.
#include "mg_test_main.h"
#include <QLabel>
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
}  // namespace

class TestSendReportWindow : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void reportInWords() {
        QTemporaryDir dir;
        mgtest::MockHttpServer server;
        server.body = R"({"id":"m","type":"message","role":"assistant","model":"test-model","content":[{"type":"text","text":"OK"}],)"
                      R"("stop_reason":"end_turn","usage":{"input_tokens":10,"output_tokens":5}})";
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = std::make_shared<MemoryStore>();
        o.credentialTarget = "MidiGenesis/test-mg3799-memory";
        MainWindow window(o);
        QVERIFY(window.document()->attachWorkspace(dir.filePath("song"), "Song").ok());  // MG-4707 ruling 369: a Claude request needs a song with a folder
        auto* studio = window.providerStudio();
        studio->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        auto* label = studio->findChild<QLabel*>("studioSendReport");
        QVERIFY(label);
        QCOMPARE(label->text(), QString("No request has been prepared since the program started."));
        auto* m = window.models();
        m->setProvider(qt::ProviderChoice::Claude);
        QVERIFY(m->setProviderModel("test-model"));
        m->setProviderEndpoint(QString("http://127.0.0.1:%1").arg(server.port()));
        m->setNetworkMode(qt::NetworkMode::LocalOnly);
        QVERIFY(m->saveApiKey("test-key-not-real-0000-send-report"));
        QCOMPARE(studio->checkStatus(), ProviderStudio::Outcome::Done);
        QCOMPARE(label->text(), QString("Claude API: 0 texts replaced before sending; address check does not apply; 1 network request started."));
    }
};

MG_QTEST_MAIN(test_send_report_window, TestSendReportWindow)
#include "test_send_report_window.moc"
