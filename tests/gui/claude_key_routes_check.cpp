// MG-4060: the person's way. For each of the 16 values that are not a Claude key: type it into the field, press the
// button, and look at the store, the key file, the key ring ledger and what the window says. Offscreen; the store is a
// double in memory that takes anything and counts its writes; the clipboard and the model list are scripted; nothing is
// sent. Synthetic values only.
#include "mg_test_main.h"
#include <QTimeZone>
#include <QApplication>
#include <QDoubleSpinBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <map>

#include "../support/wrong_claude_keys.h"
#include "ai_connection.h"
#include "ai_settings_page.h"
#include "connect_claude_dialog.h"
#include "keys_panel.h"
#include "mainwindow.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/key_ring_vault.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::gui;
using mgtest::kWrongClaudeKeys;

namespace {
const QString kTarget = QString::fromLatin1(qt::kClaudeCredentialTarget);
const QString kOld = QStringLiteral("sk-ant-api03-fake-working-key-old-0000");
const QString kNew = QStringLiteral("sk-ant-api03-fake-working-key-new-0000");

class CountingStore : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    int writes = 0;
    bool unreadable = false;  // MG-4855
    bool deletesNothing = false;  // and a delete says that it deleted nothing, not that it failed
    Result<bool> holds(const QString& t) const override {
        if (unreadable) return Result<bool>::fail("cred.read_failed", "the store could not be asked (test)");
        return items.count(t) > 0;
    }
    std::optional<QString> read(const QString& t) const override {
        if (unreadable) return std::nullopt;
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        ++writes;
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override {
        if (unreadable && deletesNothing) return false;
        if (unreadable) return Result<bool>::fail("cred.delete_failed", "the store refused the delete (test)");
        return items.erase(t) > 0;
    }
    QString backendName() const override { return "memory (test)"; }
};

struct CountingModels : ai::ClaudeModelsPort {  // scripted MOCK model list; must see no request
    std::atomic<int> calls{0};
    ai::ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        ++calls;
        return {ai::makeFailure(ai::FailureKind::Network, "mock.unexpected", "no request expected (mock)"), {}};
    }
    bool isMock() const override { return true; }
};

// What the person reads for this value: another provider's key, or a web address.
bool saysWhy(const QString& text, const mgtest::WrongClaudeKey& w) {
    return QByteArray(w.reason) == "url" ? text.contains("web address") : text.contains("another AI provider");
}
QByteArray bytesOf(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
void type(QWidget& root, const char* field, const QString& text) {
    auto* e = root.findChild<QLineEdit*>(field);
    QVERIFY2(e, field);
    e->clear();
    QTest::keyClicks(e, text);
    QCOMPARE(e->text(), text);
}
void press(QWidget& root, const char* button) {
    auto* b = root.findChild<QPushButton*>(button);
    QVERIFY2(b && b->isEnabled(), button);
    b->click();
}
QString label(QWidget& root, const char* name) {
    auto* l = root.findChild<QLabel*>(name);
    return l ? l->text() : QString("no label ") + name;
}
MainWindow::Options opts(QTemporaryDir& d, std::shared_ptr<qt::CredentialStore> store, const QString& shell = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    if (!shell.isEmpty()) o.shell = shell;
    o.credentialStore = std::move(store);
    return o;
}
}  // namespace

class ClaudeKeyRoutesCheck : public QObject {
    Q_OBJECT
private slots:
    void settingsPageReplace();
    void modelsPanel();
    void connectDialog();
    void keysPanel();
    void keysPanelSaysWhatGoverns();
    void storedValueIsNamed();
};

void ClaudeKeyRoutesCheck::settingsPageReplace() {
    QTemporaryDir d;
    auto store = std::make_shared<CountingStore>();
    store->items[kTarget] = kOld;
    AiSettingsDeps deps;
    deps.store = store;
    deps.settingsFile = d.filePath("settings.ini");
    AiSettingsPage page(deps);
    const QString stateBefore = label(page, "aiKeyState");
    QVERIFY2(stateBefore.contains("is stored"), qPrintable(stateBefore));
    for (const auto& w : kWrongClaudeKeys) {
        type(page, "aiKeyInput", QString::fromLatin1(w.value));
        press(page, "aiKeyReplace");
        QCOMPARE(store->writes, 0);
        QCOMPARE(store->items[kTarget], kOld);
        const QString said = label(page, "aiKeyStatus");
        QVERIFY2(said.contains("not stored") && saysWhy(said, w), qPrintable(said));
        QVERIFY2(!mgtest::holdsPartOf(said.toStdString(), w.value), qPrintable(said));
        QVERIFY(page.findChild<QLineEdit*>("aiKeyInput")->text().isEmpty());
        QCOMPARE(label(page, "aiKeyState"), stateBefore);
    }
    type(page, "aiKeyInput", kNew);
    press(page, "aiKeyReplace");
    QCOMPARE(store->items[kTarget], kNew);
}

// Save key, and the two saves of an account.
void ClaudeKeyRoutesCheck::modelsPanel() {
    QTemporaryDir d;
    auto store = std::make_shared<CountingStore>();
    store->items[kTarget] = kOld;
    MainWindow w(opts(d, store));
    auto& m = *w.models();
    const QString file = d.filePath("keys.txt");
    const QByteArray before = "# mine\nana@example.com\n" + kOld.toLatin1() + "\n";
    {
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(before);
    }
    QVERIFY(m.loadKeyFile(file));
    for (const auto& v : kWrongClaudeKeys) {
        const QString value = QString::fromLatin1(v.value);
        type(m, "apiKeyField", value);
        press(m, "saveApiKey");
        QString said = label(m, "apiKeyStatus");
        QVERIFY2(said.contains("not saved") && saysWhy(said, v) && !mgtest::holdsPartOf(said.toStdString(), v.value), qPrintable(said));

        type(m, "accountEmail", "ana@example.com");
        type(m, "accountKey", value);
        press(m, "saveAccountToCredentialManager");
        said = label(m, "apiKeyStatus");
        QVERIFY2(said.contains("not saved") && saysWhy(said, v), qPrintable(said));

        type(m, "accountKey", value);
        press(m, "saveAccountToKeyFile");
        said = label(m, "keyFileStatus");
        QVERIFY2(said.contains("Not saved") && saysWhy(said, v) && !mgtest::holdsPartOf(said.toStdString(), v.value), qPrintable(said));

        QCOMPARE(store->writes, 0);
        QCOMPARE(store->items[kTarget], kOld);
        QCOMPARE(bytesOf(file), before);
    }
    type(m, "apiKeyField", kNew);
    press(m, "saveApiKey");
    QCOMPARE(store->items[kTarget], kNew);
}

void ClaudeKeyRoutesCheck::connectDialog() {
    QTemporaryDir d;
    auto store = std::make_shared<CountingStore>();
    store->items[kTarget] = kOld;
    auto models = std::make_shared<CountingModels>();
    auto commit = std::make_shared<qt::StudioConnectCommitPort>(store, std::make_shared<qt::ConsentStore>(d.filePath("consent.ini")), d.filePath("settings.ini"));
    ConnectClaudeDialog dialog(models, commit);
    for (const auto& w : kWrongClaudeKeys) {
        type(dialog, "connectClaudeKey", QString::fromLatin1(w.value));
        press(dialog, "connectClaudeConnect");
        QVERIFY(!dialog.isBusy() && !dialog.isConnected());
        const QString said = dialog.statusText();
        QVERIFY2(saysWhy(said, w) && !mgtest::holdsPartOf(said.toStdString(), w.value), qPrintable(said));
        QCOMPARE(models->calls.load(), 0);
        QCOMPARE(store->writes, 0);
        QCOMPARE(store->items[kTarget], kOld);
    }
}

void ClaudeKeyRoutesCheck::keysPanel() {
    QTemporaryDir d;
    const QString ledger = d.filePath("keyring-ledger.json");
    auto store = std::make_shared<CountingStore>();
    auto vault = std::make_shared<qt::CredentialKeyVault>(store);
    QString clip = kOld;
    KeysPanel panel(vault, ledger, [&] { return clip; });
    type(panel, "keysLabel", "k1");
    press(panel, "keysAdd");
    QCOMPARE(store->writes, 1);
    const auto items = store->items;
    const QByteArray before = bytesOf(ledger);
    QVERIFY(before.contains("k1"));
    for (const auto& w : kWrongClaudeKeys) {
        clip = QString::fromLatin1(w.value);
        type(panel, "keysLabel", "k2");
        press(panel, "keysAdd");
        QVERIFY2(panel.statusText().contains("not added") && saysWhy(panel.statusText(), w), qPrintable(panel.statusText()));
        QVERIFY(!mgtest::holdsPartOf(panel.statusText().toStdString(), w.value));
        QCOMPARE(store->writes, 1);
        QVERIFY(store->items == items);
        QCOMPARE(bytesOf(ledger), before);
    }
}

// MG-4535: the Claude keys window says which sends the ring governs (the lanes that use it) and that the studio's own sends use
// the Claude account key and the budget in Provider studio > Cost and budget; a past stop date is "stopped since", a coming one
// "stops at"; an empty ring governs nothing. Closing and opening the window again gives the same text and changes nothing.
void ClaudeKeyRoutesCheck::keysPanelSaysWhatGoverns() {
    QTemporaryDir d;
    const QString ledger = d.filePath("keyring-ledger.json");
    auto store = std::make_shared<CountingStore>();
    auto vault = std::make_shared<qt::CredentialKeyVault>(store);
    const QString studio = QStringLiteral("The studio's own sends use the Claude account key and the budget in Provider studio > Cost and budget.");
    const QDateTime before = QDateTime(QDate(2026, 12, 1), QTime(12, 0), QTimeZone::utc());
    const QDateTime after = QDateTime(QDate(2026, 12, 24), QTime(12, 0), QTimeZone::utc());
    {
        KeysPanel empty(vault, ledger, [] { return QString(); }, nullptr, [&] { return after; });
        empty.refresh();
        QVERIFY2(empty.summaryText().contains("The key ring is empty and governs no sends.") && empty.summaryText().contains(studio),
                 qPrintable(empty.summaryText()));
        QVERIFY(!empty.summaryText().contains("stops at"));
    }
    QString clip = kOld;
    {
        KeysPanel panel(vault, ledger, [&] { return clip; }, nullptr, [&] { return after; });
        type(panel, "keysLabel", "k1");
        press(panel, "keysAdd");
        clip = kNew;
        type(panel, "keysLabel", "k2");
        press(panel, "keysAdd");
    }
    QCOMPARE(store->writes, 2);
    const QByteArray ledgerBytes = bytesOf(ledger);
    const auto items = store->items;
    QString shown;
    for (int open = 0; open < 2; ++open) {  // close and open again: the same text, nothing changed
        KeysPanel past(vault, ledger, [] { return QString(); }, nullptr, [&] { return after; });
        past.refresh();
        const QString t = past.summaryText();
        QVERIFY2(t.startsWith("Key ring (for the lanes that use it): combined cap") && t.contains("Active key: k1.") &&
                     t.contains(QStringLiteral("Paid dispatch through the ring stopped since %1.").arg(QString::fromLatin1(ai::kKeyRingHardStopText))) &&
                     t.endsWith(studio),
                 qPrintable(t));
        QVERIFY2(!t.contains("Paid dispatch stops at") && !t.contains("stops at"), qPrintable(t));
        if (open == 1) QCOMPARE(t, shown);
        shown = t;
    }
    KeysPanel coming(vault, ledger, [] { return QString(); }, nullptr, [&] { return before; });
    coming.refresh();
    QVERIFY2(coming.summaryText().contains(QStringLiteral("Paid dispatch through the ring stops at %1.").arg(QString::fromLatin1(ai::kKeyRingHardStopText))) &&
                 coming.summaryText().endsWith(studio),
             qPrintable(coming.summaryText()));
    QCOMPARE(bytesOf(ledger), ledgerBytes);
    QVERIFY(store->items == items);
    QCOMPARE(store->writes, 2);

    // A damaged record: the window says so, and which key and budget the studio's own sends use is still true.
    const QString damaged = d.filePath("damaged-ledger.json");
    QFile f(damaged);
    QVERIFY(f.open(QIODevice::WriteOnly) && f.write("{\"keys\":") > 0);
    f.close();
    const QByteArray damagedBytes = bytesOf(damaged);
    KeysPanel unreadable(vault, damaged, [] { return QString(); }, nullptr, [&] { return after; });
    unreadable.refresh();
    const QString u = unreadable.summaryText();
    QVERIFY2(u.startsWith("The key-ring ledger cannot be read (") && u.contains("); nothing was changed. ") && u.endsWith(studio), qPrintable(u));
    QCOMPARE(bytesOf(damaged), damagedBytes);
}

// US2: a wrong value stored by an older version is named before a request, on each of the three places that speak of it.
void ClaudeKeyRoutesCheck::storedValueIsNamed() {
    QTemporaryDir d;
    auto store = std::make_shared<CountingStore>();
    {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        qt::ProviderSettings p;
        p.provider = qt::ProviderChoice::Claude;
        p.claudeModel = "claude-opus-mock-8";
        qt::saveProviderSettings(s, p);
        qt::NetworkSettings n;
        n.mode = qt::NetworkMode::ApprovedRemote;
        n.allowlist = {qt::AllowlistEntry{"api.anthropic.com", 443, "Anthropic", true}};  // else the gate stops there first
        qt::saveNetworkSettings(s, n);
    }
    store->items[kTarget] = kOld;
    MainWindow w(opts(d, store, "studio2"));
    auto& m = *w.models();
    StudioAiConnection* conn = findStudioAiConnection(&w);
    QVERIFY(conn);
    QVERIFY2(conn->peek(qt::ProviderEntryPoint::StudioComposeClaude).provider, qPrintable(conn->peek(qt::ProviderEntryPoint::StudioComposeClaude).unavailable));
    QVERIFY(!m.providerGateReason().contains("key"));
    for (const auto& v : kWrongClaudeKeys) {
        store->items[kTarget] = QString::fromLatin1(v.value);
        m.setBatchOptIn(false);  // refreshes the panel
        conn->configurationChanged();  // as after a start: a chain built before is not used again
        AiSettingsDeps deps;
        deps.store = store;
        deps.settingsFile = d.filePath("settings.ini");
        AiSettingsPage page(deps);
        const QString state = label(page, "aiKeyState"), status = label(m, "apiKeyStatus"), gate = m.providerGateReason();
        const auto route = conn->peek(qt::ProviderEntryPoint::StudioComposeClaude);
        QVERIFY2(state.contains("not a usable Claude key") && state.contains("Replace or remove"), qPrintable(state));
        QVERIFY(page.findChild<QPushButton*>("aiKeyReplace")->isEnabled() && page.findChild<QPushButton*>("aiKeyRemove")->isEnabled());
        QVERIFY2(status.contains("not a usable Claude key") && saysWhy(status, v), qPrintable(status));
        QVERIFY2(gate.contains("not a usable Claude key") && saysWhy(gate, v), qPrintable(gate));
        QVERIFY2(!route.provider && route.unavailable.contains("not a usable Claude key") && saysWhy(route.unavailable, v), qPrintable(route.unavailable));
        for (const QString& text : {state, status, gate, route.unavailable}) QVERIFY2(!mgtest::holdsPartOf(text.toStdString(), v.value), qPrintable(text));
    }
    // MG-4855 (Z-10): the store can't be read: every place says so, and none says that no key is stored or asks for one.
    store->items[kTarget] = kOld;
    store->unreadable = true;
    m.setBatchOptIn(false);
    conn->configurationChanged();
    {
        AiSettingsDeps deps;
        deps.store = store;
        deps.settingsFile = d.filePath("settings.ini");
        AiSettingsPage page(deps);
        for (const QString& text : {label(page, "aiKeyState"), label(m, "apiKeyStatus"), m.providerGateReason(),
                                    conn->peek(qt::ProviderEntryPoint::StudioComposeClaude).unavailable}) {
            QVERIFY2(text.contains("key store can't be read right now"), qPrintable(text));
            QVERIFY2(!text.contains("No API key") && !text.contains("No Claude key") && !text.contains("no Claude key") && !text.contains("paste") && !text.contains("connect Claude"), qPrintable(text));
        }
        // The same line after a removal that failed (for MG-4823): the key may still be there, and it is.
        const QString said = page.removeKey(), line = label(page, "aiKeyState");
        QVERIFY2(said.startsWith("The key could not be removed"), qPrintable(said));
        QVERIFY2(line.contains("key store can't be read right now") && !line.contains("No Claude key is stored"), qPrintable(line));
        QCOMPARE(store->items[kTarget], QString(kOld));
        // The store deleted nothing and can't say what it holds: the text claims neither a key nor none.
        store->deletesNothing = true;
        const QString unknown = page.removeKey();
        QVERIFY2(unknown.startsWith("Nothing was removed: this computer's key store can't be read right now, so it is not known whether a Claude key is stored"), qPrintable(unknown));
        store->deletesNothing = false;
    }
    store->unreadable = false;
    store->items.clear();
    m.setBatchOptIn(false);
    conn->configurationChanged();
    QVERIFY(label(m, "apiKeyStatus").contains("No API key stored"));
    QVERIFY(conn->peek(qt::ProviderEntryPoint::StudioComposeClaude).unavailable.contains("no Claude key is stored"));
    QCOMPARE(store->writes, 0);
}

MG_QTEST_MAIN(claude_key_routes_check, ClaudeKeyRoutesCheck)
#include "claude_key_routes_check.moc"
