#pragma once
// The studio window offscreen for the tests of a paid answer that the song can't take (MG-5292) or that can't be used (MG-5293): a
// scripted MOCK that counts its requests (no network, no key, no spend), another program's rule in the song file that refuses a
// record, the box with the answer, and a person who presses the buttons of the questions.
#include <QAbstractButton>
#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QDirIterator>
#include <QDockWidget>
#include <QFile>
#include <QLabel>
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
#include "midigenesis/ai/budget.h"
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

namespace paid_answer {
using namespace mg;
using namespace mg::gui;

inline const char* const kSong =
    "MGL 1\nCOMPOSITION \"Unstored fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK PAD { ENGINE pad_voice_led; ROLE pad; REGISTER C3..G4 }\n";
inline const char* const kAnswered = "toolloop.turn_answered";
inline const char* const kFailed = "toolloop.turn_failed";
inline const char* const kChecker = "harmony_specialist";  // asks the model and never brings a change
inline const char* const kMaker = "bass_specialist";       // asks the model and brings a change; runs after kChecker
inline const char* const kLead = "lead_composer";          // the only role whose change the model itself makes without tools (brief runs)
inline const std::string kLeadPlan =
    R"({"form":[{"type":"verse","weight":1},{"type":"chorus","weight":1}],"energy_shape":"arch","narrative":["Marker-5292 opens.","It rises."]})";
inline const std::string kReadable = R"({"commentary":"Checked the song. Marker-5292 été"})";
inline const std::string kUnreadable = "This is no answer. Marker-5292  été\nSecond line.";
inline const std::string kQuestion = "Which key do you want?";
inline const std::string kBadPlan = "MGL 1\nCOMPOSITION \"Bad\"\nNONSENSE\n";

inline std::string goodPlan() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}

inline ai::StructuredResponse says(const std::string& text) {
    ai::StructuredResponse r;
    r.text = text;
    r.stopReason = ai::StopReason::EndTurn;
    return r;
}
inline ai::StructuredResponse fails(const char* code, int http, ai::FailureKind kind = ai::FailureKind::ServerError) {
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
    std::atomic<int> pauseMs{0};  // the pause that the provider asks for before the next request
    std::string name() const override { return "mock-unstored"; }
    bool isMock() const override { return !paid_; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(paid_); }
    std::int64_t pauseBeforeNextMs() const override { return pauseMs; }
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

// The mock behind the budget layer: what is sent, or about to be sent, is booked in `count`.
struct Booked {
    std::shared_ptr<Mock> mock;
    ai::BudgetedProvider paid;
    Booked(std::shared_ptr<Mock> m, std::shared_ptr<ai::SpendCount> count) : mock(std::move(m)), paid(*mock, {}, {}) { paid.shareCount(std::move(count)); }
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
    std::vector<std::string> roles = {kChecker, kMaker};
    bool tools = false;
    bool fromBrief = false;  // the lead composer plans a song of 30 seconds from the brief; no other role
    QTemporaryDir consent;
    qt::ConsentStore allowed{consent.filePath("consent.ini")};
    std::shared_ptr<ai::SpendCount> count;  // set: every request goes through the budget layer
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
        flow()->setProviderSource([this] { return AiSongFlow::Connection{provider(planMock), {}, {}}; });
    }
    ~Studio() {
        for (const auto& m : {mock, planMock})
            if (m) m->released = true;  // never leave a request waiting on the mock
        w.reset();
    }
    std::shared_ptr<ai::ModelProvider> provider(const std::shared_ptr<Mock>& m) const {
        if (!count || !m) return m;
        auto b = std::make_shared<Booked>(m, count);
        return {b, &b->paid};
    }
    int booked() const { return count->totals().requestsSent; }  // with the requests that are running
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
        if (fromBrief) {
            p.roles = {kLead};
            p.durationSeconds = 30;
            run()->setConsent(&allowed, [](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
            run()->setProviderSupplier([m = mock]() -> ComposerSessionService::ProviderAccess { return {m, {}, {}}; });
            return run()->startFromBrief(p);
        }
        return run()->startFromPlanText(QString::fromUtf8(kSong), p, provider(mock));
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

inline QString titleOf(const char* role) { return QString::fromStdString(orch::findRoleProfile(role)->title); }
inline const QString kPaidQuestion = QStringLiteral("This answer was paid for and is only in this window. If you go on, it is lost.");
inline const QString kFreeQuestion = QStringLiteral("This answer is only in this window. If you go on, it is lost.");

#define SAYS(text, words) QVERIFY2((text).contains(words), qPrintable(text))
#define SAYS_NOT(text, words) QVERIFY2(!(text).contains(words), qPrintable(text))
#define SHOWS(box, words)                                         \
    do {                                                          \
        QVERIFY2((box).shown(), "no answer is shown in this tab"); \
        QCOMPARE((box).text(), std::string(words));               \
    } while (0)

// Copy and Save give the bytes as they came.
inline void copyAndSave(const Box& box, const QString& file, const std::string& words) {
    QGuiApplication::clipboard()->clear();
    box.press("aiVerbReplyCopy");
    QCOMPARE(QGuiApplication::clipboard()->text().toStdString(), words);
    box.w->setSavePathRunner([file](const QString&) { return file; });
    box.press("aiAnswerSave");
    QFile f(file);
    QVERIFY(f.open(QIODevice::ReadOnly));
    QCOMPARE(f.readAll().toStdString(), words);
}

// What "Show refused plan" shows (MG-5293).
struct Shown {
    bool button = false;
    QString intro, reasons, text;
};
// Presses "Show refused plan" as the person does.
inline Shown showRefused(Studio& s) {
    Shown v;
    auto* panel = s.w->findChild<AiSongFlowPanel*>();
    auto* button = panel ? panel->findChild<QPushButton*>(QStringLiteral("aiSongRefused")) : nullptr;
    v.button = button && !button->isHidden() && button->isEnabled();
    if (!v.button) return v;
    button->click();
    QCoreApplication::processEvents();
    auto* dialog = panel->findChild<QDialog*>(QStringLiteral("refusedPlanDialog"));
    if (!dialog || !dialog->isVisible()) return v;
    if (auto* l = dialog->findChild<QLabel*>(QStringLiteral("refusedPlanIntro"))) v.intro = l->text();
    v.reasons = dialog->findChild<QLabel*>(QStringLiteral("refusedPlanReasons"))->text();
    v.text = dialog->findChild<QPlainTextEdit*>(QStringLiteral("refusedPlanText"))->toPlainText();
    return v;
}

}  // namespace paid_answer
