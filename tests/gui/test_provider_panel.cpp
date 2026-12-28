// MG-172 Models panel provider settings and studio consent wiring (offscreen). Keys are fake and live in an
// in-memory credential store, except one Windows Credential Manager round trip on a unique test target that is
// deleted afterwards. The only server contacted is a 127.0.0.1 mock. No real network call, no real key.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QUuid>
#include <QtTest>
#include <map>

#include "../support/mg4741_counting_stores.h"
#include "../support/mock_http_server.h"
#include "mainwindow.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/provider_profiles.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::gui;
using mgtest::MockHttpServer;

namespace {
const char* kFakeKey = "test-key-not-real-0000-panel";

class MemoryStore : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        auto v = qt::validateApiKey(s);
        if (!v) return v.error();
        items[t] = v.value();
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory"; }
};

MainWindow::Options opts(QTemporaryDir& d, std::shared_ptr<qt::CredentialStore> store) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.credentialStore = std::move(store);
    o.credentialTarget = "MidiGenesis/test-mg172-memory";
    return o;
}
QByteArray fileBytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
void settle() { for (int i = 0; i < 5; ++i) QCoreApplication::processEvents(); }
QByteArray planMessage() {
    return R"({"id":"m","type":"message","role":"assistant","model":"test-model","content":[{"type":"text","text":"not a plan"}],"stop_reason":"end_turn","usage":{"input_tokens":1,"output_tokens":1}})";
}
}  // namespace

class TestProviderPanel : public QObject {
    Q_OBJECT
private slots:
    void defaultIsOfflineAndRestored();
    void invalidInputKeepsPreviousValues();
    void apiKeyFieldUsesCredentialStoreOnly();
    void apiKeyWindowsCredentialManagerRoundTrip();
    void localProfiles();
    void workspaceIdField();
    void gateReasons();
    void consentDeniedSendsNothing();
    void consentAllowedSendsAndIsReused();
    void migrationRunsAtStartup();
    void aKeyLeftInTheSettingsFileIsNamed();
    void aKeyLeftBesideAnUnusableStoredValueIsNamed();
    void everyButtonHasAnAccessibleName();
    void localProviderNeedsModel();
    void providerProfilesPersistWithoutSecrets();  // MG-483
};

void TestProviderPanel::defaultIsOfflineAndRestored() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    {
        MainWindow w(opts(d, store));
        auto* m = w.models();
        auto* kind = m->findChild<QComboBox*>("providerKind");
        QVERIFY(kind);
        QCOMPARE(m->providerSettings().provider, qt::ProviderChoice::Offline);
        QVERIFY(!m->providerGateReason().isEmpty());
        m->setProvider(qt::ProviderChoice::Claude);
        QVERIFY(m->setProviderModel("user-model-1"));
        m->setProviderEndpoint("https://api.anthropic.com");
        QVERIFY(m->setLimits({2000, 45, 12}));
        QVERIFY(m->findChild<QLabel*>("providerCapabilities")->text().contains("consent"));
    }
    MainWindow w(opts(d, store));
    const auto p = w.models()->providerSettings();
    QCOMPARE(p.provider, qt::ProviderChoice::Claude);
    QCOMPARE(p.claudeModel, QString("user-model-1"));
    QCOMPARE(p.claudeEndpoint, QString("https://api.anthropic.com"));
    QCOMPARE(p.limits.maxOutputTokens, 2000);
    QCOMPARE(p.limits.timeoutSeconds, 45);
    QCOMPARE(p.limits.maxRequestsPerSession, 12);
    QCOMPARE(w.models()->findChild<QLineEdit*>("providerModel")->text(), QString("user-model-1"));
    QCOMPARE(w.models()->findChild<QSpinBox*>("providerMaxTokens")->value(), 2000);
}

void TestProviderPanel::invalidInputKeepsPreviousValues() {
    QTemporaryDir d;
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* m = w.models();
    m->setProvider(qt::ProviderChoice::Claude);
    QVERIFY(m->setProviderModel("good-model"));
    QVERIFY(!m->setProviderModel("bad model id"));
    QCOMPARE(m->providerSettings().claudeModel, QString("good-model"));
    QVERIFY(m->findChild<QLabel*>("providerStatus")->text().contains("model", Qt::CaseInsensitive));
    QVERIFY(!m->setLimits({0, 60, 0}));
    QVERIFY(!m->setLimits({1024, 601, 0}));
    QCOMPARE(m->providerSettings().limits.maxOutputTokens, 1024);
    QCOMPARE(m->providerSettings().limits.timeoutSeconds, 60);
}

void TestProviderPanel::apiKeyFieldUsesCredentialStoreOnly() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MainWindow w(opts(d, store));
    auto* m = w.models();
    auto* field = m->findChild<QLineEdit*>("apiKeyField");
    QVERIFY(field);
    QCOMPARE(field->echoMode(), QLineEdit::Password);
    auto* status = m->findChild<QLabel*>("apiKeyStatus");
    QVERIFY(!m->hasApiKey());
    QVERIFY(!m->saveApiKey("bad key with spaces 12345"));
    QVERIFY(store->items.empty());
    QVERIFY(!m->saveApiKey("short"));
    field->setText(kFakeKey);
    m->findChild<QPushButton*>("saveApiKey")->click();
    QCOMPARE(store->items["MidiGenesis/test-mg172-memory"], QString(kFakeKey));
    QVERIFY(field->text().isEmpty());
    QVERIFY(m->hasApiKey());
    QVERIFY(status->text().contains("stored", Qt::CaseInsensitive));
    QVERIFY(!status->text().contains(kFakeKey));
    for (auto* l : m->findChildren<QLabel*>()) QVERIFY(!l->text().contains(kFakeKey));
    QSettings(d.filePath("settings.ini"), QSettings::IniFormat).sync();
    QVERIFY(!fileBytes(d.filePath("settings.ini")).contains(kFakeKey));
    m->findChild<QPushButton*>("removeApiKey")->click();
    QVERIFY(store->items.empty());
    QVERIFY(!m->hasApiKey());
}

void TestProviderPanel::apiKeyWindowsCredentialManagerRoundTrip() {
    QTemporaryDir d;
    const QString target = "MidiGenesis/test/mg172-" + QUuid::createUuid().toString(QUuid::Id128);
    auto store = std::make_shared<qt::WindowsCredentialStore>(std::make_shared<mgtest::CountingWindowsApi>());  // MG-4831: in memory
    auto o = opts(d, store);
    o.credentialTarget = target;
    {
        MainWindow w(o);
        QVERIFY(!w.models()->hasApiKey());
        QVERIFY(w.models()->saveApiKey(kFakeKey));
        QCOMPARE(store->read(target).value_or(QString()), QString(kFakeKey));
        QVERIFY(!fileBytes(d.filePath("settings.ini")).contains(kFakeKey));
        w.models()->removeApiKey();
    }
    QVERIFY(!store->read(target).has_value());
}

void TestProviderPanel::localProfiles() {
    QTemporaryDir d;
    {
        MainWindow w(opts(d, std::make_shared<MemoryStore>()));
        auto* m = w.models();
        QVERIFY(m->addLocalProfile("192.168.1.20", 1234, "studio PC"));
        QVERIFY(!m->addLocalProfile("8.8.8.8", 1234, "public"));
        QVERIFY(!m->addLocalProfile("example.org", 1234, "name"));
        QVERIFY(!m->addLocalProfile("127.0.0.1", 1234, "loopback"));
        QVERIFY(!m->addLocalProfile("192.168.1.21", 0, "port"));
        QVERIFY(!m->addLocalProfile("192.168.001.022", 1234, "noncanonical"));
        QCOMPARE(m->networkSettings().localProfiles.size(), std::size_t(1));
        QCOMPARE(m->findChild<QListWidget*>("localProfiles")->count(), 1);
    }
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* m = w.models();
    QCOMPARE(m->networkSettings().localProfiles.size(), std::size_t(1));
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    QVERIFY(qt::evaluateEndpoint("http://192.168.1.20:1234/v1", m->networkSettings()).allowed);
    m->removeLocalProfile(0);
    QVERIFY(m->networkSettings().localProfiles.empty());
    QVERIFY(!qt::evaluateEndpoint("http://192.168.1.20:1234/v1", m->networkSettings()).allowed);
}

void TestProviderPanel::workspaceIdField() {
    QTemporaryDir d;
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* m = w.models();
    QVERIFY(m->setWorkspaceId("wrkspc_01JwQvzr7rXLA5AGx3HKfFUJ"));
    QVERIFY(!m->setWorkspaceId("workspace-1"));
    QCOMPARE(m->providerSettings().workspaceId, QString("wrkspc_01JwQvzr7rXLA5AGx3HKfFUJ"));
    QVERIFY(m->setWorkspaceId(""));
    QVERIFY(m->providerSettings().workspaceId.isEmpty());
    QVERIFY(!fileBytes(d.filePath("settings.ini")).contains("workspace-1"));
}

void TestProviderPanel::gateReasons() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MainWindow w(opts(d, store));
    auto* m = w.models();
    QVERIFY(m->providerGateReason().contains("offline", Qt::CaseInsensitive));
    m->setProvider(qt::ProviderChoice::Claude);
    QVERIFY(m->providerGateReason().contains("model", Qt::CaseInsensitive));
    QVERIFY(m->setProviderModel("test-model"));
    QVERIFY(m->providerGateReason().contains("network", Qt::CaseInsensitive));
    m->setNetworkMode(qt::NetworkMode::ApprovedRemote);
    QVERIFY(m->providerGateReason().contains("allowlist", Qt::CaseInsensitive));
    m->addKnownProvider("api.anthropic.com");
    QVERIFY(m->providerGateReason().contains("key", Qt::CaseInsensitive));
    QVERIFY(m->saveApiKey(kFakeKey));
    QVERIFY(m->providerGateReason().isEmpty());
    // An unusable configuration never reaches the prompter: no job, no prompt.
    int prompts = 0;
    w.setConsentPrompter([&](const qt::ConsentRequest&) { ++prompts; return qt::ConsentScope::None; });
    m->setProvider(qt::ProviderChoice::Offline);
    QCOMPARE(w.composeWithProvider("x", 1), -1);
    QCOMPARE(prompts, 0);
}

void TestProviderPanel::consentDeniedSendsNothing() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MockHttpServer srv;
    srv.body = planMessage();
    MainWindow w(opts(d, store));
    auto* m = w.models();
    m->setProvider(qt::ProviderChoice::Claude);
    QVERIFY(m->setProviderModel("test-model"));
    m->setProviderEndpoint(QString("http://127.0.0.1:%1").arg(srv.port()));
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    QVERIFY(m->saveApiKey(kFakeKey));
    QVERIFY2(m->providerGateReason().isEmpty(), qPrintable(m->providerGateReason()));
    int prompts = 0;
    qt::ConsentRequest seen;
    w.setConsentPrompter([&](const qt::ConsentRequest& r) { ++prompts; seen = r; return qt::ConsentScope::None; });
    QCOMPARE(w.composeWithProvider("ambient at 70 bpm", 3), -1);
    QCOMPARE(prompts, 1);
    QCOMPARE(seen.model, QString("test-model"));
    QVERIFY(seen.destination.contains("127.0.0.1"));
    QTest::qWait(100);
    QCOMPARE(srv.connections, 0);
}

void TestProviderPanel::consentAllowedSendsAndIsReused() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MockHttpServer srv;
    srv.body = planMessage();
    MainWindow w(opts(d, store));
    auto* m = w.models();
    m->setProvider(qt::ProviderChoice::Claude);
    QVERIFY(m->setProviderModel("test-model"));
    m->setProviderEndpoint(QString("http://127.0.0.1:%1").arg(srv.port()));
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    QVERIFY(m->setWorkspaceId("wrkspc_abc123"));
    QVERIFY(m->saveApiKey(kFakeKey));
    int prompts = 0;
    w.setConsentPrompter([&](const qt::ConsentRequest&) { ++prompts; return qt::ConsentScope::Session; });
    int id = w.composeWithProvider("ambient at 70 bpm in C major, 1 minute", 3);
    QVERIFY(id > 0);
    QVERIFY(w.jobs()->waitFor(id, 60000));
    settle();
    QCOMPARE(w.jobs()->state(id), QString("done"));
    QCOMPARE(prompts, 1);
    QVERIFY(srv.requests.size() >= 1);
    QCOMPARE(srv.lastHeader("anthropic-workspace-id"), QByteArray("wrkspc_abc123"));
    QVERIFY(srv.lastHeader("authorization").endsWith(kFakeKey));  // the fake key reached only the loopback mock
    const auto& md = w.document()->comp().metadata;
    QVERIFY(md.count("planNote"));
    const int before = int(srv.requests.size());
    id = w.composeWithProvider("ambient at 70 bpm in C major, 1 minute", 4);
    QVERIFY(id > 0);
    QVERIFY(w.jobs()->waitFor(id, 60000));
    settle();
    QCOMPARE(prompts, 1);  // the session grant is reused
    QVERIFY(int(srv.requests.size()) > before);
}

void TestProviderPanel::migrationRunsAtStartup() {
    QTemporaryDir d;
    {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        s.setValue("claude/apiKey", kFakeKey);
        s.setValue("llm/model", "legacy-model");
    }
    auto store = std::make_shared<MemoryStore>();
    MainWindow w(opts(d, store));
    QCOMPARE(w.models()->migrationReport().secretsMoved, 1);
    QCOMPARE(store->items["MidiGenesis/test-mg172-memory"], QString(kFakeKey));
    QCOMPARE(w.models()->providerSettings().localModel, QString("legacy-model"));
    QVERIFY(!fileBytes(d.filePath("settings.ini")).contains(kFakeKey));
}

// MG-4962: the key store can't be read at the start. Nothing is written, the key stays in the file, and the panel says so.
void TestProviderPanel::aKeyLeftInTheSettingsFileIsNamed() {
    class UnreadableStore : public MemoryStore {
    public:
        int writes = 0;
        bool unreadable = true;
        std::optional<QString> read(const QString& t) const override { return unreadable ? std::nullopt : MemoryStore::read(t); }
        Result<bool> holds(const QString& t) const override {
            if (unreadable) return Result<bool>::fail("cred.read_failed", "the store could not be asked (test)");
            return items.count(t) > 0;
        }
        Result<bool> write(const QString& t, const QString& s) override {
            ++writes;
            return MemoryStore::write(t, s);
        }
    };
    QTemporaryDir d;
    const QString ini = d.filePath("settings.ini");
    {
        QSettings s(ini, QSettings::IniFormat);
        s.setValue("claude/apiKey", kFakeKey);
    }
    auto store = std::make_shared<UnreadableStore>();
    const auto text = [](MainWindow& w) { return w.models()->findChild<QLabel*>("apiKeyStatus")->text(); };
    {
        MainWindow w(opts(d, store));
        QCOMPARE(store->writes, 0);
        QVERIFY(fileBytes(ini).contains(kFakeKey));
        QVERIFY2(text(w).contains("still in the settings file") && !text(w).contains(kFakeKey), qPrintable(text(w)));
    }
    store->unreadable = false;
    MainWindow w(opts(d, store));
    QCOMPARE(store->items["MidiGenesis/test-mg172-memory"], QString(kFakeKey));
    QVERIFY(!fileBytes(ini).contains(kFakeKey));
    QVERIFY2(!text(w).contains("still in the settings file"), qPrintable(text(w)));
    // A key in the field of the model id: the person enters a model there, so the key is gone and the notice with it.
    {
        QSettings s(d.filePath("model.ini"), QSettings::IniFormat);
        qt::ProviderSettings p;
        p.provider = qt::ProviderChoice::Claude;
        qt::saveProviderSettings(s, p);
        s.setValue("providers/claude/model", "sk-ant-api03-FAKE-made-up-old-key-0000000000000");
    }
    auto locked = std::make_shared<UnreadableStore>();
    auto o = opts(d, locked);
    o.settingsFile = d.filePath("model.ini");
    MainWindow other(o);
    QVERIFY2(text(other).contains("still in the settings file"), qPrintable(text(other)));
    QVERIFY(other.models()->setProviderModel("good-model"));
    QVERIFY(!fileBytes(o.settingsFile).contains("sk-ant-api03-FAKE-made-up-old-key"));
    QVERIFY2(!text(other).contains("still in the settings file"), qPrintable(text(other)));
}

// MG-4962: the store works, but holds something that is no key. The old key stays, and the text fits: save a key here.
void TestProviderPanel::aKeyLeftBesideAnUnusableStoredValueIsNamed() {
    const QString target = "MidiGenesis/test-mg172-memory", unusable = "not a key", saved = "test-key-saved-later-0001";
    QTemporaryDir d;
    const QString ini = d.filePath("settings.ini");
    {
        QSettings s(ini, QSettings::IniFormat);
        s.setValue("claude/apiKey", kFakeKey);
    }
    auto store = std::make_shared<MemoryStore>();
    store->items[target] = unusable;
    const auto text = [](MainWindow& w) { return w.models()->findChild<QLabel*>("apiKeyStatus")->text(); };
    {
        MainWindow w(opts(d, store));
        QCOMPARE(store->items[target], unusable);
        QVERIFY(fileBytes(ini).contains(kFakeKey));
        const QString said = text(w);
        QVERIFY2(said.contains("still in the settings file") && said.contains("the stored value was not overwritten"), qPrintable(said));
        QVERIFY2(!said.contains("unlock") && !said.contains(kFakeKey) && !said.contains(unusable), qPrintable(said));
        w.models()->removeApiKey();  // the person removes the stored value: the store works, so nothing is to be unlocked
        QVERIFY(store->items.empty());
        QVERIFY2(text(w).contains("still in the settings file") &&
                     text(w).contains("because the key store could not take it when MidiGenesis started. Start MidiGenesis again") && !text(w).contains("unlock") &&
                     !text(w).contains("not overwritten") && !text(w).contains("Make the key store work"), qPrintable(text(w)));
        QVERIFY(w.models()->saveApiKey(saved));
        QVERIFY2(!text(w).contains("still in the settings file"), qPrintable(text(w)));
    }
    MainWindow w(opts(d, store));
    QCOMPARE(store->items[target], saved);
    QVERIFY(!fileBytes(ini).contains(kFakeKey));
}

void TestProviderPanel::everyButtonHasAnAccessibleName() {
    QTemporaryDir d;
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    int buttons = 0;
    for (auto* b : w.models()->findChildren<QAbstractButton*>()) {
        ++buttons;
        QVERIFY2(!b->accessibleName().isEmpty(), qPrintable(b->objectName() + " / " + b->text()));
    }
    QVERIFY(buttons >= 8);
    for (const char* name : {"providerKind", "providerModel", "providerEndpoint", "providerMaxTokens", "providerTimeout",
                             "providerMaxRequests", "claudeWorkspaceId", "apiKeyField", "localProfileHost", "localProfilePort"}) {
        auto* wdg = w.models()->findChild<QWidget*>(name);
        QVERIFY2(wdg, name);
        QVERIFY2(!wdg->accessibleName().isEmpty(), name);
    }
}

void TestProviderPanel::localProviderNeedsModel() {
    QTemporaryDir d;
    MockHttpServer srv;
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* m = w.models();
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    m->setProvider(qt::ProviderChoice::LocalCompatible);
    m->setProviderEndpoint(srv.url());
    QVERIFY(m->providerGateReason().contains("model", Qt::CaseInsensitive));
    QCOMPARE(w.composeWithProvider("x", 1), -1);  // no model id: no job, no connection
    QTest::qWait(50);
    QCOMPARE(srv.connections, 0);
}

void TestProviderPanel::providerProfilesPersistWithoutSecrets() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    QString id;
    {
        MainWindow w(opts(d, store));
        auto* m = w.models();
        m->setProvider(qt::ProviderChoice::Claude);
        QVERIFY(m->setProviderModel("user-model-1"));
        QVERIFY(m->saveApiKey(kFakeKey));
        qt::ProviderSettings ps;
        ps.provider = qt::ProviderChoice::Claude;
        ps.claudeModel = "user-model-1";
        auto expected = qt::profileFromSettings(ps);
        QVERIFY(expected.ok());
        id = QString::fromStdString(expected.value().id);
    }
    MainWindow w(opts(d, store));
    const auto reg = w.models()->providerProfiles();
    const auto* p = reg.find(id.toStdString());
    QVERIFY2(p != nullptr, qPrintable(id));
    QCOMPARE(QString::fromStdString(p->model), QString("user-model-1"));
    QCOMPARE(QString::fromStdString(p->origin), QString("https://api.anthropic.com"));
    const QByteArray bytes = fileBytes(d.filePath("settings.ini"));
    QVERIFY(bytes.contains(id.toUtf8()));
    QVERIFY(!bytes.contains(kFakeKey));
}

MG_QTEST_MAIN(test_provider_panel, TestProviderPanel)
#include "test_provider_panel.moc"
