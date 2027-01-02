// MG-221 composer session panel: offscreen Qt journeys (never shown) over the MG-218 coordinator: offline session from
// the MGL plan and from a brief (plan approval, then proposals), approve/reject through the MG-202 state with one undo
// step per approval, cancellation, run log and budgets, accessible names on every control, and a mock remote workflow
// where consent is denied (offline, nothing sent) or granted (bounded requests to the mock provider, labelled mock).
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QAccessible>
#include <QCheckBox>
#include <QComboBox>
#include <QDirIterator>
#include <QDockWidget>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>
#include <QThread>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <algorithm>
#include <atomic>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

#include "ai_answer_box.h"
#include "composer_session.h"
#include "mainwindow.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/refused_answer.h"
#include "midigenesis/orchestration/role_model_change.h"
#include "midigenesis/orchestration/session_locks.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

// Waits (offscreen) until the panel's background run finished and its views were refreshed.
#define WAIT_IDLE(p)                                       \
    do {                                                   \
        QTRY_VERIFY_WITH_TIMEOUT(!(p).isRunning(), 60000); \
        /* the panel hears of the end a moment later */    \
        QTRY_VERIFY_WITH_TIMEOUT(!(p).statusText().startsWith("Running ("), 60000); \
        QCoreApplication::processEvents();                 \
    } while (0)

namespace {
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Session fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";

// Mock remote provider (protocol test, not a real model, no network): declares remote + consent like a cloud provider.
class MockRemote : public ai::ModelProvider {
public:
    std::shared_ptr<std::atomic<int>> requests = std::make_shared<std::atomic<int>>(0);
    std::shared_ptr<std::atomic<int>> toldOfLocks = std::make_shared<std::atomic<int>>(0);  // requests that say what is locked
    // MG-4044: what the person does in the window while the n-th request (from 1) is under way; `says`: it names locks.
    std::function<void(int request, bool says)> during;
    std::vector<bool> told;  // by request; read it when the run has ended
    std::string answer = R"({"commentary":"Symbolic findings summarized."})";
    std::string name() const override { return "mock-remote"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = ai::ProviderKind::Mock;
        c.remote = true;
        c.requiresConsent = true;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ++*requests;
        const bool says = req.system.find("Locked music") != std::string::npos;
        if (says) ++*toldOfLocks;
        told.push_back(says);
        if (during) QMetaObject::invokeMethod(qApp, [&] { during(static_cast<int>(told.size()), says); }, Qt::BlockingQueuedConnection);
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.text = answer;
        r.stopReason = ai::StopReason::EndTurn;
        r.usage.reported = true;
        r.usage.outputTokens = 8;
        return r;
    }
};
// MG-4822: a mock remote that holds each request back, as the studio's chain does after a rate limit, until `heldMs` is 0 or cancel().
class PausedRemote : public MockRemote {
public:
    std::atomic<std::int64_t> heldMs{0};
    std::int64_t waitBeforeSendMs() const override { return heldMs; }
    void cancel() override { cancelled_ = true; }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        for (int i = 0; i < 6000 && heldMs > 0 && !cancelled_; ++i) QThread::msleep(10);
        if (cancelled_) return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Cancelled, "budget.cancelled", "cancelled; nothing was sent"));
        ++leftWait;  // the test waits for this before it holds the next request back, so this request doesn't see that hold
        for (int i = 0; i < 6000 && holdAnswer && !cancelled_; ++i) QThread::msleep(10);
        return MockRemote::send(req);
    }
    std::atomic<bool> holdAnswer{false};
    std::atomic<int> leftWait{0};  // requests that have passed the hold

private:
    std::atomic<bool> cancelled_{false};
};
// MG-4554: a mock remote whose first request with tools is answered by one tool round that reports most of the session's
// output tokens; every later request gets the plain answer. Keeps every request (read them when the run has ended).
class ToolRoundRemote : public MockRemote {
public:
    std::int64_t firstRoundTokens = 7900;
    std::vector<ai::StructuredRequest> seen;
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        seen.push_back(req);
        const bool offersSummary =
            std::any_of(req.tools.begin(), req.tools.end(), [](const ai::ToolDefinition& t) { return t.name == "song_summary"; });
        if (!roundSent_ && offersSummary) {
            roundSent_ = true;
            ++*requests;
            ai::StructuredResponse r;
            r.ok = true;
            r.isMock = true;
            r.toolCalls = {{"round-1", "song_summary", Json::object()}};
            r.stopReason = ai::StopReason::ToolUse;
            r.stopReasonRaw = "tool_use";
            r.usage.reported = true;
            r.usage.outputTokens = firstRoundTokens;
            return r;
        }
        return MockRemote::send(req);
    }

private:
    bool roundSent_ = false;
};
// MG-4969: a mock remote as the chain hands it on when another model than the pinned one answers the first request: that answer
// comes back refused, and every later request is refused before it is sent.
class OtherModelRemote : public MockRemote {
public:
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ai::StructuredResponse r = MockRemote::send(req);
        const bool answered = requests->load() == 1;
        if (answered) r.refusedText = r.text;
        r.ok = false;
        r.text.clear();
        r.model = answered ? "model-b" : "";
        r.failure = ai::makeFailure(ai::FailureKind::PolicyRefused, ai::kPinMismatchCode, "the answer came from model-b, not from the pinned model-a", answered ? 200 : 0);
        return r;
    }
};
qt::ConsentRequest consentRequest() {
    qt::ConsentRequest r;
    r.providerName = "mock-remote";
    r.destination = "https://mock.invalid:443";
    r.dataCategories = qt::defaultDataCategories();
    r.model = "mock-model";
    r.maxOutputTokensPerRequest = 1024;
    return r;
}
// The files of an open song folder, without its lock: the folder as the next start finds it when the program ends now.
void copyWithoutLock(const QString& from, const QString& to) {
    QDirIterator it(from, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString file = it.next(), target = QDir(to).filePath(QDir(from).relativeFilePath(file));
        if (it.fileName() == QLatin1String(ws::kLockFileName)) continue;
        QVERIFY(QDir().mkpath(QFileInfo(target).absolutePath()));
        QVERIFY2(QFile::copy(file, target), qPrintable(file));
    }
}
int firstRow(const ComposerSessionPanel& p, orch::ProposalStatus s) {
    const auto& ps = p.coordinator()->proposals();
    for (int i = 0; i < static_cast<int>(ps.size()); ++i)
        if (ps[static_cast<std::size_t>(i)].status == s) return i;
    return -1;
}
std::vector<std::size_t> stagedRows(const ComposerSessionPanel& p) {
    std::vector<std::size_t> rows;
    const auto& ps = p.coordinator()->proposals();
    for (std::size_t i = 0; i < ps.size(); ++i)
        if (ps[i].status == orch::ProposalStatus::Staged) rows.push_back(i);
    return rows;
}
// MG-4554: a stored session with one task, on which the tool loops of every role are recorded (as the AI song flow does).
struct StoredTask {
    ws::SessionId session;
    ws::TaskId task;
};
std::optional<StoredTask> storedTask(ws::WorkspaceService& svc) {
    auto head = svc.snapshot("main");
    if (!head.ok()) return std::nullopt;
    ws::IdGenerator& g = ws::processIdGenerator();
    auto tx = svc.store().write();
    if (!tx.ok()) return std::nullopt;
    const ws::UtcTime t = ws::utcNow();
    ws::WorkspaceSessionRecord s{g.next<ws::IdKind::Session>().value(), head->branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                 ws::SessionStatus::Active, t, t};
    ws::TaskRecord tr;
    tr.id = g.next<ws::IdKind::Task>().value();
    tr.session = s.id;
    tr.role = "composer";
    tr.baseRevision = head->revision.id;
    tr.providerProfile = "pp_00112233aabbccdd";
    tr.createdAt = tr.updatedAt = t;
    if (!tx.value()->insertSession(s).ok() || !tx.value()->insertTask(tr).ok() || !tx.value()->commit().ok()) return std::nullopt;
    return StoredTask{s.id, tr.id};
}
// The stored sends of the task's tool loops: all of them, and those whose request went without tools after a tool round.
std::pair<int, int> storedSends(ws::WorkspaceService& svc, const ws::TaskId& task) {
    std::pair<int, int> n{0, 0};
    auto rd = svc.store().read();
    if (!rd.ok()) return n;
    auto events = rd.value()->eventsFor(task.str());
    if (!events.ok()) return n;
    for (const auto& e : events.value()) {
        if (e.kind != "toolloop.turn_dispatched") continue;
        ++n.first;
        const auto p = Json::parse(e.payload);
        if (p.ok() && p.value()["turn"].asInt() == 2 && p.value()["without_tools"].asBool(false)) ++n.second;
    }
    return n;
}
// The song of kPlan, changed by hand in bar 1 of LEAD, so that the plan alone does not make it again.
Composition planSong() {
    Composition song = *mgl::compile(*mgl::parseText(kPlan).document).composition;
    song.tracks[0].notes[0].velocity = 61;
    return song;
}
enum class Lock { Track, Section, Region };
void setLock(Composition& song, Lock lock) {
    if (lock == Lock::Track) song.tracks[0].locked = true;
    if (lock == Lock::Section) song.sections[1].locked = true;
    if (lock != Lock::Region) return;
    RegionLock l;
    l.id = "rl1";
    l.start = song.timeMap.barToTick(4);
    l.end = song.timeMap.barToTick(8);
    l.tracks = {song.tracks[0].id};
    l.kinds = kRegionNotes;
    l.reason = "test";
    QVERIFY(setRegionLocks(song, {l}).ok());
}
// What the lock protects is the same in both.
bool sameLockedMusic(const Composition& a, const Composition& b, Lock lock) {
    if (lock == Lock::Track) return a.tracks[0] == b.tracks[0];
    return orch::checkLocksBeforeSaving(a, b).ok() && orch::checkLocksBeforeSaving(b, a).ok();
}
std::vector<std::size_t> waitingRows(const ComposerSessionPanel& p) {
    std::vector<std::size_t> rows;
    const auto& ps = p.coordinator()->proposals();
    for (std::size_t i = 0; i < ps.size(); ++i)
        if (ps[i].status == orch::ProposalStatus::Staged || ps[i].status == orch::ProposalStatus::Restaged) rows.push_back(i);
    return rows;
}
// The waiting changes that the lock rule refuses or takes for `song`, as rows.
std::pair<std::vector<int>, std::vector<int>> refusedAndTaken(const ComposerSessionPanel& p, const Composition& song) {
    std::pair<std::vector<int>, std::vector<int>> out;
    for (const std::size_t row : waitingRows(p)) {
        const auto result = p.state()->pendingResult(p.coordinator()->proposals()[row].pendingId);
        if (!result) continue;
        const Composition score = orch::withLocksOf(song, result->project.score);
        (orch::checkLocksBeforeSaving(song, score).ok() ? out.second : out.first).push_back(static_cast<int>(row));
    }
    return out;
}
}  // namespace

class TestComposerSession : public QObject {
    Q_OBJECT
private slots:
    void accessibleNames();
    void sessionNamesItsAi();
    void offlineJourneyFromPlan();
    void briefJourney();
    void sessionFromABriefHasNoFile();
    void sessionSongUndoAsksForAPlace();
    void sessionSongEditsKeepTheFile();
    void refusedPlanStaysWaiting();
    void refusedChangeStaysWaiting();
    void failedSaveCanBeTriedAgain();
    void sessionKeepsTheLocksOfTheSong();
    void lockedSongRefusesTheStart();
    void lockSetDuringTheSession();
    void locksDuringTheRunReachTheNextRole();
    void lockBeforeThePlanIsApproved();
    void anotherSongIsNotFollowed();
    void refusedBriefOffersTheOpenPlan();
    void noOfferWithoutThePlanOfTheSong();
    void offerEndsWithTheSong();
    void rejectAndCancel();
    void mockRemoteConsentDenied();
    void mockRemoteConsentGranted();
    void dockInStudio();
    void staleApprovalAndUndo();
    void approveStopsWhenAnEditIsRefused_data();
    void approveStopsWhenAnEditIsRefused();
    void roleWithLittleBudgetAnswersWithoutTools();  // MG-4554
    void roleWithOneTurnLeftAnswersWithoutTools();   // MG-4950
    void modelChangeShownBeforeSend();               // MG-4558
    void melodyScoreSaysWhatItIs();  // MG-2370
    void otherModelAnswerListed();                   // MG-4969
    void otherModelAnswerOnlyInItsSong();            // MG-4969
    void pauseAfterRateLimitShown();                 // MG-4822
    void readOnlySongStartsNoProviderRun();          // MG-4707 FR-009
    void goingOnAfterThePlanWaitsWhileSavingFails(); // MG-4707 FR-002 (research SWEEP-E3)
    void cancelWhileTheRunWaitsForASave();  // MG-4707 FR-007
    void unwritableFolderEndsTheRun();               // MG-4707 FR-007/FR-009 (research second read)
    void roleCells();
    void rolesLine();
    void cutOffRole();

private:
    void littleBudget(std::int64_t firstRoundTokens, int leastLimit, int mostLimit);
};

// MG-4822: while a request of the session is held back, the status says for how long and that it has not been sent; when it leaves, the
// session runs as before; Cancel during the wait sends nothing.
void TestComposerSession::pauseAfterRateLimitShown() {
    StudioDocument doc;
    QTemporaryDir consent;
    qt::ConsentStore store(consent.filePath("consent.ini"));
    ComposerSessionPanel p(&doc);
    auto mock = std::make_shared<PausedRemote>();
    mock->heldMs = 12000;
    mock->holdAnswer = true;
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
    p.setConsent(&store, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    p.providerCheck()->setChecked(true);
    QVERIFY2(p.startFromPlan(), qPrintable(p.statusText()));
    const auto waits = [&](int seconds) {
        return p.statusText().startsWith(QStringLiteral("Waiting %1 s before the next request (").arg(seconds)) &&
               p.statusText().endsWith("That request has not been sent yet; Cancel now adds no cost.");
    };
    QTRY_VERIFY2_WITH_TIMEOUT(waits(12), qPrintable(p.statusText()), 20000);
    mock->heldMs = 10500;
    QTRY_VERIFY2_WITH_TIMEOUT(waits(11), qPrintable(p.statusText()), 20000);
    QCOMPARE(mock->requests->load(), 0);
    mock->heldMs = 0;  // it leaves
    QTRY_VERIFY2_WITH_TIMEOUT(p.statusText().startsWith("Running ("), qPrintable(p.statusText()), 20000);
    QVERIFY(p.isRunning());
    // The window shows "Running" as soon as the hold reads 0; the request's own thread may look at it later (on macOS its 10 ms
    // sleeps run long), so the next hold is set only once this request has passed it.
    QTRY_COMPARE_WITH_TIMEOUT(mock->leftWait.load(), 1, 20000);
    mock->heldMs = 5000;  // the next request is held back
    mock->holdAnswer = false;
    QTRY_VERIFY2_WITH_TIMEOUT(waits(5), qPrintable(p.statusText()), 20000);
    QTRY_COMPARE_WITH_TIMEOUT(mock->requests->load(), 1, 20000);
    // MG-4749: Pause while the request is held back. Nothing has left, so no request is said to finish, and the wait doesn't hide the pause.
    QVERIFY(!p.service()->requestInFlight());
    QVERIFY(p.service()->pause());
    QVERIFY2(p.statusText().startsWith("Paused: nothing more is sent"), qPrintable(p.statusText()));
    QTest::qWait(400);
    QVERIFY2(p.statusText().startsWith("Paused: nothing more is sent"), qPrintable(p.statusText()));
    QVERIFY2(p.service()->resumePaused(), qPrintable(p.statusText()));
    QTRY_VERIFY2_WITH_TIMEOUT(waits(5), qPrintable(p.statusText()), 20000);
    p.cancel();
    QCOMPARE(p.statusText(), QStringLiteral("Cancelling the wait; the request that was held back had not been sent when you cancelled."));
    WAIT_IDLE(p);
    QVERIFY2(p.statusText().startsWith("Cancelled: no further role runs.") && !p.statusText().contains("may be"), qPrintable(p.statusText()));
    QCOMPARE(mock->requests->load(), 1);
}

// MG-4132 FR-007: the person's edit waits, another writer stores a version, and the edit's save is refused. Approve writes
// nothing, the edit stays in the window and the words name it, whether an action was stopped before ("kept", then only
// the save attempt inside Approve stops it) or Approve is the first to try.
void TestComposerSession::approveStopsWhenAnEditIsRefused_data() {
    QTest::addColumn<bool>("kept");
    QTest::newRow("edit kept before") << true;
    QTest::newRow("first refused at Approve") << false;
}

void TestComposerSession::approveStopsWhenAnEditIsRefused() {
    QFETCH(bool, kept);
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("song.mgworkspace")).ok());
    QVERIFY(doc.setAutosaveOptions({2000, 10000}).ok());
    ComposerSessionPanel p(&doc);
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    const int row = firstRow(p, orch::ProposalStatus::Staged);
    QVERIFY(row >= 0);

    QVERIFY(doc.apply("name the song", [](Composition& c) {
        c.title = "Mine";
        return okStatus();
    }));
    QVERIFY(doc.hasPendingEdits());
    auto other = ws::DocumentBridge::attach(*doc.workspaceService());
    QVERIFY(other.ok());
    Composition theirs = other.value().score();
    theirs.title = "Theirs";
    QVERIFY(other.value().edit(theirs, "other writer").ok());
    const auto stored = [&] { return toJson(doc.workspaceService()->snapshot("main").value().envelope.score).dump(); };
    const std::string before = stored();
    if (kept) QVERIFY(!doc.storePendingEdits().isEmpty());

    QVERIFY(!p.approveRow(row));
    const QString said = p.statusText();
    WAIT_IDLE(p);
    QCOMPARE(stored(), before);
    QVERIFY(doc.hasPendingEdits());
    QCOMPARE(QString::fromStdString(doc.comp().title), QString("Mine"));
    QCOMPARE(p.coordinator()->proposals()[static_cast<std::size_t>(row)].status, orch::ProposalStatus::Staged);  // MG-3932: it waits
    QVERIFY2(said.contains("(name the song)") && said.contains("still in the window"), qPrintable(said));
}

// MG-3013 (AC-1, backlog.cap_3013.ac01_role_cells): every staged change of a restored session names its role; a change
// whose role was not recorded says "role not recorded" (in the cell and in what a screen reader reads) and stays
// approvable (planted: one proposal with an empty role).
void TestComposerSession::roleCells() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ws::SessionRecord rec;
    rec.origin = "plan";
    rec.status = "completed";
    rec.providerMode = "offline";
    rec.baseToken = doc.revisionToken().toStdString();
    int n = 0;
    for (const char* role : {"bass_specialist", "drum_specialist", ""}) {
        ws::SessionProposalRecord pr;
        pr.id = "s" + std::to_string(++n);
        pr.role = role;
        pr.summary = "a change";
        pr.status = "staged";
        pr.baseToken = rec.baseToken;
        pr.candidateRevision = ws::processIdGenerator().next<ws::IdKind::Revision>().value();
        pr.candidateHash = std::string(64, 'b');
        pr.candidateBranch = "session/" + pr.id;
        rec.proposals.push_back(pr);
    }
    QVERIFY(doc.saveDraft(QString::fromUtf8(ws::kSessionDraftKey), QString::fromStdString(ws::sessionRecordToJson(rec).dump()), true).ok());
    ComposerSessionPanel p(&doc);
    QVERIFY(p.service()->restoreFromWorkspace());
    QCoreApplication::processEvents();
    auto* table = p.proposalsTable();
    QCOMPARE(table->rowCount(), 3);
    QAccessibleInterface* ai = QAccessible::queryAccessibleInterface(table);
    QVERIFY(ai && ai->tableInterface());
    const QStringList expected = {"bass_specialist", "drum_specialist", "role not recorded"};
    for (int r = 0; r < 3; ++r) {
        QCOMPARE(table->item(r, 1)->text(), expected[r]);
        QAccessibleInterface* cell = ai->tableInterface()->cellAt(r, 1);
        QVERIFY(cell);
        QCOMPARE(cell->text(QAccessible::Name), expected[r]);
    }
    QVERIFY(p.service()->proposalRows()[2].approvable);  // the missing role does not block the decision
}

// MG-3013 (AC-1, backlog.cap_3013.ac01_roles_line): a session whose step budget ran out lists the skipped role as not
// finished after the song line, saves it as skipped with its reason, and shows the same after reopening; a record
// saved without reasons shows its statuses as before; a full run says every role finished (planted: a budget skip).
void TestComposerSession::rolesLine() {
    QTemporaryDir dir;
    QString skipped;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        ComposerSessionPanel p(&doc);
        p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        p.findChild<QSpinBox*>("sessionMaxSteps")->setValue(3);  // as the person sets the budget
        QVERIFY(p.startFromPlan());
        WAIT_IDLE(p);
        if (p.coordinator()->status() == orch::SessionStatus::AwaitingApproval) {
            QVERIFY(p.approveRow(0));
            WAIT_IDLE(p);
        }
        const auto& sk = p.coordinator()->usage().skippedRoles;
        QVERIFY2(!sk.empty(), qPrintable(p.statusText()));
        skipped = QString::fromStdString(sk.front());
        const QString status = p.statusText();
        const QString line = QStringLiteral("Not finished: %1 (skipped: the step budget ran out").arg(skipped);
        const int at = status.indexOf(line);
        QVERIFY2(at > 0 && status.left(at).contains("Session "), qPrintable(status));  // after the song line, apart from it
        QVERIFY2(!status.contains("All roles finished."), qPrintable(status));
        const auto draft = doc.draft(QString::fromUtf8(ws::kSessionDraftKey));
        QVERIFY(draft.has_value());
        auto rec = ws::parseSessionRecord(draft->toStdString());
        QVERIFY(rec.ok());
        bool found = false;
        for (const auto& t : rec->tasks) {
            const bool isSkipped = std::find(sk.begin(), sk.end(), t.role) != sk.end();
            if (isSkipped) QVERIFY2(t.status == "skipped" && t.reason == "step_budget", t.role.c_str());  // never stored as done
            found = found || QString::fromStdString(t.role) == skipped;
        }
        QVERIFY(found);
    }
    {  // reopening shows the stored reason
        StudioDocument doc2;
        QVERIFY(doc2.attachWorkspace(dir.path()).ok());
        ComposerSessionPanel p2(&doc2);
        QVERIFY(p2.service()->restoreFromWorkspace());
        QCoreApplication::processEvents();
        QVERIFY2(p2.planLabel()->text().contains(skipped + " (skipped: the step budget ran out)"), qPrintable(p2.planLabel()->text()));
    }
    {  // a record saved before reasons existed shows its stored statuses, with no reason text (FR-006)
        QTemporaryDir old;
        StudioDocument doc3;
        QVERIFY(doc3.attachWorkspace(old.path()).ok());
        QVERIFY(doc3.saveDraft(QString::fromUtf8(ws::kSessionDraftKey),
                               QStringLiteral(R"({"schema":"mg.composer.session/1","origin":"plan","status":"completed",)"
                                              R"("tasks":[{"role":"bass_specialist","status":"skipped"},{"role":"drum_specialist","status":"done"}]})"),
                               true).ok());
        ComposerSessionPanel p3(&doc3);
        QVERIFY(p3.service()->restoreFromWorkspace());
        QCoreApplication::processEvents();
        const QString text = p3.planLabel()->text();
        QVERIFY2(text.contains("bass_specialist (skipped) > drum_specialist (done)") && !text.contains("budget ran out"), qPrintable(text));
    }
    {  // a full run: every role finished
        StudioDocument doc4;
        ComposerSessionPanel p4(&doc4);
        p4.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        QVERIFY(p4.startFromPlan());
        WAIT_IDLE(p4);
        QVERIFY2(p4.coordinator()->usage().skippedRoles.empty(), qPrintable(p4.statusText()));
        QVERIFY2(p4.statusText().contains("All roles finished."), qPrintable(p4.statusText()));
    }
}

void TestComposerSession::staleApprovalAndUndo() {
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    const int row = firstRow(p, orch::ProposalStatus::Staged);
    QVERIFY(row >= 0);
    // a change approved outside the panel (here: a user lock update through the same state) makes the row stale
    auto* st = const_cast<orch::CompositionState*>(p.state());
    auto lock = orch::requestOn(*st->current(), "user", orch::ChangeKind::LockUpdate);
    orch::LockEdit e;
    e.target = orch::LockTarget::Section;
    e.name = st->current()->project.score.sections.back().label;
    lock.lockEdits = {e};
    auto staged = st->stage(lock);
    QVERIFY(staged.ok());
    QVERIFY(st->approve({staged.pending->id, staged.pending->baseRevision, "user"}).ok());
    const auto seq = st->current()->sequence;
    const std::string song = mg::toJson(doc.comp()).dump();
    const QString token = doc.revisionToken();
    const bool undo = doc.canUndo();
    QVERIFY(!p.approveRow(row));
    QVERIFY2(p.statusText().contains("orch.state.stale") || p.statusText().contains("Not applied"), qPrintable(p.statusText()));
    WAIT_IDLE(p);
    QCOMPARE(st->current()->sequence, seq);  // nothing applied
    // MG-3932: what the session refuses never reaches the song
    QCOMPARE(mg::toJson(doc.comp()).dump(), song);
    QCOMPARE(doc.revisionToken(), token);
    QCOMPARE(doc.canUndo(), undo);
    const auto status = p.coordinator()->proposals()[static_cast<std::size_t>(row)].status;
    QVERIFY(status == orch::ProposalStatus::Restaged || status == orch::ProposalStatus::Withdrawn);
    // a panel approval adds exactly one undo step
    const int again = firstRow(p, orch::ProposalStatus::Restaged);
    QVERIFY2(again >= 0, "fixture staged no change");
    const auto before = mg::toJson(doc.comp()).dump();
    QVERIFY(p.approveRow(again));
    WAIT_IDLE(p);
    QVERIFY(mg::toJson(doc.comp()).dump() != before);
    doc.undo();
    QCOMPARE(mg::toJson(doc.comp()).dump(), before);
}

void TestComposerSession::accessibleNames() {
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    QVERIFY(!p.isVisible());
    QVERIFY(!p.accessibleName().isEmpty());
    for (auto* b : p.findChildren<QAbstractButton*>()) QVERIFY2(!b->accessibleName().isEmpty(), qPrintable(b->objectName()));
    for (auto* w : p.findChildren<QComboBox*>()) QVERIFY2(!w->accessibleName().isEmpty(), qPrintable(w->objectName()));
    for (auto* w : p.findChildren<QSpinBox*>()) QVERIFY2(!w->accessibleName().isEmpty(), qPrintable(w->objectName()));
    for (auto* w : p.findChildren<QTableWidget*>()) QVERIFY2(!w->accessibleName().isEmpty(), qPrintable(w->objectName()));
    for (auto* w : p.findChildren<QPlainTextEdit*>()) QVERIFY2(!w->accessibleName().isEmpty(), qPrintable(w->objectName()));
    for (QWidget* w : std::initializer_list<QWidget*>{p.budgetLabel(), p.planLabel()}) QVERIFY(!w->accessibleName().isEmpty());
    QVERIFY(!p.providerCheck()->isChecked());  // offline by default
    QCOMPARE(p.providerModeText(), QString("offline"));
}

void TestComposerSession::offlineJourneyFromPlan() {
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QSignalSpy updated(&p, &ComposerSessionPanel::sessionUpdated);
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    QVERIFY(updated.count() >= 1);
    const auto* c = p.coordinator();
    QCOMPARE(c->status(), orch::SessionStatus::Completed);
    QCOMPARE(p.providerModeText(), QString("offline"));
    QCOMPARE(p.proposalsTable()->rowCount(), static_cast<int>(c->proposals().size()));
    QCOMPARE(p.findingsTable()->rowCount(), static_cast<int>(c->findings().size()));
    QVERIFY(p.findingsTable()->rowCount() > 0);
    QVERIFY(!p.findingsTable()->item(0, 4)->text().isEmpty());  // bars column
    QVERIFY(p.logView()->toPlainText().contains("harmonic_analyst"));
    QVERIFY(p.budgetLabel()->text().contains("Steps"));
    QVERIFY(p.planLabel()->text().contains("reviewer"));
    // nothing applied yet; approve the first staged change through the state
    QVERIFY(doc.comp().tracks.empty());
    const int row = firstRow(p, orch::ProposalStatus::Staged);
    QVERIFY(row >= 0);
    const auto revBefore = p.state()->current()->sequence;
    QVERIFY(p.approveRow(row));
    WAIT_IDLE(p);
    QCOMPARE(p.state()->current()->sequence, revBefore + 1);
    QCOMPARE(mg::toJson(doc.comp()).dump(), mg::toJson(p.state()->current()->project.score).dump());
    QVERIFY(doc.canUndo());
    QCOMPARE(p.coordinator()->proposals()[static_cast<std::size_t>(row)].status, orch::ProposalStatus::Applied);
    // other staged changes were re-staged (or withdrawn); a re-staged one can be approved too
    QVERIFY(firstRow(p, orch::ProposalStatus::Staged) < 0);
    const int again = firstRow(p, orch::ProposalStatus::Restaged);
    if (again >= 0) QVERIFY(p.approveRow(again));
    // approving a row that is not awaiting approval is refused
    QVERIFY(!p.approveRow(row));
    QVERIFY(!p.approveRow(-1));
}

void TestComposerSession::briefJourney() {
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    p.genreBox()->setCurrentIndex(p.genreBox()->findData(QString("synthwave")));
    p.durationBox()->setValue(30);
    QVERIFY(p.startFromBrief());
    WAIT_IDLE(p);
    QCOMPARE(p.coordinator()->status(), orch::SessionStatus::AwaitingApproval);
    QCOMPARE(p.proposalsTable()->rowCount(), 1);
    QVERIFY(p.proposalsTable()->item(0, 1)->text() == "lead_composer");
    QVERIFY(p.statusText().contains("approve or reject"));
    QVERIFY(p.approveRow(0));  // the plan: the session continues on the new score
    WAIT_IDLE(p);
    QCOMPARE(p.coordinator()->status(), orch::SessionStatus::Completed);
    QVERIFY(!doc.comp().sections.empty());
    QCOMPARE(mg::toJson(doc.comp()).dump(), mg::toJson(p.state()->current()->project.score).dump());
    QVERIFY(p.logView()->toPlainText().contains("rhythmic_analyst"));
}

// MG-4457: a session from a brief makes a song of its own, so its first approved change leaves the file of the song before it.
// A change that is refused leaves the file, and a session from the plan changes the song shown.
void TestComposerSession::sessionFromABriefHasNoFile() {
    QTemporaryDir dir;
    const QString file = dir.filePath("mine.mgproj");
    for (const bool brief : {true, false}) {
        StudioDocument doc;
        QVERIFY(doc.loadSong(planSong(), "load").ok());
        QVERIFY(doc.save(file).ok());
        const QByteArray old = [&] { QFile f(file); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray(); }();
        ComposerSessionPanel p(&doc);
        p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        p.durationBox()->setValue(30);
        QVERIFY(brief ? p.startFromBrief() : p.startFromPlan());
        WAIT_IDLE(p);
        const int row = firstRow(p, orch::ProposalStatus::Staged);
        QVERIFY(row >= 0);
        if (brief) {
            QVERIFY(doc.apply("lock", [](Composition& c) { c.tracks[0].locked = true; return okStatus(); }));
            QVERIFY(!p.approveRow(row));
            WAIT_IDLE(p);
            QCOMPARE(doc.path(), file);
            QVERIFY(doc.apply("unlock", [](Composition& c) { c.tracks[0].locked = false; return okStatus(); }));
        }
        QVERIFY2(p.approveRow(row), qPrintable(p.statusText()));
        WAIT_IDLE(p);
        QCOMPARE(doc.path(), brief ? QString() : file);
        QVERIFY(doc.dirty());
        QFile f(file);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), old);
    }
}

// MG-4465: the session song saved under a new name, then Undo back past its first approval: the song shown has no file, so
// Save asks for a place (the window's Save asks whenever path() is empty, MG-4457), and neither file is written; Redo does not
// give the file back; a Save As after it holds; several steps at once cross too; the session keeps running and no request is
// sent by Undo; a song folder behaves as before (its Save never takes a file name).
namespace {
QByteArray fileBytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
// The person at the window: asks to save at the question about the unsaved song, and closes the place window without a file.
class ClosesThePlaceWindow {
public:
    ClosesThePlaceWindow() {
        poll_.setInterval(5);
        QObject::connect(&poll_, &QTimer::timeout, [this] { look(); });
        poll_.start();
    }
    int placeWindows = 0, questions = 0;
    QStringList suggested;  // the name each place window came with

private:
    void look() {
        QWidget* top = QApplication::activeModalWidget();
        if (!top || top == last_) return;
        if (auto* place = qobject_cast<QFileDialog*>(top)) {
            last_ = place;
            ++placeWindows;
            const auto* name = place->findChild<QLineEdit*>();
            suggested << (name ? name->text() : QStringLiteral("no name field"));
            place->reject();
        } else if (auto* box = qobject_cast<QMessageBox*>(top); box && box->button(QMessageBox::Save)) {
            last_ = box;
            ++questions;
            box->button(QMessageBox::Save)->click();
        }
    }
    QTimer poll_;
    QPointer<QWidget> last_;
};
}  // namespace
void TestComposerSession::sessionSongUndoAsksForAPlace() {
    QTemporaryDir dir;
    {  // through the studio window: File > Open, the session, Save As, Edit > Undo, File > Save, and closing the window
        const QString before = dir.filePath("w-old.mgproj"), after = dir.filePath("w-new.mgproj"), journal = dir.filePath("recovery.mgj");
        {
            StudioDocument first;
            QVERIFY(first.loadSong(planSong(), "load").ok());
            QVERIFY(first.save(before).ok());
        }
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = journal;
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        MainWindow w(o);
        w.show();
        StudioDocument& song = *w.document();
        QVERIFY(song.load(before).ok());
        ComposerSessionPanel& panel = *w.composerSession();
        panel.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        panel.durationBox()->setValue(30);
        QVERIFY2(panel.startFromBrief(), qPrintable(panel.statusText()));
        WAIT_IDLE(panel);
        const int plan = firstRow(panel, orch::ProposalStatus::Staged);
        QVERIFY(plan >= 0);
        QVERIFY2(panel.approveRow(plan), qPrintable(panel.statusText()));
        WAIT_IDLE(panel);
        QVERIFY(w.saveProjectAs(after).ok());
        const QByteArray beforeBytes = fileBytes(before), afterBytes = fileBytes(after);
        QVERIFY(!beforeBytes.isEmpty() && !afterBytes.isEmpty() && beforeBytes != afterBytes);

        ClosesThePlaceWindow person;
        song.undo();
        const std::string shown = toJson(song.comp()).dump();
        QVERIFY(w.runAutosave().ok());
        const auto journalHoldsTheSongShown = [&] {
            const auto kept = RecoveryJournal(journal.toStdString()).recoverLatest();
            return kept.ok() && toJson(kept.value()).dump() == shown;
        };
        QVERIFY(journalHoldsTheSongShown());
        w.findChild<QAction*>("actionSave")->trigger();
        QCOMPARE(person.placeWindows, 1);  // Save asks for a place
        QCOMPARE(person.questions, 0);
        QVERIFY(song.dirty() && song.path().isEmpty());
        QVERIFY(!w.close());  // the question about the unsaved song, Save, and the place window is closed again
        QCOMPARE(person.questions, 1);
        QCOMPARE(person.placeWindows, 2);
        for (const QString& name : person.suggested)
            QVERIFY2(!name.contains("w-old", Qt::CaseInsensitive) && !name.contains("w-new", Qt::CaseInsensitive), qPrintable(name));
        QVERIFY(w.isVisible());
        QCOMPARE(toJson(song.comp()).dump(), shown);
        QCOMPARE(fileBytes(before), beforeBytes);
        QCOMPARE(fileBytes(after), afterBytes);
        QVERIFY(journalHoldsTheSongShown());
    }
    {  // FR-006: Undo and Redo across the approval send nothing (a session that asks the stand-in for the AI)
        qt::ConsentStore consent(dir.filePath("consent.ini"));
        StudioDocument song;
        QVERIFY(song.loadSong(planSong(), "load").ok());
        ComposerSessionPanel panel(&song);
        const auto mock = std::make_shared<MockRemote>();
        panel.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        panel.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
        panel.setConsent(&consent, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        panel.providerCheck()->setChecked(true);
        panel.durationBox()->setValue(30);
        QVERIFY2(panel.startFromBrief(), qPrintable(panel.statusText()));
        WAIT_IDLE(panel);
        QVERIFY2(panel.approveRow(firstRow(panel, orch::ProposalStatus::Staged)), qPrintable(panel.statusText()));
        WAIT_IDLE(panel);
        const int sent = mock->requests->load(), booked = panel.coordinator()->usage().providerCalls;
        QVERIFY(sent > 0);
        for (const auto step : {&StudioDocument::undo, &StudioDocument::redo, &StudioDocument::undo}) {
            (song.*step)();
            WAIT_IDLE(panel);
        }
        QCOMPARE(mock->requests->load(), sent);
        QCOMPARE(panel.coordinator()->usage().providerCalls, booked);
    }
    const QString old = dir.filePath("old.mgproj"), fresh = dir.filePath("new.mgproj"), third = dir.filePath("third.mgproj");
    StudioDocument doc;
    QVERIFY(doc.loadSong(planSong(), "load").ok());
    QVERIFY(doc.save(old).ok());
    QVERIFY(doc.load(old).ok());  // File > Open old.mgproj
    const QByteArray oldBytes = fileBytes(old);
    ComposerSessionPanel p(&doc);
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p.durationBox()->setValue(30);
    QVERIFY(p.startFromBrief());
    WAIT_IDLE(p);
    const int row = firstRow(p, orch::ProposalStatus::Staged);
    QVERIFY(row >= 0);
    QVERIFY2(p.approveRow(row), qPrintable(p.statusText()));
    WAIT_IDLE(p);
    QCOMPARE(doc.path(), QString());  // MG-4457
    QVERIFY(doc.save(fresh).ok());    // File > Save As new.mgproj
    QCOMPARE(doc.path(), fresh);
    const QByteArray freshBytes = fileBytes(fresh);
    const auto sessionStatus = p.coordinator()->status();
    doc.undo();  // past the first approval: the song before it
    QCOMPARE(doc.path(), QString());                  // Save asks for a place, with no name of either file
    QCOMPARE(fileBytes(fresh), freshBytes);
    QCOMPARE(fileBytes(old), oldBytes);
    QCOMPARE(p.coordinator()->status(), sessionStatus);  // FR-006: the session is not stopped
    doc.redo();  // FR-007: Redo past it again: the file does not come back
    QCOMPARE(doc.path(), QString());
    QCOMPARE(fileBytes(fresh), freshBytes);
    QVERIFY(doc.save(third).ok());  // the place the person chooses (a third file): only that file is written
    QCOMPARE(doc.path(), third);
    QCOMPARE(fileBytes(fresh), freshBytes);
    QCOMPARE(fileBytes(old), oldBytes);
    doc.undo();  // crossing again: the third file is the session song's, not the earlier song's
    QCOMPARE(doc.path(), QString());
    // several steps at once: an edit after the approval, then two Undo steps land before it
    doc.redo();
    QVERIFY(doc.save(fresh).ok());
    QVERIFY(doc.apply("edit", [](Composition& c) { c.title = "Session song, edited"; return okStatus(); }));
    QCOMPARE(doc.path(), fresh);
    doc.undo();
    QCOMPARE(doc.path(), fresh);  // within the session song
    doc.undo();
    QCOMPARE(doc.path(), QString());
    // reopen: no boundary is kept (a new history)
    QVERIFY(doc.load(fresh).ok());
    QCOMPARE(doc.path(), fresh);
    QVERIFY(doc.apply("edit", [](Composition& c) { c.title = "reopened"; return okStatus(); }));
    doc.undo();
    QCOMPARE(doc.path(), fresh);
}

// MG-4465 US2: edits inside the session's song keep its file (an edit, its Undo, its Redo, a second approval); a session from
// the open song's plan keeps old.mgproj; a second session from a brief drops the file again; in a song folder nothing changes.
void TestComposerSession::sessionSongEditsKeepTheFile() {
    QTemporaryDir dir;
    const QString old = dir.filePath("old.mgproj"), fresh = dir.filePath("new.mgproj");
    {
        StudioDocument doc;
        QVERIFY(doc.loadSong(planSong(), "load").ok());
        QVERIFY(doc.save(old).ok());
        ComposerSessionPanel p(&doc);
        p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        p.durationBox()->setValue(30);
        QVERIFY(p.startFromBrief());
        WAIT_IDLE(p);
        QVERIFY(p.approveRow(firstRow(p, orch::ProposalStatus::Staged)));
        WAIT_IDLE(p);
        QVERIFY(doc.save(fresh).ok());
        QVERIFY(doc.apply("edit", [](Composition& c) { c.title = "edited"; return okStatus(); }));
        QCOMPARE(doc.path(), fresh);
        doc.undo();
        QCOMPARE(doc.path(), fresh);
        doc.redo();
        QCOMPARE(doc.path(), fresh);
        QVERIFY(doc.save(fresh).ok());
        const int later = firstRow(p, orch::ProposalStatus::Staged);
        if (later >= 0) {  // a later approval of the same session is an edit of its song
            QVERIFY(p.approveRow(later));
            WAIT_IDLE(p);
            QCOMPARE(doc.path(), fresh);
        }
        // a second session from a brief: its first approval drops the file again
        ComposerSessionPanel q(&doc);
        q.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        q.durationBox()->setValue(30);
        QVERIFY(q.startFromBrief());
        WAIT_IDLE(q);
        QVERIFY(q.approveRow(firstRow(q, orch::ProposalStatus::Staged)));
        WAIT_IDLE(q);
        QCOMPARE(doc.path(), QString());
    }
    {  // from the plan of the open song: its approvals are edits; the file stays across Undo and Redo
        StudioDocument doc;
        QVERIFY(doc.loadSong(planSong(), "load").ok());
        QVERIFY(doc.save(old).ok());
        ComposerSessionPanel p(&doc);
        p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        p.durationBox()->setValue(30);
        QVERIFY(p.startFromPlan());
        WAIT_IDLE(p);
        QVERIFY(p.approveRow(firstRow(p, orch::ProposalStatus::Staged)));
        WAIT_IDLE(p);
        QCOMPARE(doc.path(), old);
        doc.undo();
        QCOMPARE(doc.path(), old);
        doc.redo();
        QCOMPARE(doc.path(), old);
    }
    {  // FR-005: a song folder: Save never takes a file name; Undo past the approval and Save write the folder only
        QTemporaryDir folder;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(folder.path(), "Folder").ok());
        QVERIFY(doc.loadSong(planSong(), "load").ok());
        ComposerSessionPanel p(&doc);
        p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        p.durationBox()->setValue(30);
        QVERIFY(p.startFromBrief());
        WAIT_IDLE(p);
        QVERIFY(p.approveRow(firstRow(p, orch::ProposalStatus::Staged)));
        WAIT_IDLE(p);
        const QString exported = dir.filePath("export.mgproj");
        QVERIFY(doc.save(exported).ok());
        QCOMPARE(doc.path(), QString());  // as before: an export, not the file of the song
        doc.undo();
        QCOMPARE(doc.path(), QString());
    }
}

// MG-3931 AC-2 and MG-3932: a session that starts from a brief knows nothing of the open song. Its plan may not replace a
// locked track, and it keeps waiting: no further role runs until the person rejects it.
void TestComposerSession::refusedPlanStaysWaiting() {
    StudioDocument classic, folder;
    QTemporaryDir dir;
    QVERIFY(folder.attachWorkspace(dir.path(), "Locks").ok());
    for (StudioDocument* doc : {&classic, &folder}) {
        doc->loadSong(planSong(), "load");
        ComposerSessionPanel p(doc);
        p.genreBox()->setCurrentIndex(p.genreBox()->findData(QString("synthwave")));
        p.durationBox()->setValue(30);
        QVERIFY(p.startFromBrief());
        WAIT_IDLE(p);
        // MG-3947: over a song with a lock such a session does not start, so the lock is set while the plan waits.
        QVERIFY(doc->apply("lock", [](Composition& c) { c.tracks[0].locked = true; return okStatus(); }));
        const std::string before = toJson(doc->comp()).dump();
        for (int attempt = 0; attempt < 2; ++attempt) {
            QVERIFY(!p.approveRow(0));
            WAIT_IDLE(p);
            QCOMPARE(toJson(doc->comp()).dump(), before);
            QCOMPARE(doc->lastErrorCode(), QStringLiteral("ws.service.locked"));
            QVERIFY2(p.statusText().contains("LEAD"), qPrintable(p.statusText()));
            QCOMPARE(p.coordinator()->status(), orch::SessionStatus::AwaitingApproval);
            QCOMPARE(p.coordinator()->proposals()[0].status, orch::ProposalStatus::Staged);
            QCOMPARE(p.state()->current()->sequence, std::uint64_t(1));
            QVERIFY(!p.logView()->toPlainText().contains("rhythmic_analyst"));
        }
        QVERIFY(p.rejectRow(0));
        WAIT_IDLE(p);
        QCOMPARE(p.coordinator()->status(), orch::SessionStatus::Completed);
        QCOMPARE(toJson(doc->comp()).dump(), before);
    }
}

// MG-3932: the song refuses a change that a lock is in the way of. All changes of the session stay as they were.
void TestComposerSession::refusedChangeStaysWaiting() {
    StudioDocument classic, folder;
    QTemporaryDir dir;
    QVERIFY(folder.attachWorkspace(dir.path(), "Locks").ok());
    for (StudioDocument* doc : {&classic, &folder}) {
        ComposerSessionPanel p(doc);
        p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        doc->loadSong(planSong(), "load");
        QVERIFY(p.startFromPlan());
        WAIT_IDLE(p);
        const auto rows = stagedRows(p);
        QVERIFY2(rows.size() >= 2, "the session needs two waiting changes");
        // MG-3947: the session starts from the plan, so its LEAD is not the one that the person changed and locks now.
        QVERIFY(doc->apply("lock", [](Composition& c) { c.tracks[0].locked = true; return okStatus(); }));
        const std::string song = toJson(doc->comp()).dump();
        const QString token = doc->revisionToken();
        const bool undo = doc->canUndo(), dirty = doc->dirty();
        const auto refused = p.state()->pendingResult(p.coordinator()->proposals()[rows[0]].pendingId);
        const auto other = p.state()->pendingResult(p.coordinator()->proposals()[rows[1]].pendingId);
        QVERIFY(refused && other);
        for (int attempt = 0; attempt < 2; ++attempt) {
            QVERIFY(!p.approveRow(static_cast<int>(rows[0])));
            WAIT_IDLE(p);
            QCOMPARE(doc->lastErrorCode(), QStringLiteral("ws.service.locked"));
            QVERIFY2(p.statusText().contains("LEAD"), qPrintable(p.statusText()));
            QCOMPARE(stagedRows(p), rows);
            QCOMPARE(p.state()->current()->sequence, std::uint64_t(1));
            QCOMPARE(p.state()->pendingResult(p.coordinator()->proposals()[rows[0]].pendingId), refused);
            // The other change is still the one that was prepared: nothing of the refused change was carried into it.
            QCOMPARE(p.state()->pendingResult(p.coordinator()->proposals()[rows[1]].pendingId), other);
            QCOMPARE(toJson(doc->comp()).dump(), song);
            QCOMPARE(doc->revisionToken(), token);
            QCOMPARE(doc->canUndo(), undo);
            QCOMPARE(doc->dirty(), dirty);
        }
        if (doc->attached()) {
            const auto text = doc->draft(QString::fromUtf8(ws::kSessionDraftKey));
            QVERIFY(text.has_value());
            const auto stored = ws::parseSessionRecord(text->toStdString());
            QVERIFY(stored.ok());
            QCOMPARE(stored->proposals[rows[0]].status, std::string("staged"));
        }
        // MG-4044: after an unlock the song is the one that the changes were prepared for (approved in lockSetDuringTheSession).
        // Locked again before the approval: refused for the lock. Unlocked and then edited: out of date. The changes stay listed.
        auto setLocked = [&](bool locked) { return doc->apply("lock", [&](Composition& c) { c.tracks[0].locked = locked; return okStatus(); }); };
        QVERIFY(setLocked(false));
        QCOMPARE(stagedRows(p), rows);
        QVERIFY(setLocked(true));
        QVERIFY(!p.approveRow(static_cast<int>(rows[0])));
        WAIT_IDLE(p);
        QCOMPARE(doc->lastErrorCode(), QStringLiteral("ws.service.locked"));
        QVERIFY2(p.statusText().contains("LEAD"), qPrintable(p.statusText()));
        QCOMPARE(stagedRows(p), rows);
        QCOMPARE(toJson(doc->comp()).dump(), song);
        QVERIFY(setLocked(false));
        QVERIFY(doc->apply("edit", [](Composition& c) { c.tracks[0].notes[0].velocity = 62; return okStatus(); }));
        QVERIFY(!p.approveRow(static_cast<int>(rows[0])));
        WAIT_IDLE(p);
        QVERIFY2(p.statusText().contains("ws.service.stale") && p.statusText().contains("review again"), qPrintable(p.statusText()));
        QCOMPARE(stagedRows(p), rows);
        for (const std::size_t row : rows) {
            QVERIFY(p.rejectRow(static_cast<int>(row)));
            WAIT_IDLE(p);
            QCOMPARE(p.coordinator()->proposals()[row].status, orch::ProposalStatus::Rejected);
        }
    }
}

// MG-3932: a save that fails refuses the approval. The same change, or another one, can be approved afterwards.
void TestComposerSession::failedSaveCanBeTriedAgain() {
    for (const std::size_t next : {std::size_t(0), std::size_t(1)}) {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path(), "Full disk").ok());
        ComposerSessionPanel p(&doc);
        p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        QVERIFY(p.startFromPlan());
        WAIT_IDLE(p);
        const auto rows = stagedRows(p);
        QVERIFY2(rows.size() >= 2, "the session needs two waiting changes");
        const std::string song = toJson(doc.comp()).dump();
        const auto versions = [&] { return doc.workspaceService()->history("main", 1000).value().size(); };
        const std::size_t stored = versions();
        auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&doc.workspaceService()->store());
        QVERIFY(sql);
        sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
            if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "simulated full disk"};
            return std::nullopt;
        });
        QVERIFY(!p.approveRow(static_cast<int>(rows[0])));
        WAIT_IDLE(p);
        sql->setStatementHookForTest({});
        QVERIFY2(p.statusText().contains("Not applied") && p.statusText().contains("simulated full disk"), qPrintable(p.statusText()));
        QCOMPARE(stagedRows(p), rows);
        QCOMPARE(toJson(doc.comp()).dump(), song);
        QCOMPARE(versions(), stored);

        const auto wanted = p.state()->pendingResult(p.coordinator()->proposals()[rows[next]].pendingId);
        QVERIFY(wanted);
        QVERIFY2(p.approveRow(static_cast<int>(rows[next])), qPrintable(p.statusText()));
        WAIT_IDLE(p);
        QCOMPARE(p.coordinator()->proposals()[rows[next]].status, orch::ProposalStatus::Applied);
        QCOMPARE(toJson(doc.comp()).dump(), toJson(wanted->project.score).dump());
        QCOMPARE(versions(), stored + 1);
        QCOMPARE(p.state()->current()->sequence, std::uint64_t(2));  // the refused attempt left no step in the session
    }
}

// MG-3947: a session over a song with a lock starts with it, tells its roles, and yields a change that can be approved.
void TestComposerSession::sessionKeepsTheLocksOfTheSong() {
    for (const bool folder : {false, true})
        for (const Lock lock : {Lock::Track, Lock::Section, Lock::Region}) {
            StudioDocument doc;
            QTemporaryDir dir;
            if (folder) QVERIFY(doc.attachWorkspace(dir.path(), "Locks").ok());
            doc.loadSong(planSong(), "load");
            QVERIFY(doc.apply("lock", [&](Composition& c) { setLock(c, lock); return okStatus(); }));
            const Composition song = doc.comp();

            QTemporaryDir consent;
            qt::ConsentStore store(consent.filePath("consent.ini"));
            ComposerSessionPanel p(&doc);
            auto mock = std::make_shared<MockRemote>();
            const auto requests = mock->requests, told = mock->toldOfLocks;
            p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
            p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
            p.setConsent(&store, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
            p.providerCheck()->setChecked(true);
            QVERIFY2(p.startFromPlan(), qPrintable(p.statusText()));
            const Composition start = p.state()->current()->project.score;
            QVERIFY(mgl::compositionHasLocks(start));
            QVERIFY(sameLockedMusic(song, start, lock));
            WAIT_IDLE(p);
            QVERIFY(requests->load() > 0);
            QCOMPARE(told->load(), requests->load());

            const auto taken = refusedAndTaken(p, song).second;
            QVERIFY2(!taken.empty(), "the session prepared no change that the song takes");
            QVERIFY2(p.approveRow(taken.front()), qPrintable(p.statusText()));
            WAIT_IDLE(p);
            QVERIFY(toJson(doc.comp()).dump() != toJson(song).dump());
            QVERIFY(sameLockedMusic(song, doc.comp(), lock));
        }
}

// MG-3947: when the session cannot keep the lock it does not start: no request, no question, nothing replaced.
void TestComposerSession::lockedSongRefusesTheStart() {
    const QString otherPlan = QString::fromUtf8(kPlan).replace("bass_root_fifth", "bass_walking").replace("contour_arch", "contour_wave");
    struct Case {
        const char* what;
        Lock lock;
        bool brief;
        const char* named;
    };
    const std::vector<Case> cases{{"brief over a locked track", Lock::Track, true, "LEAD"},
                                  {"plan that changes a locked section", Lock::Section, false, "section 'B'"},
                                  {"plan that changes a region", Lock::Region, false, "rl1"}};
    for (const bool folder : {false, true})
        for (const Case& c : cases) {
            StudioDocument doc;
            QTemporaryDir dir, consent;
            if (folder) QVERIFY(doc.attachWorkspace(dir.path(), "Locks").ok());
            doc.loadSong(planSong(), "load");
            qt::ConsentStore store(consent.filePath("consent.ini"));
            ComposerSessionPanel p(&doc);
            // A session that is listed already stays.
            p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
            QVERIFY(p.startFromPlan());
            WAIT_IDLE(p);
            const auto listed = stagedRows(p);
            const QString run = p.service()->runId();
            QVERIFY(doc.apply("lock", [&](Composition& s) { setLock(s, c.lock); return okStatus(); }));
            const std::string song = toJson(doc.comp()).dump();
            const auto record = doc.draft(QString::fromUtf8(ws::kSessionDraftKey));

            auto mock = std::make_shared<MockRemote>();
            const auto requests = mock->requests;
            int asked = 0;
            p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
            p.setConsent(&store, [&](const qt::ConsentRequest&) {
                ++asked;
                return qt::ConsentScope::Session;
            });
            p.providerCheck()->setChecked(true);
            p.durationBox()->setValue(30);
            // The brief is refused without a plan in the panel: with the plan of this song the message offers it (MG-4045).
            p.setPlanSupplier([&] { return c.brief ? QString() : otherPlan; });
            QVERIFY2(!(c.brief ? p.startFromBrief() : p.startFromPlan()), c.what);
            WAIT_IDLE(p);
            const QString text = p.statusText();
            QVERIFY2(text.startsWith("Not started:") && text.contains(c.named), qPrintable(text));
            QVERIFY2(text.contains("Nothing was sent. Unlock it, or start from a plan of the open song."), qPrintable(text));
            QCOMPARE(requests->load(), 0);
            QCOMPARE(asked, 0);
            QCOMPARE(toJson(doc.comp()).dump(), song);
            QCOMPARE(stagedRows(p), listed);
            QCOMPARE(p.service()->runId(), run);
            QCOMPARE(doc.draft(QString::fromUtf8(ws::kSessionDraftKey)), record);
        }
}

// MG-3947: a lock that the person sets while changes wait stops only the changes that it protects against.
void TestComposerSession::lockSetDuringTheSession() {
    for (const int run : {0, 1, 2, 3}) {
        const bool folder = run % 2 == 1, clearLock = run >= 2;
        StudioDocument doc;
        QTemporaryDir dir;
        if (folder) QVERIFY(doc.attachWorkspace(dir.path(), "Locks").ok());
        QVERIFY(doc.setComposition(*mgl::compile(*mgl::parseText(kPlan).document).composition, "plan"));
        ComposerSessionPanel p(&doc);
        p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        QVERIFY(p.startFromPlan());
        WAIT_IDLE(p);
        // Lock a track that one waiting change alters and another leaves alone.
        std::string name;
        for (const Track& t : doc.comp().tracks) {
            Composition locked = doc.comp();
            for (Track& other : locked.tracks) other.locked = other.id == t.id;
            const auto [refused, taken] = refusedAndTaken(p, locked);
            if (!refused.empty() && !taken.empty()) name = t.name;
        }
        QVERIFY2(!name.empty(), "no track that some of the waiting changes alter");
        QVERIFY(doc.apply("lock", [&](Composition& c) {
            for (Track& t : c.tracks) t.locked = t.name == name;
            return okStatus();
        }));
        const Composition song = doc.comp();
        auto lockedTrack = [&](const Composition& c) { return *std::find_if(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.name == name; }); };
        const auto [refused, taken] = refusedAndTaken(p, song);
        const auto rows = stagedRows(p);

        QVERIFY(!p.approveRow(refused.front()));
        WAIT_IDLE(p);
        QCOMPARE(doc.lastErrorCode(), QStringLiteral("ws.service.locked"));
        QVERIFY2(p.statusText().contains(QString::fromStdString(name)), qPrintable(p.statusText()));
        QCOMPARE(stagedRows(p), rows);
        QCOMPARE(toJson(doc.comp()).dump(), toJson(song).dump());

        QVERIFY2(p.approveRow(taken.front()), qPrintable(p.statusText()));
        WAIT_IDLE(p);
        QVERIFY(toJson(doc.comp()).dump() != toJson(song).dump());
        QVERIFY(lockedTrack(doc.comp()) == lockedTrack(song));
        QVERIFY(lockedTrack(doc.comp()).locked);

        const auto later = refusedAndTaken(p, doc.comp()).first;
        if (!later.empty()) {
            QVERIFY(!p.approveRow(later.front()));
            WAIT_IDLE(p);
            QCOMPARE(doc.lastErrorCode(), QStringLiteral("ws.service.locked"));
        }
        // MG-4044: a lock that is taken away again leaves the changes as they were, and an approval does not bring it back.
        if (clearLock) {
            QVERIFY(doc.apply("unlock", [](Composition& c) {
                for (Track& t : c.tracks) t.locked = false;
                return okStatus();
            }));
            const auto free = refusedAndTaken(p, doc.comp());
            QVERIFY2(free.first.empty() && !free.second.empty(), "every waiting change fits the song without the lock");
            const std::string before = toJson(doc.comp()).dump();
            QVERIFY2(p.approveRow(free.second.front()), qPrintable(p.statusText()));
            WAIT_IDLE(p);
            QVERIFY(toJson(doc.comp()).dump() != before);
            QVERIFY(!mgl::compositionHasLocks(doc.comp()));
        }
        // Any other change of the song leaves the session out of date. After the second approval no change may be left to show it.
        if (clearLock) continue;
        const auto left = waitingRows(p);
        QVERIFY2(!left.empty(), "no change left to refuse");
        QVERIFY(doc.apply("another edit", [&](Composition& c) {
            for (Track& t : c.tracks)
                if (!t.locked && !t.notes.empty()) t.notes[0].velocity = t.notes[0].velocity == 70 ? 71 : 70;
            return okStatus();
        }));
        QVERIFY(!p.approveRow(static_cast<int>(left.front())));
        WAIT_IDLE(p);
        QVERIFY2(p.statusText().contains("ws.service.stale"), qPrintable(p.statusText()));
    }
}

namespace {
// A session that asks the stand-in for the AI in each role, over the song in `doc`.
struct AskingSession {
    QTemporaryDir consent;
    qt::ConsentStore store{consent.filePath("consent.ini")};
    std::shared_ptr<MockRemote> mock = std::make_shared<MockRemote>();
    ComposerSessionPanel panel;
    explicit AskingSession(StudioDocument* doc) : panel(doc) {
        panel.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        panel.setProviderSupplier([m = mock] { return ComposerSessionPanel::ProviderAccess{m, consentRequest(), {}}; });
        panel.setConsent(&store, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        panel.providerCheck()->setChecked(true);
        panel.callsBox()->setValue(panel.callsBox()->maximum());
        // MG-5293: before the next start the person lets go of answers that no role could use
        panel.findChild<AiAnswerBox*>()->setQuestionRunner([](const QString&) { return true; });
    }
};
bool lockFirstTrack(StudioDocument& doc, bool locked) {
    return doc.apply(locked ? "lock" : "unlock", [&](Composition& c) {
        c.tracks[0].locked = locked;
        return okStatus();
    });
}
}  // namespace

// MG-4044 AC-1 in the studio: a lock set while one role works is in the next request, and gone from the one after its removal.
// The song folder stores edits 500 ms later, as in the studio; the roles do not wait for that.
void TestComposerSession::locksDuringTheRunReachTheNextRole() {
    for (const bool folder : {false, true}) {
        StudioDocument doc;
        QTemporaryDir dir;
        if (folder) {
            QVERIFY(doc.attachWorkspace(dir.path(), "Locks").ok());
            QVERIFY(doc.setAutosaveOptions({500, 2000}).ok());
        }
        QVERIFY(doc.loadSong(planSong(), "load").ok());
        const std::string song = toJson(doc.comp()).dump();
        AskingSession s(&doc);
        bool done = true, removed = false;
        s.mock->during = [&](int request, bool says) {
            if (request == 1) done = done && lockFirstTrack(doc, true) && doc.hasPendingEdits() == folder;
            if (says && !removed) done = (removed = lockFirstTrack(doc, false)) && done;
        };
        QVERIFY2(s.panel.startFromPlan(), qPrintable(s.panel.statusText()));
        WAIT_IDLE(s.panel);
        QVERIFY(done);
        const auto& told = s.mock->told;
        const QString log = s.panel.logView()->toPlainText();
        // A role can ask more than once (the harmonic analyst asks two specialists); the log says how often. All its requests
        // say what was locked when it started: the first role nothing, the second the track, the others nothing again.
        std::size_t role = 0, asked = 0;
        static const QRegularExpression calls("provider: (\\d+) provider call");
        for (auto it = calls.globalMatch(log); it.hasNext(); ++role)
            for (int left = it.next().captured(1).toInt(); left > 0; --left, ++asked)
                QVERIFY2(asked < told.size() && told[asked] == (role == 1), qPrintable(QString("role %1, request %2\n%3").arg(role + 1).arg(asked + 1).arg(log)));
        QVERIFY2(role >= 3 && asked == told.size(), qPrintable(log));
        const auto locked = log.indexOf("locked from here on: track 'LEAD'"), free = log.indexOf("nothing is locked any more");
        QVERIFY2(locked >= 0 && free > locked, qPrintable(log));
        QCOMPARE(toJson(doc.comp()).dump(), song);  // the session changed nothing in the song

        // The lock came and went, so each change can be approved.
        const auto rows = refusedAndTaken(s.panel, doc.comp()).second;
        QVERIFY(!rows.empty());
        QVERIFY2(s.panel.approveRow(rows.front()), qPrintable(s.panel.statusText()));
        WAIT_IDLE(s.panel);
        QVERIFY(toJson(doc.comp()).dump() != song);
        QVERIFY(!mgl::compositionHasLocks(doc.comp()));
    }
}

// MG-4044: the plan of a session waits, the person locks a track that it leaves alone and approves it. The roles after it know.
void TestComposerSession::lockBeforeThePlanIsApproved() {
    for (const bool folder : {false, true}) {
        StudioDocument doc;
        QTemporaryDir dir;
        if (folder) QVERIFY(doc.attachWorkspace(dir.path(), "Locks").ok());
        AskingSession s(&doc);
        ComposerSessionPanel& p = s.panel;
        p.genreBox()->setCurrentIndex(p.genreBox()->findData(QString("synthwave")));
        p.durationBox()->setValue(30);
        QVERIFY2(p.startFromBrief(), qPrintable(p.statusText()));
        WAIT_IDLE(p);
        QVERIFY2(p.approveRow(0), qPrintable(p.statusText()));
        WAIT_IDLE(p);
        // The song is the one of the plan now. Another start with the same brief gives the same plan; it changes one note back.
        QVERIFY(doc.comp().tracks.size() >= 2 && !doc.comp().tracks[0].notes.empty());
        QVERIFY(doc.apply("edit", [](Composition& c) {
            c.tracks[0].notes[0].velocity = c.tracks[0].notes[0].velocity == 70 ? 71 : 70;
            return okStatus();
        }));
        QVERIFY2(p.startFromBrief(), qPrintable(p.statusText()));
        WAIT_IDLE(p);
        QCOMPARE(p.coordinator()->status(), orch::SessionStatus::AwaitingApproval);
        QVERIFY(doc.apply("lock", [](Composition& c) {
            c.tracks[1].locked = true;
            return okStatus();
        }));
        const std::size_t before = s.mock->told.size();
        QVERIFY2(p.approveRow(0), qPrintable(p.statusText()));
        WAIT_IDLE(p);
        QCOMPARE(p.coordinator()->status(), orch::SessionStatus::Completed);
        QVERIFY(s.mock->told.size() > before);
        for (std::size_t i = before; i < s.mock->told.size(); ++i) QVERIFY(s.mock->told[i]);
        QVERIFY(p.state()->current()->project.score.tracks[1].locked);
        QVERIFY2(p.logView()->toPlainText().contains("locked from here on: track '" + QString::fromStdString(doc.comp().tracks[1].name)),
                 qPrintable(p.logView()->toPlainText()));
    }
}

// MG-4044: another song takes the place of the open one while the session runs. Its locks, then and later, are not the session's.
void TestComposerSession::anotherSongIsNotFollowed() {
    for (const bool folder : {false, true}) {
        StudioDocument doc;
        QTemporaryDir dir;
        if (folder) QVERIFY(doc.attachWorkspace(dir.path(), "Locks").ok());
        QVERIFY(doc.loadSong(planSong(), "load").ok());
        Composition other = planSong();
        other.title = "Another song";
        other.tracks[1].notes[0].velocity = 62;
        other.tracks[1].locked = true;
        AskingSession s(&doc);
        bool done = true;
        s.mock->during = [&](int request, bool) {
            if (request == 1) done = done && doc.loadSong(other, "load").ok();
        };
        QVERIFY2(s.panel.startFromPlan(), qPrintable(s.panel.statusText()));
        WAIT_IDLE(s.panel);
        QVERIFY(done);
        // MG-4749: the run ends with its song; before, it went on with requests whose changes the new song could not take.
        QCOMPARE(s.mock->told, std::vector<bool>{false});
        QCOMPARE(s.panel.coordinator()->status(), orch::SessionStatus::Cancelled);
        // The run may look at any moment, so the other song must be known as one when changed() tells of it, not only afterwards.
        std::vector<bool> coming;
        connect(&doc, &StudioDocument::changed, this, [&] { coming.push_back(doc.otherSongComing()); });
        QVERIFY(doc.apply("unlock", [](Composition& c) {  // both locks: a song with one is not replaced (MG-3935)
            for (Track& t : c.tracks) t.locked = false;
            return okStatus();
        }));
        s.mock->during = {};
        QVERIFY2(s.panel.startFromPlan(), qPrintable(s.panel.statusText()));  // a run of the song shown now
        WAIT_IDLE(s.panel);
        // Not the session's own song loaded again. MG-4044 FR-006: "An approval MUST be refused as out of date only when the open
        // song differs from the version the session was prepared on in more than its locks." With the same music it would not.
        // The third song has no lock, so that nothing but its other music can refuse the change.
        Composition third = planSong();
        third.title = "A third song";
        third.tracks[1].notes[0].velocity = 63;
        QVERIFY(doc.loadSong(third, "load").ok());
        disconnect(&doc, nullptr, this, nullptr);
        QCOMPARE(coming, (std::vector<bool>{false, true}));
        QVERIFY(!doc.otherSongComing());
        QVERIFY(s.mock->told.size() >= 3);
        QCOMPARE(std::count(s.mock->told.begin(), s.mock->told.end(), true), 0);
        QVERIFY(!mgl::compositionHasLocks(s.panel.state()->current()->project.score));
        const auto rows = waitingRows(s.panel);
        QVERIFY(!rows.empty());
        const std::string shown = toJson(doc.comp()).dump();
        QVERIFY(!s.panel.approveRow(static_cast<int>(rows.front())));
        QVERIFY2(s.panel.statusText().contains("ws.service.stale"), qPrintable(s.panel.statusText()));
        QCOMPARE(toJson(doc.comp()).dump(), shown);
    }
}

namespace {
const char* kPlainRefusal = "Nothing was sent. Unlock it, or start from a plan of the open song.";
bool offerShown(const ComposerSessionPanel& p) {
    const bool shown = !p.offeredPlanButton()->isHidden();
    if (shown != !p.service()->offeredPlan().isEmpty()) QTest::qFail("the button and the offer do not agree", __FILE__, __LINE__);
    return shown;
}
}  // namespace

// MG-4045 AC-1: the refusal names the plan of the open song and shows a button; nothing happens until the person uses it.
void TestComposerSession::refusedBriefOffersTheOpenPlan() {
    struct Title {
        QString inPlan, shown;
    };
    const QString lengthy = QString("A title that is a good deal longer than forty characters");
    for (const bool folder : {false, true})
        for (const Title& title : {Title{"Session fixture", "Session fixture"}, Title{"Rock & Roll", "Rock & Roll"}, Title{lengthy, lengthy.left(40) + "..."}}) {
            const QString plan = QString::fromUtf8(kPlan).replace("Session fixture", title.inPlan);
            StudioDocument doc;
            QTemporaryDir dir;
            if (folder) QVERIFY(doc.attachWorkspace(dir.path(), "Locks").ok());
            QVERIFY(doc.loadSong(planSong(), "load").ok());
            AskingSession s(&doc);
            ComposerSessionPanel& p = s.panel;
            p.setPlanSupplier([plan] { return plan; });
            int asked = 0;
            p.setConsent(&s.store, [&](const qt::ConsentRequest&) {
                ++asked;
                return qt::ConsentScope::Session;
            });
            // A session that is listed already stays while the offer is on the screen.
            p.providerCheck()->setChecked(false);
            QVERIFY(p.startFromPlan());
            WAIT_IDLE(p);
            const auto listed = stagedRows(p);
            const QString run = p.service()->runId();
            QVERIFY(!offerShown(p));

            QVERIFY(lockFirstTrack(doc, true));
            const std::string song = toJson(doc.comp()).dump();
            p.providerCheck()->setChecked(true);
            QVERIFY(!p.startFromBrief());
            WAIT_IDLE(p);
            const QString text = p.statusText();
            QVERIFY2(text.startsWith("Not started:") && text.contains("LEAD"), qPrintable(text));
            QVERIFY2(text.contains("start from the plan \"" + title.shown + "\" of the open song"), qPrintable(text));
            QVERIFY(offerShown(p));
            QPushButton* button = p.offeredPlanButton();
            QCOMPARE(button->accessibleName(), "Start from the plan \"" + title.shown + "\"");
            QCOMPARE(QString(button->text()).replace("&&", "&"), button->accessibleName());
            QCOMPARE(button->text().count('&'), title.shown.count('&') * 2);
            QVERIFY(button->isEnabled() && (button->focusPolicy() & Qt::TabFocus));
            QTest::qWait(50);
            QCOMPARE(asked, 0);
            QCOMPARE(s.mock->requests->load(), 0);
            QCOMPARE(toJson(doc.comp()).dump(), song);
            QCOMPARE(stagedRows(p), listed);
            QCOMPARE(p.service()->runId(), run);

            QTest::keyClick(button, Qt::Key_Space);
            QVERIFY2(p.service()->runId() != run, qPrintable(p.statusText()));
            WAIT_IDLE(p);
            QCOMPARE(asked, 1);
            QVERIFY(s.mock->requests->load() > 0);
            QCOMPARE(s.mock->toldOfLocks->load(), s.mock->requests->load());
            QVERIFY(p.state()->current()->project.score.tracks[0] == doc.comp().tracks[0]);
            QCOMPARE(toJson(doc.comp()).dump(), song);
            QVERIFY(!offerShown(p));
        }
}

// MG-4045 AC-2: without the plan of this song the refusal is the one of MG-3947.
void TestComposerSession::noOfferWithoutThePlanOfTheSong() {
    const QString own = QString::fromUtf8(kPlan);
    auto lockLead = [](Composition& c) { setLock(c, Lock::Track); };
    struct Case {
        const char* what;
        QString plan;
        std::function<void(Composition&)> change;
    };
    const std::vector<Case> cases{
        {"no plan", {}, lockLead},
        {"no plan text", "Dear diary", lockLead},
        // The chords are the same in both, so the lock alone would let it pass.
        {"plan of another song", QString(own).replace("TRACK LEAD", "TRACK FLUTE"), [](Composition& c) { c.chords[0].locked = true; }},
        {"plan that the lock refuses", QString(own).replace("contour_arch", "contour_wave"), [](Composition& c) { setLock(c, Lock::Region); }},
        {"track added by hand", own, [&](Composition& c) {
             Track more = c.tracks[0];
             more.id = c.allocateId();
             for (Note& n : more.notes) n.id = c.allocateId();
             more.name = "EXTRA";
             c.tracks.push_back(more);
             lockLead(c);
         }},
        {"region locks that cannot be read", own, [](Composition& c) { c.metadata[kRegionLocksKey] = "{"; }},
    };
    for (const bool folder : {false, true})
        for (const Case& c : cases) {
            StudioDocument doc;
            QTemporaryDir dir;
            if (folder) QVERIFY(doc.attachWorkspace(dir.path(), "Locks").ok());
            Composition song = planSong();
            c.change(song);
            QVERIFY2(doc.loadSong(song, "load").ok(), c.what);
            ComposerSessionPanel p(&doc);
            p.setPlanSupplier([&] { return c.plan; });
            QVERIFY2(!p.startFromBrief(), c.what);
            QVERIFY2(p.statusText().startsWith("Not started:") && p.statusText().endsWith(regionLocksOf(song).ok() ? kPlainRefusal : "then start again."),
                     qPrintable(QString(c.what) + ": " + p.statusText()));  // MG-4362: what can't be read can't be unlocked
            QVERIFY2(!offerShown(p), c.what);
        }
}

// MG-4045 FR-005: what ends an offer, and what does not.
void TestComposerSession::offerEndsWithTheSong() {
    for (const bool folder : {false, true}) {
        StudioDocument doc;
        QTemporaryDir dir;
        if (folder) QVERIFY(doc.attachWorkspace(dir.path(), "Locks").ok());
        QVERIFY(doc.loadSong(planSong(), "load").ok());
        QVERIFY(lockFirstTrack(doc, true));
        ComposerSessionPanel p(&doc);
        QString plan = QString::fromUtf8(kPlan);
        p.setPlanSupplier([&] { return plan; });
        auto offer = [&] { return !p.startFromBrief() && offerShown(p); };

        QVERIFY(offer());
        const QString refusal = p.statusText();
        QVERIFY(!doc.apply("refused", [](Composition& c) {
            c.tracks[0].notes[0].velocity = 5;
            return okStatus();
        }));
        QVERIFY2(offerShown(p), "a refused edit changes nothing, so the offer holds");
        QCOMPARE(p.statusText(), refusal);
        QVERIFY(doc.apply("edit", [](Composition& c) {
            c.tracks[1].notes[0].velocity = 5;
            return okStatus();
        }));
        QVERIFY(!offerShown(p));
        QVERIFY2(p.statusText().contains("song has changed") && !p.statusText().contains("button"), qPrintable(p.statusText()));

        QVERIFY(offer());
        Composition other = planSong();
        other.title = "Another song";
        QVERIFY(doc.loadSong(other, "load").ok());
        QVERIFY(!offerShown(p));

        QVERIFY(lockFirstTrack(doc, true));
        QVERIFY(offer());
        plan += "\n";
        QVERIFY(!p.startOfferedPlan());
        QVERIFY(!offerShown(p));
        QVERIFY(p.service()->runId().isEmpty());
        QVERIFY2(p.statusText().contains("plan was changed"), qPrintable(p.statusText()));
        QVERIFY(!p.startOfferedPlan());  // nothing is offered any more

        QVERIFY(offer());
        QVERIFY(p.startFromPlan());
        QVERIFY(!offerShown(p));
        WAIT_IDLE(p);
        QVERIFY(!offerShown(p));
    }
}

void TestComposerSession::rejectAndCancel() {
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    const int row = firstRow(p, orch::ProposalStatus::Staged);
    QVERIFY(row >= 0);
    QVERIFY(p.rejectRow(row));
    WAIT_IDLE(p);
    QCOMPARE(p.coordinator()->proposals()[static_cast<std::size_t>(row)].status, orch::ProposalStatus::Rejected);
    QVERIFY(doc.comp().tracks.empty());  // rejection changes nothing
    QCOMPARE(p.state()->history().size(), std::size_t(1));

    // cancel while the lead plan awaits approval: no further role runs
    StudioDocument doc2;
    ComposerSessionPanel p2(&doc2);
    p2.durationBox()->setValue(20);
    QVERIFY(p2.startFromBrief());
    WAIT_IDLE(p2);
    QCOMPARE(p2.coordinator()->status(), orch::SessionStatus::AwaitingApproval);
    p2.cancel();
    WAIT_IDLE(p2);
    QCOMPARE(p2.coordinator()->status(), orch::SessionStatus::Cancelled);
    QVERIFY(p2.statusText().contains("Cancelled"));
    // MG-3013 (US2/AC4, planted: a build that calls a cancelled session finished): never "All roles finished.", and
    // every role the roles line names is "not started".
    QVERIFY2(!p2.statusText().contains("All roles finished."), qPrintable(p2.statusText()));
    for (const auto& c : orch::roleCompletions(p2.coordinator()->roleOrder(), p2.coordinator()->usage(),
                                               p2.coordinator()->roleOutcomes(), p2.coordinator()->status()))
        if (!c.finished) {
            QVERIFY2(c.reason == "not_started" || c.reason == "stopped", c.reason.c_str());
            QVERIFY2(p2.statusText().contains(QString::fromStdString(c.role + " (" + orch::roleCompletionReasonText(c.reason) + ")")), qPrintable(p2.statusText()));
        }
    QVERIFY(!p2.logView()->toPlainText().contains("harmonic_analyst"));
    // missing plan: refused with a reason
    ComposerSessionPanel p3(&doc2);
    QVERIFY(!p3.startFromPlan());
    QVERIFY(p3.statusText().contains("no MGL plan"));
}

// MG-4844 amendment 001: the Session tab names the AI when its use is ticked. An AI chosen since then, also while the question about an
// unused answer is open, is not asked before the page has named it.
void TestComposerSession::sessionNamesItsAi() {
    QTemporaryDir dir;
    qt::ConsentStore store(dir.filePath("consent.ini"));
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    auto mock = std::make_shared<MockRemote>();
    mock->answer = "OK";  // no usable answer, so it waits in the box and the next start asks whether it may go
    int built = 0, asked = 0;
    ComposerSessionService::NamedAi now{"a", "Claude API, model-a (paid)", {}};
    p.setNamedAiSource([&now] { return now; });
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p.setProviderSupplier([&] { return ++built, ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
    p.setConsent(&store, [&](const qt::ConsentRequest&) { return ++asked, qt::ConsentScope::Session; });
    auto* line = p.findChild<QLabel*>("sessionGoesTo");
    QVERIFY(line && !line->isVisibleTo(&p));
    p.providerCheck()->setChecked(true);
    QVERIFY(line->isVisibleTo(&p));
    QCOMPARE(line->text(), QString("Goes to: Claude API, model-a (paid)."));

    const std::vector<std::function<bool()>> starts{[&] { return p.startFromPlan(); }, [&] { return p.startFromBrief(); }};
    for (const auto& start : starts) {
        now.key += "x";
        now.who = "Claude API, model-" + now.key + " (paid)";
        QVERIFY(!start());
        QVERIFY2(p.statusText().startsWith("Nothing was started or sent: ") && p.statusText().contains(now.who), qPrintable(p.statusText()));
        QCOMPARE(line->text(), "Goes to: " + now.who + ".");
        QCOMPARE(built + asked + mock->requests->load(), 0);
    }
    p.callsBox()->setValue(2);
    QVERIFY2(p.startFromPlan(), qPrintable(p.statusText()));  // unchanged since
    WAIT_IDLE(p);
    QVERIFY(built == 1 && asked == 1 && mock->requests->load() >= 1);

    // The AI changes while the start asks its own question.
    QVERIFY(p.service()->unstoredAnswer());
    const int sent = mock->requests->load();
    int questions = 0;
    p.answerBox()->setQuestionRunner([&](const QString&) {
        now = {"q", "Claude API, model-q (paid)", {}};
        return ++questions, true;
    });
    QVERIFY(!p.startFromPlan());
    QCOMPARE(questions, 1);
    QVERIFY2(p.statusText().startsWith("Nothing was started or sent: ") && p.statusText().contains("model-q (paid)"), qPrintable(p.statusText()));
    QCOMPARE(line->text(), QString("Goes to: Claude API, model-q (paid)."));
    QVERIFY(built == 1 && asked == 1 && mock->requests->load() == sent);

    now = {{}, {}, "networking is off"};
    p.providerCheck()->setChecked(false);
    QVERIFY(!line->isVisibleTo(&p));
    p.providerCheck()->setChecked(true);
    QCOMPARE(line->text(), QString("No AI can be used (networking is off), so the roles run offline."));
}

void TestComposerSession::mockRemoteConsentDenied() {
    QTemporaryDir dir;
    qt::ConsentStore store(dir.filePath("consent.ini"));
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    auto mock = std::make_shared<MockRemote>();
    auto counter = mock->requests;
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
    int asked = 0;
    p.setConsent(&store, [&](const qt::ConsentRequest&) {
        ++asked;
        return qt::ConsentScope::None;
    });
    p.providerCheck()->setChecked(true);
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    QCOMPARE(asked, 1);
    QCOMPARE(counter->load(), 0);  // nothing sent without consent
    QCOMPARE(p.providerModeText(), QString("offline"));
    QCOMPARE(store.grantFor(consentRequest()), qt::ConsentScope::None);
    QCOMPARE(p.coordinator()->status(), orch::SessionStatus::Completed);
}

void TestComposerSession::mockRemoteConsentGranted() {
    QTemporaryDir dir;
    qt::ConsentStore store(dir.filePath("consent.ini"));
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    auto mock = std::make_shared<MockRemote>();
    auto counter = mock->requests;
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
    p.setConsent(&store, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    p.providerCheck()->setChecked(true);
    p.callsBox()->setValue(2);
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    QVERIFY(counter->load() >= 1);
    QVERIFY(counter->load() <= 2);  // the session call budget
    QCOMPARE(p.coordinator()->usage().providerCalls, counter->load());
    QVERIFY(p.providerModeText().contains("mock"));
    QVERIFY(p.budgetLabel()->text().contains(QString("provider calls %1/2").arg(counter->load())));
    QCOMPARE(store.grantFor(consentRequest()), qt::ConsentScope::Session);
    QVERIFY(p.logView()->toPlainText().contains("protocol test, not a real model"));
    // provider unavailable: offline with the reason
    ComposerSessionPanel p2(&doc);
    p2.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p2.setProviderSupplier([] { return ComposerSessionPanel::ProviderAccess{nullptr, {}, "no provider selected"}; });
    p2.providerCheck()->setChecked(true);
    QVERIFY(p2.startFromPlan());
    WAIT_IDLE(p2);
    QCOMPARE(p2.providerModeText(), QString("offline"));
}

// MG-3013 (US2/AC3, FR-008, backlog.cap_3013.ac01_cut_off): a role whose answer stopped at the output limit is not
// finished. Planted: the mock answers every request with StopReason::MaxTokens (protocol test, no real model, no
// spend); a build that counts the cut-off role as finished, or calls the session done, fails here.
void TestComposerSession::cutOffRole() {
    class CutOffMock : public MockRemote {
    public:
        ai::StructuredResponse send(const ai::StructuredRequest& q) override {
            ai::StructuredResponse r = MockRemote::send(q);
            r.stopReason = ai::StopReason::MaxTokens;
            return r;
        }
    };
    QTemporaryDir dir;
    qt::ConsentStore store(dir.filePath("consent.ini"));
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    auto mock = std::make_shared<CutOffMock>();
    auto counter = mock->requests;
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
    p.setConsent(&store, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    p.providerCheck()->setChecked(true);
    p.callsBox()->setValue(2);
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    QVERIFY(counter->load() >= 1);
    std::string cut;
    for (const auto& o : p.coordinator()->roleOutcomes())
        if (o.truncatedResponses > 0) cut = o.step;  // the session's role; o.role is the reviewer that its step asked
    QVERIFY2(!cut.empty(), "the mock's cut-off answer was not recorded on any role");
    QVERIFY2(p.statusText().contains(QString::fromStdString(cut + " (answer cut off)")), qPrintable(p.statusText()));
    QVERIFY2(!p.statusText().contains("All roles finished."), qPrintable(p.statusText()));
}

void TestComposerSession::dockInStudio() {
    QTemporaryDir d;
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    MainWindow w(o);
    QVERIFY(!w.isVisible());
    auto* dock = w.findChild<QDockWidget*>("dockComposerSession");
    QVERIFY(dock);
    QVERIFY(!dock->accessibleName().isEmpty());
    QVERIFY(w.composerSession());
    QVERIFY(!w.composerSession()->providerCheck()->isChecked());
}

// MG-4554 (backlog.mg_4554.ac01): the first tool round of a role reports 7900 of the session's 8192 output tokens, so 292 are
// left, less than one turn (1024): the role's next request goes without tools and with the 292 as its limit, the role's answer
// comes from it, nothing is cut off, and the session's role record and log say tools were withheld. Nothing is resent.
void TestComposerSession::roleWithLittleBudgetAnswersWithoutTools() { littleBudget(7900, 1, 292); }

// MG-4950 (backlog.mg_4950.ac01): the first tool round reports 6500 of the 8192 tokens, so more than one turn (1024) and less
// than two are left: the next request asks for the answer, without tools and with a whole turn as its limit.
// MG-4950: the music theorist's allowance is 400 tokens (theorist.cpp); 692 left is one allowance but not two.
void TestComposerSession::roleWithOneTurnLeftAnswersWithoutTools() { littleBudget(7500, 400, 400); }

void TestComposerSession::littleBudget(std::int64_t firstRoundTokens, int leastLimit, int mostLimit) {
    QTemporaryDir dir;
    qt::ConsentStore store(dir.filePath("consent.ini"));
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    auto mock = std::make_shared<ToolRoundRemote>();
    mock->firstRoundTokens = firstRoundTokens;
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
    p.setConsent(&store, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    p.providerCheck()->setChecked(true);
    p.toolsCheck()->setChecked(true);
    p.callsBox()->setValue(8);
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    const auto& seen = mock->seen;
    std::size_t round = seen.size();
    for (std::size_t i = 0; i < seen.size(); ++i)
        if (!seen[i].tools.empty() && std::any_of(seen[i].tools.begin(), seen[i].tools.end(), [](const auto& t) { return t.name == "song_summary"; })) {
            round = i;
            break;
        }
    QVERIFY2(round + 1 < seen.size(), "a tool round and a request after it were sent");
    const auto& next = seen[round + 1];
    QVERIFY2(next.tools.empty(), "the request after the round goes without tools");
    QVERIFY2(next.maxTokens >= leastLimit && next.maxTokens <= mostLimit, qPrintable(QString::number(next.maxTokens)));
    QCOMPARE(next.role, seen[round].role);  // the same role, not a resend by another one
    bool withheld = false, cut = false;
    for (const auto& o : p.coordinator()->roleOutcomes()) {
        withheld = withheld || (o.role == seen[round].role && o.toolsWithheld && !o.fallback);
        cut = cut || o.truncatedResponses > 0;
    }
    QVERIFY2(withheld, "the role's outcome records tools withheld and its answer was used");
    QVERIFY(!cut);
    bool inRecord = false;
    for (const auto& o : p.coordinator()->roleOutcomes()) inRecord = inRecord || orch::roleOutcomeToJson(o).contains("tools_withheld");
    QVERIFY(inRecord);
    QVERIFY(p.logView()->toPlainText().contains("tools withheld"));
    QCOMPARE(p.coordinator()->usage().providerCalls, mock->requests->load());

    // KILL: the same in a song folder; the studio closes after the answer and the song is opened again. The stored sends still say
    // that the request went without tools, and nothing is sent, prepared or offered again.
    QTemporaryDir folder;
    auto kept = std::make_shared<ToolRoundRemote>();
    std::optional<StoredTask> task;
    std::pair<int, int> stored;
    {
        StudioDocument song;
        QVERIFY(song.attachWorkspace(folder.path(), "Little budget").ok());
        task = storedTask(*song.workspaceService());
        QVERIFY(task.has_value());
        ComposerSessionPanel q(&song);
        q.service()->setDurableLoopTaskResolver([id = task->task](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> { return id; });
        q.setProviderSupplier([kept] { return ComposerSessionPanel::ProviderAccess{kept, consentRequest(), {}}; });
        q.setConsent(&store, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        // As the AI song flow starts its approved plan; a start from the Session tab lets go of the AI song's session (MG-4749).
        ComposerSessionService::StartParams params;
        params.useProvider = true;
        params.useTools = true;
        params.providerCalls = 8;
        q.service()->setDurableLoopSession(task->session);
        QVERIFY(q.service()->startFromPlanText(QString::fromUtf8(kPlan), params));
        WAIT_IDLE(q);
        stored = storedSends(*song.workspaceService(), task->task);
        QVERIFY2(stored.first >= 2 && stored.second == 1, qPrintable(QString("%1 stored sends, %2 without tools").arg(stored.first).arg(stored.second)));
    }
    const int sentBefore = kept->requests->load();
    StudioDocument again;
    QVERIFY(again.attachWorkspace(folder.path()).ok());
    ComposerSessionPanel r(&again);
    int prepared = 0;
    r.setProviderSupplier([&] {
        ++prepared;
        return ComposerSessionPanel::ProviderAccess{kept, consentRequest(), {}};
    });
    QVERIFY(r.service()->restoreFromWorkspace());
    WAIT_IDLE(r);
    QCOMPARE(kept->requests->load(), sentBefore);
    QCOMPARE(prepared, 0);
    QVERIFY(!r.service()->resumeInfo().available);  // the run has ended: there is nothing to send again
    QCOMPARE(storedSends(*again.workspaceService(), task->task), stored);
}

// MG-2370 T012: the log of the Session tab names the score of the melody specialist's candidate and what it rests on; the
// proposal's own text is unchanged. Offline, no provider.
void TestComposerSession::melodyScoreSaysWhatItIs() {
    StudioDocument doc;
    ComposerSessionPanel p(&doc);
    ComposerSessionService::StartParams params;
    params.roles = {"melody_specialist"};
    const QString plan = QStringLiteral(
        "MGL 1\nCOMPOSITION \"Score basis\"\nPPQ 96\nTEMPO 110\nKEY A_MINOR\nMETER 4/4\n"
        "SECTION VERSE 8 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION CHORUS 8 BARS { TYPE CHORUS; ENERGY 0.8 }\n"
        "HARMONY main { Am | F | C | G }\n"
        "THEME HOOK { MOTIF A4 C5 E5 D5 C5 B4 A4 R; RHYTHM 1/4 1/8 1/8 1/4 1/8 1/8 1/4 1/4 }\n"
        "TRACK LEAD { ROLE LEAD; THEME HOOK }\nTRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\n");
    QVERIFY2(p.service()->startFromPlanText(plan, params), qPrintable(p.service()->statusText()));
    WAIT_IDLE(p);
    const QString log = p.logView()->toPlainText();
    QVERIFY2(QRegularExpression(QStringLiteral("note: score of the new theme HOOK: [01]\\.\\d\\d \\(model estimate, not listening\\)")).match(log).hasMatch(),
             qPrintable(log));
    for (const auto& row : p.service()->proposalRows()) QVERIFY2(!row.summary.contains(QStringLiteral("model estimate")), qPrintable(row.summary));
}

// MG-4969: the one answer that was paid for is listed in the song as refused.
void TestComposerSession::otherModelAnswerListed() {
    QTemporaryDir dir, consent;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path(), "Other model").ok());
    doc.loadSong(planSong(), "load");
    qt::ConsentStore store(consent.filePath("consent.ini"));
    ComposerSessionPanel p(&doc);
    auto mock = std::make_shared<OtherModelRemote>();
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
    p.setConsent(&store, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    p.providerCheck()->setChecked(true);
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    QVERIFY(mock->requests->load() >= 1);
    const auto list = orch::refusedAnswers(doc.workspaceService()->store());
    QVERIFY(list.ok());
    QCOMPARE(list.value().answers.size(), std::size_t(1));
    const auto& kept = list.value().answers.front();
    QCOMPARE(kept.model, std::string("model-b"));
    QCOMPARE(kept.code, std::string(ai::kPinMismatchCode));
    QVERIFY(kept.reasons.size() == 1 && kept.reasons[0].find("model-a") != std::string::npos);
    QVERIFY(kept.title.find("an answer of another model") != std::string::npos);
}

// MG-4969: another song folder is open when that answer arrives: it isn't listed there, and the session says so.
void TestComposerSession::otherModelAnswerOnlyInItsSong() {
    QTemporaryDir other, consent;
    {
        StudioDocument before;
        QVERIFY(before.attachWorkspace(other.path(), "Open now").ok());
        before.loadSong(planSong(), "load");
        QVERIFY(before.flushAutosave());
    }
    StudioDocument doc;  // a window that has a song folder keeps it (doc.ws.attached), so the session starts without one
    doc.loadSong(planSong(), "load");
    qt::ConsentStore store(consent.filePath("consent.ini"));
    ComposerSessionPanel p(&doc);
    auto mock = std::make_shared<OtherModelRemote>();
    bool opened = false;
    mock->during = [&](int request, bool) { opened = opened || (request == 1 && doc.attachWorkspace(other.path(), "Open now").ok()); };
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
    p.setConsent(&store, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    p.providerCheck()->setChecked(true);
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    QVERIFY(opened);
    const auto list = orch::refusedAnswers(doc.workspaceService()->store());
    QVERIFY(list.ok());
    QCOMPARE(list.value().answers.size(), std::size_t(0));
    std::string said = p.statusText().toStdString();
    for (const auto& o : p.coordinator()->roleOutcomes()) said += "\n" + orch::roleOutcomeToJson(o).dump();
    // MG-5292: the answer is in the box, so it isn't called lost
    QVERIFY2(said.find("An answer of Music theorist could not be stored in the song, so nothing more was sent. You can read, copy or save it in the Session tab.") !=
                     std::string::npos &&
                 said.find("Answers that arrived") == std::string::npos && said.find(ai::kPinMismatchCode) != std::string::npos, said.c_str());
}

// MG-4558 (backlog.mg_4558.ac02): the song folder holds a stored session draft per provider role: the first made by the mock
// profile with model "mock-model", the second by the offline engines, the third by the model the session now uses, the
// others none. Start with the mock remote (model "mock-model-2") shows one line for each of the first two, in role order,
// equal to the program's own model change lines; the lines are in the status and in the session record already when the
// provider receives request 1, and the start goes on without a question. Before Start nothing is recorded or sent; the
// offline route names nothing.
void TestComposerSession::modelChangeShownBeforeSend() {
    QTemporaryDir dir, consent, stopped;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path(), "Model change").ok());
    doc.loadSong(planSong(), "load");
    std::vector<std::string> roles;  // the session's provider roles, in order
    for (const auto& r : orch::defaultSessionRoles())
        if (const auto* profile = orch::findRoleProfile(r); profile && profile->mayUseProvider) roles.push_back(r);
    QVERIFY(roles.size() >= 3);
    const std::vector<std::pair<std::string, std::string>> madeBy{{"mock", "mock-model"}, {"offline", "native"}, {"mock", "mock-model-2"}};
    std::vector<orch::ProposalDetail> stored;
    for (std::size_t i = 0; i < madeBy.size(); ++i) {
        ws::WorkspaceService* svc = doc.workspaceService();
        QVERIFY(svc && doc.bridge());
        Composition music = doc.comp();
        music.tracks[0].notes[0].velocity = static_cast<decltype(music.tracks[0].notes[0].velocity)>(70 + i);
        auto env = ws::envelopeWithScore(doc.bridge()->head().envelope, music, "earlier draft");
        QVERIFY(env.ok());
        auto saved = ws::saveCandidate(*svc, doc.bridge()->head(), "session/earlier-" + std::to_string(i), env.value(), roles[i], "earlier draft",
                                       "earlier session proposal", ws::ProviderRef{madeBy[i].first, madeBy[i].second});
        QVERIFY2(saved.ok(), saved.ok() ? "" : saved.error().message.c_str());
        orch::ProposalDetail d;
        d.role = roles[i];
        d.providerProfile = madeBy[i].first;
        d.model = madeBy[i].second;
        stored.push_back(d);
    }
    std::vector<orch::RoleConfiguration> now;
    for (const auto& r : roles) {
        orch::RoleConfiguration c;
        c.role = r;
        c.providerProfile = "mock";
        c.model = "mock-model-2";
        now.push_back(c);
    }
    std::vector<std::string> expected;
    for (const auto& c : orch::announceRoleModelChanges(roles, stored, now)) expected.push_back(c.text);
    QCOMPARE(int(expected.size()), 2);
    QVERIFY(expected[0].find(roles[0]) != std::string::npos && expected[1].find(roles[1]) != std::string::npos);

    qt::ConsentStore store(consent.filePath("consent.ini"));
    ComposerSessionPanel p(&doc);
    auto mock = std::make_shared<MockRemote>();
    const auto requests = mock->requests;
    auto request = consentRequest();
    request.model = "mock-model-2";
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    // Every request is booked in the song folder before it leaves, as the studio's own provider chain does.
    const std::string period = "studio 2026-12-31T10:00:00Z";
    ws::OpenOnUseBudgetPort port(
        [open = doc.workerStoreFactory()]() -> Result<std::shared_ptr<ws::WorkspaceStore>> {
            auto s = open();
            if (!s.ok()) return s.error();
            return std::shared_ptr<ws::WorkspaceStore>(std::move(s).take());
        },
        period);
    ws::BudgetBinding binding;
    binding.sessionLabel = period;
    binding.role = "session";
    binding.providerProfile = "mock";
    binding.defaultModel = "mock-model-2";
    auto booked = std::make_shared<ws::PersistentBudgetProvider>(*mock, port, binding);
    p.setProviderSupplier([booked, request] { return ComposerSessionPanel::ProviderAccess{booked, request, {}}; });
    int asked = 0;
    p.setConsent(&store, [&](const qt::ConsentRequest&) {
        ++asked;
        return qt::ConsentScope::Session;
    });
    p.providerCheck()->setChecked(true);
    p.toolsCheck()->setChecked(false);
    p.toolTurnsBox()->setValue(orch::kDefaultRoleToolTurns);
    // second KILL case: nothing is recorded or sent before Start
    QVERIFY(!doc.draft(QString::fromUtf8(ws::kSessionDraftKey)).has_value());
    QCOMPARE(requests->load(), 0);
    QString shownAtFirst;
    std::vector<std::string> recordedAtFirst;
    mock->during = [&](int n, bool) {
        if (n != 1) return;
        shownAtFirst = p.statusText();
        auto rec = ws::parseSessionRecord(doc.draft(QString::fromUtf8(ws::kSessionDraftKey)).value_or(QString()).toStdString());
        if (rec.ok()) recordedAtFirst = rec.value().modelChanges;
        copyWithoutLock(dir.path(), stopped.filePath("song"));  // first KILL case: the files as they are while request 1 is held
    };
    QVERIFY(p.startFromPlan());
    WAIT_IDLE(p);
    QVERIFY(requests->load() >= 1);
    QCOMPARE(asked, 1);  // only the consent question: the change is shown, not asked
    QCOMPARE(p.service()->modelChangeLines(), expected);
    for (const auto& line : expected) QVERIFY2(shownAtFirst.contains(QString::fromStdString(line)), qPrintable(shownAtFirst));
    QCOMPARE(recordedAtFirst, expected);  // recorded before request 1 reached the provider
    auto rec = ws::parseSessionRecord(doc.draft(QString::fromUtf8(ws::kSessionDraftKey)).value_or(QString()).toStdString());
    QVERIFY(rec.ok() && rec.value().modelChanges == expected);
    QCOMPARE(p.coordinator()->usage().providerCalls, requests->load());

    // the offline route names nothing and sends nothing
    ComposerSessionPanel offline(&doc);
    offline.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    const int before = requests->load();
    QVERIFY(offline.startFromPlan());
    WAIT_IDLE(offline);
    QVERIFY(offline.service()->modelChangeLines().empty());
    QCOMPARE(requests->load(), before);

    // first KILL case: the studio ended while request 1 was held. Its folder opens with the lines in the session record and
    // request 1 with no known outcome; a panel with the same provider opened on it sends nothing by itself.
    StudioDocument reopened;
    QVERIFY(reopened.attachWorkspace(stopped.filePath("song"), "Model change").ok());
    QVERIFY(reopened.workspaceService() && !reopened.workspaceService()->readOnly());
    auto kept = ws::parseSessionRecord(reopened.draft(QString::fromUtf8(ws::kSessionDraftKey)).value_or(QString()).toStdString());
    QVERIFY(kept.ok());
    QCOMPARE(kept.value().modelChanges, expected);
    ComposerSessionPanel again(&reopened);
    again.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    again.setProviderSupplier([booked, request] { return ComposerSessionPanel::ProviderAccess{booked, request, {}}; });
    again.setConsent(&store, [&](const qt::ConsentRequest&) {
        ++asked;
        return qt::ConsentScope::Session;
    });
    QTest::qWait(50);
    QCOMPARE(requests->load(), before);
    QCOMPARE(asked, 1);
    auto files = reopened.workerStoreFactory()();
    QVERIFY(files.ok() && files.value());
    auto attempts = ws::ProviderBudgetLedger(*files.value()).attempts(period);
    QVERIFY(attempts.ok());
    QCOMPARE(int(attempts.value().size()), 1);
    QVERIFY(attempts.value()[0].state == ws::AttemptState::Uncertain && attempts.value()[0].dispatched);
}


// MG-4707 FR-009: a song opened read-only (another window holds its folder) keeps no answer, so a session with a provider
// is refused before the first request, with the read-only reason; the offline session still starts.
void TestComposerSession::readOnlySongStartsNoProviderRun() {
    QTemporaryDir dir;
    qt::ConsentStore store(dir.filePath("consent.ini"));
    StudioDocument writer;
    QVERIFY(writer.attachWorkspace(dir.filePath("song"), "Song").ok());
    StudioDocument reader;
    QVERIFY(reader.attachWorkspace(dir.filePath("song"), "Song").ok());
    QVERIFY(reader.workspaceService() && reader.workspaceService()->readOnly());
    QVERIFY(!reader.mayStartPaidWork());
    ComposerSessionPanel p(&reader);
    auto mock = std::make_shared<MockRemote>();
    auto counter = mock->requests;
    p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
    p.setConsent(&store, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    p.providerCheck()->setChecked(true);
    QVERIFY(!p.startFromPlan());
    QTest::qWait(50);
    QCOMPARE(counter->load(), 0);
    QVERIFY2(p.statusText().contains("read-only"), qPrintable(p.statusText()));
}

// MG-4707 FR-002, route "a composer session that goes on after its plan is approved": the save fails once after the start
// (the song stays marked as failing although the store works again). Approving the plan lets the run go on, but its send
// gate (MG-4749's status reader) waits: no request leaves until a save succeeds, then the run finishes.
void TestComposerSession::goingOnAfterThePlanWaitsWhileSavingFails() {
    QTemporaryDir dir;
    qt::ConsentStore store(dir.filePath("consent.ini"));
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("song"), "Song").ok());
    ComposerSessionPanel p(&doc);
    auto mock = std::make_shared<MockRemote>();
    auto counter = mock->requests;
    p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
    p.setConsent(&store, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    p.providerCheck()->setChecked(true);
    p.callsBox()->setValue(8);
    p.genreBox()->setCurrentIndex(p.genreBox()->findData(QString("synthwave")));
    p.durationBox()->setValue(30);
    QVERIFY2(p.startFromBrief(), qPrintable(p.statusText()));
    WAIT_IDLE(p);
    QCOMPARE(p.coordinator()->status(), orch::SessionStatus::AwaitingApproval);
    const int before = counter->load();
    QVERIFY(doc.saveTracker());
    doc.saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
    QVERIFY2(p.approveRow(0), qPrintable(p.statusText()));  // the plan: the session goes on
    QTest::qWait(1500);
    QCOMPARE(counter->load(), before);  // waits in the gate: nothing sent
    QVERIFY2(p.statusText().contains("saving the song is failing"), qPrintable(p.statusText()));
    doc.saveTracker()->clearFailure();  // a save succeeded
    WAIT_IDLE(p);
    QCOMPARE(p.coordinator()->status(), orch::SessionStatus::Completed);
    QVERIFY(counter->load() > before);  // the roles after the plan asked the provider
}

// MG-4707 FR-007: Cancel while the run waits for a save ends it. Nothing more is sent, also after a save succeeds.
void TestComposerSession::cancelWhileTheRunWaitsForASave() {
    QTemporaryDir dir;
    qt::ConsentStore store(dir.filePath("consent.ini"));
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("song"), "Song").ok());
    ComposerSessionPanel p(&doc);
    auto mock = std::make_shared<MockRemote>();
    auto counter = mock->requests;
    p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
    p.setConsent(&store, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    p.providerCheck()->setChecked(true);
    p.callsBox()->setValue(8);
    p.genreBox()->setCurrentIndex(p.genreBox()->findData(QString("synthwave")));
    p.durationBox()->setValue(30);
    QVERIFY2(p.startFromBrief(), qPrintable(p.statusText()));
    WAIT_IDLE(p);
    QCOMPARE(p.coordinator()->status(), orch::SessionStatus::AwaitingApproval);
    const int before = counter->load();
    doc.saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
    QVERIFY2(p.approveRow(0), qPrintable(p.statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(p.statusText().contains("so the next AI request of this run waits"), 20000);
    p.cancel();
    WAIT_IDLE(p);
    QCOMPARE(p.coordinator()->status(), orch::SessionStatus::Cancelled);
    // The run went on after the approval and waited at its first request, so the text also says that the change is in the song.
    // MG-3013: and that the role whose request waited did not finish.
    QVERIFY2(p.statusText().contains("Cancelled: no further role runs. Not finished: ") && p.statusText().contains(" (stopped before it finished)"),
             qPrintable(p.statusText()));
    QVERIFY2(!p.statusText().contains("All roles finished."), qPrintable(p.statusText()));
    doc.saveTracker()->clearFailure();
    QTest::qWait(700);
    QCOMPARE(counter->load(), before);
}

// MG-4707 FR-007/FR-009: a save that fails because the folder can't be written ends the waiting run with the reason; nothing
// more is sent, also after the failure clears.
void TestComposerSession::unwritableFolderEndsTheRun() {
    QTemporaryDir dir;
    qt::ConsentStore store(dir.filePath("consent.ini"));
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("song"), "Song").ok());
    ComposerSessionPanel p(&doc);
    auto mock = std::make_shared<MockRemote>();
    auto counter = mock->requests;
    p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, consentRequest(), {}}; });
    p.setConsent(&store, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    p.providerCheck()->setChecked(true);
    p.callsBox()->setValue(8);
    p.genreBox()->setCurrentIndex(p.genreBox()->findData(QString("synthwave")));
    p.durationBox()->setValue(30);
    QVERIFY2(p.startFromBrief(), qPrintable(p.statusText()));
    WAIT_IDLE(p);
    QCOMPARE(p.coordinator()->status(), orch::SessionStatus::AwaitingApproval);
    const int before = counter->load();
    doc.saveTracker()->failed(Error{"ws.store.permission", "planted: the folder can't be written"});
    QVERIFY2(p.approveRow(0), qPrintable(p.statusText()));
    WAIT_IDLE(p);
    QCOMPARE(counter->load(), before);
    QVERIFY2(p.statusText().contains("can't be written any more"), qPrintable(p.statusText()));
    doc.saveTracker()->clearFailure();
    QTest::qWait(700);
    QCOMPARE(counter->load(), before);  // the run has ended: nothing is sent by itself
}

MG_QTEST_MAIN(test_composer_session, TestComposerSession)
#include "test_composer_session.moc"
