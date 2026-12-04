// MG-832 (R6-256): gui.r6_composer_cancel_stops_request (RP-178 F5-02), offscreen. A composer session whose scripted
// provider would block for 30 s: Cancel stops the request in flight (the provider sees the cancel) and the session stops
// running within 2 s; the status says the stopped request's outcome is unknown, may be charged and is not resent; a new
// session over the same provider connection is accepted and its first request reaches the provider; closing (destroying
// the session service) during a request returns within 2 s. Cancel keeps its keyboard path and screen-reader name.
// Scripted providers only: no network, no real provider, 0 USD.
#include "mg_test_main.h"

#include <QElapsedTimer>
#include <QPushButton>
#include <QtTest>
#include <memory>

#include "composer_session.h"
#include "midigenesis/ai/budget.h"
#include "slow_provider.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::r6test;

namespace {
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Cancel fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";
constexpr qint64 kBoundMs = 2000;

// The studio-like connection: the budget layer over the slow adapter, shared by consecutive sessions.
struct Connection {
    std::shared_ptr<SlowScriptedProvider> slow = std::make_shared<SlowScriptedProvider>(30000);
    std::shared_ptr<ai::BudgetedProvider> budget = std::make_shared<ai::BudgetedProvider>(*slow, ai::BudgetLimits{}, ai::PriceTable{});
    std::shared_ptr<ai::ModelProvider> top() { return budget; }  // the Connection outlives every session
};
ComposerSessionService::StartParams params() {
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = false;
    p.providerCalls = 4;
    return p;
}
}  // namespace

class TestR6ComposerCancel : public QObject {
    Q_OBJECT
private slots:
    void cancelStopsRequestInFlight();
    void closeDuringRequestReturns();
    void cancelControlIsAccessible();
};

void TestR6ComposerCancel::cancelStopsRequestInFlight() {
    Connection conn;
    StudioDocument doc;
    ComposerSessionService svc(&doc);
    QVERIFY(svc.startFromPlanText(QString::fromUtf8(kPlan), params(), conn.top()));
    QVERIFY2(conn.slow->waitInFlight(20000), "the session never sent a provider request");
    QCOMPARE(conn.slow->sends(), 1);
    QElapsedTimer t;
    t.start();
    svc.cancel();
    // US2 scenario 1: within 2 s the run has stopped and the provider saw the cancel.
    QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning(), 10000);
    const qint64 ms = t.elapsed();
    QCoreApplication::processEvents();
    QVERIFY2(ms < kBoundMs, qPrintable(QStringLiteral("cancel took %1 ms").arg(ms)));
    QCOMPARE(conn.slow->cancels(), 1);
    // US2 scenario 2: the status names the uncertain request; nothing is resent afterwards.
    const QString st = svc.statusText();
    QVERIFY2(st.contains(QStringLiteral("outcome is unknown")) && st.contains(QStringLiteral("may be charged")) &&
                 st.contains(QStringLiteral("not resent")),
             qPrintable(st));
    QTest::qWait(300);
    QCOMPARE(conn.slow->sends(), 1);
    QVERIFY(!conn.budget->ledger().attempts().empty() && conn.budget->ledger().attempts().front().sent);
    // US2 scenario 3: a new session over the same connection is accepted and its first request reaches the provider.
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), params(), conn.top()), qPrintable(svc.statusText()));
    QVERIFY2(conn.slow->waitInFlight(20000), "the next session's request never reached the provider");
    QCOMPARE(conn.slow->sends(), 2);
    svc.cancel();
    QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning(), 10000);
}

void TestR6ComposerCancel::closeDuringRequestReturns() {
    Connection conn;
    StudioDocument doc;
    auto svc = std::make_unique<ComposerSessionService>(&doc);
    QVERIFY(svc->startFromPlanText(QString::fromUtf8(kPlan), params(), conn.top()));
    QVERIFY(conn.slow->waitInFlight(20000));
    QElapsedTimer t;
    t.start();
    svc.reset();  // US2 scenario 4: the window close destroys the service
    const qint64 ms = t.elapsed();
    QVERIFY2(ms < kBoundMs, qPrintable(QStringLiteral("close took %1 ms").arg(ms)));
    QCOMPARE(conn.slow->cancels(), 1);
    QCOMPARE(conn.slow->sends(), 1);
}

void TestR6ComposerCancel::cancelControlIsAccessible() {
    StudioDocument doc;
    ComposerSessionPanel panel(&doc);
    QPushButton* c = panel.cancelButton();
    QVERIFY(c);
    QVERIFY(!c->accessibleName().isEmpty());
    QVERIFY(c->focusPolicy() & Qt::TabFocus);
}

MG_QTEST_MAIN(test_r6_composer_cancel_stops_request, TestR6ComposerCancel)
#include "test_composer_cancel_stops_request.moc"
