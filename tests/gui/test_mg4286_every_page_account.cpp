// MG-4286: every page uses the Claude account the person chose, or refuses by name.
// The person's way through the studio window offscreen (tests/support/studio_accounts.h): Generate > Compose, the Composer
// session, the Provider studio's status check and batch, the status bar's Retry and AI settings > Replace key. The chosen
// account's key file is missing (or does not hold the account) while another account's key is stored. Invented keys, a MOCK
// adapter, a scripted model list and a stand-in server on 127.0.0.1; nothing reaches a provider.
#include "mg_test_main.h"
#include <QDirIterator>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QToolButton>
#include <QtTest>

#include "../support/studio_accounts.h"
#include "accessible_alerts.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_settings_page.h"
#include "connection_status_indicator.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/qt/local_detect.h"
#include "settings_window.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
// Three ways a chosen account cannot be used. In each of them another account's key is at hand.
void unusableChoices() {
    QTest::addColumn<bool>("fileThere");
    QTest::addColumn<QString>("chosen");
    QTest::addColumn<QString>("who");
    QTest::addColumn<QString>("why");
    QTest::newRow("file missing, account picked") << false << kBob << kBob << "does not exist";
    QTest::newRow("file missing, no account picked") << false << QString() << "first account" << "does not exist";
    QTest::newRow("account not in the file") << true << "carol@example.com" << "carol@example.com" << "not in the key file";
}
struct Choice {
    Start start;
    QString who;
    QByteArray why;
};
Choice fetchChoice() {
    QFETCH(bool, fileThere);
    QFETCH(QString, chosen);
    QFETCH(QString, who);
    QFETCH(QString, why);
    Start s;
    s.file = fileThere ? KeyFile::TwoAccounts : KeyFile::Missing;
    s.chosen = chosen;
    return {s, who, why.toLatin1()};
}
Start twoAccounts(const QString& chosen) {
    Start s;
    s.file = KeyFile::TwoAccounts;
    s.chosen = chosen;
    return s;
}
// Every request carried this owner's key, and there was at least one.
bool onlyOwner(const QStringList& owners, const QString& owner) { return !owners.isEmpty() && owners.count(owner) == owners.size(); }

QString press(StudioWindow& s, const char* button, const char* label) {
    auto* studio = s.w->providerStudio();
    studio->findChild<QPushButton*>(QLatin1String(button))->click();
    return studio->findChild<QLabel*>(QLatin1String(label))->text();
}
// Whose key each request to the stand-in server carried.
QStringList ownersAt(const MockHttpServer& server) {
    QStringList out;
    for (const QByteArray& r : server.requests) out << ownerIn(QString::fromLatin1(r));
    return out;
}

struct ModelList : ai::ClaudeModelsPort {  // scripted MOCK of the model list; notes whose key asked
    explicit ModelList(std::shared_ptr<MockRequests> r) : asked(std::move(r)) {}
    ai::ModelsPageResponse fetchPage(const std::string& key, const std::string&, const std::atomic<bool>&) override {
        {
            std::lock_guard<std::mutex> l(asked->m);
            asked->owners << ownerIn(QString::fromStdString(key));
        }
        return {ai::ProviderFailure{},
                R"({"data":[{"id":"claude-test-model","display_name":"Claude Test Model","created_at":"2026-11-20T00:00:00Z","line":"opus",)"
                R"("lifecycle":"active","max_input_tokens":200000,"max_tokens":64000}],"has_more":false,"last_id":null})"};
    }
    bool isMock() const override { return true; }
    std::shared_ptr<MockRequests> asked;
};
// After a failed request: a press on Retry in the status bar. Returns whose keys asked for the model list; every
// announcement of the check is appended to `said`.
QStringList pressRetry(StudioWindow& s, QString* said) {
    auto asked = std::make_shared<MockRequests>();
    auto* conn = findStudioAiConnection(s.w.get());
    auto* wiring = s.w->findChild<AiConnectionWiring*>("aiConnectionWiring");
    if (!conn || !wiring) return {QStringLiteral("no window")};
    conn->setModelsPortFactory([asked] { return std::make_shared<ModelList>(asked); });
    conn->noteClaudeAccepted();
    qt::ChainOutcome lost;
    lost.kind = ai::ProviderKind::Claude;
    lost.model = kStudioModel;
    lost.finished = true;
    lost.failure = ai::makeFailure(ai::FailureKind::Network, "net.unreachable", "scripted");
    wiring->apply(lost);
    const auto before = s.w->alertCenter()->history().size();
    wiring->indicator()->retryButton()->click();
    (void)QTest::qWaitFor([&] { return !wiring->indicator()->text().contains("connecting"); }, 20000);
    const auto& all = s.w->alertCenter()->history();
    for (std::size_t i = before; i < all.size(); ++i) *said += all[i].text + "\n";
    return asked->list();
}

AiSettingsPage* aiSettings(StudioWindow& s) {
    auto* wiring = s.w->findChild<AiConnectionWiring*>("aiConnectionWiring");
    if (!wiring) return nullptr;
    wiring->setDetectRunner([](const qt::LocalDetectOptions&, const std::atomic<bool>&) { return qt::LocalDetectResult{}; });  // looks for no server
    return wiring->openAiSettings();
}
QString replaceKey(AiSettingsPage& page, const QString& key) {
    page.findChild<QLineEdit*>("aiKeyInput")->setText(key);
    page.findChild<QPushButton*>("aiKeyReplace")->click();
    return page.findChild<QLabel*>("aiKeyStatus")->text();
}

// The classic window gives its AI settings page neither a key store nor a search for a local model, so the page takes the
// computer's own. Here the store is the test's double, and the page is not told that it is shown: that would start the search.
class ClassicPage : public QObject {
public:
    explicit ClassicPage(std::shared_ptr<AccountStore> keys) {
        qt::setPlatformCredentialStoreForTests([keys] { return keys; });
        qApp->installEventFilter(this);
    }
    ~ClassicPage() override { qt::setPlatformCredentialStoreForTests({}); }
    bool eventFilter(QObject* o, QEvent* e) override {
        return e->type() == QEvent::Show && qobject_cast<AiSettingsPage*>(o) != nullptr;
    }
};
}  // namespace

class TestMg4286EveryPageAccount : public QObject {
    Q_OBJECT
private slots:
    void composeRefused_data() { unusableChoices(); }
    void composeRefused();
    void sessionRefused_data() { unusableChoices(); }
    void sessionRefused();
    void statusCheckRefused_data() { unusableChoices(); }
    void statusCheckRefused();
    void batchRefused_data() { unusableChoices(); }
    void batchRefused();
    void batchResultsRefused();
    void stopUsesTheStartingAccount();
    void resultsUseTheStartingAccount();
    void startingAccountSurvivesARestart();
    void goneAccountContactsNobody();
    void unknownAccountIsNamed();
    void songFolderHoldsNoAccount();
    void retryRefused_data() { unusableChoices(); }
    void retryRefused();
    void retryUsesChosenAccount();
    void removedStoredKeyRefused();
    void rejectedAccountsRefused();
    void replacedKeyIsUsed();
    void replaceKeepsOtherSettings();
    void classicWindowReadsAgain();
    void chosenAccountUsed();
};

// Generate > Compose: no request with another account's key, and the dialog says why no model can plan.
void TestMg4286EveryPageAccount::composeRefused() {
    const Choice c = fetchChoice();
    StudioWindow s;
    s.open(c.start);
    if (QTest::currentTestFailed()) return;
    const QString said = s.compose();
    QVERIFY2(s.requests.list().isEmpty(), qPrintable("billed: " + s.requests.list().join(", ")));
    s.saysRefusal(said, c.who, c.why.constData());
}

// Composer session: the run is offline, and the notice says why.
void TestMg4286EveryPageAccount::sessionRefused() {
    const Choice c = fetchChoice();
    StudioWindow s;
    s.open(c.start);
    if (QTest::currentTestFailed()) return;
    s.runSession();
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.requests.list().isEmpty(), qPrintable("billed: " + s.requests.list().join(", ")));
    s.saysRefusal(s.w->composerSession()->service()->providerNotice(), c.who, c.why.constData());
}

// Provider studio > Check status.
void TestMg4286EveryPageAccount::statusCheckRefused() {
    const Choice c = fetchChoice();
    StudioWindow s;
    s.open(c.start);
    if (QTest::currentTestFailed()) return;
    const QString said = press(s, "studioCheck", "studioLastCheck");
    QVERIFY2(s.requests.list().isEmpty(), qPrintable("billed: " + s.requests.list().join(", ")));
    s.saysRefusal(said, c.who, c.why.constData());
    // The panel does not name the stored key as the active one either.
    const QString account = s.w->providerStudio()->credentialText();
    QVERIFY2(!account.contains("Active key") && !account.contains("Active account"), qPrintable(account));
    const QString models = s.w->models()->findChild<QLabel*>("activeAccount")->text();
    QVERIFY2(models.contains("Active key: none") && models.contains("no other key"), qPrintable(models));
}

// Provider studio > batch: no offer and nothing sent.
void TestMg4286EveryPageAccount::batchRefused() {
    const Choice c = fetchChoice();
    StudioWindow s;
    s.server.body = R"({"id":"msgbatch_T1","type":"message_batch","processing_status":"in_progress","results_url":null})";
    s.open(c.start);
    if (QTest::currentTestFailed()) return;
    s.w->providerStudio()->setBatchSave([](const ai::BatchRecord&) { return okStatus(); });
    const QString said = press(s, "studioBatchOffer", "studioBatchNote");
    if (s.w->providerStudio()->findChild<QPushButton*>("studioBatchSend")->isEnabled()) press(s, "studioBatchSend", "studioBatchNote");
    QVERIFY2(s.server.requests.isEmpty(), qPrintable("billed: " + ownersAt(s.server).join(", ")));
    s.saysRefusal(said, c.who, c.why.constData());
}

// A batch sent with the chosen account: once that account is gone, its results are not asked for with another key.
void TestMg4286EveryPageAccount::batchResultsRefused() {
    StudioWindow s;
    s.server.body = R"({"id":"msgbatch_T1","type":"message_batch","processing_status":"in_progress","results_url":null})";
    s.open(twoAccounts(kBob));
    if (QTest::currentTestFailed()) return;
    s.w->providerStudio()->setBatchSave([](const ai::BatchRecord&) { return okStatus(); });
    press(s, "studioBatchOffer", "studioBatchNote");
    const QString sent = press(s, "studioBatchSend", "studioBatchNote");
    QVERIFY2(sent.contains("Sent once"), qPrintable(sent));
    QCOMPARE(ownersAt(s.server), QStringList{kBob});
    QFile file(s.keyFile());
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray accounts = file.readAll();
    file.close();
    QVERIFY(file.remove());
    press(s, "studioCheck", "studioLastCheck");  // the loaded accounts stay usable until the file is loaded again
    QCOMPARE(s.requests.list(), QStringList{kBob});
    (void)s.w->models()->reloadKeyFile();
    for (const char* button : {"studioBatchCollect", "studioBatchStop"}) {
        const QString said = press(s, button, "studioBatchNote");
        QVERIFY2(s.server.requests.size() == 1, qPrintable("asked with the keys of: " + ownersAt(s.server).join(", ")));
        QVERIFY2(said.contains("stays open"), qPrintable(said));
        s.saysRefusal(said, kBob, "does not exist");
        if (QTest::currentTestFailed()) return;
    }
    QVERIFY(file.open(QIODevice::WriteOnly) && file.write(accounts) == accounts.size());  // the file is back: so is the batch
    file.close();
    QVERIFY(s.w->models()->reloadKeyFile());
    press(s, "studioBatchCollect", "studioBatchNote");
    QVERIFY2(onlyOwner(ownersAt(s.server), kBob) && s.server.requests.size() == 2, qPrintable(ownersAt(s.server).join(", ")));
}

// MG-4316: Stop and Get results use the account that sent the batch, whatever is chosen meanwhile.
namespace {
QByteArray batchText(const char* name, const char* status) {
    return QByteArray(R"({"id":")") + name + R"(","type":"message_batch","processing_status":")" + status + R"(","results_url":null})";
}
QString sendBatch(StudioWindow& s, const char* name) {
    s.server.body = batchText(name, "in_progress");
    press(s, "studioBatchOffer", "studioBatchNote");
    return press(s, "studioBatchSend", "studioBatchNote");
}
// Whose key each request about this batch carried.
QStringList ownersOf(const MockHttpServer& server, const char* name) {
    QStringList out;
    for (const QByteArray& r : server.requests)
        if (r.left(r.indexOf('\n')).contains(name)) out << ownerIn(QString::fromLatin1(r));
    return out;
}
// Bob's batch is with the provider, and Ana is chosen now.
void bobsBatch(StudioWindow& s) {
    s.open(twoAccounts(kBob));
    if (QTest::currentTestFailed()) return;
    const QString sent = sendBatch(s, "msgbatch_T1");
    QVERIFY2(sent.contains("Sent once"), qPrintable(sent));
    QVERIFY(s.w->models()->switchAccount(kAna));
    s.server.requests.clear();
}
}  // namespace

void TestMg4286EveryPageAccount::stopUsesTheStartingAccount() {
    StudioWindow s;
    bobsBatch(s);
    if (QTest::currentTestFailed()) return;
    s.server.script = {{200, "OK", batchText("msgbatch_T1", "canceling"), {}}, {200, "OK", batchText("msgbatch_T1", "canceling"), {}}};
    QString said = press(s, "studioBatchStop", "studioBatchNote");
    QVERIFY2(said.contains("accepted the stop") && !said.contains("not known which account"), qPrintable(said));
    QCOMPARE(ownersAt(s.server), (QStringList{kBob, kBob}));
    QCOMPARE(s.w->models()->activeAccountEmail(), kAna);  // the person's choice stays
    // A second batch, sent with the account chosen now: one press asks for each with its own account.
    QVERIFY2(sendBatch(s, "msgbatch_T2").contains("Sent once"), "the second batch");
    s.server.requests.clear();
    s.server.script = {{200, "OK", batchText("msgbatch_T1", "canceling"), {}}, {200, "OK", batchText("msgbatch_T1", "canceling"), {}},
                       {200, "OK", batchText("msgbatch_T2", "canceling"), {}}, {200, "OK", batchText("msgbatch_T2", "canceling"), {}}};
    said = press(s, "studioBatchStop", "studioBatchNote");
    QCOMPARE(ownersOf(s.server, "msgbatch_T1"), (QStringList{kBob, kBob}));
    QCOMPARE(ownersOf(s.server, "msgbatch_T2"), (QStringList{kAna, kAna}));
    QVERIFY(!said.contains(keyOf(kAna)) && !said.contains(keyOf(kBob)));
}

void TestMg4286EveryPageAccount::resultsUseTheStartingAccount() {
    StudioWindow s;
    bobsBatch(s);
    if (QTest::currentTestFailed()) return;
    press(s, "studioBatchCollect", "studioBatchNote");
    QCOMPARE(ownersAt(s.server), QStringList{kBob});
    QCOMPARE(s.w->models()->activeAccountEmail(), kAna);
}

void TestMg4286EveryPageAccount::startingAccountSurvivesARestart() {
    StudioWindow s;
    bobsBatch(s);
    if (QTest::currentTestFailed()) return;
    s.w.reset();
    s.open(twoAccounts(kAna));
    if (QTest::currentTestFailed()) return;
    const QString said = press(s, "studioBatchCollect", "studioBatchNote");
    QVERIFY2(ownersAt(s.server) == QStringList{kBob} && !said.contains("not known which account"), qPrintable(ownersAt(s.server).join(", ") + ": " + said));
}

// The account is no longer in the key file. Another account is chosen and a third key is stored: neither is used.
void TestMg4286EveryPageAccount::goneAccountContactsNobody() {
    StudioWindow s;
    bobsBatch(s);
    if (QTest::currentTestFailed()) return;
    QFile file(s.keyFile());
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write((kAna + "\n" + keyOf(kAna) + "\n").toLatin1());
    file.close();
    QVERIFY(s.w->models()->reloadKeyFile());
    for (const char* button : {"studioBatchStop", "studioBatchCollect"}) {
        const QString said = press(s, button, "studioBatchNote");
        QVERIFY2(s.server.requests.isEmpty(), qPrintable("asked with the keys of: " + ownersAt(s.server).join(", ")));
        QVERIFY2(said.contains("it was sent with " + kBob) && said.contains("Nothing was contacted") && said.contains("stays open"), qPrintable(said));
        s.saysRefusal(said, kBob, "not in the key file");
        if (QTest::currentTestFailed()) return;
        QVERIFY(s.w->providerStudio()->findChild<QPushButton*>(button)->isEnabled());
    }
}

// A batch from before this version, or from another computer: the page names the account it used.
void TestMg4286EveryPageAccount::unknownAccountIsNamed() {
    StudioWindow s;
    bobsBatch(s);
    if (QTest::currentTestFailed()) return;
    s.w.reset();
    {
        QSettings kept(s.ini(), QSettings::IniFormat);
        kept.beginGroup("batches/accounts");
        QCOMPARE(kept.childKeys().size(), 1);
        kept.remove("");
        kept.endGroup();
        kept.sync();
    }
    s.open(twoAccounts(kAna));
    if (QTest::currentTestFailed()) return;
    const QByteArray unknown = R"({"type":"error","error":{"type":"not_found_error","message":"no such batch"}})";
    s.server.script = {{404, "Not Found", unknown, {}}, {404, "Not Found", unknown, {}}};
    const QString said = press(s, "studioBatchStop", "studioBatchNote");
    QCOMPARE(ownersAt(s.server), (QStringList{kAna, kAna}));
    QVERIFY2(said.contains("not known which account sent this batch; " + kAna + " was used") && said.contains("may belong to another account") &&
                 said.contains("stays open"), qPrintable(said));
}

// The account's name stays on this computer: neither it nor a key is in the song's folder, and no key is in the settings.
void TestMg4286EveryPageAccount::songFolderHoldsNoAccount() {
    StudioWindow s;
    bobsBatch(s);
    if (QTest::currentTestFailed()) return;
    s.server.script = {{200, "OK", batchText("msgbatch_T1", "canceling"), {}}, {200, "OK", batchText("msgbatch_T1", "canceling"), {}}};
    press(s, "studioBatchStop", "studioBatchNote");
    s.w.reset();
    int records = 0;
    QDirIterator files(s.d.filePath("song.mgworkspace"), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (files.hasNext()) {
        QFile f(files.next());
        QVERIFY2(f.open(QIODevice::ReadOnly), qPrintable(f.fileName()));
        const QByteArray bytes = f.readAll();
        records += bytes.contains("msgbatch_T1") && f.fileName().endsWith(".json");
        for (const QString& who : {kAna, kBob, kStored}) {
            QVERIFY2(who == kStored || !bytes.contains(who.toUtf8()), qPrintable(f.fileName()));
            QVERIFY2(!bytes.contains(keyOf(who).toUtf8()), qPrintable(f.fileName()));
        }
    }
    QCOMPARE(records, 1);
    QFile settings(s.ini());
    QVERIFY(settings.open(QIODevice::ReadOnly));
    const QByteArray bytes = settings.readAll();
    for (const QString& who : {kAna, kBob, kStored}) QVERIFY(!bytes.contains(keyOf(who).toUtf8()));
}

// Retry in the status bar checks the chosen account, or says why it cannot.
void TestMg4286EveryPageAccount::retryRefused() {
    const Choice c = fetchChoice();
    StudioWindow s;
    s.open(c.start);
    if (QTest::currentTestFailed()) return;
    QString said;
    const QStringList asked = pressRetry(s, &said);
    QVERIFY2(asked.isEmpty(), qPrintable("asked with the key of: " + asked.join(", ")));
    s.saysRefusal(said, c.who, c.why.constData());
    if (QTest::currentTestFailed()) return;
    QVERIFY2(!said.contains("did not accept the key"), qPrintable(said));  // nobody asked Claude
}
void TestMg4286EveryPageAccount::retryUsesChosenAccount() {
    StudioWindow s;
    s.open(twoAccounts(kBob));
    if (QTest::currentTestFailed()) return;
    QString said;
    QCOMPARE(pressRetry(s, &said), QStringList{kBob});
    QVERIFY2(said.contains("AI connected"), qPrintable(said));
    QVERIFY(s.w->models()->switchAccount(kCredentialManager));  // the next Retry follows the new choice
    QCOMPARE(pressRetry(s, &said), QStringList{kStored});
}

// The Credential Manager key is the choice and is gone; the key file's accounts are not used instead.
void TestMg4286EveryPageAccount::removedStoredKeyRefused() {
    StudioWindow s;
    Start start = twoAccounts(kCredentialManager);
    start.storedKey = false;
    s.open(start);
    if (QTest::currentTestFailed()) return;
    const QString compose = s.compose();
    s.runSession();
    if (QTest::currentTestFailed()) return;
    const QString check = press(s, "studioCheck", "studioLastCheck");
    QVERIFY2(s.requests.list().isEmpty(), qPrintable("billed: " + s.requests.list().join(", ")));
    for (const QString& said : {compose, s.w->composerSession()->service()->providerNotice(), check})
        QVERIFY2(said.contains("no API key stored") && said.contains("no other key was used"), qPrintable(said));
    QString retry;
    QVERIFY(pressRetry(s, &retry).isEmpty());
    QVERIFY2(retry.contains("no Claude key is stored") && retry.contains("no other key was used"), qPrintable(retry));
    QVERIFY2(!retry.contains("did not accept the key"), qPrintable(retry));
}

// Control: Claude rejected both accounts of the file. Compose tried the second one and said so; then nothing more is sent.
void TestMg4286EveryPageAccount::rejectedAccountsRefused() {
    StudioWindow s;
    s.open(twoAccounts(kAna));
    if (QTest::currentTestFailed()) return;
    s.requests.rejectKeys = true;
    s.compose();
    QCOMPARE(s.requests.list(), (QStringList{kAna, kBob}));
    QVERIFY(s.w->models()->accountNotices().join(" ").contains(kBob));  // announced
    const QString said = s.compose();
    s.runSession();
    if (QTest::currentTestFailed()) return;
    press(s, "studioCheck", "studioLastCheck");
    QCOMPARE(s.requests.count(), 2);
    QVERIFY2(said.contains("every key-file account was rejected"), qPrintable(said));
}

// AI settings > Replace key while a key file is loaded: the page says which key is used from now on, and it is that one.
void TestMg4286EveryPageAccount::replacedKeyIsUsed() {
    StudioWindow s;
    s.server.body = R"({"id":"msgbatch_T1","type":"message_batch","processing_status":"in_progress","results_url":null})";
    s.open(twoAccounts(kBob));
    if (QTest::currentTestFailed()) return;
    AiSettingsPage* page = aiSettings(s);
    QVERIFY(page);
    // A refused or failed save changes nothing.
    QVERIFY(replaceKey(*page, "not a key").contains("not stored"));
    s.keys->refuseWrites = true;
    QVERIFY(replaceKey(*page, keyOf(kPasted)).contains("not stored"));
    s.keys->refuseWrites = false;
    QCOMPARE(s.stored().selectedAccount, kBob);
    // The person chose the other account in the Models panel while this page was open: another save here keeps that choice.
    QVERIFY(s.w->models()->switchAccount(kAna));
    (void)page->setPinnedModel(QString());
    QCOMPARE(s.stored().selectedAccount, kAna);
    QCOMPARE(s.w->models()->activeAccountEmail(), kAna);

    const QString said = replaceKey(*page, keyOf(kPasted));
    QVERIFY2(said.contains("from now on") && said.contains("my-accounts.txt"), qPrintable(said));
    QVERIFY(!said.contains("sk-ant") && !said.contains(s.d.path()));
    QCOMPARE(s.stored().selectedAccount, kCredentialManager);
    QCOMPARE(s.stored().keyFilePath, s.keyFile());  // the file stays loaded
    s.compose();
    s.runSession();
    if (QTest::currentTestFailed()) return;
    press(s, "studioCheck", "studioLastCheck");
    QVERIFY2(onlyOwner(s.requests.list(), kPasted), qPrintable("billed: " + s.requests.list().join(", ")));
    s.w->providerStudio()->setBatchSave([](const ai::BatchRecord&) { return okStatus(); });
    press(s, "studioBatchOffer", "studioBatchNote");
    press(s, "studioBatchSend", "studioBatchNote");
    QCOMPARE(ownersAt(s.server), QStringList{kPasted});
    QString retry;
    QCOMPARE(pressRetry(s, &retry), QStringList{kPasted});
}

// AI settings > Replace key after a change in the Models panel: only the account changes, the lower limit and the model stay.
void TestMg4286EveryPageAccount::replaceKeepsOtherSettings() {
    StudioWindow s;
    s.open(twoAccounts(kBob));
    if (QTest::currentTestFailed()) return;
    auto* limit = s.w->models()->findChild<QSpinBox*>("providerMaxRequests");
    QVERIFY(limit);
    limit->setValue(50);
    AiSettingsPage* page = aiSettings(s);  // reads the settings now and lives as long as the window
    QVERIFY(page);
    QCOMPARE(page->settings().limits.maxRequestsPerSession, 50);
    limit->setValue(3);
    QVERIFY(s.w->models()->setProviderModel(QStringLiteral("claude-other-model")));
    QCOMPARE(s.stored().limits.maxRequestsPerSession, 3);

    QVERIFY(replaceKey(*page, keyOf(kPasted)).contains("from now on"));
    QCOMPARE(s.stored().selectedAccount, kCredentialManager);
    QCOMPARE(s.stored().limits.maxRequestsPerSession, 3);
    QCOMPARE(s.stored().claudeModel, QStringLiteral("claude-other-model"));
    // The Models panel and this page go on with the same values.
    QCOMPARE(limit->value(), 3);
    QCOMPARE(s.w->models()->providerSettings().limits.maxRequestsPerSession, 3);
    QCOMPARE(page->settings().limits.maxRequestsPerSession, 3);
}

// The classic window (T011): Settings > AI has no status bar behind it, and a change there is used by the Models panel and by
// Generate > Compose at once, without a new start.
void TestMg4286EveryPageAccount::classicWindowReadsAgain() {
    StudioWindow s;
    const ClassicPage classic(s.keys);
    Start how = twoAccounts(kBob);
    how.shell = QStringLiteral("classic");
    s.open(how);
    if (QTest::currentTestFailed()) return;
    QVERIFY(!s.w->findChild<AiConnectionWiring*>("aiConnectionWiring"));  // this is the classic window
    QCOMPARE(s.w->models()->activeAccountEmail(), kBob);
    SettingsWindow* settings = settingsWindowFor(s.w.get());
    QVERIFY(settings && settings->openSection("ai"));
    auto* page = qobject_cast<AiSettingsPage*>(settings->page("aiSettings"));
    QVERIFY(page);

    (void)page->setPinnedModel(QStringLiteral("claude-other-model"));
    QCOMPARE(s.w->models()->providerSettings().claudePinnedModel, QStringLiteral("claude-other-model"));
    QCOMPARE(s.w->models()->activeAccountEmail(), kBob);  // another change keeps the chosen account
    (void)page->setPinnedModel(QString());
    QVERIFY(s.w->models()->providerSettings().claudePinnedModel.isEmpty());

    const QString said = replaceKey(*page, keyOf(kPasted));
    QVERIFY2(said.contains("from now on"), qPrintable(said));
    QCOMPARE(s.stored().selectedAccount, kCredentialManager);
    QCOMPARE(s.w->models()->providerSettings().selectedAccount, kCredentialManager);
    QVERIFY(s.w->models()->activeAccountEmail().isEmpty());
    s.compose();
    QVERIFY2(onlyOwner(s.requests.list(), kPasted), qPrintable("billed: " + s.requests.list().join(", ")));
    settings->close();
}

// Control: with a usable choice every page sends with that account's key, also after a switch.
void TestMg4286EveryPageAccount::chosenAccountUsed() {
    StudioWindow s;
    s.open(twoAccounts(kBob));
    if (QTest::currentTestFailed()) return;
    int questions = 0;
    s.w->models()->setAccountAsk([&questions](const QString&) { return ++questions > 0; });  // MG-5429: the person agrees to the new account
    for (const QString& who : {kBob, kAna, kStored}) {
        if (who != kBob) QVERIFY(s.w->models()->switchAccount(who == kStored ? kCredentialManager : who));
        s.requests.owners.clear();
        s.compose();
        const int composed = s.requests.count();
        s.runSession();
        if (QTest::currentTestFailed()) return;
        const int ran = s.requests.count();
        const QString check = press(s, "studioCheck", "studioLastCheck");
        QVERIFY2(check.contains("Reachable"), qPrintable(check));
        QVERIFY(composed > 0 && ran > composed && s.requests.count() > ran);  // each page sent
        QVERIFY2(onlyOwner(s.requests.list(), who), qPrintable(who + " chosen, billed: " + s.requests.list().join(", ")));
    }
    QCOMPARE(questions, 2);  // one for each switch
}

MG_QTEST_MAIN(test_mg4286_every_page_account, TestMg4286EveryPageAccount)
#include "test_mg4286_every_page_account.moc"
