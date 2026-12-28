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
#include <atomic>

#include <QDirIterator>
#include <QFile>
#include <QProcess>
#include <QSaveFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>

#include "../support/studio_accounts.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/provider_parameters.h"
#include "provider_studio.h"
#include "ai_connection.h"
#include "ai_song_flow.h"
#include "ai_connection_wiring.h"
#include "midigenesis/qt/local_detect.h"
#include "provider_parameters_panel.h"
#include "settings_window.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ai_verb_panel.h"
#include "ai_verb_transport.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/verbs.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {

constexpr const char* kStudioPage = "The limit is set in the Provider studio (Cost and budget)";
// Findings 14, 15 and 18 (A48): a way out the person can follow whatever made the song read-only (another window, or another
// program such as the MCP server with write access): a window keeps its song until it closes, so this window is closed too and the
// song opened in a new start of the studio. A damaged song stays read-only; the
// window says so when it opens it, and the guide names File > Restore Backup as New Workspace.
constexpr const char* kReadOnlyWayOut =
    "If another window or program has the song open, send from that window, or close the window or program. Then close this window "
    "too, start the studio again and open the song";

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
// No local model on this computer: the AI settings page looks for one when it opens; nothing is reached.
qt::LocalDetectResult noLocalModel(const qt::LocalDetectOptions& o, const std::atomic<bool>&) {
    qt::LocalDetectResult r;
    r.trigger = o.trigger;
    r.state = qt::DetectState::NoServer;
    return r;
}
// A connected Claude model (MG-588): without one the parameters page is greyed out and says "Connect a model first". Its own
// request limit is set high, so that the Provider studio's limit is the one that counts.
void connectedModel(StudioWindow& s) {
    ai::ModelMetadata m = ai::metadataFromLocalModel(kStudioModel, 200000);
    m.kind = ai::ProviderKind::Claude;
    m.displayName = "Test Model";
    qt::ProviderParameterStore store(s.ini());
    QVERIFY(store.deriveAndApply(m).ok());
    ai::ParameterOverrides o;
    o.maxRequestsPerSession = 100;
    const auto applied = store.applyOverrides(ai::ProviderKind::Claude, o);
    QVERIFY2(applied.ok(), applied.ok() ? "" : applied.error().message.c_str());
}
// Settings > AI > Provider parameters of the window, as the person opens it (the window's own settings window and page factory).
ProviderParametersPanel* parametersPage(StudioWindow& s) {
    auto* wiring = s.w->findChild<AiConnectionWiring*>("aiConnectionWiring");
    if (!wiring) return nullptr;
    wiring->setDetectRunner(noLocalModel);
    if (!wiring->openAiSettings()) return nullptr;
    return qobject_cast<ProviderParametersPanel*>(settingsWindowFor(s.w.get())->page(QStringLiteral("providerParameters")));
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
    void oldSongFirstRequestGoes();
    void newCountButton();
    void damagedCountRefused();
    void clockBehindRefused();
    void readOnlyNothingPaid();
    void readOnlyFreeGoes();
    void readOnlyAfterNoSongVerbs();
    void readOnlyHeldConnection();
    void readOnlyNewCountWords();
    void scopeWords();
    void scopeDateOfSelectedWay();
    void rowsProfileFallback();
    void lowerLimitNoRoom();
    void sameLimitNoRoom();
    void raiseLimitRoom();
    void newCountThisSongOnly();
    void paramsNewCount();
    void newCountNoSong();
    void killAndRestart();
    void childSendsThenWaits();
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
    QVERIFY2(said.contains("your request limit of 2 (this song used 2 in its studio windows since ") &&
                 said.contains(" UTC, this request up to 1); nothing was sent"),
             qPrintable(said));
    QVERIFY2(said.contains(QString::fromLatin1(kStudioPage) + "; raise it there, or choose Start a new count beside it to count this song again from 0"),
             qPrintable(said));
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
    restart(s, paid(2));  // the window's own count is new: what refuses is the song's
    if (QTest::currentTestFailed()) return;
    const QString said = send(s);
    QVERIFY2(said.contains("since the renewal of"), qPrintable(said));
    QCOMPARE(s.requests.count(), 4);
}

// FR-010: what the other way used doesn't count. A local request recorded in another window of the song doesn't fill Claude's
// limit; Claude's own requests do.
void TestMg4650SongLimits::localOwnCount() {
    StudioWindow s;
    s.open(paid(2));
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
        q.prepare(QStringLiteral("UPDATE provider_attempts SET created_at = 'not-a-time-of-24-chars!!' WHERE session_budget_id = ?"));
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

// FR-014 (ruling 480): a song with paid requests from before the update (no start of the count kept yet): its first request
// after the update goes, the history doesn't count, and a refusal later names the way out.
void TestMg4650SongLimits::oldSongFirstRequestGoes() {
    StudioWindow s;
    s.open(paid(3));
    if (QTest::currentTestFailed()) return;
    for (int i = 0; i < 3; ++i) QCOMPARE(send(s), QStringLiteral("answered"));
    s.w.reset();
    QVERIFY(QFile::remove(qt::songCountFile(s.ini())));  // as before this feature: nothing kept
    s.open(paid(3));
    if (QTest::currentTestFailed()) return;
    for (int i = 0; i < 3; ++i) QCOMPARE(send(s), QStringLiteral("answered"));  // the 3 from before don't count
    restart(s, paid(3));  // the window's own count is new: what refuses is the song's
    if (QTest::currentTestFailed()) return;
    const QString said = send(s);
    QVERIFY2(said.startsWith("budget.persistent_refused: ") && said.contains("choose Start a new count beside it"), qPrintable(said));
    QCOMPARE(s.requests.count(), 6);
}

// Ruling 480 (2), FR-016: Start a new count beside the limits lets a person content with the limit go on, once; it says what it
// does before it is pressed; opening the page doesn't start anything.
void TestMg4650SongLimits::newCountButton() {
    StudioWindow s;
    s.open(paid(2));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(send(s), QStringLiteral("answered"));
    restart(s, paid(2));  // the window's own count is new: what refuses is the song's
    if (QTest::currentTestFailed()) return;
    auto* page = s.w->providerStudio();
    QVERIFY(page);
    page->show();
    page->hide();  // opening and closing the page starts nothing
    QVERIFY(send(s).startsWith("budget.persistent_refused: "));
    auto* button = page->findChild<QPushButton*>("studioNewCount");
    QVERIFY(button);
    QCOMPARE(button->text(), QStringLiteral("Start a new count"));
    auto* says = page->findChild<QLabel*>("studioNewCountSays");
    QVERIFY(says);
    QCOMPARE(says->text(), QStringLiteral("The counts for this song and this window start again at 0; what was spent stays spent."));
    QTest::qWait(5);  // the new count starts after the last row
    button->click();
    QVERIFY2(says->text().startsWith("A new count of this song and this window started at ") && says->text().endsWith(" UTC."), qPrintable(says->text()));
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(send(s), QStringLiteral("answered"));
    QVERIFY(send(s).startsWith("budget."));  // once: the song's count (and the window's) are full again
    QCOMPARE(s.requests.count(), 4);
}

// Ruling 480 (3): a damaged file with the start of the count refuses with the cause; a missing one makes room once.
void TestMg4650SongLimits::damagedCountRefused() {
    StudioWindow s;
    s.open(paid(1));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    s.w.reset();
    {
        QFile f(qt::songCountFile(s.ini()));
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write("claude not-a-time\n");
    }
    s.open(paid(1));  // the window's own count is new
    if (QTest::currentTestFailed()) return;
    const QString said = send(s);
    QVERIFY2(said.startsWith("budget.persistent_refused: your limits cannot be checked: the start of their count in ") &&
                 said.contains("song-limit-count.txt is damaged; nothing was sent. Repair or remove that file"),
             qPrintable(said));
    QCOMPARE(s.requests.count(), 1);
    QVERIFY(QFile::remove(qt::songCountFile(s.ini())));
    QCOMPARE(send(s), QStringLiteral("answered"));  // the named limit: a deleted file makes room once
    // A40: the first check cannot keep its moment (here the settings "folder" is a file): the cause names the file it could not
    // write and why, and the program's sentence then names the folder (budget_limits_check, count_unreadable_refused).
    const QString blocker = QFileInfo(s.ini()).absolutePath() + QStringLiteral("/not-a-folder");
    {
        QFile b(blocker);
        QVERIFY(b.open(QIODevice::WriteOnly));
    }
    const auto unwritable = qt::songCountFrom(blocker + QStringLiteral("/settings.ini"), ai::ProviderKind::Claude);
    QVERIFY(!unwritable.ok());
    if (!unwritable.ok()) {
        const QString why = QString::fromStdString(unwritable.error().message);
        QCOMPARE(QString::fromStdString(unwritable.error().code), QStringLiteral("params.song_count_unwritable"));
        QVERIFY2(why.startsWith(QStringLiteral("the start of their count cannot be written to ") + QDir::toNativeSeparators(blocker)) &&
                     why.endsWith(QLatin1Char(')')) && why.contains(QStringLiteral("song-limit-count.txt (")),
                 qPrintable(why));
    }
}

// Ruling 480 (4): a start of the count in this computer's future (the clock was set back) never makes room.
void TestMg4650SongLimits::clockBehindRefused() {
    StudioWindow s;
    s.open(paid(5));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    {
        QFile f(qt::songCountFile(s.ini()));
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        const std::string later = ws::formatUtc(ws::UtcTime{ws::utcNow().ms + 3600'000});
        f.write(("claude " + later + "\n").c_str());  // kept an hour ahead of this clock
    }
    const QString said = send(s);
    QVERIFY2(said.contains("this computer's clock is behind the start of their count") && said.contains("nothing was sent. Set the clock right"),
             qPrintable(said));
    static const QRegularExpression readable(R"(count \(\d{4}-\d\d-\d\d \d\d:\d\d UTC\))");  // A40: as a person reads it
    QVERIFY2(readable.match(said).hasMatch(), qPrintable(said));
    QCOMPARE(s.requests.count(), 1);
    // Ruling 484 (outside reading of 12-28, finding 2): the clock is right and only the kept moment was ahead; the sentence names the
    // button, and after the press the song is not blocked, because the press counts by its place in the song's record.
    QVERIFY2(said.contains("Set the clock right, or choose Start a new count beside your limits to count this song again from 0"), qPrintable(said));
    auto* button = s.w->providerStudio()->findChild<QPushButton*>("studioNewCount");
    QVERIFY(button);
    button->click();
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(s.requests.count(), 2);
}

// Ruling 483 (outside reading of 12-28, finding 1): a second window has the song open read-only. Nothing that would send the song to a
// model paid per request goes from there: it is refused before anything is held, with the reason and the way out. The window that
// can write still sends, and the song's count holds what it sent.
void TestMg4650SongLimits::readOnlyNothingPaid() {
    StudioWindow s;
    s.open(paid(5));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    auto first = std::move(s.w);
    s.open(paid(5));  // the same song in a second window, while the first one holds it
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.w->document()->workspaceReadOnly(), "precondition: the second window has the song open read-only");
    const QString said = send(s);
    QVERIFY2(said.startsWith("budget.song_read_only: this song is open read-only in this window") &&
                 said.contains(kReadOnlyWayOut),
             qPrintable(said));
    (void)s.compose();  // Generate > Compose with "plan with a model"
    QCOMPARE(s.requests.count(), 1);  // nothing left the read-only window
    s.w = std::move(first);
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(s.requests.count(), 2);
    QCOMPARE(int(s.songRecord().size()), 2);
}

// T028 (FR-017, converge of 12-28): the read-only window leaves alone what isn't paid per request and what doesn't belong to the
// song: Claude at this computer's address is sent, and Check status (Provider studio) at a paid address is not refused for the
// read-only song. The Models panel's connection test reaches only a model on this computer, which the first part covers.
void TestMg4650SongLimits::readOnlyFreeGoes() {
    StudioWindow s;
    Start free = paid(5);
    free.paidAddress = false;  // 127.0.0.1: not paid per request
    s.open(free);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    auto first = std::move(s.w);
    s.open(free);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.w->document()->workspaceReadOnly(), "precondition: the second window has the song open read-only");
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(s.requests.count(), 2);
    s.w.reset();
    s.w = std::move(first);

    StudioWindow p;
    p.open(paid(5));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(p), QStringLiteral("answered"));
    auto holder = std::move(p.w);
    p.open(paid(5));
    if (QTest::currentTestFailed()) return;
    QVERIFY2(p.w->document()->workspaceReadOnly(), "precondition: the second window has the song open read-only");
    auto* studio = p.w->providerStudio();
    QVERIFY(studio);
    studio->findChild<QPushButton*>("studioCheck")->click();
    const QString checked = studio->findChild<QLabel*>("studioLastCheck")->text();
    QVERIFY2(!checked.contains("read-only") && !checked.contains("song_read_only"), qPrintable(checked));
    QVERIFY2(p.requests.count() == 2, qPrintable(checked));  // Check status was sent from the read-only window
    p.w.reset();
    p.w = std::move(holder);
}

// Finding 12: Ask in the AI verbs, its connection kept from a time when no song was open (New song with AI up to the preview),
// and then a song opened read-only: nothing is sent, nothing is held, and the panel names why (finding 13).
static QString askByVerb(StudioWindow& s) {
    auto* connection = findStudioAiConnection(s.w.get());
    if (!connection) return "no connection";
    connection->setVerbApiConsentRunner([](const ai::apiroute::Preview&, const QString&) { return true; });
    ws::WorkspaceService* song = s.w->document()->workspaceService();
    if (!song) return "no song";
    AiVerbPanel panel(*song, "main");
    panel.setVerb(ai::verbs::Verb::Ask);
    panel.setSentence("which key is this song in?");
    if (panel.prepare() && panel.confirmSend()) (void)QTest::qWaitFor([&panel] { return !panel.busy(); }, 20000);
    return panel.statusText() + QStringLiteral(" | ") + panel.backendText();
}
void TestMg4650SongLimits::readOnlyAfterNoSongVerbs() {
    StudioWindow holder;
    holder.open(paid(5));
    if (QTest::currentTestFailed()) return;
    StudioWindow s;
    Start noSong = paid(5);
    noSong.workspace = false;
    noSong.maxCost = 5;  // the Claude API route needs a cost limit
    s.open(noSong);
    if (QTest::currentTestFailed()) return;
    auto* connection = findStudioAiConnection(s.w.get());
    QVERIFY(connection);
    connection->setVerbApiConsentRunner([](const ai::apiroute::Preview&, const QString&) { return true; });
    QCOMPARE(connection->buildVerbApiRoute(), QString());  // the AI verbs' connection, kept
    QVERIFY(s.w->document()->attachWorkspace(holder.d.filePath(QStringLiteral("song.mgworkspace"))).ok());
    QVERIFY2(s.w->document()->workspaceReadOnly(), "precondition: the other window holds the song");
    const QString said = askByVerb(s);
    QVERIFY2(s.requests.count() == 0, qPrintable(said));  // planted (the kept connection): the song's text reached the MOCK
    QVERIFY2(said.contains("this song is open read-only in this window") && said.contains(kReadOnlyWayOut), qPrintable(said));
    QVERIFY2(!said.contains("No AI connected"), qPrintable(said));
    QCOMPARE(int(holder.songRecord().size()), 0);
}

// Finding 12, the check at the moment of sending: a connection taken while the window had no song folder (so its song could be
// written) sends nothing once the song shown is read-only here, whatever connection is used; Compose and the song flow too.
// Finding 15: the refusal's way out, walked step by step, ends in a song that can be written and sends.
void TestMg4650SongLimits::readOnlyHeldConnection() {
    StudioWindow holder;  // "another window or program has the song open": here a window
    holder.open(paid(5));
    if (QTest::currentTestFailed()) return;
    const QString held = holder.d.filePath(QStringLiteral("song.mgworkspace"));
    {  // the kept connection ends before its window
        StudioWindow s;  // "this window"
        Start noSong = paid(5);
        noSong.workspace = false;
        s.open(noSong);
        if (QTest::currentTestFailed()) return;
        const auto kept = findStudioAiConnection(s.w.get())->songConnection();
        QVERIFY2(kept.provider, qPrintable(kept.unavailable));
        QVERIFY(s.w->document()->attachWorkspace(held).ok());
        QVERIFY(s.w->document()->workspaceReadOnly());
        const auto r = kept.provider->send(request());
        QVERIFY2(!r.ok && r.failure.code == "budget.song_read_only", r.failure.code.c_str());
        const QString said = send(s);
        QVERIFY2(said.startsWith("budget.song_read_only: ") && said.contains(kReadOnlyWayOut), qPrintable(said));
        (void)s.compose();
        QCOMPARE(s.requests.count(), 0);
        QCOMPARE(int(holder.songRecord().size()), 0);

        // The way out as the refusal names it (finding 15). A window keeps its song until it closes, so the read-only one can't
        // open it again; the song is opened again in a new start of the studio. "close the window or program":
        holder.w.reset();
        QVERIFY(s.w->document()->workspaceReadOnly());  // the closing of the other window doesn't change this one
        QVERIFY2(send(s).startsWith("budget.song_read_only: "), "this window still sends nothing");
        QCOMPARE(s.requests.count(), 0);
    }  // "Then close this window too"
    holder.open(paid(5));  // "start the studio again and open the song": the same settings and song folder
    if (QTest::currentTestFailed()) return;
    QVERIFY(!holder.w->document()->workspaceReadOnly());
    QCOMPARE(send(holder), QStringLiteral("answered"));
    QCOMPARE(holder.requests.count(), 1);
    QCOMPARE(int(holder.songRecord().size()), 1);
}

// Finding 14: Start a new count in a window that has the song read-only says so, and changes nothing.
void TestMg4650SongLimits::readOnlyNewCountWords() {
    StudioWindow holder;
    holder.open(paid(5));
    if (QTest::currentTestFailed()) return;
    StudioWindow s;
    Start noSong = paid(5);
    noSong.workspace = false;
    s.open(noSong);
    if (QTest::currentTestFailed()) return;
    QVERIFY(s.w->document()->attachWorkspace(holder.d.filePath(QStringLiteral("song.mgworkspace"))).ok());
    QVERIFY(s.w->document()->workspaceReadOnly());
    auto* page = s.w->providerStudio();
    page->findChild<QPushButton*>("studioNewCount")->click();
    const QString said = page->findChild<QLabel*>("studioNewCountSays")->text();
    QCOMPARE(said, QStringLiteral("This song is open read-only in this window, so its count can't be started again here. Nothing was changed."));
}

// Ruling 480 (1): the pages say what counts now; "per session" is gone from the limits.
void TestMg4650SongLimits::scopeWords() {
    StudioWindow s;
    s.open(paid(2));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    auto* page = s.w->providerStudio();
    QVERIFY(page);
    auto* scope = page->findChild<QLabel*>("studioLimitScope");
    QVERIFY(scope);
    auto* button = page->findChild<QPushButton*>("studioNewCount");
    QVERIFY(button);
    button->click();  // the label is read again with the new start
    QVERIFY2(scope->text().contains("what the open song used in all its studio windows since ") && scope->text().contains(" UTC") &&
                 scope->text().contains("Changing a limit never starts a new count; raising one gives room."),
             qPrintable(scope->text()));
    for (auto* w : page->findChildren<QWidget*>())
        QVERIFY2(!w->accessibleName().contains("per session", Qt::CaseInsensitive) && !w->accessibleName().startsWith("Session "),
                 qPrintable(w->accessibleName()));
}

// Outside reading of 12-28, finding 9: the text under the limits names the start of the count of the way that is selected, not
// always Claude's.
void TestMg4650SongLimits::scopeDateOfSelectedWay() {
    QTemporaryDir d;
    const QString ini = d.filePath("settings.ini");
    {
        QSettings s(ini, QSettings::IniFormat);
        qt::ProviderSettings p;
        p.provider = qt::ProviderChoice::LocalCompatible;
        qt::saveProviderSettings(s, p);
        s.sync();
    }
    {
        QFile f(qt::songCountFile(ini));
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write("claude 2026-01-02T03:04:00.000Z\n");  // only Claude's count has a start
    }
    const QString text = qt::limitScopeText(ini);
    QVERIFY2(!text.contains("2026-01-02") && text.contains("since its first paid request after this update"), qPrintable(text));
}

// T013 (FR-007, outside reading of 12-28): with no model, or an address that isn't valid, the row names the kind alone; with both,
// "<kind>:pp_" and 16 hex. Written after the code: a guard.
void TestMg4650SongLimits::rowsProfileFallback() {
    qt::ProviderChainOptions o;
    o.claude = qt::ClaudeConfig{};
    o.claude->baseUrl = QStringLiteral("https://api.anthropic.com");
    o.claude->model = QString();
    QCOMPARE(QString::fromStdString(qt::chainProfileText(o)), QStringLiteral("claude"));
    o.claude->model = QStringLiteral("  ");
    QCOMPARE(QString::fromStdString(qt::chainProfileText(o)), QStringLiteral("claude"));
    o.claude->model = QString::fromLatin1(kStudioModel);
    static const QRegularExpression id(QStringLiteral("^claude:pp_[0-9a-f]{16}$"));
    QVERIFY2(id.match(QString::fromStdString(qt::chainProfileText(o))).hasMatch(), qt::chainProfileText(o).c_str());
    o.claude->baseUrl = QStringLiteral("not an address");
    QCOMPARE(QString::fromStdString(qt::chainProfileText(o)), QStringLiteral("claude"));
}

// Ruling 481: lowering a limit makes no room (someone who used 2 of 3 and lowers it to 2 gets no fresh 2).
void TestMg4650SongLimits::lowerLimitNoRoom() {
    StudioWindow s;
    s.open(paid(3));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(send(s), QStringLiteral("answered"));
    restart(s, paid(2));  // the window's own count is new; the song's is not
    if (QTest::currentTestFailed()) return;
    const QString said = send(s);
    QVERIFY2(said.startsWith("budget.persistent_refused: ") && said.contains("your request limit of 2 (this song used 2"), qPrintable(said));
    QCOMPARE(s.requests.count(), 2);
}

// Ruling 481: saving a limit again (changed on the page and back) makes no room.
void TestMg4650SongLimits::sameLimitNoRoom() {
    StudioWindow s;
    s.open(paid(2));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(send(s), QStringLiteral("answered"));
    restart(s, paid(2));
    if (QTest::currentTestFailed()) return;
    QVERIFY(send(s).startsWith("budget.persistent_refused: "));
    auto* page = s.w->providerStudio();
    QVERIFY(page);
    auto* limit = page->findChild<QSpinBox*>("studioMaxRequests");
    QVERIFY(limit);
    QCOMPARE(limit->value(), 2);
    limit->setValue(3);
    limit->setValue(2);  // saved twice; the same limit again
    const QString said = send(s);
    QVERIFY2(said.startsWith("budget.persistent_refused: "), qPrintable(said));
    QCOMPARE(s.requests.count(), 2);
}

// Ruling 481: raising a limit gives room by itself, and only the room it adds.
void TestMg4650SongLimits::raiseLimitRoom() {
    StudioWindow s;
    s.open(paid(2));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(send(s), QStringLiteral("answered"));
    restart(s, paid(3));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));  // 2 + 1 of 3
    QVERIFY(send(s).startsWith("budget.persistent_refused: "));
    QCOMPARE(s.requests.count(), 3);
}

// FR-016 (ruling 481): two songs of one install; Start a new count in the window of one leaves the other refused.
void TestMg4650SongLimits::newCountThisSongOnly() {
    StudioWindow s;
    s.open(paid(1));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));  // song A at its limit
    Start other = paid(1);
    other.song = QStringLiteral("other");
    restart(s, other);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));  // song B at its limit
    restart(s, other);
    if (QTest::currentTestFailed()) return;
    QVERIFY(send(s).startsWith("budget.persistent_refused: "));
    auto* button = s.w->providerStudio()->findChild<QPushButton*>("studioNewCount");
    QVERIFY(button);
    QTest::qWait(5);
    button->click();
    QCOMPARE(send(s), QStringLiteral("answered"));  // B's count again from 0
    QVERIFY(send(s).startsWith("budget."));  // once
    restart(s, paid(1));
    if (QTest::currentTestFailed()) return;
    const QString said = send(s);
    QVERIFY2(said.startsWith("budget.persistent_refused: "), qPrintable(said));  // A's count did not start again
    QCOMPARE(s.requests.count(), 3);
}

// FR-016 (converge T027): the button on AI settings "Provider parameters" acts like the one in the Provider studio: its sentence
// stands beside it before the press, and one press makes room once for the song open in this window.
void TestMg4650SongLimits::paramsNewCount() {
    StudioWindow s;
    s.open(paid(2));
    if (QTest::currentTestFailed()) return;
    connectedModel(s);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(send(s), QStringLiteral("answered"));
    restart(s, paid(2));  // the window's own count is new: what refuses is the song's
    if (QTest::currentTestFailed()) return;
    QVERIFY(send(s).startsWith("budget.persistent_refused: "));
    auto* page = parametersPage(s);
    QVERIFY(page);
    auto* button = page->findChild<QPushButton*>("paramsNewCount");
    auto* says = page->findChild<QLabel*>("paramsNewCountSays");
    QVERIFY(button && says);
    QVERIFY(!button->isHidden() && !says->isHidden());
    QCOMPARE(button->text(), QStringLiteral("Start a new count"));
    QCOMPARE(says->text(), QStringLiteral("The counts for this song and this window start again at 0; what was spent stays spent."));
    QVERIFY(send(s).startsWith("budget.persistent_refused: "));  // opening the page started nothing
    QTest::qWait(5);  // the new count starts after the last row
    button->click();
    QVERIFY2(says->text().startsWith("A new count of this song and this window started at ") && says->text().endsWith(" UTC."), qPrintable(says->text()));
    auto* scope = page->findChild<QLabel*>("paramsLimitScope");  // A43: still true after the press
    QVERIFY(scope);
    QVERIFY2(scope->text().contains("used since this window opened or since its newest new count, and"), qPrintable(scope->text()));
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(send(s), QStringLiteral("answered"));
    QVERIFY(send(s).startsWith("budget."));  // once
    QCOMPARE(s.requests.count(), 4);
}

// FR-016, edge case (converge T027): a window with no song that has a stored record: the press on either page changes nothing
// (the window's own count still refuses) and the page says so.
void TestMg4650SongLimits::newCountNoSong() {
    StudioWindow s;
    Start how = paid(1);
    how.workspace = false;
    s.open(how);
    if (QTest::currentTestFailed()) return;
    connectedModel(s);
    if (QTest::currentTestFailed()) return;
    s.runSession();  // a window with no song sends through the Composer session (MG-4287)
    s.runSession();  // refused by the window's own count of 1
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 1);
    const QString nothing = QStringLiteral("No song with a stored record is open in this window, so there is no song count to start again. Nothing was changed.");
    auto* studio = s.w->providerStudio();
    QVERIFY(studio);
    auto* studioButton = studio->findChild<QPushButton*>("studioNewCount");
    auto* studioSays = studio->findChild<QLabel*>("studioNewCountSays");
    QVERIFY(studioButton && studioSays);
    studioButton->click();
    QCOMPARE(studioSays->text(), nothing);
    auto* page = parametersPage(s);
    QVERIFY(page);
    auto* button = page->findChild<QPushButton*>("paramsNewCount");
    auto* says = page->findChild<QLabel*>("paramsNewCountSays");
    QVERIFY(button && says);
    button->click();
    QCOMPARE(says->text(), nothing);
    s.runSession();  // nothing changed: the window's own count still refuses
    if (QTest::currentTestFailed()) return;
    QCOMPARE(s.requests.count(), 1);
}

// Cycle-time rule 2(d), the part's user path with a kill: a separate studio process sends 2 requests under a limit of 2 and is
// killed (TerminateProcess: no Save, no close, no destructor) right after the second is stored. A new studio window opens the
// same song folder: opening sends nothing, the song's count holds both stored requests once (nothing written twice, nothing
// older written back), the next request is refused before anything is sent, and only the person's Start a new count makes room.
void TestMg4650SongLimits::killAndRestart() {
    QTemporaryDir t;
    QVERIFY(t.isValid());
    const QString ready = QDir(t.path()).filePath("child-sent.txt");
    QProcess child;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("MG_4650_KILL_DIR"), t.path());
    // The killed child can't remove its own folder, so it makes it inside this test's folder, which is removed at the end.
    for (const char* name : {"TEMP", "TMP", "TMPDIR"}) env.insert(QString::fromLatin1(name), QDir::toNativeSeparators(t.path()));
    child.setProcessEnvironment(env);
    child.setProcessChannelMode(QProcess::ForwardedChannels);
    child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_mg4650_song_limits"), QStringLiteral("childSendsThenWaits")});
    QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(ready) || child.state() == QProcess::NotRunning, 240000);
    QVERIFY2(QFile::exists(ready), "the child studio ended before it sent its two requests");
    child.kill();
    QVERIFY(child.waitForFinished(30000));
    QVERIFY2(child.exitStatus() == QProcess::CrashExit || child.exitCode() != 0, "the child studio was not killed");
    QFile f(ready);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QString childDir = QString::fromUtf8(f.readAll()).trimmed();
    QVERIFY2(QFileInfo(childDir).isDir(), qPrintable(childDir));

    StudioWindow s;
    // Every file the killed studio left (the store with its journal files, the settings, the start of the count) as it left it.
    QDirIterator it(childDir, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString from = it.next();
        const QString to = s.d.filePath(QDir(childDir).relativeFilePath(from));
        QVERIFY(QDir().mkpath(QFileInfo(to).absolutePath()));
        QVERIFY2(QFile::copy(from, to), qPrintable(from));
    }
    s.open(paid(2));
    if (QTest::currentTestFailed()) return;
    QTest::qWait(1500);
    QCOMPARE(s.requests.count(), 0);  // nothing is sent on reopening
    const QString said = send(s);
    QCOMPARE(s.requests.count(), 0);
    QVERIFY2(said.startsWith("budget.persistent_refused: ") && said.contains("your request limit of 2 (this song used 2 in its studio windows since "),
             qPrintable(said));  // both stored requests count, once
    QCOMPARE(s.songRecord().size(), std::size_t(0));  // the refusal reserved nothing
    auto* button = s.w->providerStudio()->findChild<QPushButton*>("studioNewCount");
    QVERIFY(button);
    QTest::qWait(5);
    button->click();
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(s.requests.count(), 1);
}

// The child of killAndRestart only (it skips unless MG_4650_KILL_DIR is set): sends 2 requests, says where its folder is, waits.
void TestMg4650SongLimits::childSendsThenWaits() {
    const QString dir = qEnvironmentVariable("MG_4650_KILL_DIR");
    if (dir.isEmpty()) QSKIP("the child of killAndRestart; started only by it");
    StudioWindow s;
    s.d.setAutoRemove(false);
    s.open(paid(2));
    if (QTest::currentTestFailed()) return;
    QCOMPARE(send(s), QStringLiteral("answered"));
    QCOMPARE(send(s), QStringLiteral("answered"));
    QSaveFile f(QDir(dir).filePath("child-sent.txt"));
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(s.d.path().toUtf8());
    QVERIFY(f.commit());
    QTest::qWait(240000);  // killed here
    QFAIL("the child studio was not killed");
}

MG_QTEST_MAIN(test_mg4650_song_limits, TestMg4650SongLimits)
#include "test_mg4650_song_limits.moc"
