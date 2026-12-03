// MG-590 persistent AI connection status widget: text for every state (never colour alone), Retry visibility and
// keyboard reachability, alert-center posts for every announced transition (assertive for failures), Retry emits a
// check of the SAME provider and never twice in a row. No provider, no network: failures are typed values.
#include "mg_test_main.h"
#include <QLabel>
#include <QSignalSpy>
#include <QToolButton>
#include <QtTest>
#include <vector>

#include "connection_status_indicator.h"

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

MG_QTEST_MAIN(test_connection_status_indicator, TestConnectionStatusIndicator)
#include "test_connection_status_indicator.moc"
