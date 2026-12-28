// MG-4650: the person's limits hold against what the song used in all its studio windows since the newest renewal, so closing
// the studio and opening the song again never makes room for more money. The person's way through the studio window offscreen
// (tests/support/studio_accounts.h): the AI song flow's own connection to Claude at a paid address, which a MOCK adapter answers;
// nothing reaches a provider. Invented keys. Protocol evidence only, never a real model run.
#include "mg_test_main.h"
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QtTest>

#include "../support/studio_accounts.h"
#include "ai_connection.h"
#include "ai_song_flow.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {

constexpr const char* kStudioPage = "The limit is set in the Provider studio (Cost and budget)";

ai::StructuredRequest request() {
    ai::StructuredRequest r;
    r.model = kStudioModel;
    r.turns.push_back(ai::ChatTurn{"user", "a plan", {}, {}});
    r.maxTokens = 500;
    r.content = ai::SongContent::noSong();
    return r;
}
Start paid(int maxRequests) {
    Start how;
    how.maxRequests = maxRequests;
    how.paidAddress = true;  // never reached, the MOCK answers
    return how;
}
// One request over the connection that the AI song flow gets from the window; "answered" or "<code>: <sentence>".
QString send(StudioWindow& s) {
    const auto c = findStudioAiConnection(s.w.get())->songConnection();
    if (!c.provider) return QStringLiteral("unavailable: ") + c.unavailable;
    const auto r = c.provider->send(request());
    return r.ok ? QStringLiteral("answered") : QString::fromStdString(r.failure.code + ": " + r.failure.message);
}
// Closes the window and opens the song again in a new one, as after a restart; the MOCK keeps its count.
void restart(StudioWindow& s, const Start& how) {
    s.w.reset();
    s.open(how);
}
std::optional<ws::BudgetId> budgetOf(StudioWindow& s, const std::string& period) {
    auto store = ws::SqliteWorkspaceStore::open(s.database().toStdString(), ws::SqliteOptions{});
    if (!store.ok()) return std::nullopt;
    auto rd = store.value()->read();
    if (!rd.ok()) return std::nullopt;
    auto b = rd.value()->sessionBudget(period);
    return b.ok() && b.value() ? std::optional<ws::BudgetId>(b.value()->id) : std::nullopt;
}

}  // namespace

class TestMg4650SongLimits : public QObject {
    Q_OBJECT
private slots:
    void restartRefused();
    void ownPeriodRows();
    void renewalCountsAfter();
    void localOwnCount();
    void unreadableBetweenSends();
    void freeRequestGoes();
    void rowsNameProfile();
};

// US1 AS2, FR-001/FR-002/FR-006: two requests under a limit of 2, the studio closed and the song opened again: the next request
// is refused before anything is sent, and the sentence names the limit, the song's use and the page.
void TestMg4650SongLimits::restartRefused() {
    StudioWindow s;
    s.open(paid(2));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(send(s), QStringLiteral("answered"));
    restart(s, paid(2));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 2);  // opening the window sent nothing
    const QString said = send(s);
    QCOMPARE(s.requests.count(), 2);  // planted (record-only limits): a third request reaches the MOCK
    QVERIFY2(said.startsWith("budget.persistent_refused: "), qPrintable(said));
    QVERIFY2(said.contains("your request limit of 2 (this song used 2 in its studio windows so far, this request up to 1); nothing was sent"),
             qPrintable(said));
    QVERIFY2(said.contains(kStudioPage), qPrintable(said));
    QVERIFY2(!said.contains("open the studio again"), qPrintable(said));
    QCOMPARE(s.songRecord().size(), std::size_t(0));  // the refusal reserved nothing
}

// US1 AS1, FR-003: a request that fits after a restart is sent, and each window's rows stay in its own period.
void TestMg4650SongLimits::ownPeriodRows() {
    StudioWindow s;
    s.open(paid(3));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    const std::string first = s.w->spendPeriod().toStdString();
    restart(s, paid(3));
    if (QTest::currentTestFailed()) return;
    QVERIFY(s.w->spendPeriod().toStdString() != first);
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(s.songRecord(first).size(), std::size_t(1));
    QCOMPARE(s.songRecord().size(), std::size_t(2));
    QVERIFY(send(s).startsWith("budget.persistent_refused: "));  // 1 + 2 used of 3
    QCOMPARE(s.requests.count(), 3);
}

// US1 AS4, FR-006: after a renewal stored in the song (MG-494) only what came after it counts.
void TestMg4650SongLimits::renewalCountsAfter() {
    StudioWindow s;
    s.open(paid(2));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(send(s), QStringLiteral("answered"));
    const std::string first = s.w->spendPeriod().toStdString();
    s.w.reset();
    {
        auto store = ws::SqliteWorkspaceStore::open(s.database().toStdString(), ws::SqliteOptions{});
        QVERIFY(store.ok());
        ws::ProviderBudgetLedger ledger(*store.value());
        QVERIFY(ledger.renewSession(first, "studio renewed by the person", {}, ws::Actor::user()).ok());
    }
    s.open(paid(2));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(send(s), QStringLiteral("answered"));
    const QString said = send(s);
    QVERIFY2(said.contains("since the renewal of"), qPrintable(said));
    QCOMPARE(s.requests.count(), 4);
}

// FR-010: what the other way used doesn't count. A local request recorded in another window of the song doesn't fill Claude's
// limit; Claude's own requests do.
void TestMg4650SongLimits::localOwnCount() {
    StudioWindow s;
    s.open(paid(1));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    s.w.reset();
    {
        auto store = ws::SqliteWorkspaceStore::open(s.database().toStdString(), ws::SqliteOptions{});
        QVERIFY(store.ok());
        ws::ProviderBudgetLedger ledger(*store.value());
        const std::string local = "studio 2026-12-28 09:00:00.000Z 00000000aaaa";
        QVERIFY(ledger.openSession(local, {}).ok());
        ws::ReservationRequest r;
        r.sessionLabel = local;
        r.role = "composer";
        r.providerProfile = "local_compatible:pp_00000000000000aa";
        r.model = "local";
        r.inputTokens = 10;
        r.outputTokens = 10;
        r.costMicros = 0;
        for (int i = 0; i < 3; ++i) QVERIFY(ledger.reserve(r).ok());
    }
    s.open(paid(2));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));  // 1 Claude request used of 2; the 3 local rows don't count
    QVERIFY(send(s).startsWith("budget.persistent_refused: "));
    QCOMPARE(s.requests.count(), 2);
}

// US2 AS2, FR-004: an earlier window's row can't be read any more: the next paid request is not sent, and the person reads why.
void TestMg4650SongLimits::unreadableBetweenSends() {
    StudioWindow s;
    s.open(paid(5));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    const std::string first = s.w->spendPeriod().toStdString();
    restart(s, paid(5));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    const auto older = budgetOf(s, first);
    QVERIFY(older.has_value());
    {
        auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("damage_row"));
        db.setDatabaseName(s.database());
        QVERIFY(db.open());
        QSqlQuery q(db);
        q.prepare(QStringLiteral("UPDATE provider_attempts SET created_at = 'not-a-time-of-24-chars!' WHERE session_budget_id = ?"));
        q.addBindValue(QString::fromStdString(older->str()));
        QVERIFY2(q.exec(), qPrintable(q.lastError().text()));
        QCOMPARE(q.numRowsAffected(), 1);
    }
    QSqlDatabase::removeDatabase(QStringLiteral("damage_row"));
    const QString said = send(s);
    QCOMPARE(s.requests.count(), 2);  // planted (a failed read counts as zero): the request reaches the MOCK
    QVERIFY2(said.startsWith("budget.persistent_unavailable: ") && said.contains("nothing was sent"), qPrintable(said));
}

// US2 AS3, FR-008: a request that costs nothing (Claude at this computer's address) goes as today.
void TestMg4650SongLimits::freeRequestGoes() {
    StudioWindow s;
    Start free = paid(1);
    free.paidAddress = false;  // 127.0.0.1: not paid per request
    s.open(free);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    restart(s, free);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));  // no money can be spent here; the window's own count holds
    QCOMPARE(s.requests.count(), 2);
}

// US3, FR-007: the attempt and the audit row of a send name the way and the MG-483 profile id.
void TestMg4650SongLimits::rowsNameProfile() {
    StudioWindow s;
    s.open(paid(0));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    const auto rows = s.songRecord();
    QCOMPARE(rows.size(), std::size_t(1));
    const QRegularExpression id(QStringLiteral("^claude:pp_[0-9a-f]{16}$"));
    QVERIFY2(id.match(QString::fromStdString(rows[0].providerProfile)).hasMatch(), rows[0].providerProfile.c_str());
    auto store = ws::SqliteWorkspaceStore::open(s.database().toStdString(), ws::SqliteOptions{});
    QVERIFY(store.ok());
    auto rd = store.value()->read();
    QVERIFY(rd.ok());
    auto audit = rd.value()->providerAuditForSession(s.w->spendPeriod().toStdString());
    QVERIFY(audit.ok() && !audit.value().empty());
    for (const auto& a : audit.value()) {
        QVERIFY2(a.providerProfile == rows[0].providerProfile, a.providerProfile.c_str());
        QCOMPARE(QString::fromStdString(a.providerKind), QStringLiteral("claude"));
    }
}

MG_QTEST_MAIN(test_mg4650_song_limits, TestMg4650SongLimits)
#include "test_mg4650_song_limits.moc"
