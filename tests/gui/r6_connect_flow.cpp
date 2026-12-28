// MG-828 (R6-252), RP-178 F1-01/F1-02: the REAL studio connection flow (StudioConnectionFlow, not a mock flow) in an
// offscreen Studio 2.0 window. Nothing is contacted: the local detection is a scripted runner (no socket), the Claude
// model list is a scripted MOCK port that must see 0 requests, and the provider factory must build 0 chains.
//   localNotReadyExplained (gui.r6_connect_local_not_ready_explained)
//     US1-1/US1-2: for NoServer, NoChatModel, SeveralModels, TokenRequired and Malformed the Connect Claude status line
//     contains that state's sentence and "Open AI settings" / "Compose offline" are visible with accessible names;
//     US1-3: Compose offline -> offline with exactly one new announcement; US1-4: Open AI settings -> the AI settings
//     page is shown and the offer is back to Offered.
//   cancelRestoresOffer (gui.r6_connect_cancel_restores_offer)
//     US2-1: start screen, NoServer, Cancel the Connect Claude dialog -> Offered, "Not connected...", the key check still
//     refuses (offer.not_accepted); US2-2: a found local model, Cancel the offer -> mode and provider as before;
//     US2-3: offline session, File > Connect AI, Cancel -> Offline, no new announcement; US2-4: 0 outbound contacts.
#include "mg_test_main.h"
#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <map>
#include <memory>

#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_settings_page.h"
#include "connect_claude_dialog.h"
#include "mainwindow.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/online_offer.h"
#include "midigenesis/qt/local_detect.h"
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

class MemoryStore : public qt::CredentialStore {  // test credential store: never the Windows Credential Manager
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

struct MockModels : ai::ClaudeModelsPort {  // scripted MOCK: every request is counted and fails; must stay at 0
    std::atomic<int> calls{0};
    ai::ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        ++calls;
        return {ai::makeFailure(ai::FailureKind::Network, "mock.unexpected", "no request expected (mock)"), {}};
    }
    bool isMock() const override { return true; }
};

MainWindow::Options opts(QTemporaryDir& d, std::shared_ptr<qt::CredentialStore> store) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.credentialStore = std::move(store);
    return o;
}

qt::LocalModelOffer scriptedOffer() {
    qt::LocalModelOffer offer;
    offer.model.id = QStringLiteral("test/mock-local-27b");
    offer.model.displayName = QStringLiteral("Mock Local 27B");
    offer.model.type = QStringLiteral("llm");
    offer.model.loaded = true;
    offer.model.loadedKnown = true;
    offer.model.loadedContextTokens = 32768;
    offer.model.baseUrl = QStringLiteral("http://127.0.0.1:1234/v1");
    offer.model.source = qt::ListSource::NativeV1;
    offer.params = qt::deriveLocalParameters(offer.model);
    offer.label = QStringLiteral("Use local model Mock Local 27B");
    return offer;
}

// One studio window with every contact seam scripted.
struct Harness {
    QTemporaryDir dir;
    std::shared_ptr<MemoryStore> store = std::make_shared<MemoryStore>();
    std::shared_ptr<MockModels> models = std::make_shared<MockModels>();
    std::shared_ptr<std::atomic<int>> detects = std::make_shared<std::atomic<int>>(0);
    std::shared_ptr<std::atomic<int>> state = std::make_shared<std::atomic<int>>(static_cast<int>(qt::DetectState::NoServer));
    int chains = 0;
    std::unique_ptr<MainWindow> w;
    StudioAiConnection* conn = nullptr;

    bool setUp() {
        w = std::make_unique<MainWindow>(opts(dir, store));
        conn = findStudioAiConnection(w.get());
        if (!conn) return false;
        auto runner = [d = detects, s = state](const qt::LocalDetectOptions& o, const std::atomic<bool>&) {  // scripted: no socket
            ++*d;
            qt::LocalDetectResult r;
            r.trigger = o.trigger;
            r.state = static_cast<qt::DetectState>(s->load());
            r.detail = qt::detectStateText(r.state);
            if (r.state == qt::DetectState::Found) r.offer = scriptedOffer();
            return r;
        };
        conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
        conn->setDetectRunner(runner);
        if (auto* wiring = w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"))) wiring->setDetectRunner(runner);
        auto m = models;
        conn->setModelsPortFactory([m] { return m; });
        w->providerFactory().setObserver([this](const qt::ChainRecord&) { ++chains; });
        w->show();
        return QTest::qWaitForWindowExposed(w.get());
    }
    void setState(qt::DetectState s) { state->store(static_cast<int>(s)); }
    StudioShell* shell() const { return w->studioShell(); }
    ai::OnlineOfferPolicy& offer() const { return w->studioShell()->onlineOffer(); }
};

template <class T>
T* waitForVisible(QObject* root) {
    for (int i = 0; i < 300; ++i) {
        for (auto* c : root->findChildren<T*>())
            if (c->isVisible()) return c;
        QTest::qWait(20);
    }
    return nullptr;
}
bool waitHidden(QWidget* wdg) {
    QPointer<QWidget> p(wdg);
    for (int i = 0; i < 300; ++i) {
        if (!p || !p->isVisible()) return true;
        QTest::qWait(20);
    }
    return false;
}
ConnectClaudeDialog* composeWithAiFromStart(Harness& h, StartScreenDialog*& s) {
    s = h.shell()->openStartScreen();
    if (!s) return nullptr;
    QTest::qWait(50);
    s->composeAiButton()->click();
    return waitForVisible<ConnectClaudeDialog>(h.w.get());
}
AiSettingsPage* visibleSettingsPage() {
    for (QWidget* top : QApplication::topLevelWidgets()) {
        if (auto* p = qobject_cast<AiSettingsPage*>(top); p && p->isVisible()) return p;
        for (auto* p : top->findChildren<AiSettingsPage*>())
            if (p->isVisible()) return p;
    }
    return nullptr;
}

}  // namespace

class R6ConnectFlow : public QObject {
    Q_OBJECT
private slots:
    void localNotReadyExplained();
    void cancelRestoresOffer();
};

void R6ConnectFlow::localNotReadyExplained() {
    const qt::DetectState states[] = {qt::DetectState::NoServer, qt::DetectState::NoChatModel, qt::DetectState::SeveralModels,
                                      qt::DetectState::TokenRequired, qt::DetectState::Malformed};
    int expectedDetects = 0;
    Harness h;
    QVERIFY(h.setUp());
    QCOMPARE(h.shell()->connectionFlow()->name(), QString("studio"));  // the real flow
    for (qt::DetectState st : states) {
        const QString sentence = qt::detectStateText(st);
        QVERIFY(!sentence.isEmpty());
        h.setState(st);
        StartScreenDialog* s = nullptr;
        ConnectClaudeDialog* d = composeWithAiFromStart(h, s);
        QVERIFY2(d, qPrintable("Connect Claude step for " + qt::detectStateName(st)));
        ++expectedDetects;
        QCOMPARE(h.detects->load(), expectedDetects);
        // US1-1/US1-2: the state's own sentence, never empty, never another state's sentence.
        auto* status = d->findChild<QLabel*>(QStringLiteral("connectClaudeStatus"));
        QVERIFY(status);
        QVERIFY2(status->text().contains(sentence), qPrintable(qt::detectStateName(st) + ": status '" + status->text() + "'"));
        for (qt::DetectState other : states)
            if (other != st) QVERIFY(!status->text().contains(qt::detectStateText(other)));
        auto* settingsBtn = d->findChild<QPushButton*>(QStringLiteral("connectClaudeOpenAiSettings"));
        auto* offlineBtn = d->findChild<QPushButton*>(QStringLiteral("connectClaudeComposeOffline"));
        QVERIFY(settingsBtn && offlineBtn);
        QVERIFY(settingsBtn->isVisible() && offlineBtn->isVisible());
        QVERIFY(!settingsBtn->accessibleName().isEmpty() && !offlineBtn->accessibleName().isEmpty());
        QVERIFY(!settingsBtn->isDefault() && !offlineBtn->isDefault());
        QVERIFY(settingsBtn->focusPolicy() & Qt::TabFocus);
        QVERIFY(offlineBtn->focusPolicy() & Qt::TabFocus);
        // The key field stays usable: the sentence never blocks the Claude path (FR-002).
        QVERIFY(d->findChild<QLineEdit*>(QStringLiteral("connectClaudeKey"))->isEnabled());
        if (st == qt::DetectState::Malformed) {
            // US1-4: Open AI settings -> the AI settings page is shown and the offer is back to Offered.
            settingsBtn->click();
            QVERIFY(waitHidden(d));
            QVERIFY(QTest::qWaitFor([] { return visibleSettingsPage() != nullptr; }, 5000));
            QCOMPARE(h.offer().mode(), ai::OfferMode::Offered);
            QVERIFY(!h.offer().target());
            QVERIFY(!h.conn->contactAllowedForClaude());
            QVERIFY(s->stateLabel()->text().startsWith(QStringLiteral("Not connected")));
            if (auto* p = visibleSettingsPage()) p->window()->close();
            QTest::qWait(100);
        } else {
            QTest::keyClick(d, Qt::Key_Escape);  // cancel; the next state starts from the restored offer
            QVERIFY(waitHidden(d));
            QCOMPARE(h.offer().mode(), ai::OfferMode::Offered);
        }
        if (s && s->isVisible()) s->close();
        QTest::qWait(50);
    }
    // US1-3: Compose offline from the Connect Claude step -> offline, exactly one new announcement.
    h.setState(qt::DetectState::NoChatModel);
    StartScreenDialog* s = nullptr;
    ConnectClaudeDialog* d = composeWithAiFromStart(h, s);
    QVERIFY(d);
    const size_t before = h.offer().announcements().size();
    d->findChild<QPushButton*>(QStringLiteral("connectClaudeComposeOffline"))->click();
    QVERIFY(waitHidden(d));
    QVERIFY(QTest::qWaitFor([&h] { return h.offer().mode() == ai::OfferMode::Offline; }, 5000));
    QCOMPARE(h.offer().announcements().size(), before + 1);
    QCOMPARE(QString::fromStdString(h.offer().announcements().back().reasonId), QString("declined"));
    QVERIFY(!h.conn->contactAllowedForClaude());
    // US2-4 for this test: nothing was contacted.
    QCOMPARE(h.models->calls.load(), 0);
    QCOMPARE(h.chains, 0);
    qInfo("local not ready explained: 5 states, %d scripted detections, 0 model-list requests, 0 chains", h.detects->load());
}

void R6ConnectFlow::cancelRestoresOffer() {
    Harness h;
    QVERIFY(h.setUp());
    QCOMPARE(h.shell()->connectionFlow()->name(), QString("studio"));  // the real flow, not the MockFlow
    // US2-1: start screen, NoServer, Cancel the Connect Claude dialog.
    QCOMPARE(h.offer().mode(), ai::OfferMode::Offered);
    h.setState(qt::DetectState::NoServer);
    StartScreenDialog* s = nullptr;
    ConnectClaudeDialog* d = composeWithAiFromStart(h, s);
    QVERIFY(d);
    QCOMPARE(h.offer().mode(), ai::OfferMode::Accepted);  // the journey accepted Claude while its step is open
    d->findChild<QPushButton*>(QStringLiteral("connectClaudeClose"))->click();
    QVERIFY(waitHidden(d));
    QVERIFY(QTest::qWaitFor([s] { return s->composeAiButton()->isEnabled(); }, 5000));
    QCOMPARE(h.offer().mode(), ai::OfferMode::Offered);
    QVERIFY(!h.offer().target());
    QCOMPARE(h.offer().choice(), ai::OfferChoice::Undecided);
    QVERIFY2(s->stateLabel()->text().startsWith(QStringLiteral("Not connected")), qPrintable(s->stateLabel()->text()));
    QVERIFY(!h.conn->contactAllowedForClaude());
    auto check = h.conn->claudeChecker()();
    QVERIFY(!check.ok);
    QCOMPARE(QString::fromStdString(check.failure.code), QString("offer.not_accepted"));
    s->close();
    QTest::qWait(50);

    // US2-2: a found local model; Cancel the local-model offer -> mode and provider as before.
    h.setState(qt::DetectState::Found);
    const ai::OfferSnapshot before = h.offer().snapshot();
    s = h.shell()->openStartScreen();
    QVERIFY(s);
    QTest::qWait(50);
    s->composeAiButton()->click();
    auto* offerDlg = waitForVisible<LocalModelOfferDialog>(h.w.get());
    QVERIFY(offerDlg);
    offerDlg->cancelButton()->click();
    QVERIFY(waitHidden(offerDlg));
    QVERIFY(QTest::qWaitFor([s] { return s->composeAiButton()->isEnabled(); }, 5000));
    QCOMPARE(h.offer().mode(), before.mode);
    QCOMPARE(h.offer().target().has_value(), before.target.has_value());
    QCOMPARE(h.offer().choice(), before.choice);
    QVERIFY(s->stateLabel()->text().startsWith(QStringLiteral("Not connected")));
    s->close();
    QTest::qWait(50);

    // US2-3: an offline session; File > Connect AI; Cancel -> offline again, no new announcement.
    (void)h.offer().chooseOffline();
    QCOMPARE(h.offer().mode(), ai::OfferMode::Offline);
    const size_t announced = h.offer().announcements().size();
    h.setState(qt::DetectState::NoServer);
    QVERIFY(h.shell()->connectAi());
    d = waitForVisible<ConnectClaudeDialog>(h.w.get());
    QVERIFY(d);
    QTest::keyClick(d, Qt::Key_Escape);
    QVERIFY(waitHidden(d));
    QTest::qWait(50);
    QCOMPARE(h.offer().mode(), ai::OfferMode::Offline);
    QCOMPARE(h.offer().choice(), ai::OfferChoice::Offline);
    QVERIFY(!h.offer().target());
    QCOMPARE(h.offer().announcements().size(), announced);
    QVERIFY(!h.conn->contactAllowedForClaude());

    // US2-4: nothing was contacted.
    QCOMPARE(h.detects->load(), 3);
    QCOMPARE(h.models->calls.load(), 0);
    QCOMPARE(h.chains, 0);
    qInfo("cancel restores offer: 3 journeys cancelled, 3 scripted detections, 0 model-list requests, 0 chains");
}

MG_QTEST_MAIN(r6_connect_flow, R6ConnectFlow)
#include "r6_connect_flow.moc"
