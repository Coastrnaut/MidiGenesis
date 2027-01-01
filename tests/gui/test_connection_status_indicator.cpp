// MG-590 persistent AI connection status widget: text for every state (never colour alone), Retry visibility and
// keyboard reachability, alert-center posts for every announced transition (assertive for failures), Retry emits a
// check of the SAME provider and never twice in a row. No provider, no network: failures are typed values.
// MG-4558 (uncertainCountShown): in a real studio window the status names the open song folder's requests with no known
// outcome, after open, reopen and a settle; nothing is sent or resent.
#include "mg_test_main.h"
#include <QLabel>
#include <QSignalSpy>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>
#include <vector>

#include "ai_connection_wiring.h"
#include "connection_status_indicator.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/qt/midi_devices.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::ai;
using mg::gui::ConnectionStatusIndicator;

class TestConnectionStatusIndicator : public QObject {
    Q_OBJECT
private slots:
    void startsOfflineWithoutRetry();
    void connectingThenConnected();
    void everyFailureFallsBackAnnouncedWithRetry();
    void retryChecksSameProviderOnce();
    void budgetStopAndGoingOffline();
    void requestLevelFailureIsSilent();
    void uncertainCountShown();  // MG-4558
};

namespace {
struct Posted { QString text; bool assertive; };
}

void TestConnectionStatusIndicator::startsOfflineWithoutRetry() {
    std::vector<Posted> posts;
    ConnectionStatusIndicator w([&](const QString& t, bool a) { posts.push_back({t, a}); });
    QCOMPARE(w.text(), QString("AI: offline"));
    QVERIFY(w.retryButton()->isHidden());
    QCOMPARE(w.label()->focusPolicy(), Qt::TabFocus);
    QCOMPARE(w.accessibleName(), QString("AI connection status"));
    QCOMPARE(w.label()->accessibleDescription(), QString("AI: offline"));
    QVERIFY(posts.empty());
}

void TestConnectionStatusIndicator::connectingThenConnected() {
    std::vector<Posted> posts;
    ConnectionStatusIndicator w([&](const QString& t, bool a) { posts.push_back({t, a}); });
    QSignalSpy changed(&w, &ConnectionStatusIndicator::statusChanged);
    w.onConnectRequested(int(ProviderKind::Claude), "Claude", "claude-test-model");
    QVERIFY(w.text().startsWith("AI: connecting to Claude"));
    w.onConnected("claude-test-model");
    QCOMPARE(w.text(), QString("AI: connected, Claude, claude-test-model"));
    QCOMPARE(changed.count(), 2);
    QCOMPARE(posts.size(), std::size_t(2));
    QVERIFY(!posts[0].assertive && !posts[1].assertive);
    QVERIFY(w.retryButton()->isHidden());
}

void TestConnectionStatusIndicator::everyFailureFallsBackAnnouncedWithRetry() {
    const std::pair<FailureKind, QString> cases[] = {
        {FailureKind::Authentication, "AI: error (invalid or missing key), working offline"},
        {FailureKind::RateLimited, "AI: paused (rate limit), working offline"},
        {FailureKind::ServerError, "AI: error (provider unavailable), working offline"},
        {FailureKind::SpendLimit, "AI: paused (budget limit), working offline"},
    };
    for (const auto& [kind, text] : cases) {
        std::vector<Posted> posts;
        ConnectionStatusIndicator w([&](const QString& t, bool a) { posts.push_back({t, a}); });
        w.onConnectRequested(int(ProviderKind::Claude), "Claude", "claude-test-model");
        w.onConnected("claude-test-model");
        posts.clear();
        w.onFailure(makeFailure(kind, "code", "detail with fake-secret-text", 400));
        QCOMPARE(w.text(), text);
        QVERIFY(!w.retryButton()->isHidden());
        QVERIFY(w.retryButton()->isEnabled());
        QCOMPARE(w.retryButton()->focusPolicy(), Qt::StrongFocus);
        QCOMPARE(posts.size(), std::size_t(1));
        QVERIFY(posts[0].assertive);
        QVERIFY(posts[0].text.contains("continues offline"));
        QVERIFY(!posts[0].text.contains("fake-secret-text"));
        QCOMPARE(w.status().provider, ProviderKind::Claude);
    }
}

void TestConnectionStatusIndicator::retryChecksSameProviderOnce() {
    ConnectionStatusIndicator w({});
    QSignalSpy retry(&w, &ConnectionStatusIndicator::retryRequested);
    QVERIFY(!w.retry());  // nothing to retry
    w.onConnectRequested(int(ProviderKind::LocalCompatible), "Local model", "qwen/qwen3.8-27b");
    w.onFailure(makeFailure(FailureKind::Network, "net.unreachable", "x"));
    QTest::mouseClick(w.retryButton(), Qt::LeftButton);  // the one-click Retry
    QCOMPARE(retry.count(), 1);
    QCOMPARE(retry.at(0).at(0).toInt(), int(ProviderKind::LocalCompatible));
    QVERIFY(w.text().startsWith("AI: connecting to Local model"));
    QVERIFY(w.retryButton()->isHidden());
    QVERIFY(!w.retry());  // one check at a time
    QCOMPARE(retry.count(), 1);
    w.onConnected("qwen/qwen3.8-27b");
    QCOMPARE(w.text(), QString("AI: connected, Local model, qwen/qwen3.8-27b"));
    QVERIFY(!w.status().offlineFallback);
}

void TestConnectionStatusIndicator::budgetStopAndGoingOffline() {
    std::vector<Posted> posts;
    ConnectionStatusIndicator w([&](const QString& t, bool a) { posts.push_back({t, a}); });
    w.onConnectRequested(int(ProviderKind::Claude), "Claude", "m");
    w.onConnected("m");
    posts.clear();
    w.onBudgetStopped();
    QCOMPARE(w.text(), QString("AI: paused (budget limit), working offline"));
    QVERIFY(posts.size() == 1 && posts[0].assertive);
    w.onWentOffline();
    QCOMPARE(w.text(), QString("AI: offline (your choice)"));
    QVERIFY(w.retryButton()->isHidden());
    QVERIFY(posts.size() == 2 && !posts[1].assertive);
}

void TestConnectionStatusIndicator::requestLevelFailureIsSilent() {
    std::vector<Posted> posts;
    ConnectionStatusIndicator w([&](const QString& t, bool a) { posts.push_back({t, a}); });
    w.onConnectRequested(int(ProviderKind::Claude), "Claude", "m");
    w.onConnected("m");
    posts.clear();
    w.onFailure(makeFailure(FailureKind::InvalidRequest, "provider.invalid_request", "x", 400));
    QCOMPARE(w.text(), QString("AI: connected, Claude, m"));
    QVERIFY(posts.empty());
}

namespace {
mg::gui::MainWindow::Options windowOptions(QTemporaryDir& d) {
    mg::gui::MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<qt::MidiOutputPort>(new qt::MockMidiOutputPort()); };
    o.shell = "studio2";
    return o;
}
ws::ReservationRequest reservation(const std::string& label) {
    ws::ReservationRequest r;
    r.sessionLabel = label;
    r.role = "harmony_specialist";
    r.providerProfile = "claude";
    r.model = "model-label";
    r.inputTokens = 100;
    r.outputTokens = 200;
    r.costMicros = 50;
    return r;
}
// Every attempt of the two studio periods, in their stored state.
std::vector<ws::ProviderAttemptRecord> attemptsOf(mg::gui::StudioDocument& doc) {
    std::vector<ws::ProviderAttemptRecord> all;
    auto store = doc.workerStoreFactory()();
    if (!store.ok() || !store.value()) return all;
    ws::ProviderBudgetLedger ledger(*store.value());
    for (const char* label : {"studio 2026-12-24T10:00:00Z", "studio 2026-12-24T11:00:00Z"})
        if (auto a = ledger.attempts(label); a.ok()) all.insert(all.end(), a.value().begin(), a.value().end());
    return all;
}
constexpr const char* kProved = "studio 2026-12-24T11:00:00Z";  // the period whose attempt has a stored receipt
// The request journal's proof that the answer of `attempt` arrived and was stored, while the budget row was not settled
// (the studio stopped between the two).
void keepAnswerReceipt(mg::gui::StudioDocument& doc, ws::WorkspaceStore& store, const ws::ProviderAttemptId& attempt) {
    QVERIFY(doc.workspaceService());
    auto head = doc.workspaceService()->snapshot("main");
    QVERIFY(head.ok());
    ws::IdGenerator& ids = ws::processIdGenerator();
    const ws::UtcTime t = ws::utcNow();
    ws::TaskRecord task;
    {
        auto tx = store.write();
        QVERIFY(tx.ok());
        ws::WorkspaceSessionRecord s{ids.next<ws::IdKind::Session>().value(), head->branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                     ws::SessionStatus::Active, t, t};
        task.id = ids.next<ws::IdKind::Task>().value();
        task.session = s.id;
        task.role = "harmony_specialist";
        task.baseRevision = head->revision.id;
        task.providerProfile = "claude";
        task.createdAt = task.updatedAt = t;
        QVERIFY(tx.value()->insertSession(s).ok());
        QVERIFY(tx.value()->insertTask(task).ok());
        QVERIFY(tx.value()->commit().ok());
    }
    ws::IntentInput in;
    in.task = task.id;
    in.requestDigest = std::string(64, 'a');
    in.providerAttempt = attempt;
    auto intent = ws::RequestJournal(store).recordIntent(in);
    QVERIFY(intent.ok());
    ws::Usage usage;
    usage.known = true;
    usage.inputTokens = 80;
    usage.outputTokens = 30;
    usage.costMicros = 40;
    auto tx = store.write();
    QVERIFY(tx.ok());
    QVERIFY(tx.value()->transitionAttempt(intent->attempt, ws::DispatchState::Intent, ws::DispatchState::Dispatched, ws::Usage{}, std::nullopt, t).ok());
    QVERIFY(tx.value()->transitionAttempt(intent->attempt, ws::DispatchState::Dispatched, ws::DispatchState::Completed, usage, std::nullopt, t).ok());
    auto entry = tx.value()->journalEntry(intent->attempt);
    QVERIFY(entry.ok() && entry.value());
    auto sent = *entry.value();
    sent.dispatchedAt = t;
    QVERIFY(tx.value()->updateJournalEntry(sent).ok());
    QVERIFY(tx.value()->commit().ok());
}
}  // namespace

// MG-4558 US1: two studio periods of one song folder each hold an attempt dispatched without a result (the studio
// stopped). Reopening marks them uncertain; the status's full text, tooltip and accessible description name 2, the
// compact text is the state only; reopening again names 2 again; the settle action holds the attempt without proof (the
// count stays 2) and settles the one whose answer has a stored receipt (the count goes to 1, also after the next open);
// another folder without such attempts shows today's text. No provider is set: nothing is sent, and no attempt is added.
void TestConnectionStatusIndicator::uncertainCountShown() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song");
    const QString two = QString::fromStdString(uncertainRequestsNote(2)), one = QString::fromStdString(uncertainRequestsNote(1));
    {
        mg::gui::MainWindow w(windowOptions(dir));
        QVERIFY(w.document()->attachWorkspace(song, QStringLiteral("Uncertain requests")).ok());
        auto* ind = w.statusBar()->findChild<ConnectionStatusIndicator*>("aiConnectionStatus");
        QVERIFY(ind);
        QCOMPARE(ind->text(), QString("AI: offline"));  // FR-006: no uncertain request, today's text
        auto store = w.document()->workerStoreFactory()();
        QVERIFY(store.ok() && store.value());
        ws::ProviderBudgetLedger ledger(*store.value());
        ws::BudgetLimitValues limits;
        limits.maxRequests = 10;
        for (const char* label : {"studio 2026-12-24T10:00:00Z", "studio 2026-12-24T11:00:00Z"}) {
            QVERIFY(ledger.openSession(label, limits).ok());
            auto a = ledger.reserve(reservation(label));
            QVERIFY(a.ok());
            // A request of the journal is linked only to a fresh reservation; its dispatch marks the ledger row dispatched too.
            if (QByteArray(label) == kProved) keepAnswerReceipt(*w.document(), *store.value(), a.value().id);
            else QVERIFY(ledger.markDispatched(a.value().id).ok());
            if (QTest::currentTestFailed()) return;
        }
    }  // the studio stops with both requests dispatched and no result
    for (int opening = 1; opening <= 2; ++opening) {  // open, then close and reopen (KILL): the same text
        mg::gui::MainWindow w(windowOptions(dir));
        QVERIFY(w.document()->attachWorkspace(song, QStringLiteral("Uncertain requests")).ok());
        auto* ind = w.statusBar()->findChild<ConnectionStatusIndicator*>("aiConnectionStatus");
        QVERIFY(ind);
        QVERIFY2(ind->text().endsWith(two), qPrintable(ind->text()));
        QCOMPARE(ind->text(), QString("AI: offline") + two);
        QCOMPARE(ind->toolTip(), ind->text());
        QCOMPARE(ind->accessibleDescription(), ind->text());
        QCOMPARE(ind->label()->property("mgStatusCompactText").toString(), QString("AI: offline"));  // the compact text: the state only
        const auto attempts = attemptsOf(*w.document());
        QCOMPARE(int(attempts.size()), 2);  // FR-005: nothing resent, no attempt added
        for (const auto& a : attempts) QVERIFY(a.state == ws::AttemptState::Uncertain);
        if (opening == 2) {  // the person's settle action (MG-2725 verify, as `studio provider verify` runs it), nothing sent
            auto store = w.document()->workerStoreFactory()();
            QVERIFY(store.ok() && store.value());
            ws::ProviderBudgetLedger ledger(*store.value());
            auto* wiring = w.findChild<mg::gui::AiConnectionWiring*>("aiConnectionWiring");
            QVERIFY(wiring);
            // without stored proof the attempt is held: the count read again stays 2
            auto rep = ledger.verifyUncertain("studio 2026-12-24T10:00:00Z", ws::Actor{});
            QVERIFY(rep.ok() && rep.value().sent == 0 && rep.value().held.size() == 1);
            wiring->refreshUncertainCount();
            QCOMPARE(ind->text(), QString("AI: offline") + two);
            // US1/AC3: with the stored receipt the attempt is settled, and the count read again is 1
            rep = ledger.verifyUncertain(kProved, ws::Actor{});
            QVERIFY(rep.ok() && rep.value().sent == 0 && rep.value().held.empty() && rep.value().reconciledCompleted.size() == 1);
            wiring->refreshUncertainCount();
            QCOMPARE(ind->text(), QString("AI: offline") + one);
            QCOMPARE(ind->toolTip(), ind->text());
            QCOMPARE(ind->accessibleDescription(), ind->text());
            QCOMPARE(int(attemptsOf(*w.document()).size()), 2);
        }
    }
    {  // opened once more: the settled attempt is not counted again
        mg::gui::MainWindow w(windowOptions(dir));
        QVERIFY(w.document()->attachWorkspace(song, QStringLiteral("Uncertain requests")).ok());
        auto* ind = w.statusBar()->findChild<ConnectionStatusIndicator*>("aiConnectionStatus");
        QVERIFY(ind);
        QCOMPARE(ind->text(), QString("AI: offline") + one);
        QCOMPARE(int(attemptsOf(*w.document()).size()), 2);
    }
    {  // FR-002: another song folder without uncertain attempts (a window holds one folder): today's text
        mg::gui::MainWindow w(windowOptions(dir));
        QVERIFY(w.document()->attachWorkspace(dir.filePath("other"), QStringLiteral("Other")).ok());
        auto* ind = w.statusBar()->findChild<ConnectionStatusIndicator*>("aiConnectionStatus");
        QVERIFY(ind);
        QCOMPARE(ind->text(), QString("AI: offline"));
    }
}

MG_QTEST_MAIN(test_connection_status_indicator, TestConnectionStatusIndicator)
#include "test_connection_status_indicator.moc"
