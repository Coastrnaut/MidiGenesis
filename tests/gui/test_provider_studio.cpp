// MG-292 Provider studio (offscreen). Proves the acceptance "Qt offline/mock/provider workflows with no background
// network": Offline is the default, startup and idle make no transport attempt, host lookup or network object in any
// mode, every Local/Claude action asks for consent first (declined = nothing sent), credentials are shown masked
// only, accounts are never switched on usage limits, cost/transcript settings persist without secrets, and mock mode
// is labelled as a mock. Fake keys and example.com addresses only; the only server contacted is a 127.0.0.1 mock and
// its replies are never a real model result.
// MG-4173: transcripts past their time go at start, after a write and on a folder change; a lower retention asks first
// with the counts and deletes nothing when declined; files that are not studio transcripts stay and are named.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QComboBox>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QApplication>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QPlainTextEdit>
#include <QSettings>
#include <QSpinBox>
#include <QTimer>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>
#include <map>
#include <memory>

#include "../support/mock_http_server.h"
#include "document.h"
#include "mainwindow.h"
#include "provider_studio.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/transcripts.h"
#include "midigenesis/qt/transport_counters.h"

using namespace mg;
using namespace mg::gui;
using mgtest::MockHttpServer;
using Mode = ProviderStudio::Mode;
using Outcome = ProviderStudio::Outcome;

namespace {
const QString kKeyA = "sk-ant-api03-FAKEFAKEFAKE-studioaaaaaaaaaaaaaaa-SA11";
const QString kKeyB = "sk-ant-api03-FAKEFAKEFAKE-studiobbbbbbbbbbbbbbb-SB22";
const QString kCmKey = "test-key-not-real-0000-provider-studio";
const char* kTarget = "MidiGenesis/test-mg292-memory";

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
    f.write(("alice@example.com\n" + kKeyA + "\n\nbob@example.com\n" + kKeyB + "\n").toUtf8());
}
QByteArray claudeReply() {
    return R"({"id":"m","type":"message","role":"assistant","model":"test-model","content":[{"type":"text","text":"OK"}],"stop_reason":"end_turn","usage":{"input_tokens":3,"output_tokens":1}})";
}
QByteArray localReply() {
    return R"({"id":"c","object":"chat.completion","model":"test-model","choices":[{"index":0,"message":{"role":"assistant","content":"OK"},"finish_reason":"stop"}],"usage":{"prompt_tokens":3,"completion_tokens":1,"total_tokens":4}})";
}
void readyForClaude(ModelManager* m, const MockHttpServer& srv) {
    m->setProvider(qt::ProviderChoice::Claude);
    QVERIFY(m->setProviderModel("test-model"));
    m->setProviderEndpoint(QString("http://127.0.0.1:%1").arg(srv.port()));
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
}
void readyForLocal(ModelManager* m, const MockHttpServer& srv) {
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    m->setProvider(qt::ProviderChoice::LocalCompatible);
    QVERIFY(m->setProviderModel("test-model"));
    m->setProviderEndpoint(QString("http://127.0.0.1:%1/v1").arg(srv.port()));
}
bool sameCounters(const qt::TransportCounters& a, const qt::TransportCounters& b) {
    return a.attempts == b.attempts && a.hostLookups == b.hostLookups && a.networkObjects == b.networkObjects;
}
QString describe(const qt::TransportCounters& c) {
    return QString("attempts=%1 lookups=%2 objects=%3").arg(c.attempts).arg(c.hostLookups).arg(c.networkObjects);
}
// Every user-visible text of every widget below `root`.
QStringList visibleTexts(QWidget* root) {
    QStringList out;
    for (auto* l : root->findChildren<QLabel*>()) out << l->text() << l->toolTip();
    for (auto* e : root->findChildren<QLineEdit*>()) out << e->text() << e->placeholderText();
    for (auto* e : root->findChildren<QPlainTextEdit*>()) out << e->toPlainText();
    for (auto* c : root->findChildren<QComboBox*>())
        for (int i = 0; i < c->count(); ++i) out << c->itemText(i);
    for (auto* b : root->findChildren<QAbstractButton*>()) out << b->text() << b->toolTip();
    return out;
}
}  // namespace

class TestProviderStudio : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void offlineIsTheDefaultAndStartupIsSilent();
    void noNetworkInAnyModeIdleOrWhileEditing();
    void configuredProviderWithGrantStaysSilentAtStartup();
    void onlyTheTransportCreatesNetworkObjects();
    void claudeDeclinedConsentSendsNothing();
    void localDeclinedConsentSendsNothing();
    void allowedCheckSendsOneRequestAndReusesTheGrant();
    void revokeAsksAgain();
    void localAllowedCheckUsesTheLoopbackMock();
    void gateFailureNeitherPromptsNorSends();
    void credentialsAreMaskedAndSwitchIsManual();
    void usageLimitNeverSwitchesAccounts();
    void costAndTranscriptSettingsPersistWithoutSecrets();
    void transcriptsOffByDefaultAndRedactedWhenEnabled();
    void unwritableTranscriptLocationIsReportedNotFatal();
    void expiredTranscriptsGoAtStartAfterWriteAndOnFolderChange();  // MG-4173 US1
    void lowerRetentionAsksFirstAndDeclineKeepsAll();               // MG-4173 US2
    void unreadableRetentionDeletesNothing();                       // MG-4173 reader a44, fault 1
    void secondWindowReadsTheStoredSetting();                       // MG-4173 reader a44, fault 2
    void firstStartWithOldFilesAsksFirst();                         // MG-4173 lead ruling 3
    void unreadableTimeOfNoDeletesNothing();                        // MG-4173 lead ruling 4 (a44 gap)
    void hourlyCheckWaitsWhileTheRetentionBoxIsOpen();              // MG-4173 lead ruling 4 (a44 gap)
    void noUnderOffKeepsEveryEntry();                               // MG-4173 a44: a No under "off"
    void budgetFailsClosedWithoutApproval();
    void mockModeIsLabelledAndOffline();
    void noSentenceDeniesOtherSenders();  // MG-4342
    void controlsHaveAccessibleNames();
    void realCheckWaitsWhileSavingFails();  // MG-4707 FR-008
    void savingFailsDuringConsentSendsNothing();  // MG-4707 T027 (asked again after the last question)
    void noFolderRealCheckSendsNothing();         // MG-4707 T032 (ruling 369)
};

void TestProviderStudio::offlineIsTheDefaultAndStartupIsSilent() {
    const auto before = qt::transportCounters();
    QTemporaryDir d;
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    auto* ps = w.providerStudio();
    QVERIFY(ps);
    QCOMPARE(ps->mode(), Mode::Offline);
    QCOMPARE(w.models()->providerSettings().provider, qt::ProviderChoice::Offline);
    QVERIFY2(ps->statusText().contains("nothing is contacted"), qPrintable(ps->statusText()));
    QVERIFY(ps->lastCheckText().contains("not checked"));
    QTest::qWait(1200);  // idle
    const auto after = qt::transportCounters();
    QVERIFY2(sameCounters(before, after), qPrintable(describe(before) + " -> " + describe(after)));
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
}

// Offline and Mock are choices of this page. Claude Code and a batch from the command line can send all the same, so no sentence of
// the page says that nothing leaves the computer.
void TestProviderStudio::noSentenceDeniesOtherSenders() {
    QTemporaryDir d;
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* ps = w.providerStudio();
    for (Mode m : {Mode::Offline, Mode::Mock}) {
        ps->setMode(m);
        const QString said = ps->consentStateText();
        QVERIFY2(said.contains("does not cover Claude Code") && said.contains("both send to Anthropic"), qPrintable(said));
        for (auto* label : ps->findChildren<QLabel*>())
            QVERIFY2(!label->text().contains("leaves this computer"), qPrintable(label->text()));
    }
}

void TestProviderStudio::noNetworkInAnyModeIdleOrWhileEditing() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MainWindow w(opts(d, store));
    auto* ps = w.providerStudio();
    ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });  // never asked: no action
    const auto before = qt::transportCounters();
    for (Mode m : {Mode::Mock, Mode::Local, Mode::Claude, Mode::Offline, Mode::Claude}) {
        ps->setMode(m);
        QCOMPARE(ps->mode(), m);
        QVERIFY(ps->setPrices("test-model", "3", "15", "USD"));
        QVERIFY(ps->setBudget(10, 100000, 1.0));
        QVERIFY(ps->setTranscriptRetention(3));
        ps->setSharing(true, true);
        QVERIFY(w.models()->setProviderModel("test-model") || m == Mode::Offline || m == Mode::Mock);
        w.models()->setNetworkMode(qt::NetworkMode::LocalOnly);
        QVERIFY(w.models()->saveApiKey(kCmKey));
        ps->refresh();
        QTest::qWait(250);
    }
    QCOMPARE(ps->consentPrompts(), 0);
    const auto after = qt::transportCounters();
    QVERIFY2(sameCounters(before, after), qPrintable(describe(before) + " -> " + describe(after)));
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
}

void TestProviderStudio::configuredProviderWithGrantStaysSilentAtStartup() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    MockHttpServer srv;
    srv.body = claudeReply();
    {
        MainWindow w(opts(d, store));
        readyForClaude(w.models(), srv);
        QVERIFY(w.models()->saveApiKey(kCmKey));
        w.consentStore().grant(qt::consentRequestFor(w.models()->providerSettings()), qt::ConsentScope::Persistent);
    }
    const auto before = qt::transportCounters();
    MainWindow w(opts(d, store));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QCOMPARE(w.providerStudio()->mode(), Mode::Claude);
    QVERIFY(w.providerStudio()->consentStateText().contains("persistent"));
    QVERIFY(w.providerStudio()->lastCheckText().contains("not checked"));
    QTest::qWait(1200);
    const auto after = qt::transportCounters();
    QVERIFY2(sameCounters(before, after), qPrintable(describe(before) + " -> " + describe(after)));
    QCOMPARE(srv.connections, 0);
}

void TestProviderStudio::onlyTheTransportCreatesNetworkObjects() {
    // Product code may construct network objects and resolve names only inside the guarded transport (MG-168) and the
    // resolver, where the counters live; a new call site elsewhere would bypass the proof above.
    const QString src = QString(MG_FIXTURE_DIR) + "/../../src";
    QVERIFY(QDir(src).exists());
    QStringList offenders;
    QDirIterator it(src, {"*.cpp", "*.h"}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QString text = QString::fromUtf8(fileBytes(path));
        const QString rel = QDir(src).relativeFilePath(path);
        if (text.contains("QNetworkAccessManager ") || text.contains("QNetworkAccessManager>") || text.contains("QTcpSocket") || text.contains("QUdpSocket"))
            if (rel != "qt/llm.cpp") offenders << rel;
        if (text.contains("QHostInfo::") && rel != "qt/netpolicy.cpp") offenders << rel;
    }
    QVERIFY2(offenders.isEmpty(), qPrintable(offenders.join(", ")));
}

void TestProviderStudio::claudeDeclinedConsentSendsNothing() {
    QTemporaryDir d;
    MockHttpServer srv;
    srv.body = claudeReply();
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    readyForClaude(w.models(), srv);
    QVERIFY(w.models()->saveApiKey(kCmKey));
    auto* ps = w.providerStudio();
    QCOMPARE(ps->mode(), Mode::Claude);
    QStringList shown;
    ps->setConsentPrompter([&](const qt::ConsentRequest& r) {
        shown << qt::describeConsentRequest(r);
        return qt::ConsentScope::None;
    });
    const auto before = qt::transportCounters();
    QCOMPARE(ps->checkStatus(), Outcome::ConsentDeclined);
    QCOMPARE(ps->consentPrompts(), 1);
    QCOMPARE(shown.size(), 1);
    QVERIFY(shown[0].contains("test-model"));
    QVERIFY(sameCounters(before, qt::transportCounters()));
    QCOMPARE(srv.connections, 0);
    QVERIFY(ps->lastCheckText().contains("consent", Qt::CaseInsensitive));
    QVERIFY(ps->consentStateText().contains("none"));
}

void TestProviderStudio::localDeclinedConsentSendsNothing() {
    QTemporaryDir d;
    MockHttpServer srv;
    srv.body = localReply();
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    readyForLocal(w.models(), srv);
    auto* ps = w.providerStudio();
    QCOMPARE(ps->mode(), Mode::Local);
    QVERIFY2(w.models()->providerGateReason().isEmpty(), qPrintable(w.models()->providerGateReason()));
    ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::None; });
    const auto before = qt::transportCounters();
    QCOMPARE(ps->checkStatus(), Outcome::ConsentDeclined);
    QCOMPARE(ps->consentPrompts(), 1);
    QVERIFY(sameCounters(before, qt::transportCounters()));
    QCOMPARE(srv.connections, 0);
}

void TestProviderStudio::allowedCheckSendsOneRequestAndReusesTheGrant() {
    QTemporaryDir d;
    MockHttpServer srv;
    srv.body = claudeReply();
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    QVERIFY(w.document()->attachWorkspace(d.filePath("song"), "Song").ok());  // MG-4707 ruling 369: a Claude request needs a song with a folder
    readyForClaude(w.models(), srv);
    QVERIFY(w.models()->saveApiKey(kCmKey));
    auto* ps = w.providerStudio();
    ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    const auto before = qt::transportCounters();
    QCOMPARE(ps->checkStatus(), Outcome::Done);
    QCOMPARE(srv.requests.size(), 1);
    QCOMPARE(qt::transportCounters().attempts, before.attempts + 1);
    QVERIFY(srv.lastRequest.contains("\"max_tokens\":8"));
    QVERIFY(ps->consentStateText().contains("session"));
    QVERIFY2(ps->lastCheckText().contains("reachable", Qt::CaseInsensitive), qPrintable(ps->lastCheckText()));
    QVERIFY(!ps->lastCheckText().contains("mock", Qt::CaseInsensitive));
    QCOMPARE(ps->checkStatus(), Outcome::Done);  // grant reused: no second prompt
    QCOMPARE(ps->consentPrompts(), 1);
    QCOMPARE(srv.requests.size(), 2);
}

void TestProviderStudio::revokeAsksAgain() {
    QTemporaryDir d;
    MockHttpServer srv;
    srv.body = claudeReply();
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    QVERIFY(w.document()->attachWorkspace(d.filePath("song"), "Song").ok());  // MG-4707 ruling 369: a Claude request needs a song with a folder
    readyForClaude(w.models(), srv);
    QVERIFY(w.models()->saveApiKey(kCmKey));
    auto* ps = w.providerStudio();
    qt::ConsentScope answer = qt::ConsentScope::Persistent;
    ps->setConsentPrompter([&](const qt::ConsentRequest&) { return answer; });
    QCOMPARE(ps->checkStatus(), Outcome::Done);
    QVERIFY(ps->consentStateText().contains("persistent"));
    ps->revokeConsent();
    QVERIFY(ps->consentStateText().contains("none"));
    answer = qt::ConsentScope::None;
    QCOMPARE(ps->checkStatus(), Outcome::ConsentDeclined);
    QCOMPARE(ps->consentPrompts(), 2);
    QCOMPARE(srv.requests.size(), 1);
    answer = qt::ConsentScope::Session;
    QCOMPARE(ps->checkStatus(), Outcome::Done);
    ps->revokeAllConsent();
    QVERIFY(ps->consentStateText().contains("none"));
    QCOMPARE(w.consentStore().grantFor(qt::consentRequestFor(w.models()->providerSettings())), qt::ConsentScope::None);
}

void TestProviderStudio::localAllowedCheckUsesTheLoopbackMock() {
    QTemporaryDir d;
    MockHttpServer srv;
    srv.body = localReply();
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    readyForLocal(w.models(), srv);
    auto* ps = w.providerStudio();
    ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    QCOMPARE(ps->checkStatus(), Outcome::Done);
    QCOMPARE(ps->consentPrompts(), 1);
    QCOMPARE(srv.requests.size(), 1);
    QVERIFY(srv.lastRequest.startsWith("POST /v1/chat/completions"));
}

void TestProviderStudio::gateFailureNeitherPromptsNorSends() {
    QTemporaryDir d;
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* ps = w.providerStudio();
    ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    const auto before = qt::transportCounters();
    QCOMPARE(ps->checkStatus(), Outcome::Gated);  // Offline
    ps->setMode(Mode::Claude);                       // no model id, networking off, no key
    QCOMPARE(ps->checkStatus(), Outcome::Gated);
    QVERIFY(ps->lastCheckText().contains("model", Qt::CaseInsensitive));
    QVERIFY(w.models()->setProviderModel("test-model"));
    QCOMPARE(ps->checkStatus(), Outcome::Gated);     // networking off
    ps->setMode(Mode::Local);
    QCOMPARE(ps->checkStatus(), Outcome::Gated);     // no local model / endpoint
    QCOMPARE(ps->consentPrompts(), 0);
    QVERIFY(sameCounters(before, qt::transportCounters()));
}

void TestProviderStudio::credentialsAreMaskedAndSwitchIsManual() {
    QTemporaryDir d;
    const QString keyFile = d.filePath("fake-keys.txt");
    writeKeyFile(keyFile);
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* ps = w.providerStudio();
    ps->setMode(Mode::Claude);
    QVERIFY(ps->credentialText().contains("none", Qt::CaseInsensitive));
    QVERIFY(ps->loadKeyFile(keyFile));
    const QString maskA = QString::fromStdString(ai::maskApiKey(kKeyA.toStdString()));
    const QString maskB = QString::fromStdString(ai::maskApiKey(kKeyB.toStdString()));
    QVERIFY2(ps->credentialText().contains("alice@example.com"), qPrintable(ps->credentialText()));
    QVERIFY(ps->credentialText().contains(maskA));
    auto* accounts = ps->findChild<QComboBox*>("studioAccounts");
    QVERIFY(accounts);
    QCOMPARE(accounts->count(), 2);
    QVERIFY(accounts->itemText(1).contains(maskB));
    QVERIFY(ps->switchAccount("bob@example.com"));
    QCOMPARE(w.models()->activeAccountEmail(), QString("bob@example.com"));
    QVERIFY(ps->credentialText().contains(maskB));
    QVERIFY(!ps->switchAccount("nobody@example.com"));
    for (const auto& t : visibleTexts(&w)) {
        QVERIFY2(!t.contains(kKeyA) && !t.contains(kKeyB), "key text visible");
    }
    const QByteArray settings = fileBytes(d.filePath("settings.ini"));
    QVERIFY(!settings.contains(kKeyA.toUtf8()) && !settings.contains(kKeyB.toUtf8()));
}

void TestProviderStudio::usageLimitNeverSwitchesAccounts() {
    QTemporaryDir d;
    const QString keyFile = d.filePath("fake-keys.txt");
    writeKeyFile(keyFile);
    MockHttpServer srv;
    srv.status = 429;
    srv.reason = "Too Many Requests";
    srv.extraHeaders = "retry-after: 30\r\n";
    srv.body = R"({"type":"error","error":{"type":"rate_limit_error","message":"rate limited"}})";
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    QVERIFY(w.document()->attachWorkspace(d.filePath("song"), "Song").ok());  // MG-4707 ruling 369: a Claude request needs a song with a folder
    readyForClaude(w.models(), srv);
    auto* ps = w.providerStudio();
    QVERIFY(ps->loadKeyFile(keyFile));
    ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    ps->setOverCapApprover([](const ai::OverCapRequest&) { return false; });
    QCOMPARE(ps->checkStatus(), Outcome::Failed);
    QCOMPARE(w.models()->activeAccountEmail(), QString("alice@example.com"));  // no automatic switch
    QVERIFY2(ps->credentialText().contains("Switch account"), qPrintable(ps->credentialText()));
    QCOMPARE(srv.requests.size() >= 1, true);
    for (const auto& r : srv.requests) QVERIFY(!r.contains(kKeyB.toUtf8()));  // bob's key never sent
}

void TestProviderStudio::costAndTranscriptSettingsPersistWithoutSecrets() {
    QTemporaryDir d;
    auto store = std::make_shared<MemoryStore>();
    {
        MainWindow w(opts(d, store));
        auto* ps = w.providerStudio();
        ps->setMode(Mode::Claude);
        QVERIFY(w.models()->setProviderModel("test-model"));
        qt::ProviderLimits lim;
        lim.maxOutputTokens = 1000;
        QVERIFY(w.models()->setLimits(lim));
        QVERIFY(w.models()->saveApiKey(kCmKey));
        QVERIFY(ps->costText().contains("unknown"));
        QVERIFY(ps->setPrices("test-model", "3", "15", "USD"));
        QVERIFY2(ps->costText().contains("0.015000 USD"), qPrintable(ps->costText()));
        QVERIFY(!ps->setPrices("test-model", "-1", "15", "USD"));
        QCOMPARE(*ps->prefs().inputPerMTok, 3.0);
        QVERIFY(!ps->setPrices("test-model", "3", "abc", "USD"));
        QCOMPARE(*ps->prefs().outputPerMTok, 15.0);
        QVERIFY(ps->setBudget(5, 9000, 0.5));
        QVERIFY(!ps->setBudget(-1, 9000, 0.5));
        QVERIFY(ps->setTranscriptRetention(7));
        QVERIFY(!ps->setTranscriptRetention(400));
        ps->setSharing(true, false);
    }
    MainWindow w(opts(d, store));
    auto* ps = w.providerStudio();
    QCOMPARE(ps->mode(), Mode::Claude);
    QCOMPARE(ps->prefs().priceModel, QString("test-model"));
    QCOMPARE(*ps->prefs().outputPerMTok, 15.0);
    QCOMPARE(ps->prefs().budgetMaxRequests, 5);
    QCOMPARE(ps->prefs().budgetMaxTotalTokens, qint64(9000));
    QCOMPARE(ps->prefs().budgetMaxCost, 0.5);
    QCOMPARE(ps->prefs().transcriptRetentionDays, 7);
    QCOMPARE(ps->prefs().shareTitle, true);
    QCOMPARE(ps->prefs().shareTrackNames, false);
    QVERIFY(ps->costText().contains("0.015000 USD"));
    QVERIFY(!fileBytes(d.filePath("settings.ini")).contains(kCmKey.toUtf8()));
}

void TestProviderStudio::transcriptsOffByDefaultAndRedactedWhenEnabled() {
    QTemporaryDir d;
    MockHttpServer srv;
    srv.body = claudeReply();
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    QVERIFY(w.document()->attachWorkspace(d.filePath("song"), "Song").ok());  // MG-4707 ruling 369: a Claude request needs a song with a folder
    readyForClaude(w.models(), srv);
    QVERIFY(w.models()->saveApiKey(kCmKey));
    auto* ps = w.providerStudio();
    ps->setTranscriptDirectory(d.filePath("transcripts"));
    ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    QCOMPARE(ps->checkStatus(), Outcome::Done);
    qt::TranscriptStore reader(d.filePath("transcripts"), 7, qt::defaultPrivacyPolicy());
    QVERIFY(reader.sessions().isEmpty());  // retention 0 (default): nothing written
    QVERIFY(ps->setTranscriptRetention(7));
    QCOMPARE(ps->checkStatus(), Outcome::Done);
    const auto sessions = reader.sessions();
    QCOMPARE(sessions.size(), 1);
    const auto entries = reader.load(sessions[0]);
    QCOMPARE(int(entries.size()), 1);
    QVERIFY(!entries[0].request.contains(kCmKey));
    QCOMPARE(entries[0].model, QString("test-model"));
    ps->setTranscriptDeleteConfirmation([](const QString&) { return true; });  // MG-4965: the question has its own test
    QCOMPARE(ps->deleteAllTranscripts(), 1);
    QVERIFY(reader.sessions().isEmpty());
}

void TestProviderStudio::unwritableTranscriptLocationIsReportedNotFatal() {
    QTemporaryDir d;
    MockHttpServer srv;
    srv.body = claudeReply();
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    QVERIFY(w.document()->attachWorkspace(d.filePath("song"), "Song").ok());  // MG-4707 ruling 369: a Claude request needs a song with a folder
    readyForClaude(w.models(), srv);
    QVERIFY(w.models()->saveApiKey(kCmKey));
    auto* ps = w.providerStudio();
    {
        QFile blocker(d.filePath("not-a-directory"));  // a file where the transcript folder should be
        QVERIFY(blocker.open(QIODevice::WriteOnly));
        blocker.write("x");
    }
    ps->setTranscriptDirectory(d.filePath("not-a-directory"));
    QVERIFY(ps->setTranscriptRetention(7));
    ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    QCOMPARE(ps->checkStatus(), Outcome::Done);  // the check result stands
    auto* note = ps->findChild<QLabel*>("studioTranscriptNote");
    QVERIFY(note);
    QVERIFY2(note->text().contains("not written", Qt::CaseInsensitive), qPrintable(note->text()));
}

namespace {
// Whole seconds, so that entries written now (stored without milliseconds) are never before it.
QDateTime wholeSecondNow() {
    QDateTime t = QDateTime::currentDateTimeUtc();
    t.setTime(QTime(t.time().hour(), t.time().minute(), t.time().second()));
    return t;
}
// confirmed: the person already confirmed deletion under this setting (MG-4173 ruling 3); false = as the build before
// MG-4173 left it, with nothing confirmed.
void plantRetention(QTemporaryDir& d, int days, bool confirmed = true) {
    QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
    s.setValue("studio/version", 1);
    s.setValue("studio/transcriptRetentionDays", days);
    if (confirmed) s.setValue("studio/transcriptRetentionConfirmedDays", days);
}
void plantSettingsBytes(QTemporaryDir& d, const QByteArray& ini) {
    QFile f(d.filePath("settings.ini"));
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    f.write(ini);
}
// Answers every question box the studio shows, the way a person does: a click on Yes or No, or closing the box.
// Each box's text is added to `texts`, which must outlive the returned timer.
enum class BoxAnswer { Yes, No, Close };
std::unique_ptr<QTimer> answerBoxes(BoxAnswer answer, QStringList* texts) {
    auto t = std::make_unique<QTimer>();
    t->setInterval(10);
    QObject::connect(t.get(), &QTimer::timeout, [answer, texts] {
        for (auto* w : QApplication::topLevelWidgets()) {
            auto* box = qobject_cast<QMessageBox*>(w);
            if (!box || !box->isVisible() || box->property("mgAnswered").toBool()) continue;
            box->setProperty("mgAnswered", true);
            *texts << box->text();
            if (answer == BoxAnswer::Close) box->close();
            else box->button(answer == BoxAnswer::Yes ? QMessageBox::Yes : QMessageBox::No)->click();
        }
    });
    t->start();
    return t;
}
int countOf(const QString& text, const QString& part) { return int(text.count(part)); }
void plantEntry(const QString& dir, const QString& session, const QDateTime& at) {
    qt::TranscriptStore planter(dir, 365, qt::defaultPrivacyPolicy());
    QVERIFY(planter.append({session, at, "p", "m", "q", "a"}).value());
}
}  // namespace

void TestProviderStudio::expiredTranscriptsGoAtStartAfterWriteAndOnFolderChange() {
    QTemporaryDir d;
    const QDateTime base = wholeSecondNow();
    const QString dir = d.filePath("transcripts");
    plantRetention(d, 7);
    plantEntry(dir, "old", base.addDays(-8));
    plantEntry(dir, "recent", base.addDays(-1));
    const QByteArray notes = R"({"title":"mine"})";
    {
        QFile f(QDir(dir).filePath("notes.json"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(notes);
    }
    MockHttpServer srv;
    srv.body = claudeReply();
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));  // the studio starts: the planted fault had no caller here
    QVERIFY(w.document()->attachWorkspace(d.filePath("song"), "Song").ok());  // MG-4707 ruling 369: a Claude request needs a song with a folder
    auto* ps = w.providerStudio();
    QCOMPARE(ps->transcriptDirectory(), dir);
    qt::TranscriptStore reader(dir, 7, qt::defaultPrivacyPolicy());
    QCOMPARE(reader.sessions(), QStringList{"recent"});
    QVERIFY2(ps->transcriptNoteText().contains("1 expired transcript entry removed"), qPrintable(ps->transcriptNoteText()));
    QVERIFY2(ps->transcriptNoteText().contains("notes.json"), qPrintable(ps->transcriptNoteText()));
    QCOMPARE(fileBytes(QDir(dir).filePath("notes.json")), notes);
    QVERIFY(w.findChild<QTimer*>("studioTranscriptExpiryTimer"));
    QCOMPARE(w.findChild<QTimer*>("studioTranscriptExpiryTimer")->interval(), 60 * 60 * 1000);

    // After a write: a week later "recent" has passed its time; the new entry has not.
    ps->setTranscriptClock([base] { return base.addDays(7); });
    readyForClaude(w.models(), srv);
    QVERIFY(w.models()->saveApiKey(kCmKey));
    ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    QCOMPARE(ps->checkStatus(), Outcome::Done);
    const auto sessions = reader.sessions();
    QCOMPARE(sessions.size(), 1);
    QVERIFY(sessions.front() != "recent");
    QCOMPARE(int(reader.load(sessions.front()).size()), 1);
    QCOMPARE(fileBytes(QDir(dir).filePath("notes.json")), notes);
    // "Delete all transcripts" deletes the studio's session only and names the file it leaves (US3-AC3).
    ps->setTranscriptDeleteConfirmation([](const QString&) { return true; });  // MG-4965: the question has its own test
    QCOMPARE(ps->deleteAllTranscripts(), 1);
    QVERIFY(reader.sessions().isEmpty());
    QCOMPARE(fileBytes(QDir(dir).filePath("notes.json")), notes);
    QVERIFY2(ps->transcriptNoteText().contains("Not studio transcripts, left in place: notes.json."), qPrintable(ps->transcriptNoteText()));

    // Another folder: its expired transcript goes when the studio is pointed at it.
    const QString other = d.filePath("other");
    plantEntry(other, "elsewhere", base.addDays(-1));
    ps->setTranscriptDirectory(other);
    QVERIFY(qt::TranscriptStore(other, 7, qt::defaultPrivacyPolicy()).sessions().isEmpty());
    QVERIFY2(ps->transcriptNoteText().contains("1 expired transcript entry removed"), qPrintable(ps->transcriptNoteText()));
}

void TestProviderStudio::lowerRetentionAsksFirstAndDeclineKeepsAll() {
    QTemporaryDir d;
    const QDateTime base = wholeSecondNow();
    const QString dir = d.filePath("transcripts");
    plantRetention(d, 30);
    plantEntry(dir, "two", base.addDays(-2));
    plantEntry(dir, "ten", base.addDays(-10));
    plantEntry(dir, "twenty", base.addDays(-20));
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* ps = w.providerStudio();
    ps->setTranscriptClock([base] { return base; });
    qt::TranscriptStore reader(dir, 30, qt::defaultPrivacyPolicy());
    QCOMPARE(reader.sessions().size(), 3);  // all within 30 days
    QStringList asked;
    bool agree = false;
    ps->setTranscriptDeleteConfirmation([&](const QString& q) {
        asked << q;
        return agree;
    });
    auto* box = ps->findChild<QSpinBox*>("studioRetention");
    QVERIFY(box);
    QVERIFY(!box->keyboardTracking());

    QVERIFY(!ps->setTranscriptRetention(3));  // declined: nothing deleted, the old value stays
    QCOMPARE(asked.size(), 1);
    QVERIFY2(asked.back().contains("deletes 2 transcript file(s)"), qPrintable(asked.back()));
    QVERIFY2(asked.back().contains("removing 2 entr"), qPrintable(asked.back()));
    QVERIFY2(asked.back().contains(base.addDays(-20).toLocalTime().date().toString(Qt::ISODate) + " to " +
                                   base.addDays(-10).toLocalTime().date().toString(Qt::ISODate)),
             qPrintable(asked.back()));  // the oldest and newest date (lead ruling 3)
    QCOMPARE(ps->prefs().transcriptRetentionDays, 30);
    QCOMPARE(box->value(), 30);
    QCOMPARE(reader.sessions().size(), 3);

    agree = true;
    QVERIFY(ps->setTranscriptRetention(3));
    QCOMPARE(asked.size(), 2);
    QCOMPARE(reader.sessions(), QStringList{"two"});
    QCOMPARE(ps->prefs().transcriptRetentionDays, 3);
    QVERIFY2(ps->transcriptNoteText().contains("2 expired transcript entries removed"), qPrintable(ps->transcriptNoteText()));

    QVERIFY(ps->setTranscriptRetention(2));   // lower, but "two" is exactly at the cut-off: nothing to delete, no question
    QVERIFY(ps->setTranscriptRetention(5));   // higher: no question
    QCOMPARE(asked.size(), 2);
    QCOMPARE(reader.sessions(), QStringList{"two"});

    QVERIFY(ps->setTranscriptRetention(0));   // off: asks, then deletes every studio transcript
    QCOMPARE(asked.size(), 3);
    QVERIFY2(asked.back().contains("deletes 1 transcript file(s)"), qPrintable(asked.back()));
    QVERIFY(reader.sessions().isEmpty());
}

// Reader a44, fault 1: an unreadable setting counted as 0 ("off"), and 0 deleted every transcript at start. Each case
// below read as 0 before; now nothing is deleted, nothing is asked, and the note says why, once.
void TestProviderStudio::unreadableRetentionDeletesNothing() {
    struct Case {
        const char* name;
        QByteArray ini;
    };
    const Case cases[] = {
        {"unknown version", "[studio]\nversion=2\ntranscriptRetentionDays=0\ntranscriptRetentionConfirmedDays=0\n"},
        {"version missing", "[studio]\ntranscriptRetentionDays=0\ntranscriptRetentionConfirmedDays=0\n"},
        {"damaged value", "[studio]\nversion=1\ntranscriptRetentionDays=abc\ntranscriptRetentionConfirmedDays=0\n"},
        {"out of range", "[studio]\nversion=1\ntranscriptRetentionDays=400\ntranscriptRetentionConfirmedDays=0\n"},
        {"key missing", "[studio]\nversion=1\ntranscriptRetentionConfirmedDays=0\n"},
        {"unreadable file", "[studio\nversion=1\ntranscriptRetentionDays=0\ntranscriptRetentionConfirmedDays=0\n"},
    };
    for (const auto& c : cases) {
        QTemporaryDir d;
        const QDateTime base = wholeSecondNow();
        const QString dir = d.filePath("transcripts");
        plantEntry(dir, "recent", base.addDays(-1));
        plantEntry(dir, "ancient", base.addDays(-400));  // would go under any retention
        plantSettingsBytes(d, c.ini);
        if (QByteArray(c.name) == "unreadable file")
            QVERIFY2(QSettings(d.filePath("settings.ini"), QSettings::IniFormat).status() != QSettings::NoError,
                     "precondition: Qt reports the planted file as unreadable");
        QStringList asked;
        const auto boxes = answerBoxes(BoxAnswer::Yes, &asked);  // a question would be answered yes: none may come
        MainWindow w(opts(d, std::make_shared<MemoryStore>()));
        auto* ps = w.providerStudio();
        QTest::qWait(50);
        qt::TranscriptStore reader(dir, 365, qt::defaultPrivacyPolicy());
        QVERIFY2(reader.sessions() == (QStringList{"ancient", "recent"}), c.name);
        QVERIFY2(asked.isEmpty(), c.name);
        const QString said = "the stored transcript retention cannot be used";
        QVERIFY2(ps->transcriptNoteText().contains(said), qPrintable(QString(c.name) + ": " + ps->transcriptNoteText()));
        QVERIFY2(ps->transcriptNoteText().contains("nothing was deleted"), qPrintable(ps->transcriptNoteText()));
        ps->expireTranscripts();  // the hourly check: still nothing deleted, and the note says it once
        ps->expireTranscripts();
        QVERIFY2(reader.sessions().size() == 2, c.name);
        QVERIFY2(countOf(ps->transcriptNoteText(), said) == 1, qPrintable(ps->transcriptNoteText()));
        QVERIFY2(asked.isEmpty(), c.name);
    }
}

// Reader a44, fault 2: a second window kept the setting it read at start. Both windows share one settings file; each
// expiry reads the stored setting again, in both directions, and saving another preference keeps the other's value.
void TestProviderStudio::secondWindowReadsTheStoredSetting() {
    QTemporaryDir d;
    const QDateTime base = wholeSecondNow();
    const QString dir = d.filePath("transcripts");
    plantRetention(d, 30);
    plantEntry(dir, "two", base.addDays(-2));
    plantEntry(dir, "ten", base.addDays(-10));
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* a = w.providerStudio();
    ProviderStudio b(w.models(), &w.consentStore(), d.filePath("settings.ini"));
    QStringList askedA, askedB;
    a->setTranscriptClock([base] { return base; });
    b.setTranscriptClock([base] { return base; });
    a->setTranscriptDeleteConfirmation([&](const QString& q) { askedA << q; return true; });
    b.setTranscriptDeleteConfirmation([&](const QString& q) { askedB << q; return true; });
    qt::TranscriptStore reader(dir, 365, qt::defaultPrivacyPolicy());
    QCOMPARE(reader.sessions().size(), 2);

    // Shorter in B: A's next expiry uses 3 days, not the 30 it read at start.
    QVERIFY(b.setTranscriptRetention(3));
    QCOMPARE(askedB.size(), 1);
    QCOMPARE(reader.sessions(), QStringList{"two"});
    plantEntry(dir, "late", base.addDays(-10));
    a->expireTranscripts();
    QCOMPARE(reader.sessions(), QStringList{"two"});  // fault: A kept "late" under its old 30 days
    QCOMPARE(a->prefs().transcriptRetentionDays, 3);
    QVERIFY(askedA.isEmpty());  // B's person confirmed 3 days

    // Longer in B: A's next expiry uses 60 days, not its 3.
    QVERIFY(b.setTranscriptRetention(60));
    QCOMPARE(askedB.size(), 1);  // a longer time removes nothing: no question
    a->setSharing(true, false);  // A, still holding 3 days, saves another preference: B's 60 days stay
    {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        QCOMPARE(s.value("studio/transcriptRetentionDays").toInt(), 60);  // fault: A wrote its 3 back
        QCOMPARE(s.value("studio/shareTitle").toBool(), true);
    }
    plantEntry(dir, "forty", base.addDays(-40));
    a->expireTranscripts();
    QCOMPARE(reader.sessions(), (QStringList{"forty", "two"}));  // fault: A deleted "forty" under its old 3 days
    QCOMPARE(a->prefs().transcriptRetentionDays, 60);
    QVERIFY(askedA.isEmpty());
}

// Lead ruling 3: files that stayed from before the update are never deleted without a word. At the first start the
// studio names their number and the oldest and newest date; only a yes deletes them. No, or closing the box, keeps them,
// and the question is not asked again until the setting changes. After a yes, files that expire later go silently.
void TestProviderStudio::firstStartWithOldFilesAsksFirst() {
    for (const BoxAnswer answer : {BoxAnswer::Close, BoxAnswer::No, BoxAnswer::Yes}) {
        QTemporaryDir d;
        const QDateTime base = wholeSecondNow();
        const QString dir = d.filePath("transcripts");
        plantRetention(d, 7, /*confirmed=*/false);  // as the build before MG-4173 left it
        plantEntry(dir, "twenty", base.addDays(-20));
        plantEntry(dir, "ten", base.addDays(-10));
        plantEntry(dir, "recent", base.addDays(-1));
        QStringList asked;
        const auto boxes = answerBoxes(answer, &asked);
        MainWindow w(opts(d, std::make_shared<MemoryStore>()));
        auto* ps = w.providerStudio();
        qt::TranscriptStore reader(dir, 365, qt::defaultPrivacyPolicy());
        QCOMPARE(reader.sessions().size(), 3);  // nothing goes before the person answers (fault: both went at start)
        QTRY_COMPARE(asked.size(), 1);          // the real Yes/No box, shown once the studio runs
        const QString q = asked.front();
        QVERIFY2(q.contains("2 transcript entries in 2 files"), qPrintable(q));
        QVERIFY2(q.contains(base.addDays(-20).toLocalTime().date().toString(Qt::ISODate)), qPrintable(q));
        QVERIFY2(q.contains(base.addDays(-10).toLocalTime().date().toString(Qt::ISODate)), qPrintable(q));
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        if (answer == BoxAnswer::Yes) {
            QCOMPARE(reader.sessions(), QStringList{"recent"});
            QCOMPARE(s.value("studio/transcriptRetentionConfirmedDays").toInt(), 7);
            // Later, "recent" passes its 7 days under the confirmed setting: it goes without a question.
            ps->setTranscriptClock([base] { return base.addDays(7); });
            ps->expireTranscripts();
            QVERIFY(reader.sessions().isEmpty());
            QTest::qWait(50);
            QCOMPARE(asked.size(), 1);
            continue;
        }
        QCOMPARE(reader.sessions().size(), 3);  // no, or the box closed: everything stays
        QCOMPARE(ps->keptTranscriptEntries(), 2);
        QVERIFY2(ps->transcriptNoteText().contains("2 older transcript entries are kept because you said no"), qPrintable(ps->transcriptNoteText()));
        auto* deleteKept = ps->findChild<QPushButton*>("studioDeleteKeptTranscripts");
        QVERIFY(deleteKept && !deleteKept->isHidden());
        ps->expireTranscripts();  // the hourly check asks nothing and deletes nothing
        QTest::qWait(50);
        QCOMPARE(asked.size(), 1);
        QCOMPARE(reader.sessions().size(), 3);
        // Lead ruling 4: the no holds back only the two entries it named. "recent" passes its 7 days later, and so
        // does an entry written after the no: both go without a question (fault: the no stopped expiry for good).
        plantEntry(dir, "new", base.addDays(1));
        ps->setTranscriptClock([base] { return base.addDays(9); });
        ps->expireTranscripts();
        QTest::qWait(50);
        QCOMPARE(asked.size(), 1);
        QCOMPARE(reader.sessions(), (QStringList{"ten", "twenty"}));
        QCOMPARE(ps->keptTranscriptEntries(), 2);  // never "3": "recent" was not in the question
        QVERIFY2(ps->transcriptNoteText().contains("2 older transcript entries are kept because you said no"), qPrintable(ps->transcriptNoteText()));
        if (answer == BoxAnswer::No) {
            // The person deletes the kept entries from the screen; then the setting counts as confirmed.
            ps->setTranscriptDeleteConfirmation([](const QString&) { return true; });  // MG-4965: the question has its own test
            deleteKept->click();
            QVERIFY(reader.sessions().isEmpty());
            QCOMPARE(ps->keptTranscriptEntries(), 0);
            QVERIFY(deleteKept->isHidden());
            QCOMPARE(QSettings(d.filePath("settings.ini"), QSettings::IniFormat).value("studio/transcriptRetentionConfirmedDays").toInt(), 7);
            continue;
        }
        // The person changes the setting: the question comes again, for the new setting.
        QStringList askedAgain;
        ps->setTranscriptDeleteConfirmation([&](const QString& again) { askedAgain << again; return true; });
        QVERIFY(ps->setTranscriptRetention(8));
        QCOMPARE(askedAgain.size(), 1);
        QVERIFY(reader.sessions().isEmpty());
        QCOMPARE(ps->keptTranscriptEntries(), 0);
    }
}

// Lead ruling 4: when the time of the person's no cannot be read, nothing is deleted and nothing is asked.
void TestProviderStudio::unreadableTimeOfNoDeletesNothing() {
    QTemporaryDir d;
    const QDateTime base = wholeSecondNow();
    const QString dir = d.filePath("transcripts");
    plantRetention(d, 7, /*confirmed=*/false);
    {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        s.setValue("studio/transcriptRetentionDeclinedDays", 7);
        s.setValue("studio/transcriptRetentionDeclinedAt", "yesterday at noon");
    }
    plantEntry(dir, "twenty", base.addDays(-20));
    plantEntry(dir, "recent", base.addDays(-1));
    QStringList asked;
    const auto boxes = answerBoxes(BoxAnswer::Yes, &asked);  // a question would be answered yes: none may come
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* ps = w.providerStudio();
    QTest::qWait(50);
    qt::TranscriptStore reader(dir, 365, qt::defaultPrivacyPolicy());
    QCOMPARE(reader.sessions(), (QStringList{"recent", "twenty"}));  // fault: an unreadable time held nothing back
    ps->setTranscriptClock([base] { return base.addDays(9); });     // "recent" has passed its 7 days too
    ps->expireTranscripts();
    QTest::qWait(50);
    QCOMPARE(reader.sessions(), (QStringList{"recent", "twenty"}));
    QVERIFY(asked.isEmpty());
    QVERIFY2(ps->transcriptNoteText().contains("the time of your earlier no cannot be read; nothing was deleted"), qPrintable(ps->transcriptNoteText()));
}

// a44: a No under "off" (0 days) holds every entry the question named: a dated, an undated and a future-dated one.
// Planted fault: the date comparison of a No let the future entry go at the next check.
void TestProviderStudio::noUnderOffKeepsEveryEntry() {
    QTemporaryDir d;
    const QDateTime base = wholeSecondNow();
    const QString dir = d.filePath("transcripts");
    plantRetention(d, 0, /*confirmed=*/false);  // "off", as the build before MG-4173 left it
    plantEntry(dir, "dated", base.addDays(-3));
    plantEntry(dir, "future", base.addDays(2));  // written while the clock was ahead
    QDir().mkpath(dir);
    {
        QFile f(QDir(dir).filePath("undated.json"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(R"({"version":1,"session":"undated","entries":[{"at":"not a date","provider":"p","model":"m","request":"q","response":"a"}]})");
    }
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* ps = w.providerStudio();
    QStringList asked;
    ps->setTranscriptDeleteConfirmation([&](const QString& q) { asked << q; return false; });  // the person says no
    QTRY_COMPARE(asked.size(), 1);
    QVERIFY2(asked.front().contains("3 transcript entries in 3 files"), qPrintable(asked.front()));
    qt::TranscriptStore reader(dir, 365, qt::defaultPrivacyPolicy());
    QCOMPARE(reader.sessions(), (QStringList{"dated", "future", "undated"}));
    QCOMPARE(ps->keptTranscriptEntries(), 3);
    ps->setTranscriptClock([base] { return base.addDays(5); });  // the next checks, after the future date has passed
    ps->expireTranscripts();
    ps->expireTranscripts();
    QCOMPARE(reader.sessions(), (QStringList{"dated", "future", "undated"}));
    QCOMPARE(ps->keptTranscriptEntries(), 3);
    QCOMPARE(asked.size(), 1);
}

// Lead ruling 4: while the question of a retention change is open, the hourly check neither deletes nor asks.
void TestProviderStudio::hourlyCheckWaitsWhileTheRetentionBoxIsOpen() {
    QTemporaryDir d;
    const QDateTime base = wholeSecondNow();
    const QString dir = d.filePath("transcripts");
    plantRetention(d, 7);
    plantEntry(dir, "two", base.addDays(-2));
    plantEntry(dir, "six", base.addDays(-6));
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* ps = w.providerStudio();
    QDateTime clock = base;
    ps->setTranscriptClock([&clock] { return clock; });
    qt::TranscriptStore reader(dir, 365, qt::defaultPrivacyPolicy());
    QStringList asked;
    QStringList seenDuringBox;
    ps->setTranscriptDeleteConfirmation([&](const QString& q) {
        asked << q;
        clock = base.addDays(2);  // the box stays open long enough for "six" to pass 7 days
        ps->expireTranscripts();  // the hourly check fires meanwhile
        seenDuringBox = reader.sessions();
        return false;
    });
    QVERIFY(!ps->setTranscriptRetention(3));  // "six" would go: the question opens
    QCOMPARE(asked.size(), 1);                // fault: the hourly check opened a second box
    QCOMPARE(seenDuringBox, (QStringList{"six", "two"}));  // fault: it deleted "six" behind the open box
    QCOMPARE(ps->prefs().transcriptRetentionDays, 7);
    ps->expireTranscripts();  // after the box: the hourly check runs as the setting says
    QCOMPARE(reader.sessions(), QStringList{"two"});
}

void TestProviderStudio::budgetFailsClosedWithoutApproval() {
    QTemporaryDir d;
    MockHttpServer srv;
    srv.body = claudeReply();
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    QVERIFY(w.document()->attachWorkspace(d.filePath("song"), "Song").ok());  // MG-4707 ruling 369: a Claude request needs a song with a folder
    readyForClaude(w.models(), srv);
    QVERIFY(w.models()->saveApiKey(kCmKey));
    auto* ps = w.providerStudio();
    ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    QVERIFY(ps->setBudget(1, 0, 0));
    QCOMPARE(ps->checkStatus(), Outcome::Done);
    QCOMPARE(srv.requests.size(), 1);
    QCOMPARE(ps->checkStatus(), Outcome::Failed);  // no approver: fail closed
    QVERIFY2(ps->lastCheckText().contains("budget", Qt::CaseInsensitive), qPrintable(ps->lastCheckText()));
    QCOMPARE(srv.requests.size(), 1);
    int asked = 0;
    ps->setOverCapApprover([&](const ai::OverCapRequest&) { ++asked; return true; });
    QCOMPARE(ps->checkStatus(), Outcome::Done);
    QVERIFY(asked >= 1);
    QCOMPARE(srv.requests.size(), 2);
    QVERIFY(ps->costText().contains("2 requests"));
}

void TestProviderStudio::mockModeIsLabelledAndOffline() {
    QTemporaryDir d;
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* ps = w.providerStudio();
    ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    ps->setMode(Mode::Mock);
    QCOMPARE(w.models()->providerSettings().provider, qt::ProviderChoice::Offline);
    const auto before = qt::transportCounters();
    QCOMPARE(ps->checkStatus(), Outcome::Mock);
    QVERIFY2(ps->lastCheckText().contains("not a real model"), qPrintable(ps->lastCheckText()));
    QVERIFY(ps->statusText().contains("mock", Qt::CaseInsensitive));
    QCOMPARE(ps->consentPrompts(), 0);
    QVERIFY(sameCounters(before, qt::transportCounters()));
    // MG-4707 T007a: it sends nothing, so it also answers while saving the song fails.
    QVERIFY(w.document()->attachWorkspace(d.filePath("song"), "Song").ok());
    w.document()->saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
    QCOMPARE(ps->checkStatus(), Outcome::Mock);
    QVERIFY(sameCounters(before, qt::transportCounters()));
    w.document()->saveTracker()->clearFailure();
    {
        MainWindow w2(opts(d, std::make_shared<MemoryStore>()));  // mock mode is restored, provider stays Offline
        QCOMPARE(w2.providerStudio()->mode(), Mode::Mock);
    }
}

void TestProviderStudio::controlsHaveAccessibleNames() {
    QTemporaryDir d;
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    auto* ps = w.providerStudio();
    QVERIFY(!ps->accessibleName().isEmpty());
    int controls = 0;
    for (auto* b : ps->findChildren<QAbstractButton*>()) { QVERIFY2(!b->accessibleName().isEmpty(), qPrintable(b->objectName())); ++controls; }
    for (auto* e : ps->findChildren<QLineEdit*>()) {
        if (e->parent() && qobject_cast<QAbstractSpinBox*>(e->parent())) continue;  // spin box internals
        if (e->parent() && qobject_cast<QComboBox*>(e->parent())) continue;
        QVERIFY2(!e->accessibleName().isEmpty(), qPrintable(e->objectName()));
        ++controls;
    }
    for (auto* c : ps->findChildren<QComboBox*>()) { QVERIFY2(!c->accessibleName().isEmpty(), qPrintable(c->objectName())); ++controls; }
    for (auto* s : ps->findChildren<QAbstractSpinBox*>()) { QVERIFY2(!s->accessibleName().isEmpty(), qPrintable(s->objectName())); ++controls; }
    QVERIFY(controls >= 15);
    for (const char* name : {"studioMode", "studioCheck", "studioRevoke", "studioRevokeAll", "studioAccounts", "studioSwitchAccount",
                             "studioKeyFilePath", "studioLoadKeyFile", "studioInputPrice", "studioOutputPrice", "studioCurrency",
                             "studioMaxRequests", "studioMaxTokens", "studioMaxCost", "studioRetention", "studioShareTitle",
                             "studioShareTracks", "studioDeleteTranscripts", "studioStatus", "studioConsent", "studioRevoked", "studioCredentials", "studioCost",
                             "studioLastCheck"})
        QVERIFY2(ps->findChild<QWidget*>(name), name);
}


// MG-4707 FR-008: with the open song's save failing, the real test call asks no consent and sends nothing, and says why;
// once saving works the next check sends one request (nothing was queued meanwhile).
void TestProviderStudio::realCheckWaitsWhileSavingFails() {
    QTemporaryDir d;
    MockHttpServer srv;
    srv.body = claudeReply();
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    QVERIFY(w.document()->attachWorkspace(d.filePath("song"), "Song").ok());
    readyForClaude(w.models(), srv);
    QVERIFY(w.models()->saveApiKey(kCmKey));
    auto* ps = w.providerStudio();
    ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    QVERIFY(w.document()->saveTracker());
    w.document()->saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
    QCOMPARE(ps->checkStatus(), Outcome::Failed);
    QCOMPARE(srv.requests.size(), 0);
    QCOMPARE(ps->consentPrompts(), 0);
    QVERIFY2(ps->lastCheckText().contains("saving the song is failing"), qPrintable(ps->lastCheckText()));
    w.document()->saveTracker()->clearFailure();
    QTest::qWait(50);
    QCOMPARE(srv.requests.size(), 0);  // nothing resent by itself
    QCOMPARE(ps->checkStatus(), Outcome::Done);
    QCOMPARE(srv.requests.size(), 1);
}

// MG-4707 T027: saving starts to fail while the consent window is open; the check asked again after the last question
// refuses, and nothing is sent.
void TestProviderStudio::savingFailsDuringConsentSendsNothing() {
    QTemporaryDir d;
    MockHttpServer srv;
    srv.body = claudeReply();
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));
    QVERIFY(w.document()->attachWorkspace(d.filePath("song"), "Song").ok());
    readyForClaude(w.models(), srv);
    QVERIFY(w.models()->saveApiKey(kCmKey));
    auto* ps = w.providerStudio();
    auto* doc = w.document();
    ps->setConsentPrompter([doc](const qt::ConsentRequest&) {
        doc->saveTracker()->failed(Error{"ws.store.io", "planted: fails while the window is open"});
        return qt::ConsentScope::Session;
    });
    QCOMPARE(ps->checkStatus(), Outcome::Failed);
    QCOMPARE(ps->consentPrompts(), 1);
    QCOMPARE(srv.requests.size(), 0);
    QVERIFY2(ps->lastCheckText().contains("saving the song is failing"), qPrintable(ps->lastCheckText()));
}

// MG-4707 ruling 369: a song with no folder sends no real Claude test call; the reason is shown.
void TestProviderStudio::noFolderRealCheckSendsNothing() {
    QTemporaryDir d;
    MockHttpServer srv;
    srv.body = claudeReply();
    MainWindow w(opts(d, std::make_shared<MemoryStore>()));  // no folder attached
    readyForClaude(w.models(), srv);
    QVERIFY(w.models()->saveApiKey(kCmKey));
    auto* ps = w.providerStudio();
    ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    QCOMPARE(ps->checkStatus(), Outcome::Failed);
    QCOMPARE(srv.requests.size(), 0);
    QVERIFY2(ps->lastCheckText().contains("has no folder"), qPrintable(ps->lastCheckText()));
}

MG_QTEST_MAIN(test_provider_studio, TestProviderStudio)
#include "test_provider_studio.moc"
