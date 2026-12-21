// MG-2299 (R8-026, extends MG-062): the studio's AI status indicator names the three states of a local model request -
// unavailable, slow and cancelled - in text (never colour alone) and posts the matching alerts. Retry is offered for
// unavailable and slow (a check of the SAME provider), not for a cancelled request. Planted failures only; no server.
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

class TestLocalRequestStatus : public QObject {
    Q_OBJECT
private slots:
    void threeStatesAreNamed();
};

namespace {
struct Posted { QString text; bool assertive; };
}

void TestLocalRequestStatus::threeStatesAreNamed() {
    struct Case { FailureKind kind; QString text; bool assertive; bool retry; const char* word; };
    const Case cases[] = {
        {FailureKind::Network, "AI: error (local model unavailable), working offline", true, true, "unavailable"},
        {FailureKind::Timeout, "AI: error (local model slow), working offline", true, true, "slow"},
        {FailureKind::Cancelled, "AI: connected, Local model, qwen/test-model (last request cancelled)", false, false, "cancelled"},
    };
    QStringList seen;
    for (const auto& c : cases) {
        std::vector<Posted> posts;
        ConnectionStatusIndicator w([&](const QString& t, bool a) { posts.push_back({t, a}); });
        w.onConnectRequested(int(ProviderKind::LocalCompatible), "Local model", "qwen/test-model");
        w.onConnected("qwen/test-model");
        posts.clear();
        QSignalSpy retry(&w, &ConnectionStatusIndicator::retryRequested);
        w.onFailure(makeFailure(c.kind, "local.planted", "PLANTED message that must not be shown"));
        QCOMPARE(w.text(), c.text);
        QVERIFY(w.accessibleDescription().contains(c.word));
        QCOMPARE(posts.size(), std::size_t(1));
        QCOMPARE(posts[0].assertive, c.assertive);
        QVERIFY(posts[0].text.contains(c.word));
        QVERIFY(!posts[0].text.contains("PLANTED"));
        QCOMPARE(w.retryButton()->isHidden(), !c.retry);
        QCOMPARE(w.retry(), c.retry);
        QCOMPARE(retry.count(), c.retry ? 1 : 0);
        if (c.retry) QCOMPARE(retry.at(0).at(0).toInt(), int(ProviderKind::LocalCompatible));
        seen << c.text;
    }
    seen.removeDuplicates();
    QCOMPARE(seen.size(), 3);
}

MG_QTEST_MAIN(test_local_request_status, TestLocalRequestStatus)
#include "test_local_request_status.moc"
