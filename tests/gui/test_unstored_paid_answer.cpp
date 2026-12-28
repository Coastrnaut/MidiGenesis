// MG-5292: the song can't store an answer of an AI session or of Compose with AI. The person sees its words in that tab, can copy
// and save them, and is asked before they are lost. The person's way: the studio window offscreen; another program's rule in the song
// file refuses the record. The model is a scripted MOCK that counts its requests (no network, no key, no spend).
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QDirIterator>
#include <QDockWidget>
#include <QFile>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSessionManager>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStatusBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QtTest>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <thread>

#include "../core_standalone/session_mode_fixture.h"
#include "ai_answer_box.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "composer_session.h"
#include "counting_key_store.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/refused_answer.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "session_controls_bar.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

const char* kSong =
    "MGL 1\nCOMPOSITION \"Unstored fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK PAD { ENGINE pad_voice_led; ROLE pad; REGISTER C3..G4 }\n";
const char* kAnswered = "toolloop.turn_answered";
const char* kFailed = "toolloop.turn_failed";
const char* kCritic = "independent_critic";        // its answer never brings a change
const char* kReviser = "revision_specialist";      // its answer brings two
const std::string kReadable = R"({"commentary":"Checked the song. Marker-5292 été"})";
const std::string kUnreadable = "This is no answer. Marker-5292  été\nSecond line.";
const std::string kQuestion = "Which key do you want?";
const std::string kBadPlan = "MGL 1\nCOMPOSITION \"Bad\"\nNONSENSE\n";

std::string goodPlan() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}

ai::StructuredResponse says(const std::string& text) {
    ai::StructuredResponse r;
    r.text = text;
    r.stopReason = ai::StopReason::EndTurn;
    return r;
}
ai::StructuredResponse fails(const char* code, int http, ai::FailureKind kind = ai::FailureKind::ServerError) {
    ai::StructuredResponse r;
    r.failure = ai::makeFailure(kind, code, "refused (mock)", http);
    return r;
}

// MOCK: gives its answers in order, the last one again and again, and holds request number `holdAt` until release().
class Mock final : public ai::ModelProvider {
public:
    explicit Mock(std::vector<ai::StructuredResponse> answers, int holdAt = 0, bool paid = true) : paid_(paid), holdAt_(holdAt), answers_(std::move(answers)) {}
    std::atomic<int> requests{0};
    std::atomic<bool> held{false}, released{false};
    std::string name() const override { return "mock-unstored"; }
    bool isMock() const override { return !paid_; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(paid_); }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        const int n = ++requests;
        if (n == holdAt_) {
            held = true;
            for (int i = 0; i < 12000 && !released; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        ai::StructuredResponse r = answers_[std::min(answers_.size(), static_cast<std::size_t>(n)) - 1];
        r.ok = r.failure.kind == ai::FailureKind::None;
        r.isMock = !paid_;
        r.providerName = name();
        r.usage = {10, 5, 0, 0, true};
        return r;
    }

private:
    bool paid_;
    int holdAt_;
    std::vector<ai::StructuredResponse> answers_;
};

// Answers each question of the studio with the button that starts with `press`, and keeps what was asked.
struct Presser {
    QStringList asked;
    std::function<void()> look;  // called while a question is open
    QTimer timer;
    explicit Presser(const QString& press) {
        timer.setInterval(20);
        QObject::connect(&timer, &QTimer::timeout, [this, press] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || box->property("mg5292Answered").toBool()) return;
            box->setProperty("mg5292Answered", true);
            asked << box->text();
            if (look) look();
            for (QAbstractButton* b : box->buttons())
                if (b->text().remove(QLatin1Char('&')).startsWith(press)) return b->click();
            QTest::keyClick(box, Qt::Key_Escape);
        });
        timer.start();
    }
};

// Another program's connection to the song file, with a rule that refuses one kind of record.
class OtherProgram {
public:
    explicit OtherProgram(const QString& song) {
        db_ = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg5292_other"));
        db_.setDatabaseName(QDir(song).filePath(QString::fromUtf8(ws::kDatabaseFileName)));
        open_ = db_.open();
    }
    ~OtherProgram() {
        db_.close();
        db_ = QSqlDatabase();
        QSqlDatabase::removeDatabase(QStringLiteral("mg5292_other"));
    }
    bool refuse(const char* kind) {
        return open_ && QSqlQuery(db_).exec(QStringLiteral("CREATE TRIGGER mg5292 BEFORE INSERT ON events WHEN NEW.kind = '%1' "
                                                           "BEGIN SELECT RAISE(ABORT, 'full'); END").arg(QString::fromUtf8(kind)));
    }
    bool allow() { return open_ && QSqlQuery(db_).exec(QStringLiteral("DROP TRIGGER mg5292")); }
    int records() {
        QSqlQuery q(db_);
        return open_ && q.exec(QStringLiteral("SELECT COUNT(*) FROM events")) && q.next() ? q.value(0).toInt() : -1;
    }

private:
    QSqlDatabase db_;
    bool open_ = false;
};

// The box with the answer in one tab; none before MG-5292.
struct Box {
    AiAnswerBox* w = nullptr;
    explicit Box(QWidget* tab) : w(tab ? tab->findChild<AiAnswerBox*>() : nullptr) {}
    bool shown() const { return w && !w->isHidden() && w->hasAnswer(); }
    std::string text() const { return shown() ? w->findChild<QPlainTextEdit*>(QStringLiteral("aiVerbReplyText"))->toPlainText().toStdString() : std::string(); }
    void press(const char* button) const { w->findChild<QPushButton*>(QString::fromLatin1(button))->click(); }
};

struct Studio {
    QDir d;
    QString song;
    std::unique_ptr<MainWindow> w;
    std::shared_ptr<Mock> mock, planMock;
    std::vector<std::string> roles = {kCritic, kReviser};
    bool tools = false;
    bool endUntold = false;  // ended() stops when the run's thread has ended and the window hasn't heard of it yet

    explicit Studio(const QTemporaryDir& dir, const char* folder = "song.mgworkspace") : d(dir.path()), song(d.filePath(QString::fromLatin1(folder))) {
        MainWindow::Options o;
        o.credentialStore = std::make_shared<mgtest::CountingStore>();
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = song;
        w = std::make_unique<MainWindow>(o);
        w->show();
        run()->setReplacePrompter([](int) { return true; });
        flow()->setProviderSource([this] { return AiSongFlow::Connection{planMock, {}, {}}; });
    }
    ~Studio() {
        for (const auto& m : {mock, planMock})
            if (m) m->released = true;  // never leave a request waiting on the mock
        w.reset();
    }
    ComposerSessionService* run() const { return w->composerSession()->service(); }
    AiSongFlow* flow() const { return w->studioShell()->aiSongFlow(); }
    StudioDocument* doc() const { return w->document(); }
    Box session() const { return Box(w->composerSession()); }
    Box plan() const { return Box(w->findChild<AiSongFlowPanel*>()); }

    // A saved session with an approved plan, as Compose with AI leaves it before the generation.
    std::optional<ws::SessionId> newSession() {
        if (doc()->comp().tracks.empty() && !doc()->setComposition(mgtest::modeSong(), "seed")) return std::nullopt;
        ws::WorkspaceService& store = *doc()->workspaceService();
        orch::SessionService sessions(store.store());
        auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main", mgtest::modePlan());
        if (!sid.ok()) return std::nullopt;
        orch::GuidedMode guided(store, sessions);
        if (!guided.decidePlan(sid.value(), orch::DecisionChoice::Approve, orch::TaskActor::user(), "ok").ok()) return std::nullopt;
        return sid.value();
    }
    bool start(std::shared_ptr<Mock> m) {
        mock = std::move(m);
        ComposerSessionService::StartParams p;
        p.useProvider = true;
        p.useTools = tools;
        p.providerCalls = 32;
        p.roles = roles;
        return run()->startFromPlanText(QString::fromUtf8(kSong), p, mock);
    }
    void ended() {
        if (endUntold) {  // only what the run itself hands to the window
            for (int i = 0; i < 30000 && run()->isRunning(); ++i) {
                QCoreApplication::sendPostedEvents(run(), QEvent::MetaCall);
                QThread::msleep(2);
            }
            return;
        }
        run()->waitForRun();
        (void)QTest::qWaitFor([&] { return !run()->isRunning() && !run()->endNotToldYet(); }, 60000);
        QCoreApplication::processEvents();
    }
    // A session whose answer number `request` the song can't record.
    bool lose(ai::StructuredResponse answer, int request = 1, const char* kind = kAnswered, const std::function<void()>& meanwhile = {}, bool paid = true) {
        const auto sid = newSession();
        if (!sid) return false;
        if (tools) {  // every loop is recorded on one task of the session
            orch::SessionService sessions(doc()->workspaceService()->store());
            const ws::TaskId task = mgtest::taskId(sessions, *sid, "form@song");
            run()->setDurableLoopTaskResolver([task](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> { return task; });
        }
        run()->setDurableLoopSession(sid);
        std::vector<ai::StructuredResponse> answers(static_cast<std::size_t>(request - 1), says(kReadable));
        answers.push_back(std::move(answer));
        if (!start(std::make_shared<Mock>(std::move(answers), request, paid)) || !QTest::qWaitFor([&] { return mock->held.load(); }, 60000)) return false;
        if (meanwhile) meanwhile();
        OtherProgram other(song);
        if (!other.refuse(kind)) return false;
        mock->released = true;
        ended();
        return other.allow() && mock->requests == request;
    }
    // A plan question whose answer number `request` the song can't store.
    bool losePlan(std::vector<ai::StructuredResponse> answers, const char* kind = orch::kLlmPlanResultEvent, const std::function<void()>& meanwhile = {},
                  bool paid = false) {
        brief();
        planMock = std::make_shared<Mock>(std::move(answers), 1, paid);
        if (!flow()->askForPlan() || !QTest::qWaitFor([&] { return planMock->held.load(); }, 60000)) return false;
        if (meanwhile) meanwhile();
        OtherProgram other(song);
        if (!other.refuse(kind)) return false;
        planMock->released = true;
        flow()->waitForIdle();
        (void)QTest::qWaitFor([&] { return !flow()->isBusy(); }, 60000);
        QCoreApplication::processEvents();
        return other.allow();
    }
    void brief() {
        (void)w->composeWithAi();
        composer::SongBrief b;
        b.prompt = "A warm evening song.";
        b.tempo = 96;
        w->findChild<BriefPanel*>()->setBrief(b);
        QCoreApplication::processEvents();
    }
    int records() const { return OtherProgram(song).records(); }
};

QString titleOf(const char* role) { return QString::fromStdString(orch::findRoleProfile(role)->title); }
const QString kSessionTail = QStringLiteral(" You can read, copy or save it in the Session tab.");
QString w1(const char* role) {
    return QStringLiteral("An answer of %1 could not be stored in the song, so nothing more was sent.").arg(titleOf(role)) + kSessionTail +
           QStringLiteral(" It may already have been charged.");
}
QString w2(const char* role) {
    return QStringLiteral("An answer of %1 could not be recorded in the song, so nothing more was sent. The changes that could be used are in the list. "
                          "It may already have been charged.").arg(titleOf(role));
}
const QString kPlanTail = QStringLiteral(" You can read, copy or save it above.");
const QString kNotSent = QStringLiteral("Nothing was sent. The earlier answer is kept in the Session tab.");
const QString kPlanNotSent = QStringLiteral("Nothing was sent. The earlier reply is kept above.");
const QString kPaidQuestion = QStringLiteral("This answer was paid for and is only in this window. If you go on, it is lost.");
const QString kFreeQuestion = QStringLiteral("This answer is only in this window. If you go on, it is lost.");

#define SAYS(text, words) QVERIFY2((text).contains(words), qPrintable(text))
#define SAYS_NOT(text, words) QVERIFY2(!(text).contains(words), qPrintable(text))
#define SHOWS(box, words)                                         \
    do {                                                          \
        QVERIFY2((box).shown(), "no answer is shown in this tab"); \
        QCOMPARE((box).text(), std::string(words));               \
    } while (0)

Status lockAll(Composition& c) {
    for (auto& t : c.tracks) t.locked = true;
    return okStatus();
}

// Copy and Save give the bytes as they came.
void copyAndSave(const Box& box, const QString& file, const std::string& words) {
    QGuiApplication::clipboard()->clear();
    box.press("aiVerbReplyCopy");
    QCOMPARE(QGuiApplication::clipboard()->text().toStdString(), words);
    box.w->setSavePathRunner([file](const QString&) { return file; });
    box.press("aiAnswerSave");
    QFile f(file);
    QVERIFY(f.open(QIODevice::ReadOnly));
    QCOMPARE(f.readAll().toStdString(), words);
}

}  // namespace

class TestUnstoredPaidAnswer : public QObject {
    Q_OBJECT
private slots:
    void sessionAnswerShown_data();
    void sessionAnswerShown();
    void sessionUsedAnswerNotShown();
    void sessionUsedAnswerAllRefused();
    void sessionOtherModelAnswerShown();
    void sessionNoTextSaysSo();
    void sessionResumedAnswerShown();
    void sessionOfflineChangesDontCount();
    void sessionDecidedOnce();
    void sessionDeletedStaysDeleted();
    void sessionLeftSong();
    void planAnswerShown();
    void planRepairNotRecorded();
    void planCancelledAnswerShown();
    void planPausedRepairShown();
    void planWithoutMglShown();
    void planDeletedMessage();
    void planFailureWithoutText();
    void closeAsksSession();
    void closeAsksPlan();
    void closeAsksBothOnce();
    void closeBeforeTheEndIsToldAsks();
    void closeDuringTheRunAsks();
    void endOfWindowsSessionAsksNothing();
    void freeModelQuestion();
    void nextSessionAsks();
    void resumeAsks();
    void nextPlanAsks();
    void retryAsks();
    void offlineStartLeavesTheBox();
    void refusedConsentLeavesTheBox();
    void approvedPlanGoBack();
    void otherSongLeavesTheBox();
    void textIsInNoFile();
};

// ---- user story 1: the Session tab ----

void TestUnstoredPaidAnswer::sessionAnswerShown_data() {
    QTest::addColumn<bool>("tools");
    QTest::addColumn<bool>("readable");
    QTest::newRow("without tools, the run could use it") << false << true;
    QTest::newRow("with tools") << true << true;
    QTest::newRow("without tools, nobody could read it") << false << false;
}
void TestUnstoredPaidAnswer::sessionAnswerShown() {
    QFETCH(bool, tools);
    QFETCH(bool, readable);
    const std::string words = readable ? kReadable : kUnreadable;
    QTemporaryDir d;
    Studio s(d);
    s.tools = tools;
    if (tools) s.roles = {"bass_specialist", kReviser};
    QVERIFY2(s.lose(says(words)), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), words);
    QVERIFY(!s.plan().shown());
    const char* role = tools ? "bass_specialist" : kCritic;
    SAYS(s.run()->statusText(), w1(role));
    SAYS_NOT(s.run()->statusText(), QStringLiteral("That answer is lost"));
    SAYS(s.session().w->whereText(), QStringLiteral("This is the answer of %1.").arg(titleOf(role)));
    copyAndSave(s.session(), s.d.filePath("saved.txt"), words);
}

void TestUnstoredPaidAnswer::sessionUsedAnswerNotShown() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable), 2), qPrintable(s.run()->statusText()));
    int open = 0;
    for (const auto& r : s.run()->proposalRows()) open += r.approvable && r.role == QLatin1String(kReviser) ? 1 : 0;
    QVERIFY(open > 0);
    SAYS(s.run()->statusText(), w2(kReviser));
    QVERIFY(!s.session().shown());
}

void TestUnstoredPaidAnswer::sessionUsedAnswerAllRefused() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable), 2, kAnswered, [&] { QVERIFY(s.doc()->apply("lock", lockAll)); }), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kReadable);
    SAYS(s.run()->statusText(), w1(kReviser));
}

void TestUnstoredPaidAnswer::sessionOtherModelAnswerShown() {
    QTemporaryDir d;
    Studio s(d);
    auto other = fails(ai::kPinMismatchCode, 200, ai::FailureKind::PolicyRefused);
    other.refusedText = kUnreadable;
    QVERIFY2(s.lose(other, 1, orch::kRefusedAnswerEvent), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kUnreadable);
    SAYS(s.run()->statusText(), w1(kCritic));
}

void TestUnstoredPaidAnswer::sessionNoTextSaysSo() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(fails("http.400", 400, ai::FailureKind::InvalidRequest), 1, kFailed), qPrintable(s.run()->statusText()));
    SAYS(s.run()->statusText(), QStringLiteral("The outcome of a request for %1 could not be stored in the song, so nothing more was sent. "
                                               "It may already have been charged.").arg(titleOf(kCritic)));
    SAYS_NOT(s.run()->statusText(), kSessionTail.trimmed());
    QVERIFY(!s.session().shown());
}

// The list of a resumed run carries an earlier change of the same role with the same id. The new answer isn't recorded, and all of
// its own changes are refused.
void TestUnstoredPaidAnswer::sessionResumedAnswerShown() {
    const std::vector<std::string> roles = {"music_theorist", kCritic, kReviser};
    std::vector<orch::SessionProposal> whole;
    {
        QTemporaryDir d;
        Studio s(d);
        s.roles = roles;
        const auto sid = s.newSession();
        QVERIFY(sid);
        s.run()->setDurableLoopSession(sid);
        QVERIFY(s.start(std::make_shared<Mock>(std::vector{says(kReadable)})));
        s.ended();
        QCOMPARE(s.mock->requests.load(), 3);
        for (const auto& p : s.run()->coordinator()->proposals())
            if (p.role == kReviser) whole.push_back(p);
        QVERIFY(!whole.empty());
    }
    QTemporaryDir d;
    {
        Studio s(d);  // the studio is closed while the critic's answer is on its way
        s.roles = roles;
        const auto sid = s.newSession();
        QVERIFY(sid);
        s.run()->setDurableLoopSession(sid);
        QVERIFY(s.start(std::make_shared<Mock>(std::vector{says(kReadable)}, 2)));
        QTRY_VERIFY_WITH_TIMEOUT(s.mock->held.load(), 60000);
        QVERIFY(s.run()->pause());
        s.mock->released = true;
        QTRY_VERIFY_WITH_TIMEOUT(!s.run()->requestInFlight(), 30000);
        s.run()->endForClose();
        s.ended();
        QCOMPARE(s.mock->requests.load(), 2);
    }
    {
        Studio s(d);
        const auto text = s.doc()->draft(QString::fromUtf8(ws::kSessionDraftKey));
        QVERIFY(text);
        auto rec = ws::parseSessionRecord(text->toStdString());
        QVERIFY(rec.ok() && !rec.value().proposals.empty());
        auto copy = rec.value().proposals.front();
        copy.id = whole.front().id;
        copy.role = kReviser;
        copy.summary = whole.front().summary;
        rec.value().proposals.push_back(std::move(copy));
        QVERIFY(s.doc()->saveDraftOn(s.doc()->activeBranchId(), QString::fromUtf8(ws::kSessionDraftKey),
                                     QString::fromStdString(ws::sessionRecordToJson(rec.value()).dump())).ok());
    }
    Studio s(d);
    s.mock = std::make_shared<Mock>(std::vector{says(kReadable)}, 1);
    QVERIFY2(s.run()->resumeRun(s.mock), qPrintable(s.run()->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(s.mock->held.load(), 60000);
    QVERIFY(s.doc()->apply("lock", lockAll));
    {
        OtherProgram other(s.song);
        QVERIFY(other.refuse(kAnswered));
        s.mock->released = true;
        s.ended();
    }
    QCOMPARE(s.mock->requests.load(), 1);
    SHOWS(s.session(), kReadable);
    SAYS(s.run()->statusText(), w1(kReviser));
    SAYS_NOT(s.run()->statusText(), QStringLiteral("could not be recorded in the song"));
}

void TestUnstoredPaidAnswer::sessionOfflineChangesDontCount() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kUnreadable), 2), qPrintable(s.run()->statusText()));
    int offline = 0;
    for (const auto& p : s.run()->coordinator()->proposals()) offline += p.role == kReviser ? 1 : 0;
    QVERIFY(offline > 0);  // the offline engine worked in its place
    SHOWS(s.session(), kUnreadable);
    SAYS(s.run()->statusText(), w1(kReviser));
}

void TestUnstoredPaidAnswer::sessionDecidedOnce() {
    {  // used and listed: rejecting its changes brings no box
        QTemporaryDir d;
        Studio s(d);
        QVERIFY2(s.lose(says(kReadable), 2), qPrintable(s.run()->statusText()));
        for (int guard = 0; guard < 8; ++guard) {
            const auto rows = s.run()->proposalRows();
            const auto at = std::find_if(rows.begin(), rows.end(), [](const auto& r) { return r.approvable; });
            if (at == rows.end()) break;
            QVERIFY(s.run()->rejectRow(static_cast<int>(at - rows.begin())));
        }
        SAYS_NOT(s.run()->statusText(), kSessionTail.trimmed());
        QVERIFY(!s.session().shown());
    }
    // shown beside an offline change: a decision, Cancel and showing the song again leave it, and it doesn't come back after Delete
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kUnreadable), 2), qPrintable(s.run()->statusText()));
    const auto rows = s.run()->proposalRows();
    const auto at = std::find_if(rows.begin(), rows.end(), [](const auto& r) { return r.approvable; });
    QVERIFY(at != rows.end());
    QVERIFY(s.run()->approveRow(static_cast<int>(at - rows.begin())));
    SHOWS(s.session(), kUnreadable);
    s.run()->cancel();
    SHOWS(s.session(), kUnreadable);
    {
        Presser discard(QStringLiteral("Discard the answer"));
        s.session().press("aiVerbReplyDelete");
        QCOMPARE(discard.asked, QStringList{kPaidQuestion});
    }
    s.doc()->undo();
    s.doc()->redo();
    s.run()->cancel();
    QVERIFY(!s.session().shown());
}

// A generation of Compose with AI: its tab says the session's words, and after Delete neither tab points to the box.
void TestUnstoredPaidAnswer::sessionDeletedStaysDeleted() {
    QTemporaryDir d;
    Studio s(d);
    s.brief();
    s.planMock = std::make_shared<Mock>(std::vector{says(goodPlan()), says(kUnreadable)}, 2);
    QVERIFY(s.flow()->askForPlan());
    s.flow()->waitForIdle();
    QCoreApplication::processEvents();
    QVERIFY2(s.flow()->proposal(), qPrintable(s.flow()->statusText()));
    QVERIFY2(s.flow()->approvePlan(), qPrintable(s.flow()->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(s.planMock->held.load(), 60000);
    {
        OtherProgram other(s.song);
        QVERIFY(other.refuse(kAnswered));
        s.planMock->released = true;
        s.ended();
        QVERIFY(other.allow());
    }
    SHOWS(s.session(), kUnreadable);
    SAYS(s.run()->statusText(), kSessionTail);
    SAYS(s.flow()->statusText(), kSessionTail);
    Presser discard(QStringLiteral("Discard the answer"));
    s.session().press("aiVerbReplyDelete");
    QCOMPARE(discard.asked.size(), 1);
    QVERIFY(!s.session().shown());
    for (const QString& said : {s.run()->statusText(), s.flow()->statusText()}) {
        SAYS_NOT(said, kSessionTail.trimmed());
        SAYS(said, QStringLiteral("could not be stored in the song, so nothing more was sent."));
    }
}

void TestUnstoredPaidAnswer::sessionLeftSong() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable), 1, kAnswered,
                    [&] {
                        Composition other = s.doc()->comp();
                        other.title = "Another song";
                        QVERIFY(s.doc()->loadSong(other, "Open project").ok());
                    }),
             qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kReadable);
    SAYS_NOT(s.run()->statusText(), QStringLiteral("Answers that arrived"));
}

// ---- user story 2: Compose with AI ----

void TestUnstoredPaidAnswer::planAnswerShown() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(goodPlan())}));
    SHOWS(s.plan(), goodPlan());
    QVERIFY(!s.session().shown());
    const QString said = s.flow()->statusText();
    QVERIFY2(said.startsWith(QStringLiteral("The AI's answer arrived but could not be stored in the song: ")) &&
                 said.endsWith(kPlanTail + QStringLiteral(" Nothing more is sent, and the request keeps an unknown outcome.")),
             qPrintable(said));
    QVERIFY(!s.flow()->isBusy() && !s.flow()->proposal());
    copyAndSave(s.plan(), s.d.filePath("plan.txt"), goodPlan());
}

void TestUnstoredPaidAnswer::planRepairNotRecorded() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(kBadPlan), says(goodPlan())}, orch::kLlmPlanRequestEvent));
    SHOWS(s.plan(), kBadPlan);
    QCOMPARE(s.planMock->requests.load(), 1);
}

void TestUnstoredPaidAnswer::planCancelledAnswerShown() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(kQuestion)}, orch::kLlmPlanResultEvent, [&] { s.flow()->cancel(); }));
    SHOWS(s.plan(), kQuestion);
    QCOMPARE(s.planMock->requests.load(), 1);
}

// Saving is paused before the repair, and the song can't store that end either.
void TestUnstoredPaidAnswer::planPausedRepairShown() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(kQuestion)}, orch::kLlmPlanResultEvent, [&] { s.doc()->saveTracker()->failed(Error{"ws.store.io", "planted save failure"}); }));
    s.doc()->saveTracker()->clearFailure();
    SHOWS(s.plan(), kQuestion);
    QCOMPARE(s.planMock->requests.load(), 1);
}

// The song's record of the repair holds only the part from the line "MGL 1", and this reply has none.
void TestUnstoredPaidAnswer::planWithoutMglShown() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(kQuestion), says(goodPlan())}));
    SHOWS(s.plan(), kQuestion + "\n\n" + goodPlan());
    QCOMPARE(s.planMock->requests.load(), 2);
}

void TestUnstoredPaidAnswer::planDeletedMessage() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(goodPlan())}));
    QVERIFY(s.plan().shown());
    Presser discard(QStringLiteral("Discard the answer"));
    s.plan().press("aiVerbReplyDelete");
    QVERIFY(!s.plan().shown());
    SAYS_NOT(s.flow()->statusText(), kPlanTail.trimmed());
    SAYS(s.flow()->statusText(), QStringLiteral("could not be stored in the song"));
}

void TestUnstoredPaidAnswer::planFailureWithoutText() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({fails("http.500", 500)}));
    const QString said = s.flow()->statusText();
    QVERIFY2(said.startsWith(QStringLiteral("The outcome of the request could not be stored in the song: ")) &&
                 said.endsWith(QStringLiteral(" Nothing more is sent, and the request keeps an unknown outcome.")),
             qPrintable(said));
    SAYS_NOT(said, kPlanTail.trimmed());
    QVERIFY(!s.plan().shown());
}

// ---- user story 3: closing and the next request ask first ----

namespace {
// Go back keeps the window and the text; a saved file that holds all of it ends the question, a changed one doesn't; Discard closes.
void closeAsks(Studio& s, bool plan, const std::string& words) {
    const auto box = [&] { return plan ? s.plan() : s.session(); };
    SHOWS(box(), words);
    s.w->composeWithAi();  // the tab with the answer comes to the front by itself
    {
        Presser back(QStringLiteral("Go back"));
        bool front = false;
        back.look = [&] { front = box().w->isVisible(); };
        QVERIFY(!s.w->close());
        QCOMPARE(back.asked, QStringList{kPaidQuestion});
        QVERIFY2(front, "the answer is behind another tab while the question is open");
        SAYS(s.w->statusBar()->currentMessage(), QStringLiteral("Not closed: an answer of the AI is only in this window."));
    }
    QVERIFY(s.w->isVisible());
    SHOWS(box(), words);
    const QString file = s.d.filePath("kept.txt");
    box().w->setSavePathRunner([file](const QString&) { return file; });
    box().press("aiAnswerSave");
    {
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write("changed") > 0);
    }
    Presser discard(QStringLiteral("Discard the answer"));
    QVERIFY(s.w->close());
    QCOMPARE(discard.asked, QStringList{kPaidQuestion});
}
}  // namespace

void TestUnstoredPaidAnswer::closeAsksSession() {
    QTemporaryDir d;
    {
        Studio s(d);
        QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
        closeAsks(s, false, kReadable);
        if (QTest::currentTestFailed()) return;
    }
    QTemporaryDir again;
    Studio s(again);  // saved: no question
    QVERIFY(s.lose(says(kReadable)) && s.session().shown());
    s.session().w->setSavePathRunner([&](const QString&) { return s.d.filePath("kept.txt"); });
    s.session().press("aiAnswerSave");
    Presser back(QStringLiteral("Go back"));
    QVERIFY(s.w->close());
    QCOMPARE(back.asked, QStringList());
}

void TestUnstoredPaidAnswer::closeAsksPlan() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(goodPlan())}, orch::kLlmPlanResultEvent, {}, true));
    closeAsks(s, true, goodPlan());
}

void TestUnstoredPaidAnswer::closeAsksBothOnce() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(goodPlan())}, orch::kLlmPlanResultEvent, {}, true));
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    SHOWS(s.plan(), goodPlan());
    SHOWS(s.session(), kReadable);
    Presser discard(QStringLiteral("Discard the answer"));
    QVERIFY(s.w->close());
    QCOMPARE(discard.asked.size(), 2);  // one for each answer
}

namespace {
// The window learns of the run's end; the closing that waited for it asks, and Go back keeps the window and the text.
void waitedClosingAsks(Studio& s) {
    Presser back(QStringLiteral("Go back"));
    QVERIFY2(QTest::qWaitFor([&] { return !back.asked.empty(); }, 20000), "closed, or still waiting, without a question");
    QCoreApplication::processEvents();
    QCOMPARE(back.asked, QStringList{kPaidQuestion});
    QVERIFY(s.w->isVisible());
    SHOWS(s.session(), kReadable);
}
}  // namespace

// The run's thread has ended, but the window hasn't judged the answer yet: closing waits for that moment.
void TestUnstoredPaidAnswer::closeBeforeTheEndIsToldAsks() {
    QTemporaryDir d;
    Studio s(d);
    s.endUntold = true;
    QVERIFY(s.lose(says(kReadable)));
    QVERIFY(s.run()->endNotToldYet() && !s.session().shown());
    QVERIFY2(!s.w->close(), "closed without asking");
    waitedClosingAsks(s);
}

// Closed while the last request runs, "Stop the request and close"; its answer arrives and the song can't record it.
void TestUnstoredPaidAnswer::closeDuringTheRunAsks() {
    QTemporaryDir d;
    Studio s(d);
    s.endUntold = true;
    QVERIFY(s.lose(says(kReadable), 1, kAnswered, [&] {
        Presser stop(QStringLiteral("Stop the request and close"));
        QVERIFY(!s.w->close());
        QCOMPARE(stop.asked.size(), 1);
    }));
    QVERIFY(s.run()->endNotToldYet());  // the closing's own wake-up is waiting already
    waitedClosingAsks(s);
}

void TestUnstoredPaidAnswer::endOfWindowsSessionAsksNothing() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    QVERIFY(s.session().shown());
    alignas(16) static char notUsed[256];
    emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
    Presser back(QStringLiteral("Go back"));
    s.w->close();
    QCOMPARE(back.asked, QStringList());
    QVERIFY(!s.w->isVisible());
}

void TestUnstoredPaidAnswer::freeModelQuestion() {
    QTemporaryDir d;
    Studio s(d);
    s.tools = true;  // a free model's requests are recorded with tools only
    s.roles = {"bass_specialist", kReviser};
    QVERIFY2(s.lose(says(kReadable), 1, kAnswered, {}, false), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kReadable);
    Presser back(QStringLiteral("Go back"));
    QVERIFY(!s.w->close());
    QCOMPARE(back.asked, QStringList{kFreeQuestion});
}

void TestUnstoredPaidAnswer::nextSessionAsks() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kReadable);
    const int before = s.records();
    {
        Presser back(QStringLiteral("Go back"));
        QVERIFY(!s.start(std::make_shared<Mock>(std::vector{says(kReadable)})));
        QCOMPARE(back.asked, QStringList{kPaidQuestion});
    }
    QCOMPARE(s.mock->requests.load(), 0);
    QCOMPARE(s.records(), before);
    QCOMPARE(s.run()->statusText(), kNotSent);
    SHOWS(s.session(), kReadable);
    Presser discard(QStringLiteral("Discard the answer"));
    QVERIFY2(s.start(std::make_shared<Mock>(std::vector{says(kReadable)}, 1)), qPrintable(s.run()->statusText()));
    QCOMPARE(discard.asked.size(), 1);
    QTRY_VERIFY_WITH_TIMEOUT(s.mock->held.load(), 60000);
    QVERIFY(!s.session().shown());
}

void TestUnstoredPaidAnswer::resumeAsks() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kReadable);
    SAYS(s.run()->statusText(), QStringLiteral("The AI run did not finish; choose Resume interrupted run to continue it. It asks before that answer is asked for again."));
    const int before = s.records();
    s.mock = std::make_shared<Mock>(std::vector{says(kReadable)}, 1);
    {
        Presser back(QStringLiteral("Go back"));
        QVERIFY(!s.run()->resumeRun(s.mock));
        QCOMPARE(back.asked, QStringList{kPaidQuestion});
    }
    QCOMPARE(s.mock->requests.load(), 0);
    QCOMPARE(s.records(), before);
    QCOMPARE(s.run()->statusText(), kNotSent);
    SHOWS(s.session(), kReadable);
    Presser discard(QStringLiteral("Discard the answer"));
    s.run()->setLoopDecisionPrompter({});
    QVERIFY(!s.run()->resumeRun(s.mock));
    SAYS(s.run()->statusText(), QStringLiteral("Not resumed: the song holds no answer to 1 turn(s) that were sent; decide each one first."));
    SHOWS(s.session(), kReadable);  // nothing began
    s.run()->setLoopDecisionPrompter([](const auto&) { return ComposerSessionService::LoopChoice::Retry; });
    QVERIFY2(s.run()->resumeRun(s.mock), qPrintable(s.run()->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(s.mock->held.load(), 60000);
    QVERIFY(!s.session().shown());
}

void TestUnstoredPaidAnswer::nextPlanAsks() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(goodPlan())}, orch::kLlmPlanResultEvent, {}, true));
    SHOWS(s.plan(), goodPlan());
    const int before = s.records();
    s.planMock = std::make_shared<Mock>(std::vector{says(goodPlan())}, 1);
    {
        Presser back(QStringLiteral("Go back"));
        QVERIFY(!s.flow()->askForPlan());
        QCOMPARE(back.asked, QStringList{kPaidQuestion});
    }
    QCOMPARE(s.planMock->requests.load(), 0);
    QCOMPARE(s.records(), before);
    QCOMPARE(s.flow()->statusText(), kPlanNotSent);
    SHOWS(s.plan(), goodPlan());
    Presser discard(QStringLiteral("Discard the answer"));
    QVERIFY2(s.flow()->askForPlan(), qPrintable(s.flow()->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(s.planMock->held.load(), 60000);
    QVERIFY(!s.plan().shown());
}

// Another song is opened over the answer; its newest plan request was refused for its rate and can be asked again.
void TestUnstoredPaidAnswer::retryAsks() {
    QTemporaryDir d;
    {
        Studio s(d, "limited.mgworkspace");
        s.brief();
        s.planMock = std::make_shared<Mock>(std::vector{fails("http.429", 429, ai::FailureKind::RateLimited)});
        QVERIFY(s.flow()->askForPlan());
        s.flow()->waitForIdle();
        QCoreApplication::processEvents();
        QVERIFY(s.flow()->retryAvailable());
    }
    Studio s(d);
    QVERIFY(s.losePlan({says(goodPlan())}, orch::kLlmPlanResultEvent, {}, true));
    QVERIFY(s.doc()->attachWorkspace(s.d.filePath("limited.mgworkspace")).ok());
    QCoreApplication::processEvents();
    s.song = s.d.filePath("limited.mgworkspace");
    QVERIFY(s.flow()->retryAvailable());
    SHOWS(s.plan(), goodPlan());
    const int before = s.records();
    s.planMock = std::make_shared<Mock>(std::vector{says(goodPlan())}, 1);
    {
        Presser back(QStringLiteral("Go back"));
        QVERIFY(!s.flow()->retryPlanStep());
        QCOMPARE(back.asked, QStringList{kPaidQuestion});
    }
    QCOMPARE(s.planMock->requests.load(), 0);
    QCOMPARE(s.records(), before);
    SHOWS(s.plan(), goodPlan());
    Presser discard(QStringLiteral("Discard the answer"));
    QVERIFY2(s.flow()->retryPlanStep(), qPrintable(s.flow()->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(s.planMock->held.load(), 60000);
    QVERIFY(!s.plan().shown());
}

void TestUnstoredPaidAnswer::offlineStartLeavesTheBox() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    Presser back(QStringLiteral("Go back"));
    ComposerSessionService::StartParams p;
    p.roles = s.roles;
    QVERIFY2(s.run()->startFromPlanText(QString::fromUtf8(kSong), p), qPrintable(s.run()->statusText()));
    s.ended();
    QCOMPARE(back.asked, QStringList());
    SHOWS(s.session(), kReadable);
}

// The connection isn't allowed after all, so the session goes on offline: the answer stays.
void TestUnstoredPaidAnswer::refusedConsentLeavesTheBox() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kReadable);
    s.run()->setProviderSupplier([] {
        ComposerSessionService::ProviderAccess a;
        a.unavailable = QStringLiteral("no key");
        return a;
    });
    Presser discard(QStringLiteral("Discard the answer"));
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = false;
    p.roles = s.roles;
    QVERIFY2(s.run()->startFromPlanText(QString::fromUtf8(kSong), p), qPrintable(s.run()->statusText()));
    s.ended();
    QCOMPARE(s.run()->providerModeText(), QStringLiteral("offline"));
    SHOWS(s.session(), kReadable);
}

void TestUnstoredPaidAnswer::approvedPlanGoBack() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    SHOWS(s.session(), kReadable);
    s.brief();
    s.planMock = std::make_shared<Mock>(std::vector{says(goodPlan())});
    QVERIFY(s.flow()->askForPlan());
    s.flow()->waitForIdle();
    QCoreApplication::processEvents();
    QCOMPARE(s.planMock->requests.load(), 1);
    Presser back(QStringLiteral("Go back"));
    bool front = false;
    back.look = [&] { front = s.session().w->isVisible(); };
    QVERIFY(!s.flow()->approvePlan());
    QCOMPARE(back.asked, QStringList{kPaidQuestion});
    QVERIFY2(front, "the Session tab isn't in front while the question is open");
    QCOMPARE(s.planMock->requests.load(), 1);
    SAYS(s.run()->statusText(), kNotSent);
    SAYS(s.flow()->statusText(), kNotSent);
    QVERIFY(s.flow()->canStartGeneration());  // approved, and no run
    SHOWS(s.session(), kReadable);
}

void TestUnstoredPaidAnswer::otherSongLeavesTheBox() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.losePlan({says(goodPlan())}, orch::kLlmPlanResultEvent, {}, true));
    QVERIFY2(s.lose(says(kReadable)), qPrintable(s.run()->statusText()));
    Presser back(QStringLiteral("Go back"));
    const auto both = [&] { return s.plan().text() == goodPlan() && s.session().text() == kReadable; };
    QVERIFY(both());
    Composition other = s.doc()->comp();
    other.title = "Another song";
    QVERIFY(s.doc()->loadSong(other, "Open project").ok());
    QVERIFY(both());
    s.doc()->undo();
    QVERIFY(both());
    s.doc()->redo();
    QVERIFY(both());
    QVERIFY(s.doc()->workspaceService()->createBranch("other", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    QVERIFY(s.doc()->switchBranch("other"));
    QVERIFY(both());
    QCOMPARE(back.asked, QStringList());
}

void TestUnstoredPaidAnswer::textIsInNoFile() {
    QTemporaryDir d;
    {
        Studio s(d);
        QVERIFY(s.losePlan({says(kUnreadable)}, orch::kLlmPlanRequestEvent, {}, true));
        QVERIFY2(s.lose(says(kUnreadable)), qPrintable(s.run()->statusText()));
        SHOWS(s.plan(), kUnreadable);
        SHOWS(s.session(), kUnreadable);
        Presser discard(QStringLiteral("Discard the answer"));
        QVERIFY(s.w->close());
    }
    int files = 0;
    for (QDirIterator it(d.path(), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories); it.hasNext(); ++files) {
        QFile f(it.next());
        QVERIFY2(f.open(QIODevice::ReadOnly), qPrintable(f.fileName()));
        QVERIFY2(!f.readAll().contains("Marker-5292"), qPrintable(f.fileName()));
    }
    QVERIFY(files > 0);
}

MG_QTEST_MAIN(test_unstored_paid_answer, TestUnstoredPaidAnswer)
#include "test_unstored_paid_answer.moc"
