// MG-4105: a composer session run going in the real studio window ends when the Models panel changes the network
// settings its provider was built with (what arrived stays, nothing is resent); equal settings and no run change nothing.
// The provider is a scripted MOCK that holds its answer until it is cancelled or released (no network, no key, not a real
// model). The Claude API route's retire (route.api.retired) is checked in core.api_verb_route (retireCase).
// MG-4227: the same for a run whose provider is handed in by the caller (the AI song flow's generation and a resumed run, MG-592):
// Offline ends it with "Offline stopped the run; the results that arrived are kept.", equal settings keep it, another network change
// ends it with MG-4105's wording.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <cstdio>
#include <chrono>
#include <memory>
#include <thread>

#include "composer_session.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/netpolicy.h"

using namespace mg;
using namespace mg::gui;

namespace {

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Running work fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

// Scripted MOCK: every request waits until cancel() or release (at most 30 s), so a run is reliably "going".
class HoldingMock : public ai::ModelProvider {
public:
    std::atomic<int> requests{0};
    std::atomic<bool> entered{false}, released{false}, cancelled{false};
    std::string name() const override { return "mock-holding"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = ai::ProviderKind::Mock;
        c.remote = false;
        c.requiresConsent = false;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++requests;
        entered = true;
        for (int i = 0; i < 6000 && !released && !cancelled; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        if (cancelled)
            return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Cancelled, "mock.cancelled", "cancelled (mock)"));
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.text = R"({"commentary":"Symbolic findings summarized."})";
        r.stopReason = ai::StopReason::EndTurn;
        r.usage.reported = true;
        r.usage.outputTokens = 8;
        return r;
    }
    void cancel() override { cancelled = true; }
};

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}

struct Rig {
    QTemporaryDir d;
    std::unique_ptr<MainWindow> w;
    std::shared_ptr<HoldingMock> mock = std::make_shared<HoldingMock>();
    ComposerSessionPanel* session = nullptr;

    bool start() {
        w = std::make_unique<MainWindow>(opts(d));
        session = w->composerSession();
        if (!session || !w->models() || !w->mglEditor()) return false;
        w->models()->setNetworkMode(qt::NetworkMode::LocalOnly);  // the settings the run's provider is built with
        auto m = mock;
        session->setProviderSupplier([m] { return ComposerSessionPanel::ProviderAccess{m, {}, {}}; });
        w->mglEditor()->setPlanText(QString::fromUtf8(kPlan));
        session->providerCheck()->setChecked(true);
        if (!session->startFromPlan()) return false;
        return QTest::qWaitFor([&] { return mock->entered.load(); }, 20000);
    }
    // MG-4227: the run the AI song flow starts, with its connection's provider handed in (no supplier is asked).
    bool startHandedIn() {
        w = std::make_unique<MainWindow>(opts(d));
        session = w->composerSession();
        if (!session || !w->models()) return false;
        w->models()->setNetworkMode(qt::NetworkMode::LocalOnly);
        session->setProviderSupplier([] {
            qWarning("the window's supplier was asked for a run with a handed-in provider");
            return ComposerSessionPanel::ProviderAccess{};
        });
        ComposerSessionService::StartParams p;
        p.useProvider = true;
        if (!session->service()->startFromPlanText(QString::fromUtf8(kPlan), p, mock)) return false;
        return QTest::qWaitFor([&] { return mock->entered.load(); }, 20000);
    }
    ~Rig() {
        mock->released = true;  // never leave a run waiting on the mock
        if (session) (void)QTest::qWaitFor([&] { return !session->isRunning(); }, 30000);
    }
};

}  // namespace

class TestRunningWorkFollowsOffline : public QObject {
    Q_OBJECT
private slots:
    void offlineEndsRun();
    void equalSettingsKeepRun();
    void noRunNothing();
    void offlineEndsHandedInRun();       // MG-4227 US1 scenario 1
    void equalSettingsKeepHandedInRun();  // MG-4227 US1 scenario 2
    void otherChangeEndsHandedInRun();    // MG-4227 US1 scenario 3
};

// US1 scenario 1, SC-001: Offline ends the run within 10 s; the mock sees no further request.
void TestRunningWorkFollowsOffline::offlineEndsRun() {
    Rig r;
    QVERIFY2(r.start(), qPrintable(r.session ? r.session->statusText() : QStringLiteral("no composer session")));
    QVERIFY(r.session->isRunning());
    const int sent = r.mock->requests.load();
    const std::size_t rowsBefore = r.session->service()->proposalRows().size();  // what arrived so far
    r.w->models()->setNetworkMode(qt::NetworkMode::Offline);
    // MG-4227 FR-004: Offline names itself in the status (any other change keeps MG-4105's wording).
    QVERIFY2(r.session->statusText().startsWith("Offline stopped the run; the results that arrived are kept."),
             qPrintable(r.session->statusText()));
    QVERIFY(r.mock->cancelled.load());
    QTRY_VERIFY_WITH_TIMEOUT(!r.session->isRunning(), 10000);
    QCOMPARE(r.mock->requests.load(), sent);  // nothing resent
    QVERIFY(r.session->service()->proposalRows().size() >= rowsBefore);  // what arrived stays
    QCOMPARE(r.session->coordinator()->status(), orch::SessionStatus::Cancelled);
}

// US1 scenario 2, SC-002: a change that leaves the network settings equal does not end the run.
void TestRunningWorkFollowsOffline::equalSettingsKeepRun() {
    Rig r;
    QVERIFY2(r.start(), qPrintable(r.session ? r.session->statusText() : QStringLiteral("no composer session")));
    r.w->models()->setNetworkMode(qt::NetworkMode::LocalOnly);  // stored again, same settings
    QCoreApplication::processEvents();
    QVERIFY(r.session->isRunning());
    QVERIFY(!r.mock->cancelled.load());
    QVERIFY(!r.session->statusText().contains("network settings changed"));
    QVERIFY(!r.session->statusText().contains("Offline stopped the run"));
    r.mock->released = true;
    QTRY_VERIFY_WITH_TIMEOUT(!r.session->isRunning(), 30000);
    QVERIFY(!r.mock->cancelled.load());
}

// US1 scenario 3: no run going, a change does nothing (the next run reads the new settings).
void TestRunningWorkFollowsOffline::noRunNothing() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    ComposerSessionPanel* s = w.composerSession();
    QVERIFY(s && w.models());
    const QString before = s->statusText();
    w.models()->setNetworkMode(qt::NetworkMode::LocalOnly);
    w.models()->setNetworkMode(qt::NetworkMode::Offline);
    QVERIFY(!s->isRunning());
    QCOMPARE(s->statusText(), before);
}

// MG-4227 US1 scenario 1, SC-001, SC-003: Offline ends a run with a handed-in provider within 10 s; the mock sees no further
// request; what arrived stays; the status names Offline.
void TestRunningWorkFollowsOffline::offlineEndsHandedInRun() {
    Rig r;
    QVERIFY2(r.startHandedIn(), qPrintable(r.session ? r.session->statusText() : QStringLiteral("no composer session")));
    QVERIFY(r.session->isRunning());
    const int sent = r.mock->requests.load();
    const std::size_t rowsBefore = r.session->service()->proposalRows().size();
    r.w->models()->setNetworkMode(qt::NetworkMode::Offline);
    QVERIFY2(r.mock->cancelled.load(), "the run with a handed-in provider was not stopped when Offline was chosen");
    QVERIFY2(r.session->statusText().startsWith("Offline stopped the run; the results that arrived are kept."),
             qPrintable(r.session->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(!r.session->isRunning(), 10000);
    QCOMPARE(r.mock->requests.load(), sent);  // no further role or tool round, nothing resent
    QVERIFY(r.session->service()->proposalRows().size() >= rowsBefore);
    QCOMPARE(r.session->coordinator()->status(), orch::SessionStatus::Cancelled);
}

// MG-4227 US1 scenario 2, SC-002: settings stored again unchanged keep the run.
void TestRunningWorkFollowsOffline::equalSettingsKeepHandedInRun() {
    Rig r;
    QVERIFY2(r.startHandedIn(), qPrintable(r.session ? r.session->statusText() : QStringLiteral("no composer session")));
    r.w->models()->setNetworkMode(qt::NetworkMode::LocalOnly);
    QCoreApplication::processEvents();
    QVERIFY(r.session->isRunning());
    QVERIFY(!r.mock->cancelled.load());
    r.mock->released = true;
    QTRY_VERIFY_WITH_TIMEOUT(!r.session->isRunning(), 30000);
    QVERIFY(!r.mock->cancelled.load());
}

// MG-4227 US1 scenario 3: another network change (Approved remote) ends the run with MG-4105's wording.
void TestRunningWorkFollowsOffline::otherChangeEndsHandedInRun() {
    Rig r;
    QVERIFY2(r.startHandedIn(), qPrintable(r.session ? r.session->statusText() : QStringLiteral("no composer session")));
    const int sent = r.mock->requests.load();
    r.w->models()->setNetworkMode(qt::NetworkMode::ApprovedRemote);
    QVERIFY(r.mock->cancelled.load());
    QVERIFY2(r.session->statusText().startsWith("The network settings changed while the run was going."),
             qPrintable(r.session->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(!r.session->isRunning(), 10000);
    QCOMPARE(r.mock->requests.load(), sent);
}

MG_QTEST_MAIN(test_running_work_follows_offline, TestRunningWorkFollowsOffline)
#include "test_running_work_follows_offline.moc"
