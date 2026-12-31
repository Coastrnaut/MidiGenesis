// MG-3461 T009 (FR-001, US1/AC1): in the studio window, a connection check whose model address answers with a redirect
// shows the recovery catalogue's sentences for net.redirect in the provider window, not the transport's raw text. The
// redirect is not followed. The provider is a loopback stand-in; nothing leaves this computer.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>
#include <map>

#include "../support/mock_http_server.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/shell/recovery.h"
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

class TestRedirectRecoveryText : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void checkNamesTheRedirect() {
        QTemporaryDir dir;
        mgtest::MockHttpServer server;
        server.status = 307;
        server.reason = "Temporary Redirect";
        server.body = "{}";
        server.extraHeaders = "Location: http://127.0.0.1:9/elsewhere\r\n";
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = std::make_shared<MemoryStore>();
        o.credentialTarget = "MidiGenesis/test-mg3461-memory";
        MainWindow window(o);
        QVERIFY(window.document()->attachWorkspace(dir.filePath("song"), "Song").ok());  // MG-4707 ruling 369: a Claude request needs a song with a folder
        auto* m = window.models();
        auto* studio = window.providerStudio();
        studio->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        m->setProvider(qt::ProviderChoice::Claude);
        m->setProviderEndpoint(QString("http://127.0.0.1:%1").arg(server.port()));
        m->setNetworkMode(qt::NetworkMode::LocalOnly);
        QVERIFY(m->setProviderModel("model-a"));
        QVERIFY(m->saveApiKey("test-key-not-real-0000-redirect-text"));
        QVERIFY(studio->setPrices("model-a", "3", "15", "USD"));

        QCOMPARE(studio->checkStatus(), ProviderStudio::Outcome::Failed);
        const QString line = studio->lastCheckText();
        const QString wanted = QString::fromStdString(shell::recoveryText(shell::recoveryMessage("net.redirect")));
        QVERIFY2(wanted.contains("did not follow it"), qPrintable(wanted));
        QVERIFY2(line.contains(wanted), qPrintable(line));
        QVERIFY2(!line.contains("elsewhere") && !line.contains("127.0.0.1"), qPrintable(line));  // no address in the line
        QVERIFY2(!line.contains("test-key"), qPrintable(line));
        QCOMPARE(server.connections, 1);  // the redirect was not followed
    }
};

MG_QTEST_MAIN(test_redirect_recovery_text, TestRedirectRecoveryText)
#include "test_redirect_recovery_text.moc"
