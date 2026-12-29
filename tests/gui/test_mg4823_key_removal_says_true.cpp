// MG-4823: after "Remove key" the AI settings page never says that Claude is off while a chosen key file, the stored key or
// Claude Code still works, and "Stop using the key file" is offered. The person's way through the studio window offscreen
// (tests/support/studio_accounts.h). Invented keys, a MOCK adapter; nothing reaches a provider.
#include "mg_test_main.h"
#include <QLabel>
#include <QPushButton>
#include <QtTest>

#include "../support/studio_accounts.h"
#include "ai_connection_wiring.h"
#include "ai_settings_page.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/local_detect.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
AiSettingsPage* aiSettings(StudioWindow& s) {
    auto* wiring = s.w->findChild<AiConnectionWiring*>("aiConnectionWiring");
    if (!wiring) return nullptr;
    wiring->setDetectRunner([](const qt::LocalDetectOptions&, const std::atomic<bool>&) { return qt::LocalDetectResult{}; });  // looks for no server
    return wiring->openAiSettings();
}
QString label(QWidget* page, const char* name) { return page->findChild<QLabel*>(QLatin1String(name))->text(); }
QString press(QWidget* page, const char* button) {
    page->findChild<QPushButton*>(QLatin1String(button))->click();
    return label(page, "aiKeyStatus");
}
bool stopOffered(QWidget* page) { return !page->findChild<QPushButton*>("aiKeyFileStop")->isHidden(); }
Start withFile(const QString& chosen) {
    Start s;
    s.file = KeyFile::TwoAccounts;
    s.chosen = chosen;
    return s;
}
// Every way of the window that sends to the Claude API.
void tryToSend(StudioWindow& s) {
    s.compose();
    s.runSession();
    if (QTest::currentTestFailed()) return;
    s.w->providerStudio()->findChild<QPushButton*>("studioCheck")->click();
}
// Every request carried this owner's key. Before the send the person reads that at most one more request follows an answer that can't be used.
bool onlyOwner(const QStringList& owners, const QString& owner) {
    return !owners.isEmpty() && owners.size() <= 2 && owners.count(owner) == owners.size();
}
const QString kOff = QStringLiteral("Claude stays off until you add a key.");
}  // namespace

class TestMg4823KeyRemovalSaysTrue : public QObject {
    Q_OBJECT
private slots:
    void removedKeyNamesTheKeyFile_data();
    void removedKeyNamesTheKeyFile();
    void stoppedFileNamesTheStoredKey();
    void withoutAFileTheTextIsAsBefore();
    void loadedFileThatIsNotUsed();
    void oldMessageGoesWhenAFileIsChosen();
    void claudeCodeStaysOn();
};

// The two steps. After the first the file's key is still used, and the page says so; after the second no request leaves.
// Planted faults: 4823-file-ignored, 4823-stop-keeps-the-file.
void TestMg4823KeyRemovalSaysTrue::removedKeyNamesTheKeyFile_data() {
    QTest::addColumn<QString>("chosen");
    QTest::addColumn<QString>("used");
    QTest::newRow("an account of the file") << kBob << kBob;
    QTest::newRow("the first account, none picked") << QString() << kAna;
}
void TestMg4823KeyRemovalSaysTrue::removedKeyNamesTheKeyFile() {
    QFETCH(QString, chosen);
    QFETCH(QString, used);
    StudioWindow s;
    s.open(withFile(chosen));
    if (QTest::currentTestFailed()) return;
    AiSettingsPage* page = aiSettings(s);
    QVERIFY(page);
    QCOMPARE(press(page, "aiKeyRemove"),
             QString("The key was deleted from memory (test). Claude can still use the key file you chose: my-accounts.txt."));
    QVERIFY(s.keys->items.empty());
    QCOMPARE(label(page, "aiKeyState"), QString("No Claude key is stored. Claude can still use the key file you chose: my-accounts.txt."));
    QVERIFY(stopOffered(page));
    s.compose();
    QVERIFY2(onlyOwner(s.requests.list(), used), qPrintable("sent with the key of: " + s.requests.list().join(", ")));  // the sentence is true

    s.requests.owners.clear();
    QCOMPARE(press(page, "aiKeyFileStop"),
             QString("MidiGenesis no longer uses the key file my-accounts.txt. The file itself was not deleted. " + kOff));
    QCOMPARE(label(page, "aiKeyState"), QString("No Claude key is stored. " + kOff));
    QVERIFY(!stopOffered(page));
    QVERIFY(QFile::exists(s.keyFile()));
    QVERIFY(s.stored().keyFilePath.isEmpty() && s.stored().selectedAccount.isEmpty());
    tryToSend(s);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.requests.list().isEmpty(), qPrintable("sent with the key of: " + s.requests.list().join(", ")));
}

// Only the file is stopped: the stored key is used from then on, and the page says so.
void TestMg4823KeyRemovalSaysTrue::stoppedFileNamesTheStoredKey() {
    StudioWindow s;
    s.open(withFile(kBob));
    if (QTest::currentTestFailed()) return;
    AiSettingsPage* page = aiSettings(s);
    QVERIFY(page && stopOffered(page));
    const QString said = press(page, "aiKeyFileStop");
    QVERIFY2(said.endsWith("Claude can still use the key stored in memory (test)."), qPrintable(said));
    s.compose();
    QVERIFY2(onlyOwner(s.requests.list(), kStored), qPrintable("sent with the key of: " + s.requests.list().join(", ")));
}

// Control: no key file, so "off" is true.
void TestMg4823KeyRemovalSaysTrue::withoutAFileTheTextIsAsBefore() {
    StudioWindow s;
    s.open(Start{});
    if (QTest::currentTestFailed()) return;
    AiSettingsPage* page = aiSettings(s);
    QVERIFY(page && !stopOffered(page));
    QCOMPARE(press(page, "aiKeyRemove"), QString("The key was deleted from memory (test). " + kOff));
    tryToSend(s);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.requests.list().isEmpty(), qPrintable(s.requests.list().join(", ")));
}

// The stored key is the choice although a file is loaded: its accounts are not used instead, so "off" is true.
void TestMg4823KeyRemovalSaysTrue::loadedFileThatIsNotUsed() {
    StudioWindow s;
    s.open(withFile(kCredentialManager));
    if (QTest::currentTestFailed()) return;
    AiSettingsPage* page = aiSettings(s);
    QVERIFY(page && !stopOffered(page));
    QCOMPARE(press(page, "aiKeyRemove"), QString("The key was deleted from memory (test). " + kOff));
    tryToSend(s);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.requests.list().isEmpty(), qPrintable(s.requests.list().join(", ")));
}

// "Claude stays off" does not stay on the page after a key file is chosen in the Models panel.
// Planted fault: 4823-old-message-stays.
void TestMg4823KeyRemovalSaysTrue::oldMessageGoesWhenAFileIsChosen() {
    StudioWindow s;
    s.open(withFile(kBob));
    if (QTest::currentTestFailed()) return;
    AiSettingsPage* page = aiSettings(s);
    QVERIFY(page);
    press(page, "aiKeyFileStop");
    QVERIFY(press(page, "aiKeyRemove").contains(kOff));
    QVERIFY(s.w->models()->loadKeyFile(s.keyFile()));
    QVERIFY2(!label(page, "aiKeyStatus").contains(kOff) && !label(page, "aiKeyState").contains(kOff), qPrintable(label(page, "aiKeyState")));
    QVERIFY(stopOffered(page));
}

// Claude Code needs no key: the page does not say that Claude is off while it is switched on. Without a consent it says that
// Claude Code asks first; after a withdrawn consent too. Planted faults: 4823-claude-code-forgotten, 4823-consent-not-looked-at.
void TestMg4823KeyRemovalSaysTrue::claudeCodeStaysOn() {
    QTemporaryDir dir;
    AiSettingsDeps deps;
    auto keys = std::make_shared<AccountStore>();
    keys->items[QString::fromLatin1(qt::kClaudeCredentialTarget)] = keyOf(kStored);
    deps.store = keys;
    deps.settingsFile = dir.filePath("settings.ini");
    deps.detectOnOpen = false;
    deps.cliRoute = std::make_shared<qt::CliStudioRoute>(dir.filePath("cli-route.json"), dir.path());
    qt::CliProgram none;  // a program that does not exist is given, so none is looked for; nothing here starts it
    none.program = dir.filePath("no-such-program");
    deps.cliRoute->setProgram(none);
    QVERIFY(deps.cliRoute->choose(true).ok());
    AiSettingsPage page(deps);
    const QString api = QStringLiteral("The Claude API stays off until you add a key. Claude Code (subscription) ");
    const QString asks = api + "stays available, and asks before the first call.", on = api + "can still be used.";
    QCOMPARE(press(&page, "aiKeyRemove"), QString("The key was deleted from memory (test). " + asks));
    QVERIFY(deps.cliRoute->recordConsent("song-1").ok());
    QCOMPARE(press(&page, "aiKeyRemove"), QString("No key was stored; nothing to remove. " + on));
    QVERIFY(deps.cliRoute->withdrawAllConsent().ok());
    QCOMPARE(press(&page, "aiKeyRemove"), QString("No key was stored; nothing to remove. " + asks));
}

MG_QTEST_MAIN(test_mg4823_key_removal_says_true, TestMg4823KeyRemovalSaysTrue)
#include "test_mg4823_key_removal_says_true.moc"
