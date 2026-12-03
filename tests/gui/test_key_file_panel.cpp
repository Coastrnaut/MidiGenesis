// MG-169/MG-172 amendment (owner decision 2026-11-30): Models panel key-file accounts (offscreen). Startup loads the
// configured key file and selects the first account, Switch account persists the e-mail only, the add/edit fields
// save to the key file or the (in-memory) credential store, every control has an accessible name, and the studio
// applies the failover policy (401/403 switch, 429 does not) against a 127.0.0.1 mock. Fake keys only.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <map>

#include "../support/mock_http_server.h"
#include "mainwindow.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/keyfile.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::gui;
using mgtest::MockHttpServer;

namespace {
const QString kKeyA = "sk-ant-api03-FAKEFAKEFAKE-aaaaaaaaaaaaaaaaaaaa-GA11";
const QString kKeyB = "sk-ant-api03-FAKEFAKEFAKE-bbbbbbbbbbbbbbbbbbbb-GB22";
const QString kKeyNew = "sk-ant-api03-FAKEFAKEFAKE-nnnnnnnnnnnnnnnnnnnn-GN33";
const QString kCmKey = "sk-ant-api03-FAKEFAKEFAKE-credentialmanager-GM44";
const char* kTarget = "MidiGenesis/test-keyfile-panel-memory";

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
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.credentialStore = std::move(store);
    o.credentialTarget = kTarget;
    return o;
}
QByteArray fileBytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
void writeKeyFile(const QString& path) {
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(("alice@example.com\r\n" + kKeyA + "\r\n\r\nbob@example.com\r\n" + kKeyB + "\r\n").toUtf8());
}
void configureKeyFile(QTemporaryDir& d) {
    writeKeyFile(d.filePath("claude-api.txt"));
    QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
    qt::ProviderSettings p;
    p.keyFilePath = d.filePath("claude-api.txt");
    qt::saveProviderSettings(s, p);
}
void settle() {
    for (int i = 0; i < 10; ++i) QCoreApplication::processEvents();
}
QByteArray planMessage() {
    return R"({"id":"m","type":"message","role":"assistant","model":"test-model","content":[{"type":"text","text":"not a plan"}],"stop_reason":"end_turn","usage":{"input_tokens":1,"output_tokens":1}})";
}
QStringList keysSeen(const MockHttpServer& s) {
    QStringList out;
    for (const auto& r : s.requests)
        for (const auto& line : r.left(r.indexOf("\r\n\r\n")).split('\n'))
            if (line.toLower().startsWith("authorization:")) out << QString::fromUtf8(line.mid(14).trimmed()).remove("Bearer ");
    return out;
}
void readyForClaude(ModelManager* m, const MockHttpServer& srv) {
    m->setProvider(qt::ProviderChoice::Claude);
    QVERIFY(m->setProviderModel("test-model"));
    m->setProviderEndpoint(QString("http://127.0.0.1:%1").arg(srv.port()));
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
}
}  // namespace

class TestKeyFilePanel : public QObject {
    Q_OBJECT
private slots:
    void controlsHaveAccessibleNames();
    void startupLoadsTheFileAndSelectsTheFirstAccount();
    void switchAccountPersistsTheEmailOnly();
    void precedenceWithCredentialManagerKey();
    void addEditFieldsSaveToKeyFileAndCredentialManager();
    void studioFailsOverOnRejectedKey();
    void studioDoesNotSwitchOnRateLimit();
};

void TestKeyFilePanel::controlsHaveAccessibleNames() {
    QTemporaryDir d;
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    for (auto* b : w.models()->findChildren<QAbstractButton*>())
        QVERIFY2(!b->accessibleName().isEmpty(), qPrintable(b->objectName() + " / " + b->text()));
    for (const char* name : {"keyFilePath", "loadKeyFile", "stopUsingKeyFile", "keyFileStatus", "claudeAccounts", "switchAccount", "activeAccount",
                             "accountNotice", "accountEmail", "accountKey", "saveAccountToKeyFile", "saveAccountToCredentialManager"}) {
        auto* wdg = w.models()->findChild<QWidget*>(name);
        QVERIFY2(wdg, name);
        // MG-529: status labels are spoken by their live text and keep their caption as the description.
        if (auto* l = qobject_cast<QLabel*>(wdg)) QVERIFY2(!l->accessibleDescription().isEmpty() && l->accessibleName().isEmpty(), name);
        else QVERIFY2(!wdg->accessibleName().isEmpty(), name);
    }
    QCOMPARE(w.models()->findChild<QLineEdit*>("accountKey")->echoMode(), QLineEdit::Password);
    QVERIFY(w.models()->findChild<QLineEdit*>("keyFilePath")->text().isEmpty());  // not used by default
}

void TestKeyFilePanel::startupLoadsTheFileAndSelectsTheFirstAccount() {
    QTemporaryDir d;
    configureKeyFile(d);
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* m = w.models();
    QCOMPARE(m->accountPool()->size(), 2);
    QCOMPARE(m->activeAccountEmail(), QString("alice@example.com"));
    QCOMPARE(m->keySource(), mg::ai::KeySource::KeyFileFirst);
    QVERIFY(m->hasUsableKey());
    auto* combo = m->findChild<QComboBox*>("claudeAccounts");
    QCOMPARE(combo->count(), 2);
    QVERIFY(combo->itemText(0).contains("alice@example.com"));
    QVERIFY(combo->itemText(0).contains("GA11"));
    for (int i = 0; i < combo->count(); ++i) QVERIFY(!combo->itemText(i).contains("FAKE"));  // masked
    for (auto* l : m->findChildren<QLabel*>()) QVERIFY2(!l->text().contains("FAKEFAKE"), qPrintable(l->objectName()));
    QVERIFY(m->findChild<QLabel*>("activeAccount")->text().contains("alice@example.com"));
}

void TestKeyFilePanel::switchAccountPersistsTheEmailOnly() {
    QTemporaryDir d;
    configureKeyFile(d);
    {
        MainWindow w(opts(d, std::make_shared<MemoryStore>()));
        auto* m = w.models();
        auto* combo = m->findChild<QComboBox*>("claudeAccounts");
        combo->setCurrentIndex(1);
        m->findChild<QPushButton*>("switchAccount")->click();
        QCOMPARE(m->activeAccountEmail(), QString("bob@example.com"));
        QCOMPARE(m->keySource(), mg::ai::KeySource::ExplicitSelection);
        QVERIFY(!m->switchAccount("nobody@example.com"));
        QVERIFY(!m->switchAccount(kKeyA));  // a key is never accepted as a selection
    }
    const QByteArray ini = fileBytes(d.filePath("settings.ini"));
    QVERIFY(ini.contains("bob@example.com"));
    QVERIFY(!ini.contains("FAKEFAKE"));
    MainWindow again(opts(d, std::make_shared<MemoryStore>()));
    QCOMPARE(again.models()->activeAccountEmail(), QString("bob@example.com"));  // explicit selection restored
    QCOMPARE(again.models()->keySource(), mg::ai::KeySource::ExplicitSelection);
    again.models()->stopUsingKeyFile();
    QCOMPARE(again.models()->accountPool()->size(), 0);
    QVERIFY(again.models()->providerSettings().keyFilePath.isEmpty());
    QVERIFY(again.models()->providerSettings().selectedAccount.isEmpty());
}

void TestKeyFilePanel::precedenceWithCredentialManagerKey() {
    QTemporaryDir d;
    configureKeyFile(d);
    auto store = std::make_shared<MemoryStore>();
    store->items[kTarget] = kCmKey;
    MainWindow w(opts(d, store));
    auto* m = w.models();
    QCOMPARE(m->activeAccountEmail(), QString("alice@example.com"));  // key file first beats the Credential Manager
    auto* combo = m->findChild<QComboBox*>("claudeAccounts");
    QCOMPARE(combo->count(), 3);
    QVERIFY(m->switchAccount(mg::ai::kCredentialManagerAccount));
    QVERIFY(m->activeAccountEmail().isEmpty());
    QCOMPARE(m->keySource(), mg::ai::KeySource::ExplicitSelection);
    QVERIFY(m->findChild<QLabel*>("activeAccount")->text().contains("memory"));
    m->stopUsingKeyFile();  // the explicit Credential Manager choice survives
    QCOMPARE(m->providerSettings().selectedAccount, QString(mg::ai::kCredentialManagerAccount));
    QVERIFY(m->hasUsableKey());
}

void TestKeyFilePanel::addEditFieldsSaveToKeyFileAndCredentialManager() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MainWindow w(opts(d, store));
    auto* m = w.models();
    auto* email = m->findChild<QLineEdit*>("accountEmail");
    auto* key = m->findChild<QLineEdit*>("accountKey");
    email->setText("new@example.com");
    key->setText(kKeyNew);
    m->findChild<QPushButton*>("saveAccountToKeyFile")->click();  // no key file configured yet: refused
    QVERIFY(key->text().isEmpty());
    QVERIFY(m->findChild<QLabel*>("keyFileStatus")->text().contains("choose a key file", Qt::CaseInsensitive));
    const QString path = d.filePath("team.keys.txt");
    QVERIFY(!m->loadKeyFile(path));  // missing file: nothing loaded, path kept for saving
    key->setText(kKeyNew);
    m->findChild<QPushButton*>("saveAccountToKeyFile")->click();
    QVERIFY(key->text().isEmpty());
    QVERIFY(fileBytes(path).contains(kKeyNew.toUtf8()));
    QCOMPARE(m->accountPool()->size(), 1);
    QCOMPARE(m->activeAccountEmail(), QString("new@example.com"));
    key->setText(kCmKey);
    m->findChild<QPushButton*>("saveAccountToCredentialManager")->click();
    QVERIFY(key->text().isEmpty());
    QCOMPARE(store->items[kTarget], kCmKey);
    QCOMPARE(m->activeAccountEmail(), QString("new@example.com"));  // saving is not selecting
    QVERIFY(!fileBytes(d.filePath("settings.ini")).contains("FAKEFAKE"));
}

void TestKeyFilePanel::studioFailsOverOnRejectedKey() {
    QTemporaryDir d;
    configureKeyFile(d);
    MockHttpServer srv;
    srv.script = {{401, "Unauthorized", R"({"type":"error","error":{"type":"authentication_error","message":"invalid x-api-key"}})", {}}};
    srv.body = planMessage();
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* m = w.models();
    readyForClaude(m, srv);
    QVERIFY2(m->providerGateReason().isEmpty(), qPrintable(m->providerGateReason()));
    int prompts = 0;
    w.setConsentPrompter([&](const qt::ConsentRequest&) { ++prompts; return qt::ConsentScope::Session; });
    const int id = w.composeWithProvider("ambient at 70 bpm in C major, 1 minute", 3);
    QVERIFY(id > 0);
    QVERIFY(w.jobs()->waitFor(id, 60000));
    settle();
    QCOMPARE(prompts, 1);  // the consent flow runs before any request
    const QStringList keys = keysSeen(srv);
    QVERIFY(keys.size() >= 2);
    QCOMPARE(keys[0], kKeyA);
    QCOMPARE(keys[1], kKeyB);
    QCOMPARE(m->activeAccountEmail(), QString("bob@example.com"));
    QCOMPARE(m->accountNotices().size(), 1);
    const QString notice = m->findChild<QLabel*>("accountNotice")->text();
    QVERIFY(notice.contains("alice@example.com") && notice.contains("bob@example.com"));
    QVERIFY(!notice.contains("FAKE"));
    const auto& md = w.document()->comp().metadata;
    for (const auto& [k, v] : md) QVERIFY2(v.find("FAKEFAKE") == std::string::npos && v.find("alice@") == std::string::npos, k.c_str());
    QCOMPARE(m->providerSettings().selectedAccount, QString());  // automatic failover is not persisted as a choice
}

void TestKeyFilePanel::studioDoesNotSwitchOnRateLimit() {
    QTemporaryDir d;
    configureKeyFile(d);
    MockHttpServer srv;
    srv.status = 429;
    srv.reason = "Too Many Requests";
    srv.extraHeaders = "retry-after: 30\r\n";
    srv.body = R"({"type":"error","error":{"type":"rate_limit_error","message":"rate limited"}})";
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* m = w.models();
    readyForClaude(m, srv);
    w.setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    const int id = w.composeWithProvider("ambient at 70 bpm in C major, 1 minute", 3);
    QVERIFY(id > 0);
    QVERIFY(w.jobs()->waitFor(id, 60000));
    settle();
    for (const auto& k : keysSeen(srv)) QCOMPARE(k, kKeyA);  // never another account
    QVERIFY(!keysSeen(srv).isEmpty());
    QCOMPARE(m->activeAccountEmail(), QString("alice@example.com"));
    QVERIFY(!m->accountNotices().isEmpty());
    const QString notice = m->findChild<QLabel*>("accountNotice")->text();
    QVERIFY(notice.contains("alice@example.com"));
    QVERIFY(notice.contains("30 s"));
    QVERIFY(notice.contains("Switch account"));
    // The manual action is available and takes effect immediately.
    QVERIFY(m->switchAccount("bob@example.com"));
    QCOMPARE(m->activeAccountEmail(), QString("bob@example.com"));
}

MG_QTEST_MAIN(test_key_file_panel, TestKeyFilePanel)
#include "test_key_file_panel.moc"
