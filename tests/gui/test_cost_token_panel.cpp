// MG-463: cost and token panel (offscreen) over a real SQLite song workspace. The cap and attempt tables show the stored
// ledger values with their sources ("reported", "estimate", "unknown"); unknown costs never read 0; closing and
// reopening the workspace shows identical text; an attempt at another provider profile after reopening adds to the same
// period (no reset); refresh writes nothing; controls have accessible names and a keyboard order. Scripted ledger rows
// only: no provider is called. Automated offscreen checks only, not a screen-reader walkthrough or user research.
#include "mg_test_main.h"
#include <QComboBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "cost_token_panel.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;
using mg::gui::CostTokenPanel;

namespace {
constexpr const char* kA = "pp_00112233aabbccdd";
constexpr const char* kB = "pp_1111222233334444";

ReservationRequest req(const std::string& profile, std::optional<std::int64_t> cost) {
    ReservationRequest r;
    r.sessionLabel = "panel-song";
    r.role = "melody";
    r.providerProfile = profile;
    r.model = "model-label";
    r.inputTokens = 100;
    r.outputTokens = 200;
    r.costMicros = cost;
    return r;
}

std::size_t storedRows(WorkspaceStore& s) {
    auto rd = std::move(s.read()).take();
    auto b = rd->sessionBudget("panel-song").value();
    return rd->events(100000).value().size() + (b ? rd->providerAttempts(b->id).value().size() : 0);
}
// The next widget Tab reaches: the focus chain without children that do not take Tab focus.
QWidget* nextTabStop(QWidget* w) {
    for (QWidget* n = w->nextInFocusChain(); n && n != w; n = n->nextInFocusChain())
        if ((n->focusPolicy() & Qt::TabFocus) && n->isVisibleTo(w->window())) return n;
    return nullptr;
}
}  // namespace

class TestCostTokenPanel : public QObject {
    Q_OBJECT
private slots:
    void showsLedgerAcrossReopen();
    void emptyAndNoWorkspace();
    void olderPeriodSaysNotRecorded();  // MG-4354
    void lostLimitCannotBeRead();       // MG-4354
};

void TestCostTokenPanel::showsLedgerAcrossReopen() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const std::string path = (dir.path() + "/workspace.sqlite").toStdString();
    {
        auto opened = SqliteWorkspaceStore::open(path);
        QVERIFY(opened.ok());
        auto& store = *opened.value();
        QVERIFY(WorkspaceService::create(store, "panel").ok());
        ProviderBudgetLedger ledger(store);
        BudgetLimitValues limits;
        limits.maxRequests = 10;
        limits.currency = "USD";
        QVERIFY(ledger.openSession("panel-song", limits).ok());
        auto a1 = ledger.reserve(req(kA, 500));
        QVERIFY(a1.ok() && ledger.markDispatched(a1->id).ok());
        QVERIFY(ledger.settle(a1->id, Settlement{SettleOutcome::Completed, true, 70, 80, 300, ""}).ok());
        auto a2 = ledger.reserve(req(kA, std::nullopt));
        QVERIFY(a2.ok() && ledger.markDispatched(a2->id).ok());
        QVERIFY(ledger.settle(a2->id, Settlement{SettleOutcome::Completed, true, 50, 60, std::nullopt, ""}).ok());
    }

    auto reopened = SqliteWorkspaceStore::open(path);
    QVERIFY(reopened.ok());
    WorkspaceStore* store = reopened.value().get();
    CostTokenPanel panel([&store] { return store; }, [] { return std::vector<std::string>{"panel-song"}; });
    panel.resize(800, 600);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    QCOMPARE(panel.periodBox()->count(), 1);
    QCOMPARE(panel.attemptTable()->rowCount(), 2);
    const QString text = panel.tableText();
    QVERIFY2(text.contains("reported"), qPrintable(text));
    QVERIFY(text.contains("0.0003 USD"));
    QVERIFY(text.contains("unknown (no price)"));
    QVERIFY(text.contains("estimate from your prices"));
    // The unpriced attempt's cost cell reads "unknown", never a number.
    QCOMPARE(panel.attemptTable()->item(1, 7)->text(), QStringLiteral("unknown"));
    QVERIFY(panel.totalsText().contains("lower bound"));
    QVERIFY(panel.totalsText().contains("bill is not known"));
    // Session requests: 2 used of 10, 8 left.
    bool sawRequests = false;
    for (int r = 0; r < panel.capTable()->rowCount(); ++r)
        if (panel.capTable()->item(r, 1)->text() == "requests" && panel.capTable()->item(r, 0)->text() == "Session") {
            sawRequests = true;
            QCOMPARE(panel.capTable()->item(r, 2)->text(), QStringLiteral("2"));
            QCOMPARE(panel.capTable()->item(r, 5)->text(), QStringLiteral("8"));
        }
    QVERIFY(sawRequests);

    // Accessible names and keyboard order; refresh writes nothing.
    for (QWidget* w : std::initializer_list<QWidget*>{panel.periodBox(), panel.refreshButton(), panel.capTable(), panel.attemptTable()}) {
        QVERIFY(!w->accessibleName().isEmpty());
        QVERIFY(w->focusPolicy() & Qt::TabFocus);
    }
    QCOMPARE(nextTabStop(panel.periodBox()), static_cast<QWidget*>(panel.refreshButton()));
    QCOMPARE(nextTabStop(panel.refreshButton()), static_cast<QWidget*>(panel.capTable()));
    const auto rows0 = storedRows(*store);
    QTest::keyClick(panel.refreshButton(), Qt::Key_Space);
    QCOMPARE(storedRows(*store), rows0);
    const QString beforeClose = panel.tableText() + panel.totalsText();

    // Close and reopen: identical; then an attempt at provider B accumulates in the same period.
    store = nullptr;
    reopened.value().reset();
    auto again = SqliteWorkspaceStore::open(path);
    QVERIFY(again.ok());
    store = again.value().get();
    panel.refresh();
    QCOMPARE(panel.tableText() + panel.totalsText(), beforeClose);
    {
        ProviderBudgetLedger ledger(*store);
        auto b1 = ledger.reserve(req(kB, 400));
        QVERIFY(b1.ok() && ledger.markDispatched(b1->id).ok());
        QVERIFY(ledger.settle(b1->id, Settlement{SettleOutcome::Completed, true, 10, 20, 250, ""}).ok());
    }
    QCOMPARE(panel.refresh(), 3);
    for (int r = 0; r < panel.capTable()->rowCount(); ++r)
        if (panel.capTable()->item(r, 1)->text() == "requests" && panel.capTable()->item(r, 0)->text() == "Session")
            QCOMPARE(panel.capTable()->item(r, 5)->text(), QStringLiteral("7"));
    QVERIFY(panel.tableText().contains(kB));
}

void TestCostTokenPanel::emptyAndNoWorkspace() {
    CostTokenPanel none([] { return static_cast<WorkspaceStore*>(nullptr); });
    QVERIFY(none.totalsText().contains("No song workspace"));
    QCOMPARE(none.attemptTable()->rowCount(), 0);
    MemoryWorkspaceStore mem;
    QVERIFY(WorkspaceService::create(mem, "empty").ok());
    WorkspaceStore* ms = &mem;
    CostTokenPanel empty([ms] { return ms; });
    QVERIFY2(empty.totalsText().contains("No AI budget"), qPrintable(empty.totalsText()));
    QVERIFY(!empty.tableText().contains("0.00"));  // no budget is never shown as zero spending
}

namespace {
QString cell(CostTokenPanel& p, const char* dimension, int column) {
    for (int r = 0; r < p.capTable()->rowCount(); ++r)
        if (p.capTable()->item(r, 1)->text() == QLatin1String(dimension)) return p.capTable()->item(r, column)->text();
    return "no row";
}
// A song with the present window's period and that of an earlier window; both were recorded without limits.
void twoWindows(MemoryWorkspaceStore& store) {
    QVERIFY(WorkspaceService::create(store, "windows").ok());
    ProviderBudgetLedger ledger(store);
    for (const char* period : {"studio earlier", "studio now"}) {
        QVERIFY(ledger.openSession(period, BudgetLimitValues{}).ok());
        auto r = req(kA, 500);
        r.sessionLabel = period;
        auto a = ledger.reserve(r);
        QVERIFY(a.ok() && ledger.markDispatched(a->id).ok());
        QVERIFY(ledger.settle(a->id, Settlement{SettleOutcome::Completed, true, 70, 80, 300, ""}).ok());
    }
}
}  // namespace

// MG-4354 FR-009, FR-011: the limits of now belong to the period of now.
void TestCostTokenPanel::olderPeriodSaysNotRecorded() {
    MemoryWorkspaceStore mem;
    twoWindows(mem);
    if (QTest::currentTestFailed()) return;
    CostTokenPanel panel([&mem]() -> WorkspaceStore* { return &mem; });
    panel.setLimitsSource([] { return CostTokenPanel::LimitsNow{"studio now", {4, 0, 0}, {}}; });
    QVERIFY(panel.selectPeriod("studio now"));
    QCOMPARE(cell(panel, "requests", 4), QString("4"));
    QCOMPARE(cell(panel, "requests", 5), QString("3"));
    QCOMPARE(cell(panel, "total_tokens", 5), QString("no limit"));
    QVERIFY(!panel.windowNote().isEmpty());
    QVERIFY(panel.selectPeriod("studio earlier"));
    for (const char* d : {"requests", "cost"}) {
        QCOMPARE(cell(panel, d, 4), QString("not recorded"));
        QCOMPARE(cell(panel, d, 5), QString("not recorded"));
    }
    QVERIFY(panel.windowNote().isEmpty());
}

// MG-4354 with MG-4379: a limit that cannot be read is not shown as "no limit".
void TestCostTokenPanel::lostLimitCannotBeRead() {
    MemoryWorkspaceStore mem;
    twoWindows(mem);
    if (QTest::currentTestFailed()) return;
    CostTokenPanel panel([&mem]() -> WorkspaceStore* { return &mem; });
    panel.setLimitsSource([] { return CostTokenPanel::LimitsNow{"studio now", {}, "the cost limit"}; });
    QVERIFY(panel.selectPeriod("studio now"));
    QCOMPARE(cell(panel, "cost", 4), QString("cannot be read"));
    QCOMPARE(cell(panel, "requests", 4), QString("no limit"));
}

MG_QTEST_MAIN(test_cost_token_panel, TestCostTokenPanel)
#include "test_cost_token_panel.moc"
