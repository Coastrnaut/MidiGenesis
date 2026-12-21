// MG-2574 (R8-301, extends MG-585), ledger AC-1: the decline-to-offline-compose flow in an offscreen Studio 2.0 window.
// The offer is shown (policy Offered), a Claude provider is configured, the planted consent prompt answers "Do not
// allow": the offer policy records one consent_declined fallback, the AI song flow says nothing was sent and suggests
// Continue offline, Continue offline makes the built-in plan, the AI status stays offline, and nothing is contacted:
// 0 model-list requests (MOCK port), 0 provider chains built, 0 plan requests recorded, no consent stored. A second AI
// request asks for consent again (a decline is not stored). Registered also as backlog.r8_301.ac01.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <map>
#include <memory>

#include "ai_connection.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "connection_status_indicator.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/online_offer.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/providersettings.h"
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
    o.workspaceDir = d.filePath("declined.mgworkspace");
    o.credentialStore = std::move(store);
    return o;
}

QWidget* tab(MainWindow& w, const char* id) {
    auto* tabs = w.findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(id)) return tabs->widget(i);
    return nullptr;
}

std::size_t events(ws::WorkspaceService& svc, const char* kind) {
    auto rd = std::move(svc.store().read()).take();
    std::size_t n = 0;
    for (const auto& e : rd->events(100000).value()) n += e.kind == kind ? 1 : 0;
    return n;
}

void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}

}  // namespace

class TestDeclinedConsentOffline : public QObject {
    Q_OBJECT
private slots:
    void declineLeadsToOfflineCompose();
};

void TestDeclinedConsentOffline::declineLeadsToOfflineCompose() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        qt::ProviderSettings ps;
        ps.provider = qt::ProviderChoice::Claude;
        ps.claudeModel = QStringLiteral("claude-opus-mock-8");
        qt::saveProviderSettings(s, ps);
    }
    auto store = std::make_shared<MemoryStore>();
    auto models = std::make_shared<MockModels>();
    std::atomic<int> chains{0};
    int prompts = 0;
    auto w = std::make_unique<MainWindow>(opts(d, store));
    w->setConsentPrompter([&prompts](const qt::ConsentRequest&) {
        ++prompts;
        return qt::ConsentScope::None;  // "Do not allow"
    });
    StudioAiConnection* conn = findStudioAiConnection(w.get());
    QVERIFY(conn);
    conn->setModelsPortFactory([models] { return models; });
    w->providerFactory().setObserver([&chains](const qt::ChainRecord&) { ++chains; });
    w->show();
    QVERIFY(QTest::qWaitForWindowExposed(w.get()));
    ai::OnlineOfferPolicy& offer = w->studioShell()->onlineOffer();
    QCOMPARE(offer.mode(), ai::OfferMode::Offered);  // the offer is shown; nothing accepted yet
    ws::WorkspaceService* svc = w->document()->workspaceService();
    QVERIFY(svc);
    AiSongFlow* flow = w->studioShell()->aiSongFlow();
    QVERIFY(flow);

    QVERIFY(w->composeWithAi());
    settle();
    auto* briefTab = qobject_cast<BriefPanel*>(tab(*w, "brief"));
    QVERIFY(briefTab);
    composer::SongBrief brief;
    brief.prompt = "A short calm piano piece.";
    briefTab->setBrief(brief);
    auto* panel = qobject_cast<AiSongFlowPanel*>(tab(*w, "ai_song"));
    QVERIFY(panel);

    // Ask for the AI plan: consent is asked and declined.
    QVERIFY(!panel->triggerPrimary());
    settle();
    QCOMPARE(prompts, 1);
    QCOMPARE(offer.mode(), ai::OfferMode::Fallback);
    QCOMPARE(offer.announcements().size(), std::size_t(1));
    const ai::FallbackAnnouncement& a = offer.announcements().back();
    QCOMPARE(QString::fromStdString(a.reasonId), QString("consent_declined"));
    QVERIFY(QString::fromStdString(a.message).contains("nothing was sent"));
    QVERIFY(QString::fromStdString(a.retryHint).contains("Continue offline"));
    QVERIFY(flow->fallbackAnnounced());
    const QString status = panel->statusLabel()->text();
    QVERIFY2(status.contains("network use was not allowed, so nothing was sent") && status.contains("Continue offline"), qPrintable(status));
    QVERIFY(panel->offlineButton()->isVisible());

    // Continue offline: the built-in plan, carrying the decline as its fallback reason.
    panel->offlineButton()->click();
    settle();
    QCOMPARE(flow->step(), composer::AiFlowStep::Review);
    QVERIFY(flow->proposal() && flow->proposal()->provenance.source == orch::kPlanSourceOffline);
    QVERIFY(QString::fromStdString(flow->proposal()->provenance.fallbackReason).contains("network use was not allowed"));

    // Nothing was contacted or stored; the status is offline.
    QCOMPARE(models->calls.load(), 0);
    QCOMPARE(chains.load(), 0);
    QCOMPARE(events(*svc, orch::kLlmPlanRequestEvent), std::size_t(0));
    QVERIFY(store->items.empty());
    {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        QCOMPARE(w->consentStore().grantFor(qt::consentRequestFor(qt::loadProviderSettings(s))), qt::ConsentScope::None);
    }
    auto* indicator = w->findChild<ConnectionStatusIndicator*>();
    QVERIFY(indicator);
    QVERIFY2(indicator->text().startsWith("AI: offline"), qPrintable(indicator->text()));
    QVERIFY(!offer.mayContact(ai::ProviderTarget{"claude", ai::ProviderKind::Claude, true}, false).allowed);

    // The decline is not stored: the next AI request asks again (and is declined again, still nothing sent).
    const auto again = conn->songConnection();
    QVERIFY(!again.provider);
    QCOMPARE(prompts, 2);
    QCOMPARE(chains.load(), 0);
    QCOMPARE(models->calls.load(), 0);
}

MG_QTEST_MAIN(test_declined_consent_offline, TestDeclinedConsentOffline)
#include "test_declined_consent_offline.moc"
