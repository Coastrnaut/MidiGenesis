// MG-4734: the first look for a model server on this computer carries no key; the stored key goes only to the server the
// person picked. The real studio window against recording listeners on 127.0.0.1 (never port 1234), invented keys in memory.
//   connectAiSendsNoKey   - File > Connect AI (FR-001).
//   settingsSendNoKey     - opening the AI settings page and its Detect button (FR-001).
//   startAndReopenAskNobody - a start and a reopen of the studio make no request (FR-008).
//   pickedServerGetsItsKey - a server that needs its key is named; one press asks it, and only it, with its key (FR-002..FR-004).
//   withoutStoredKeyNoPick - no key stored for the address: the sentence is shown, the button stays disabled (FR-003).
//   keyOfAnotherPort      - a key stored for one port is never used for a server on another port: not by a look, not by Retry (FR-004).
//   keyedServerBesideAnUnusableOne - another server answers without a usable model: the keyed one is still named and picked (FR-002, FR-003).
//   savedAddressIsNamedFirst, storedKeyIsNamedFirst - which of two servers that need a key is named (clarifications).
//   secondPressSavesNothing - the press never hands the keyboard to Save; Remove forgets the named server.
//   onlyThePickedOfTwo    - two servers need a key: only the picked one gets one, and it is its own (SC-003).
//   retrySendsOnlyItsOwnKey - Retry asks the saved connection with the key stored for that address, and nobody else (FR-007).
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>
#include <map>
#include <memory>

#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_settings_page.h"
#include "connect_claude_dialog.h"
#include "connection_status_indicator.h"
#include "mainwindow.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/providersettings.h"
#include "../support/mock_http_server.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mgtest::MockHttpServer;

namespace {

const QByteArray kModels = R"({"models":[{"type":"llm","key":"test/mock-local","display_name":"Mock Local",
 "loaded_instances":[{"id":"test/mock-local","config":{"context_length":32768}}],"max_context_length":32768}]})";

class MemoryStore : public qt::CredentialStore {  // never the machine's key store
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
    QString backendName() const override { return "memory (test)"; }
};

int portOf(const MockHttpServer& s) { return static_cast<int>(s.server.serverPort()); }
QString baseOf(const MockHttpServer& s) { return qt::detectBaseUrl(portOf(s)); }
bool hasAuthorization(const QByteArray& raw) { return raw.toLower().contains("\r\nauthorization:"); }
MockHttpServer::Reply answer(int status, const QByteArray& body) {
    MockHttpServer::Reply r;
    r.status = status;
    r.reason = status == 200 ? "OK" : "Unauthorized";
    r.body = body;
    return r;
}

struct Studio {
    QTemporaryDir dir;
    std::shared_ptr<MemoryStore> store = std::make_shared<MemoryStore>();
    std::vector<int> ports;  // where every look goes instead of 1234 (a real LM Studio may listen there)
    std::unique_ptr<MainWindow> w;

    QString keyFor(const MockHttpServer& s) const { return QStringLiteral("invented-local-key-%1").arg(portOf(s)); }
    void listenTo(const MockHttpServer& s, bool keyStored = true) {
        ports.push_back(portOf(s));
        if (keyStored) store->items[qt::compatibleTokenTarget(baseOf(s))] = keyFor(s);
    }
    bool open() {
        w.reset();
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.credentialStore = store;
        w = std::make_unique<MainWindow>(o);
        // The real detection, with this test's ports.
        const auto runner = [p = ports](qt::LocalDetectOptions opt, const std::atomic<bool>& cancel) {
            opt.ports = p;
            return qt::detectLocalModels(opt, cancel);
        };
        StudioAiConnection* conn = findStudioAiConnection(w.get());
        AiConnectionWiring* wire = wiring();
        if (!conn || !wire) return false;
        conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
        conn->setDetectRunner(runner);
        wire->setDetectRunner(runner);
        w->show();
        return QTest::qWaitForWindowExposed(w.get());
    }
    AiConnectionWiring* wiring() const { return w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring")); }
};

// What the listener saw, with every authorization value replaced: safe to print.
void printRequests(const char* what, const MockHttpServer& s) {
    for (const QByteArray& raw : s.requests) {
        std::printf("%s:", what);
        for (QByteArray line : raw.split('\n')) {
            line = line.trimmed();
            if (line.isEmpty()) break;
            if (line.toLower().startsWith("authorization:")) line = "Authorization: Bearer <the stored key, not printed>";
            std::printf(" | %s", line.constData());
        }
        std::printf("\n");
    }
    std::fflush(stdout);
}

int withKey(const MockHttpServer& s) {
    int n = 0;
    for (const QByteArray& raw : s.requests) n += hasAuthorization(raw) || raw.contains("invented-local-key") ? 1 : 0;
    return n;
}

}  // namespace

class TestMg4734FirstLookNoKey : public QObject {
    Q_OBJECT
    // Two servers need a key: the second one must be named and, on the press, be the only one asked with a key.
    static void pickNames(Studio& s, MockHttpServer& first, MockHttpServer& second) {
        QVERIFY(s.open());
        AiSettingsPage* page = s.wiring()->openAiSettings();
        QVERIFY(page);
        QTRY_VERIFY(first.requests.size() == 1 && second.requests.size() == 1);
        QTRY_VERIFY(!page->detector()->running());
        QVERIFY2(page->localStatus().contains(baseOf(second)), qPrintable(page->localStatus()));
        QVERIFY(page->useDetectedButton()->isEnabled());
        page->useDetectedButton()->click();
        QTRY_COMPARE(second.requests.size(), 2);
        QTRY_VERIFY(!page->detector()->running());
        QVERIFY(second.requests.at(1).contains("Bearer " + s.keyFor(second).toUtf8()));
        QCOMPARE(first.requests.size(), 1);
        QCOMPARE(withKey(first), 0);
    }
private slots:
    void initTestCase() { QVERIFY2(mg::ai::noLiveCalls(), "run this test through CTest: MG_NO_LIVE_CALLS=1 is not set"); }
    void connectAiSendsNoKey() {
        MockHttpServer srv;
        srv.body = kModels;
        Studio s;
        s.listenTo(srv);
        QVERIFY(s.open());
        auto* action = s.w->findChild<QAction*>(QStringLiteral("actionConnectAi"));
        QVERIFY(action);
        action->trigger();
        QTRY_VERIFY(!srv.requests.isEmpty());
        QTRY_VERIFY(s.w->findChild<LocalModelOfferDialog*>());  // the look has ended
        printRequests("Connect AI", srv);
        QCOMPARE(withKey(srv), 0);
        s.w->findChild<LocalModelOfferDialog*>()->cancelButton()->click();
    }

    void settingsSendNoKey() {
        MockHttpServer srv;
        srv.body = kModels;
        Studio s;
        s.listenTo(srv);
        QVERIFY(s.open());
        AiSettingsPage* page = s.wiring()->openAiSettings();
        QVERIFY(page);
        QTRY_COMPARE(srv.requests.size(), 1);
        QTRY_VERIFY(!page->detector()->running());
        printRequests("AI settings opened", srv);
        QCOMPARE(withKey(srv), 0);
        auto* detect = page->findChild<QPushButton*>(QStringLiteral("aiLocalDetect"));
        QVERIFY(detect);
        detect->click();
        QTRY_COMPARE(srv.requests.size(), 2);
        QTRY_VERIFY(!page->detector()->running());
        QCOMPARE(withKey(srv), 0);
        QVERIFY(page->useDetectedButton()->isEnabled());  // offered without a key, as before
    }

    void startAndReopenAskNobody() {
        MockHttpServer srv;
        srv.body = kModels;
        Studio s;
        s.listenTo(srv);
        for (int i = 0; i < 2; ++i) {
            {
                // The saved connection is this server, so that a look at start would have a reason to go there.
                QSettings st(s.dir.filePath("settings.ini"), QSettings::IniFormat);
                auto ps = qt::loadProviderSettings(st);
                ps.provider = qt::ProviderChoice::LocalCompatible;
                ps.localEndpoint = baseOf(srv);
                ps.localModel = QStringLiteral("test/mock-local");
                qt::saveProviderSettings(st, ps);
            }
            QVERIFY(s.open());
            QTest::qWait(700);
            QCOMPARE(srv.connections, 0);
            QVERIFY(s.w->close());
        }
    }

    void pickedServerGetsItsKey() {
        MockHttpServer srv;
        srv.script = {answer(401, R"({"error":"key needed"})"), answer(200, kModels)};
        Studio s;
        s.listenTo(srv);
        QVERIFY(s.open());
        AiSettingsPage* page = s.wiring()->openAiSettings();
        QVERIFY(page);
        QTRY_COMPARE(srv.requests.size(), 1);
        QTRY_VERIFY(!page->detector()->running());
        QCOMPARE(withKey(srv), 0);
        QVERIFY2(page->localStatus().contains(qt::detectStateText(qt::DetectState::TokenRequired)), qPrintable(page->localStatus()));
        QVERIFY2(page->localStatus().contains(QStringLiteral("127.0.0.1:%1").arg(portOf(srv))), qPrintable(page->localStatus()));
        QVERIFY2(page->useDetectedButton()->isEnabled(), "the server that needs its key cannot be picked");
        QTest::qWait(300);
        QCOMPARE(srv.requests.size(), 1);  // nothing goes out before the press
        page->useDetectedButton()->click();
        QTRY_COMPARE(srv.requests.size(), 2);
        QTRY_VERIFY(!page->detector()->running());
        printRequests("picked", srv);
        QVERIFY(srv.requests.at(1).contains("Bearer " + s.keyFor(srv).toUtf8()));
        QCOMPARE(withKey(srv), 1);
        QVERIFY(page->useDetectedButton()->isEnabled());
        QCOMPARE(page->useDetectedButton()->text(), QStringLiteral("Use local model Mock Local"));
        QVERIFY(!page->localStatus().contains("invented-local-key"));
        page->useDetectedButton()->click();  // uses the offer: nothing more is sent
        QCOMPARE(page->settings().localModel, QStringLiteral("test/mock-local"));
        QTest::qWait(200);
        QCOMPARE(srv.requests.size(), 2);
    }

    void withoutStoredKeyNoPick() {
        MockHttpServer srv;
        srv.script = {answer(401, "{}")};
        Studio s;
        s.listenTo(srv, false);
        s.store->items[qt::compatibleTokenTarget(QStringLiteral("http://localhost:%1/v1").arg(portOf(srv)))] = "invented-local-key-elsewhere";
        QVERIFY(s.open());
        AiSettingsPage* page = s.wiring()->openAiSettings();
        QVERIFY(page);
        QTRY_COMPARE(srv.requests.size(), 1);
        QTRY_VERIFY(!page->detector()->running());
        QVERIFY(page->localStatus().contains(qt::detectStateText(qt::DetectState::TokenRequired)));
        QVERIFY(!page->useDetectedButton()->isEnabled());
        QCOMPARE(withKey(srv), 0);
    }

    void retrySendsOnlyItsOwnKey() {
        MockHttpServer chosen, other;
        for (auto* srv : {&chosen, &other}) srv->body = R"({"object":"list","data":[{"id":"test/mock-local","object":"model"}]})";
        Studio s;
        s.listenTo(other);
        s.listenTo(chosen);
        {
            QSettings st(s.dir.filePath("settings.ini"), QSettings::IniFormat);
            auto ps = qt::loadProviderSettings(st);
            ps.provider = qt::ProviderChoice::LocalCompatible;
            ps.localEndpoint = baseOf(chosen);
            ps.localModel = QStringLiteral("test/mock-local");
            qt::saveProviderSettings(st, ps);
            qt::NetworkSettings net;
            net.mode = qt::NetworkMode::LocalOnly;  // MG-2335: Retry asks nobody while no mode is stored (it counts as Offline)
            qt::saveNetworkSettings(st, net);
        }
        QVERIFY(s.open());
        auto* status = s.wiring()->indicator();
        QVERIFY(status);
        status->onConnectRequested(static_cast<int>(ai::ProviderKind::LocalCompatible), QStringLiteral("local model"), QStringLiteral("test/mock-local"));
        status->onFailure(ai::makeFailure(ai::FailureKind::Network, "test.unreachable", "the server did not answer"));
        QVERIFY(!status->retryButton()->isHidden());
        QCOMPARE(chosen.connections + other.connections, 0);
        status->retryButton()->click();
        QTRY_COMPARE(chosen.requests.size(), 1);
        QTest::qWait(300);
        printRequests("Retry", chosen);
        QVERIFY(chosen.requests.at(0).contains("Bearer " + s.keyFor(chosen).toUtf8()));
        QVERIFY(!chosen.requests.at(0).contains(s.keyFor(other).toUtf8()));
        QCOMPARE(chosen.requests.size(), 1);
        QCOMPARE(other.connections, 0);
    }

    // Two ports of 127.0.0.1 are two servers.
    void keyOfAnotherPort() {
        MockHttpServer keyed, other;
        keyed.body = other.body = R"({"error":"key needed"})";
        keyed.status = other.status = 401;
        keyed.reason = other.reason = "Unauthorized";
        Studio s;
        s.listenTo(other, false);  // no key is stored for this one
        s.store->items[qt::compatibleTokenTarget(baseOf(keyed))] = s.keyFor(keyed);
        {
            QSettings st(s.dir.filePath("settings.ini"), QSettings::IniFormat);
            auto ps = qt::loadProviderSettings(st);
            ps.provider = qt::ProviderChoice::LocalCompatible;
            ps.localEndpoint = baseOf(other);
            ps.localModel = QStringLiteral("test/mock-local");
            qt::saveProviderSettings(st, ps);
            qt::NetworkSettings net;
            net.mode = qt::NetworkMode::LocalOnly;  // MG-2335: Retry asks nobody while no mode is stored (it counts as Offline)
            qt::saveNetworkSettings(st, net);
        }
        QVERIFY(s.open());
        AiSettingsPage* page = s.wiring()->openAiSettings();
        QVERIFY(page);
        QTRY_COMPARE(other.requests.size(), 1);
        QTRY_VERIFY(!page->detector()->running());
        QVERIFY(!page->useDetectedButton()->isEnabled());
        page->useDetectedButton()->click();
        auto* status = s.wiring()->indicator();
        QVERIFY(status);
        status->onConnectRequested(static_cast<int>(ai::ProviderKind::LocalCompatible), QStringLiteral("local model"), QStringLiteral("test/mock-local"));
        status->onFailure(ai::makeFailure(ai::FailureKind::Network, "test.unreachable", "the server did not answer"));
        status->retryButton()->click();
        QTRY_VERIFY(other.requests.size() >= 2);
        QTest::qWait(300);
        printRequests("key of another port", other);
        QCOMPARE(withKey(other), 0);  // no Authorization header at all
        QCOMPARE(keyed.connections, 0);
    }

    void keyedServerBesideAnUnusableOne_data() {
        QTest::addColumn<QByteArray>("list");
        QTest::addColumn<int>("state");
        QTest::newRow("no model loaded") << QByteArray(R"({"models":[{"type":"llm","key":"test/unloaded","display_name":"Unloaded","loaded_instances":[],"max_context_length":8192}]})")
                                         << static_cast<int>(qt::DetectState::NoChatModel);
        QTest::newRow("several, state unknown") << QByteArray(R"({"object":"list","data":[{"id":"test/a","object":"model"},{"id":"test/b","object":"model"}]})")
                                                << static_cast<int>(qt::DetectState::SeveralModels);
    }
    void keyedServerBesideAnUnusableOne() {
        QFETCH(QByteArray, list);
        QFETCH(int, state);
        MockHttpServer open, keyed;
        open.body = list;
        keyed.script = {answer(401, "{}"), answer(200, kModels)};
        Studio s;
        s.listenTo(open, false);
        s.listenTo(keyed);
        QVERIFY(s.open());
        AiSettingsPage* page = s.wiring()->openAiSettings();
        QVERIFY(page);
        QTRY_COMPARE(keyed.requests.size(), 1);
        QTRY_VERIFY(!page->detector()->running());
        for (const QString& part : {qt::detectStateText(static_cast<qt::DetectState>(state)), qt::detectStateText(qt::DetectState::TokenRequired), baseOf(keyed)})
            QVERIFY2(page->localStatus().contains(part), qPrintable(page->localStatus()));
        QVERIFY(page->useDetectedButton()->isEnabled());
        const auto asked = open.requests.size();
        page->useDetectedButton()->click();
        QTRY_COMPARE(keyed.requests.size(), 2);
        QTRY_VERIFY(!page->detector()->running());
        QVERIFY(keyed.requests.at(1).contains("Bearer " + s.keyFor(keyed).toUtf8()));
        QCOMPARE(open.requests.size(), asked);  // only the picked server is asked
        QCOMPARE(withKey(open), 0);
        QCOMPARE(page->useDetectedButton()->text(), QStringLiteral("Use local model Mock Local"));
    }

    // Two servers need a key and both keys are stored; the second is the saved connection.
    void savedAddressIsNamedFirst() {
        MockHttpServer first, second;
        for (auto* srv : {&first, &second}) srv->script = {answer(401, "{}"), answer(401, "{}")};
        Studio s;
        s.listenTo(first);
        s.listenTo(second);
        {
            QSettings st(s.dir.filePath("settings.ini"), QSettings::IniFormat);
            auto ps = qt::loadProviderSettings(st);
            ps.localEndpoint = baseOf(second);
            qt::saveProviderSettings(st, ps);
        }
        pickNames(s, first, second);
    }
    // The first of two servers has no stored key.
    void storedKeyIsNamedFirst() {
        MockHttpServer first, second;
        for (auto* srv : {&first, &second}) srv->script = {answer(401, "{}"), answer(401, "{}")};
        Studio s;
        s.listenTo(first, false);
        s.listenTo(second);
        pickNames(s, first, second);
    }

    void secondPressSavesNothing() {
        MockHttpServer srv;
        srv.script = {answer(401, "{}"), answer(401, "{}"), answer(500, "{}"), answer(500, "{}"), answer(500, "{}")};
        Studio s;
        s.listenTo(srv);
        QVERIFY(s.open());
        AiSettingsPage* page = s.wiring()->openAiSettings();
        QVERIFY(page);
        QTRY_COMPARE(srv.requests.size(), 1);
        QTRY_VERIFY(!page->detector()->running());
        auto* use = page->useDetectedButton();
        auto* save = page->findChild<QPushButton*>(QStringLiteral("aiLocalSave"));
        QVERIFY(save && use->isEnabled());
        int saved = 0;
        connect(save, &QPushButton::clicked, page, [&saved] { ++saved; });
        QTRY_VERIFY((use->window()->activateWindow(), use->setFocus(), use->hasFocus()));
        for (int press = 0; press < 3; ++press) {  // during the look, after a refused key, after an answer without a list
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Space);
            QVERIFY(QApplication::focusWidget() != save);
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Space);
            QTRY_VERIFY(!page->detector()->running());
            QVERIFY(QApplication::focusWidget() != save);
        }
        QCOMPARE(saved, 0);
        // Remove forgets the named server: a press asks nobody.
        (void)page->removeLocalConnection();
        const auto asked = srv.requests.size();
        QVERIFY(!use->isEnabled());
        (void)page->useDetectedModel();
        QTest::qWait(200);
        QCOMPARE(srv.requests.size(), asked);
    }

    void onlyThePickedOfTwo() {
        MockHttpServer first, second;
        for (auto* srv : {&first, &second}) srv->script = {answer(401, "{}"), answer(401, "{}")};
        Studio s;
        s.listenTo(first);
        s.listenTo(second);
        QVERIFY(s.open());
        AiSettingsPage* page = s.wiring()->openAiSettings();
        QVERIFY(page);
        QTRY_VERIFY(first.requests.size() == 1 && second.requests.size() == 1);
        QTRY_VERIFY(!page->detector()->running());
        QCOMPARE(withKey(first) + withKey(second), 0);
        QVERIFY(page->localStatus().contains(QStringLiteral("127.0.0.1:%1").arg(portOf(first))));
        page->useDetectedButton()->click();
        QTRY_COMPARE(first.requests.size(), 2);
        QTRY_VERIFY(!page->detector()->running());
        QTest::qWait(200);
        QVERIFY(first.requests.at(1).contains("Bearer " + s.keyFor(first).toUtf8()));
        QVERIFY(!first.requests.at(1).contains(s.keyFor(second).toUtf8()));
        QCOMPARE(second.requests.size(), 1);  // the other server is not asked again
        QCOMPARE(withKey(second), 0);
        QVERIFY2(page->localStatus().contains(qt::detectStateText(qt::DetectState::TokenRequired)), "a refused key is not said");
    }
};

MG_QTEST_MAIN(test_mg4734_first_look_no_key, TestMg4734FirstLookNoKey)
#include "test_mg4734_first_look_no_key.moc"
