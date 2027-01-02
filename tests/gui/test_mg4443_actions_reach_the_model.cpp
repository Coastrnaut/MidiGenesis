// MG-4443: Regenerate, Vary and Revise on a selection reach the connected model in the studio as the program starts it. main()
// names its thread as the window's thread (jobs::registerUiThread), and the studio's transport refuses a provider request on that
// thread (net.ui_thread). The other tests of these actions don't name it, or use a stand-in in place of the transport.
//   - actionsReachTheModel: the thread is named as in main(). The person connects a local model from the start screen, marks Bass
//     notes, opens each action and presses "Create candidate". The model gets one request each time and its answer waits in Approvals.
//   - sameWayWithoutTheThread (control): the same steps in a program that doesn't name the thread. It shows that the stand-in, the
//     answer and the steps are right.
//   - composeReachesTheModel (control): the thread is named, and Generate > Compose, which asks from a job, reaches the same model.
//   - oneRequestPerPress: three alternatives are three requests, each answer is stored before the next one, the window says which is
//     being made, its own controls are off, and the song can be edited meanwhile.
//   - namedModelIsAsked (MG-4844): after a change of the model the first press of Create sends nothing and names the new one.
//   - lockedBarsAreNotPaidFor (MG-4740): no request when the locks refuse every answer; the window names the lock.
//   - cancelStopsTheRest: a real click on Cancel ends the request under way; what was stored stays, nothing more is sent.
//   - oneActionAsks: a second action window can't ask meanwhile; the offline engine works there.
//   - composeWithAiKeepsItsRequest: "Compose with AI" uses the same connection. One waits for the other, and Cancel in one leaves the
//     other's request alone.
//   - closingTheWindowAsks, closingTheStudioAsks: Escape keeps the window; Stop ends the request, an answer that came while the question
//     was open is stored, and the window closes by itself.
//   - aSecondCloseAsksNothing: Close again while the request is being stopped: no second question.
//   - aCloseAfterCancelAsksNothing: Close after "Cancel request", before the request has ended: no question, the window closes by itself.
//   - standInClosesWithoutQuestion: a stand-in model isn't a paid one.
//   - unstoredAnswerKeepsItOpen: the song can't be written when the answer arrives: the window stays open and says so.
//   - noSendWithoutConsentOrNetwork: No at the consent question sends nothing; after the switch to Offline nothing more is sent.
//   - trackNamesAreWithheld: the request of each action holds "bass 2" in place of the track's name, and the answer's "bass 2" changes
//     that track.
// The model is a stand-in server on 127.0.0.1 behind the studio's real transport. No request can leave the computer.
#include "mg_test_main.h"
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPointer>
#include <QProgressBar>
#include <QRegularExpression>
#include <QPushButton>
#include <QScopeGuard>
#include <QSpinBox>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTimer>
#include <QtConcurrent>
#include <QtTest>
#include <atomic>
#include <functional>
#include <memory>
#include <thread>
#include <vector>

#include <qpa/qwindowsysteminterface.h>

#include "../core_standalone/session_mode_fixture.h"
#include "../support/studio_accounts.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "brief_panel.h"
#include "ai_song_flow.h"
#include "ai_verb_transport.h"
#include "composer_session.h"
#include "midigenesis/mgl/examples.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "document.h"
#include "panels.h"
#include "midigenesis/core/jobs.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/workspace/private_present.h"
#include "pianoroll_raster.h"  // LayeredRollWidget
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

namespace {

// The window's thread is named as main() does it, before the window is made, until the end of the test.
struct NamedWindowThread {
    NamedWindowThread() { jobs::registerUiThread(); }
    ~NamedWindowThread() { jobs::unregisterUiThread(); }
};

const char* const kModel = "test/stand-in-27b";
// What a local server says about its models: one is loaded.
QByteArray modelList() {
    return QByteArray(R"({"models":[{"type":"llm","publisher":"test","key":"MODEL","display_name":"Stand-in 27B",)"
                      R"("loaded_instances":[{"id":"MODEL","config":{"context_length":66048,"parallel":1}}],"max_context_length":262144,)"
                      R"("format":"gguf","capabilities":{"vision":false,"trained_for_tool_use":true}}]})")
        .replace("MODEL", kModel);
}
// A chat answer: one note of `pitch` is added to `track` in bar 5.
QByteArray answer(int pitch, const char* track = "Bass") {
    NotePatch p;
    p.add = {NoteAdd{track, pitch, 4 * mgtest::kModeBar + mgtest::kModeBar / 2, mgtest::kModeBar / 4, 90}};
    Json message = Json::object();
    message["role"] = Json("assistant");
    message["content"] = Json(roleResultDocument("stand-in answer", {}, p).dump());
    Json choice = Json::object();
    choice["index"] = Json(0);
    choice["message"] = message;
    choice["finish_reason"] = Json("stop");
    Json choices = Json::array();
    choices.push(choice);
    Json usage = Json::object();
    usage["prompt_tokens"] = Json(400);
    usage["completion_tokens"] = Json(60);
    Json j = Json::object();
    j["id"] = Json("stand-in-" + std::to_string(pitch));
    j["model"] = Json(kModel);
    j["choices"] = choices;
    j["usage"] = usage;
    return QByteArray::fromStdString(j.dump());
}

template <class T>
T* shown(QObject* root) {
    T* found = nullptr;
    for (int i = 0; i < 500 && !found; ++i) {
        for (auto* c : root->findChildren<T*>())
            if (c->isVisible()) found = c;
        if (!found) QTest::qWait(20);
    }
    return found;
}

// The studio with a new song whose Bass notes of bars 5 and 6 are marked, and the stand-in connected from the start screen.
struct Studio {
    mgtest::NoWayOut noWayOut;
    QTemporaryDir d;
    mgtest::MockHttpServer model;
    std::unique_ptr<MainWindow> w;
    ContextAiActions* acts = nullptr;
    MainWindow::Options o;
    int holdFrom = 1000;  // from this request on the model takes the request and doesn't answer
    Composition first = mgtest::modeSong();
    std::string marked = "Bass";  // the track whose notes are marked
    qt::AdapterBuilder standIn;  // set: this stand-in answers in place of the server

    void setOptions() {
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = d.filePath("song.mgworkspace");
        o.credentialStore = std::make_shared<mgtest::AccountStore>();
    }
    void open() {
        model.body = modelList();
        // Runs when a request comes in, before it is read.
        QObject::connect(&model.server, &QTcpServer::newConnection, &model, [this] { model.silent = asked() + 1 >= holdFrom; });
        setOptions();
        w = std::make_unique<MainWindow>(o);
        if (standIn) w->providerFactory().setAdapterBuilder(standIn);
        auto* connection = findStudioAiConnection(w.get());
        QVERIFY(connection);
        connection->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
        connection->setDetectPorts({int(model.port())});
        w->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        w->document()->setComposition(first, QStringLiteral("seed"));
        QString why;
        QVERIFY2(w->document()->flushAutosave(&why), qPrintable(why));

        StartScreenDialog* start = w->studioShell()->openStartScreen();
        QVERIFY(start);
        start->composeAiButton()->click();
        auto* offer = shown<LocalModelOfferDialog>(w.get());
        QVERIFY2(offer, "the local model is offered");
        offer->useButton()->click();
        QTRY_VERIFY_WITH_TIMEOUT(!start->isVisible(), 10000);
        QCOMPARE(w->studioShell()->onlineOffer().mode(), ai::OfferMode::Connected);

        markTheBass();
    }
    void markTheBass() {
        acts = w->findChild<ContextAiActions*>("contextAiActions");
        QVERIFY(acts);
        QVERIFY2(acts->providerAvailable(), "the actions offer the connected model");
        std::vector<StableId> bass;
        const auto snap = song().snapshot("main");
        QVERIFY(snap.ok());
        for (const auto& t : snap.value().envelope.score.tracks)
            if (t.name == marked)
                for (const auto& n : t.notes)
                    if (n.start >= 4 * mgtest::kModeBar && n.start < 6 * mgtest::kModeBar) bass.push_back(n.id);
        QVERIFY(!bass.empty());
        QVERIFY(w->studioShell()->selection().setNotes(bass));
    }
    ws::WorkspaceService& song() const { return *w->document()->workspaceService(); }
    int asked() const {  // requests for an answer; the lists of models are read with GET
        int n = 0;
        for (const QByteArray& r : model.requests) n += r.startsWith("POST ") ? 1 : 0;
        return n;
    }
    // The model answers the requests that it has held back.
    void answerHeld(const QByteArray& body) {
        for (QTcpSocket* s : model.server.findChildren<QTcpSocket*>())
            if (s->state() == QAbstractSocket::ConnectedState) {
                s->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: " + QByteArray::number(body.size()) +
                         "\r\nConnection: close\r\n\r\n" + body);
                s->disconnectFromHost();
            }
    }
    QString songFile() const { return QDir(o.workspaceDir).filePath(QString::fromUtf8(ws::kDatabaseFileName)); }
    int waiting() const {  // changes that wait in Approvals
        SessionService sessions(song().store());
        const auto inbox = buildApprovalInbox(song(), sessions);
        int n = 0;
        if (inbox.ok())
            for (const auto& i : inbox.value().items) n += i.kind == InboxItemKind::Patch ? 1 : 0;
        return n;
    }
    int stored() const {  // answers stored in the song, listed in Approvals or not yet
        auto read = song().store().read();
        if (!read.ok()) return -1;
        const auto events = read.value()->events(100000);
        int n = 0;
        if (events.ok())
            for (const auto& e : events.value()) n += e.kind == kCandidateStoredEvent ? 1 : 0;
        return n;
    }
    ContextActionDialog* action(ContextActionKind kind, int alternatives) const {
        ContextActionDialog* dlg = acts->openAction(w->studioShell()->layeredRoll(), kind, ContextTargetKind::Selection);
        if (!dlg) return nullptr;
        dlg->routeBox()->setCurrentIndex(1);  // Connected model
        if (dlg->countBox()->isEnabled()) dlg->countBox()->setValue(alternatives);
        dlg->wordsBox()->setPlainText(QStringLiteral("a busier bass"));
        return dlg;
    }
};

// What the person does while "Create candidate" waits for the model: each step when its condition holds, one after the other, also
// while a question is open. After 60 s, or when a step has failed, the wait is ended, so that the test fails instead of hanging.
class Meanwhile {
public:
    struct Step {
        std::function<bool()> when;
        std::function<void()> act;
    };
    Meanwhile(Studio& s, std::vector<Step> steps) : studio_(&s), steps_(std::move(steps)) {
        clock_.start();
        next();
    }
    bool done() const { return at_ == steps_.size() && !gaveUp_; }
    QString text() const { return QStringLiteral("step %1 of %2%3").arg(at_).arg(steps_.size()).arg(gaveUp_ ? QStringLiteral(", gave up") : QString()); }

private:
    void next() {
        QTimer::singleShot(10, &context_, [this] { next(); });  // first, so that it goes on under a question that a step opens
        if (gaveUp_ || clock_.elapsed() > 60000 || QTest::currentTestFailed()) {
            gaveUp_ = true;
            if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) box->reject();
            studio_->holdFrom = 1000;
            studio_->answerHeld(answer(39));
            return;
        }
        if (at_ == steps_.size() || !steps_[at_].when()) return;
        const auto act = steps_[at_++].act;
        act();
    }
    Studio* studio_;
    std::vector<Step> steps_;
    std::size_t at_ = 0;
    bool gaveUp_ = false;
    QElapsedTimer clock_;
    QObject context_;
};

QMessageBox* question() { return qobject_cast<QMessageBox*>(QApplication::activeModalWidget()); }
void press(QMessageBox* box, const QString& button) {
    for (QAbstractButton* b : box->buttons())
        if (b->text() == button) {
            b->click();
            return;
        }
    QFAIL(qPrintable("the question has no button " + button));
}
// Holds from `ms` after it was asked for the first time.
std::function<bool()> after(int ms) {
    auto since = std::make_shared<QElapsedTimer>();
    return [since, ms] {
        if (!since->isValid()) since->start();
        return since->elapsed() >= ms;
    };
}
// A click as the system sends it: it waits in the queue of keys and clicks until the program takes it.
void realClick(QWidget* w) {
    QWindow* window = w->window()->windowHandle();
    const QPointF at = w->mapTo(w->window(), w->rect().center());
    const QPointF onScreen = window->mapToGlobal(at);
    using Input = QWindowSystemInterface;
    Input::handleMouseEvent<Input::AsynchronousDelivery>(window, at, onScreen, Qt::LeftButton, Qt::LeftButton, QEvent::MouseButtonPress);
    Input::handleMouseEvent<Input::AsynchronousDelivery>(window, at, onScreen, Qt::NoButton, Qt::LeftButton, QEvent::MouseButtonRelease);
}
// The question of MG-4399.
void isTheQuestion(QMessageBox* box) {
    QVERIFY(box);
#ifndef Q_OS_MACOS  // a message box shows no title on macOS
    QCOMPARE(box->windowTitle(), QStringLiteral("The AI is still working"));
#endif
    QVERIFY2(box->text().startsWith(QStringLiteral("A paid request to the AI is still running.")), qPrintable(box->text()));
    QVERIFY(box->defaultButton());
    QCOMPARE(box->defaultButton()->text(), QStringLiteral("Keep the window open"));
}

// A stand-in in place of the transport. It works until it is cancelled.
class PatientStandIn : public ai::ModelProvider {
public:
    explicit PatientStandIn(std::shared_ptr<std::atomic<int>> asked) : asked_(std::move(asked)) {}
    std::string name() const override { return "scripted-local-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        ai::ProviderCapabilities c;
        c.kind = ai::ProviderKind::LocalCompatible;
        c.structuredOutput = c.systemPrompt = true;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++*asked_;
        for (int i = 0; i < 6000 && !cancelled_; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Cancelled, "provider.cancelled", "cancelled"));
    }
    void cancel() override { cancelled_ = true; }
    void resetCancel() override { cancelled_ = false; }

private:
    std::shared_ptr<std::atomic<int>> asked_;
    std::atomic<bool> cancelled_{false};
};

// Each action once, with one answer each. A red action doesn't hide the next ones.
void eachAction(Studio& s) {
    s.open();
    if (QTest::currentTestFailed()) return;
    int n = 0;
    QStringList faults;
    for (const ContextActionKind kind : {ContextActionKind::Regenerate, ContextActionKind::Vary, ContextActionKind::Revise}) {
        const QByteArray name = QByteArray::fromStdString(std::string(contextActionName(kind)));
        ++n;
        s.model.body = answer(40 + n);
        ContextActionDialog* dlg = s.action(kind, 1);
        QVERIFY(dlg);
        QVERIFY2(dlg->createButton()->isEnabled(), qPrintable(name + ": " + dlg->statusText()));
        const QString before = dlg->statusText();
        const int asked = s.asked(), waiting = s.waiting();
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        (void)QTest::qWaitFor([&] { return s.asked() == asked + 1 && s.waiting() == waiting + 1; }, dlg->statusText() == before ? 20000 : 2000);
        qInfo("mg4443 %s: %d request(s) at the model, %d change(s) in Approvals, the window says: %s", name.constData(), s.asked() - asked,
              s.waiting() - waiting, qPrintable(dlg->statusText()));
        if (s.asked() != asked + 1) faults << name + " did not reach the model: " + dlg->statusText();
        else if (s.waiting() != waiting + 1) faults << name + " stored nothing: " + dlg->statusText();
        else if (!s.model.lastBody().contains("a busier bass")) faults << name + ": the request doesn't hold the person's words";
        dlg->close();
    }
    QVERIFY2(faults.isEmpty(), qPrintable(faults.join(QStringLiteral("; "))));
}

}  // namespace

class TestMg4443ActionsReachTheModel : public QObject {
    Q_OBJECT
private slots:
    void actionsReachTheModel();
    void sameWayWithoutTheThread();
    void trackNamesAreWithheld();
    void composeReachesTheModel();
    void oneRequestPerPress();
    void lockedBarsAreNotPaidFor();
    void lockElsewhereSameBytesOfVary();
    void namedModelIsAsked();
    void modelsPanelRenamesTheRoute();
    void paidRouteIsNamed();
    void startGenerationAfterARestart();
    void switchedOffAsksNoMore();
    void lockWhileItWaitsForItsTurn();
    void cancelStopsTheRest();
    void oneActionAsks();
    void composeWithAiKeepsItsRequest();
    void closingTheWindowAsks();
    void closingTheStudioAsks();
    void aSecondCloseAsksNothing();
    void aCloseAfterCancelAsksNothing();
    void standInClosesWithoutQuestion_data();
    void standInClosesWithoutQuestion();
    void unstoredAnswerKeepsItOpen_data();
    void unstoredAnswerKeepsItOpen();
    void noSendWithoutConsentOrNetwork();
    void markedSongIsNeverSent();
    void pauseIsShown();
};

// MG-4822: the provider answered "too many requests" and named a pause. The next action waits for it, and its window says so; Cancel
// then sends nothing.
void TestMg4443ActionsReachTheModel::pauseIsShown() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    s.model.script = {{429, "Too Many Requests", R"({"error":{"message":"slow down","type":"rate_limit_error"}})", "retry-after: 40\r\n"}};
    s.model.body = answer(41);
    ContextActionDialog* dlg = s.action(ContextActionKind::Revise, 1);
    QVERIFY(dlg && dlg->createButton()->isEnabled());
    QVERIFY(!dlg->createCandidates());
    QCOMPARE(s.asked(), 1);
    dlg->close();

    dlg = s.action(ContextActionKind::Revise, 1);
    QVERIFY(dlg && dlg->createButton()->isEnabled());
    static const QRegularExpression waits(
        "^Waiting (40|[1-3]?\\d) s before asking the model: .+ after too many requests\\. This request has not been sent yet; Cancel now adds no cost\\.$");
    Meanwhile person(s, {{[&] { return waits.match(dlg->statusText()).hasMatch(); }, [&] {
        QCOMPARE(s.asked(), 1);
        realClick(dlg->findChild<QPushButton*>("contextActionCancel"));
    }}});
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QVERIFY2(person.done(), qPrintable(person.text() + ": " + dlg->statusText()));
    QCOMPARE(dlg->statusText(), QStringLiteral("Cancelled: nothing was sent, and no candidate was stored."));
    QTest::qWait(300);
    QCOMPARE(s.asked(), 1);
    QCOMPARE(s.waiting(), 0);
}

void TestMg4443ActionsReachTheModel::actionsReachTheModel() {
    NamedWindowThread asInMain;
    Studio s;
    eachAction(s);
}

void TestMg4443ActionsReachTheModel::sameWayWithoutTheThread() {
    QVERIFY(!jobs::onUiThread());
    Studio s;
    eachAction(s);
}

// "Share track names" is off, as the settings page has it from the start.
void TestMg4443ActionsReachTheModel::trackNamesAreWithheld() {
    NamedWindowThread asInMain;
    Studio s;
    s.marked = "Quibblewort Drone";
    Track second = s.first.tracks[0];
    second.id = s.first.allocateId();
    second.name = s.marked;
    for (Note& n : second.notes) n.id = s.first.allocateId();
    s.first.tracks.push_back(second);
    s.open();
    if (QTest::currentTestFailed()) return;
    int n = 0;
    QStringList faults;
    for (const ContextActionKind kind : {ContextActionKind::Regenerate, ContextActionKind::Vary, ContextActionKind::Revise}) {
        const QString name = QString::fromStdString(std::string(contextActionName(kind)));
        ++n;
        s.model.body = answer(40 + n, "bass 2");
        ContextActionDialog* dlg = s.action(kind, 1);
        QVERIFY(dlg);
        dlg->wordsBox()->setPlainText(QStringLiteral("a busier Quibblewort Drone"));
        QVERIFY2(dlg->createButton()->isEnabled(), qPrintable(name + ": " + dlg->statusText()));
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        (void)QTest::qWaitFor([&] { return s.asked() == n && s.waiting() == n; }, 2000);
        QCOMPARE(s.asked(), n);
        const QByteArray sent = s.model.requests.back();
        if (sent.toLower().contains("quibblewort")) faults << name + ": the request holds the track's name";
        if (!sent.contains("a busier bass 2")) faults << name + ": the request doesn't hold \"bass 2\"";
        if (s.waiting() != n) faults << name + " stored nothing: " + dlg->statusText();
        dlg->close();
    }
    SessionService sessions(s.song().store());
    const auto inbox = buildApprovalInbox(s.song(), sessions);
    QVERIFY(inbox.ok());
    for (const auto& i : inbox.value().items)
        if (i.kind == InboxItemKind::Patch && i.tracks != std::vector<std::string>{s.marked})
            faults << QStringLiteral("a change is on ") + (i.tracks.empty() ? QStringLiteral("no track") : QString::fromStdString(i.tracks.front()));
    QVERIFY2(faults.isEmpty(), qPrintable(faults.join(QStringLiteral("; "))));
}

void TestMg4443ActionsReachTheModel::composeReachesTheModel() {
    NamedWindowThread asInMain;
    QVERIFY(jobs::onUiThread());
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    s.model.body = answer(45);  // no plan: the studio's own planner makes the song; only the request counts here
    CompositionWizard dialog;
    s.w->configureWizard(dialog);
    dialog.promptEdit()->setPlainText(QStringLiteral("synthwave at 100 bpm in E minor, 1 minute"));
    dialog.applyPrompt();
    QVERIFY2(dialog.llmCheck()->isEnabled(), qPrintable(dialog.llmCheck()->toolTip()));
    dialog.llmCheck()->setChecked(true);
    const int job = s.w->composeFromWizard(dialog);
    QVERIFY2(job > 0, qPrintable(s.w->statusText()));
    QVERIFY(s.w->jobs()->waitFor(job, 120000));
    qInfo("mg4443 compose: %d request(s) at the model, the job ended as %s", s.asked(), qPrintable(s.w->jobs()->state(job)));
    QVERIFY2(s.asked() >= 1, "Compose reaches the model with the window's thread named");
    QTest::qWait(200);  // what follows the job runs on the window's thread
}

void TestMg4443ActionsReachTheModel::oneRequestPerPress() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    s.model.bodies = {answer(41)};
    s.model.body = answer(43);
    s.holdFrom = 2;
    ContextActionDialog* dlg = s.action(ContextActionKind::Vary, 3);
    QVERIFY(dlg && dlg->createButton()->isEnabled());
    auto* row = dlg->findChild<QPushButton*>("contextActionCancel");
    QVERIFY(row && !row->isVisible());
    Meanwhile person(s, {{[&] { return s.asked() == 2; }, [&] {
        QCOMPARE(s.stored(), 1);  // before the second is asked for; Approvals lists it when the action has ended
        QVERIFY2(dlg->statusText().contains(QStringLiteral("alternative 2 of 3")), qPrintable(dlg->statusText()));
        QVERIFY(row->isVisible() && row->isEnabled());
        QCOMPARE(dlg->findChild<QProgressBar*>("contextActionProgress")->value(), 1);
        QVERIFY(dlg->findChild<QLabel*>("contextActionElapsed")->text().contains(QLatin1Char(':')));
        QVERIFY(!dlg->countBox()->isEnabled() && !dlg->routeBox()->isEnabled() && !dlg->wordsBox()->isEnabled());
        QVERIFY(!dlg->createButton()->isEnabled());
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);  // the person presses again
        QVERIFY(!dlg->createCandidates());
        QVERIFY2(s.w->document()->apply(QStringLiteral("title"), [](Composition& c) {
            c.title = "Edited meanwhile";
            return okStatus();
        }), "the song can be edited while the model works");
        s.holdFrom = 1000;
        s.answerHeld(answer(42));
    }}});
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QVERIFY2(person.done(), qPrintable(person.text()));
    QTest::qWait(300);
    QCOMPARE(s.asked(), 3);
    QVERIFY2(s.waiting() == 3, qPrintable(dlg->statusText()));
    QVERIFY(!row->isVisible() && dlg->countBox()->isEnabled() && !dlg->requestRuns());
}

// MG-4844: the window is open while the person connects another model. `told`: the studio hears of the change; otherwise only the settings
// file holds it, as after a change in a second window.
void TestMg4443ActionsReachTheModel::namedModelIsAsked() {
    NamedWindowThread asInMain;
    const QString other = QStringLiteral("test/other-27b");
    for (const bool told : {true, false}) {
        Studio s;
        s.open();
        if (QTest::currentTestFailed()) return;
        s.model.body = answer(41);
        int questions = 0;
        s.w->setConsentPrompter([&](const qt::ConsentRequest&) {
            ++questions;
            return qt::ConsentScope::Session;
        });
        ContextActionDialog* dlg = s.action(ContextActionKind::Vary, 1);
        QVERIFY(dlg && dlg->createButton()->isEnabled());
        QVERIFY(dlg->routeBox()->currentText().contains(QString::fromLatin1(kModel)));
        {
            QSettings ini(s.o.settingsFile, QSettings::IniFormat);
            qt::ProviderSettings p = qt::loadProviderSettings(ini);
            p.localModel = other;
            qt::saveProviderSettings(ini, p);
        }
        if (told) findStudioAiConnection(s.w.get())->configurationChanged();
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        qInfo("%s", qPrintable(dlg->statusText()));
        QCOMPARE(s.asked(), 0);
        QCOMPARE(questions, 0);
        QCOMPARE(s.stored(), 0);
        QVERIFY2(dlg->statusText().contains("Nothing was sent") && dlg->statusText().contains(QString::fromLatin1(kModel)) &&
                     dlg->statusText().contains("Press Create candidate again to ask " + other), qPrintable(dlg->statusText()));
        QVERIFY2(dlg->routeBox()->currentText().contains(other), qPrintable(dlg->routeBox()->currentText()));
        QVERIFY(dlg->previewText().contains(other));
        SessionService sessions(s.song().store());
        ContextActionService actions(s.song(), sessions);
        const auto refused = actions.list();
        QVERIFY(refused.ok());
        QCOMPARE(refused.value().size(), std::size_t(told ? 0 : 1));
        if (!told) {  // the connection itself refused: the action had been recorded for the old model
            const auto& r = refused.value().front();
            QCOMPARE(r.requests, std::int64_t(0));
            QCOMPARE(QString::fromStdString(r.code), QStringLiteral("ctx.model_changed"));
            const QString why = QString::fromStdString(r.stateText());
            QVERIFY2(why.contains(QString::fromLatin1(kModel)) && why.contains(other), qPrintable(why));
        }
        // The second press asks the model that the window names now, and the record names it. A double click doesn't reach it.
        QVERIFY(!dlg->createButton()->isEnabled());
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        QCOMPARE(s.asked(), 0);
        QTRY_VERIFY_WITH_TIMEOUT(dlg->createButton()->isEnabled(), 5000);
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        QTRY_COMPARE_WITH_TIMEOUT(s.asked(), 1, 20000);
        QVERIFY(s.model.lastBody().contains(other.toUtf8()));
        const auto all = actions.list();
        QVERIFY(all.ok());
        QCOMPARE(all.value().size(), std::size_t(told ? 1 : 2));
        int named = 0;
        for (const auto& a : all.value()) named += QString::fromStdString(a.model) == other && a.requests == 1 ? 1 : 0;
        QCOMPARE(named, 1);
        dlg->close();
    }
}

// MG-4844: the Models panel tells the windows of every change. The window that is open refuses without a stored action, one that is
// opened afterwards names the new model at once, and after AI was switched off and on again the window goes on.
void TestMg4443ActionsReachTheModel::modelsPanelRenamesTheRoute() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    const QString first = QString::fromLatin1(kModel), other = QStringLiteral("test/other-27b");
    const auto stored = [&s] {
        SessionService sessions(s.song().store());
        ContextActionService actions(s.song(), sessions);
        const auto all = actions.list();
        return all.ok() ? int(all.value().size()) : -1;
    };
    ContextActionDialog* dlg = s.action(ContextActionKind::Vary, 1);
    QVERIFY(dlg && dlg->createButton()->isEnabled());
    QCOMPARE(dlg->routeBox()->currentText(), "Goes to: LM Studio on this computer, " + first);
    auto* note = dlg->findChild<QLabel*>(QStringLiteral("contextActionRouteNote"));
    QVERIFY(note && note->text().isEmpty());

    QVERIFY(s.w->models()->setProviderModel(other));
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    qInfo("%s", qPrintable(dlg->statusText()));
    QCOMPARE(s.asked(), 0);
    QCOMPARE(stored(), 0);
    QVERIFY2(dlg->statusText().contains("It was " + first + "; now it is " + other), qPrintable(dlg->statusText()));

    s.w->models()->setProvider(qt::ProviderChoice::Offline);
    QTRY_VERIFY_WITH_TIMEOUT(dlg->createButton()->isEnabled(), 5000);
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    qInfo("%s", qPrintable(dlg->statusText()));
    QCOMPARE(s.asked(), 0);
    QCOMPARE(stored(), 0);
    QVERIFY2(dlg->statusText().contains("Nothing was sent.") && dlg->statusText().contains("press Preview again"), qPrintable(dlg->statusText()));
    QVERIFY(!dlg->createButton()->isEnabled());

    s.w->models()->setProvider(qt::ProviderChoice::LocalCompatible);
    QVERIFY(s.w->models()->setProviderModel(first));
    auto* again = dlg->findChild<QPushButton*>(QStringLiteral("contextActionRefresh"));
    QVERIFY(again);
    QTest::mouseClick(again, Qt::LeftButton);
    QVERIFY2(dlg->createButton()->isEnabled(), qPrintable(dlg->statusText()));
    QCOMPARE(dlg->routeBox()->currentText(), "Goes to: LM Studio on this computer, " + first);
    dlg->close();

    // Claude Code is chosen for the AI verbs: this window says that it isn't used here.
    setVerbRoute("cli", VerbRoute{[] { return true; }, {}, {}});
    const auto clear = qScopeGuard([] { clearVerbRoute("cli"); });
    QVERIFY(s.w->models()->setProviderModel(other));
    dlg = s.action(ContextActionKind::Vary, 1);
    QVERIFY(dlg);
    QCOMPARE(dlg->routeBox()->currentText(), "Goes to: LM Studio on this computer, " + other);
    note = dlg->findChild<QLabel*>(QStringLiteral("contextActionRouteNote"));
    QVERIFY(note && note->isVisibleTo(dlg));
    QCOMPARE(note->text(), QStringLiteral("Claude Code isn't used for this action."));
    QCOMPARE(s.asked(), 0);
    dlg->close();
}

// MG-4844: the studio's own words for the Claude API, in the action window and beside the approval of a plan. Nothing is sent.
void TestMg4443ActionsReachTheModel::paidRouteIsNamed() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    StudioAiConnection* connection = findStudioAiConnection(s.w.get());
    const auto here = connection->namedNow();
    QVERIFY(!here.key.isEmpty());
    QCOMPARE(here.goesTo, QStringLiteral("Goes to: LM Studio on this computer, ") + QString::fromLatin1(kModel));

    QVERIFY(s.o.credentialStore->write(QString::fromLatin1(qt::kClaudeCredentialTarget), mgtest::keyOf(mgtest::kStored)).ok());
    const QString claude = QString::fromLatin1(mgtest::kStudioModel);
    {
        QSettings ini(s.o.settingsFile, QSettings::IniFormat);
        qt::NetworkSettings n;
        n.mode = qt::NetworkMode::ApprovedRemote;
        n.allowlist.push_back({QStringLiteral("api.anthropic.com"), 443, QStringLiteral("Anthropic API"), true});
        qt::saveNetworkSettings(ini, n);
        qt::StudioProviderPrefs prices = qt::loadStudioProviderPrefs(ini);
        prices.priceModel = claude;
        prices.inputPerMTok = 10.0;
        prices.outputPerMTok = 50.0;
        prices.cacheWritePerMTok = 12.5;
        prices.cacheReadPerMTok = 1.0;
        prices.budgetMaxCost = 5.0;
        qt::saveStudioProviderPrefs(ini, prices);
        qt::ProviderSettings p = qt::loadProviderSettings(ini);
        p.provider = qt::ProviderChoice::Claude;
        p.claudeModel = claude;
        qt::saveProviderSettings(ini, p);
    }
    connection->configurationChanged();
    const auto paid = connection->namedNow();
    QVERIFY2(paid.unavailable.isEmpty(), qPrintable(paid.unavailable));
    QCOMPARE(paid.goesTo, "Goes to: Claude API, " + claude + " (paid)");
    QVERIFY(paid.key != here.key);
    ContextActionDialog* dlg = s.action(ContextActionKind::Vary, 1);
    QVERIFY(dlg);
    QCOMPARE(dlg->routeBox()->currentText(), "Goes to: Claude API, " + claude + " (paid). Account: " + ModelManager::storedKeyName() + ".");
    dlg->close();

    // A compatible model on another host can cost money too.
    {
        QSettings ini(s.o.settingsFile, QSettings::IniFormat);
        qt::NetworkSettings n;
        n.mode = qt::NetworkMode::ApprovedRemote;
        n.allowlist.push_back({QStringLiteral("models.example.test"), 443, QStringLiteral("Hosted models"), true});
        qt::saveNetworkSettings(ini, n);
        qt::ProviderSettings p = qt::loadProviderSettings(ini);
        p.provider = qt::ProviderChoice::LocalCompatible;
        p.localEndpoint = QStringLiteral("https://models.example.test/v1");
        p.localModel = QStringLiteral("hosted-model");
        qt::saveProviderSettings(ini, p);
    }
    connection->configurationChanged();
    const QString hosted = QStringLiteral("Goes to: models.example.test, hosted-model (may be charged)");
    const auto other = connection->namedNow();
    QVERIFY2(other.unavailable.isEmpty(), qPrintable(other.unavailable));
    QCOMPARE(other.goesTo, hosted);
    dlg = s.action(ContextActionKind::Vary, 1);
    QVERIFY(dlg);
    QCOMPARE(dlg->routeBox()->currentText(), hosted);
    dlg->close();

    s.w->models()->setProvider(qt::ProviderChoice::Offline);
    const auto none = connection->namedNow();
    QVERIFY(none.key.isEmpty() && !none.unavailable.isEmpty());
    QCOMPARE(s.asked(), 0);
}

// MG-4844 amendment 001, the case as it was found: a plan is approved with a model on this computer and its generation doesn't start. The
// Claude API is chosen and always allowed, and the studio is started again. No question comes then, so the page itself names the new AI
// before the press, and a change after that sends nothing.
void TestMg4443ActionsReachTheModel::startGenerationAfterARestart() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    ai::StructuredResponse plan;
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") plan.text = e.text;
    plan.stopReason = ai::StopReason::EndTurn;
    const auto standIn = std::make_shared<ai::ScriptedModelProvider>("scripted-flow-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{plan});
    const auto page = [&s] { return s.w->findChild<AiSongFlowPanel*>(); };
    const auto line = [&page] { return page()->findChild<QLabel*>(QStringLiteral("aiSongRolesGoTo"))->text(); };
    AiSongFlow* flow = s.w->studioShell()->aiSongFlow();
    flow->setProviderSource([standIn] { return AiSongFlow::Connection{standIn, {}, {}}; });
    s.w->composeWithAi();
    composer::SongBrief brief;
    brief.prompt = "A warm evening song.";
    flow->setBriefSource([brief] { return brief; });
    QVERIFY2(flow->askForPlan(), qPrintable(flow->statusText()));
    flow->waitForIdle();
    QTRY_COMPARE(flow->step(), composer::AiFlowStep::Review);
    const QString first = "LM Studio on this computer, " + QString::fromLatin1(kModel);
    QCOMPARE(line(), "Goes to: " + first + ". The roles send up to 32 requests.");
    s.w->document()->saveTracker()->failed(Error{"ws.store.io", "planted save failure"});
    QVERIFY(!flow->approvePlan());
    s.w->document()->saveTracker()->clearFailure();
    QVERIFY2(flow->canStartGeneration(), qPrintable(flow->statusText()));

    QVERIFY(s.o.credentialStore->write(QString::fromLatin1(qt::kClaudeCredentialTarget), mgtest::keyOf(mgtest::kStored)).ok());
    const auto choose = [&s](const QString& model) {
        QSettings ini(s.o.settingsFile, QSettings::IniFormat);
        qt::NetworkSettings n;
        n.mode = qt::NetworkMode::ApprovedRemote;
        n.allowlist.push_back({QStringLiteral("api.anthropic.com"), 443, QStringLiteral("Anthropic API"), true});
        qt::saveNetworkSettings(ini, n);
        qt::StudioProviderPrefs prices = qt::loadStudioProviderPrefs(ini);
        prices.priceModel = model;
        prices.inputPerMTok = 10.0;
        prices.outputPerMTok = 50.0;
        prices.cacheWritePerMTok = 12.5;
        prices.cacheReadPerMTok = 1.0;
        prices.budgetMaxCost = 5.0;
        qt::saveStudioProviderPrefs(ini, prices);
        qt::ProviderSettings p = qt::loadProviderSettings(ini);
        p.provider = qt::ProviderChoice::Claude;
        p.claudeModel = model;
        qt::saveProviderSettings(ini, p);
        s.w->consentStore().grant(qt::consentRequestFor(p), qt::ConsentScope::Persistent);  // "Always allow"
        return s.w->consentStore().grantFor(qt::consentRequestFor(p)) == qt::ConsentScope::Persistent;
    };
    const QString claude = QString::fromLatin1(mgtest::kStudioModel);
    QVERIFY(choose(claude));

    s.w.reset();  // the restart
    s.w = std::make_unique<MainWindow>(s.o);
    int questions = 0;
    s.w->setConsentPrompter([&questions](const qt::ConsentRequest&) { return ++questions, qt::ConsentScope::None; });
    s.w->show();
    QVERIFY(QTest::qWaitForWindowExposed(s.w.get()));
    flow = s.w->studioShell()->aiSongFlow();
    s.w->composeWithAi();
    QTRY_VERIFY2(flow->canStartGeneration(), qPrintable(flow->statusText()));
    QCOMPARE(line(), "Goes to: Claude API, " + claude + " (paid). The roles send up to 32 requests. Account: " + ModelManager::storedKeyName() + ". The plan was approved with " + first + ".");

    QVERIFY(choose(QStringLiteral("claude-other-model")));
    QVERIFY(!page()->triggerPrimary());  // the studio's own connection stands behind the button here
    QVERIFY2(flow->statusText().startsWith("Nothing was started or sent: "), qPrintable(flow->statusText()));
    QVERIFY2(line().startsWith("Goes to: Claude API, claude-other-model (paid)."), qPrintable(line()));
    QCOMPARE(questions, 0);
    QCOMPARE(s.asked(), 0);
    QVERIFY(flow->canStartGeneration() && !s.w->composerSession()->service()->isRunning());
}

// MG-4844: AI is switched off while the first of three alternatives is asked. Its answer is stored and the other two are not asked.
// An action whose request failed is not announced as one with candidates.
void TestMg4443ActionsReachTheModel::switchedOffAsksNoMore() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    s.model.body = QByteArray("{}");
    ContextActionDialog* dlg = s.action(ContextActionKind::Vary, 1);
    QVERIFY(dlg);
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QCOMPARE(s.asked(), 1);
    QCOMPARE(s.waiting(), 0);
    qInfo("%s", qPrintable(s.acts->statusText()));
    QVERIFY2(!s.acts->statusText().contains("wait in Approvals"), qPrintable(s.acts->statusText()));
    dlg->close();

    s.holdFrom = 2;
    dlg = s.action(ContextActionKind::Vary, 3);
    QVERIFY(dlg);
    {
        Meanwhile person(s, {{[&] { return s.asked() == 2; }, [&] { s.w->models()->setProvider(qt::ProviderChoice::Offline); }},
                             {after(200), [&] { s.answerHeld(answer(41)); }}});
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        QVERIFY2(person.done(), qPrintable(person.text()));
    }
    QTest::qWait(300);
    QCOMPARE(s.asked(), 2);
    QCOMPARE(s.waiting(), 1);
    QVERIFY2(dlg->statusText().contains("1 of 3 alternatives stored") && dlg->statusText().contains("AI was switched off"), qPrintable(dlg->statusText()));
    dlg->close();
}

// MG-4740: bars 5 and 6 lie in the verse. A locked verse refuses every answer, so nothing is sent, whenever the person locks it; a locked
// chorus is not in the way.
void TestMg4443ActionsReachTheModel::lockedBarsAreNotPaidFor() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    s.model.body = answer(41);
    const auto lock = [&](std::size_t section, bool on) {
        return s.w->document()->apply(QStringLiteral("lock"), [&](Composition& c) {
            c.sections[section].locked = on;
            return okStatus();
        });
    };
    const auto named = [](const ContextActionDialog* dlg) {
        qInfo("%s", qPrintable(dlg->statusText()));
        return dlg->statusText().contains("section 'verse' (bars 5-12)") && dlg->statusText().contains("Unlock it and ask again");
    };
    for (const ContextActionKind kind : {ContextActionKind::Regenerate, ContextActionKind::Vary, ContextActionKind::Revise}) {
        QVERIFY(lock(1, true));  // before the preview
        ContextActionDialog* dlg = s.action(kind, 1);
        QVERIFY(dlg);
        QVERIFY(!dlg->createButton()->isEnabled());
        QVERIFY2(named(dlg), qPrintable(dlg->statusText()));
        dlg->close();
        QVERIFY(lock(1, false));
        dlg = s.action(kind, 1);  // after the preview
        QVERIFY2(dlg && dlg->createButton()->isEnabled(), qPrintable(dlg ? dlg->statusText() : QString()));
        QVERIFY(lock(1, true));
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        QVERIFY2(named(dlg), qPrintable(dlg->statusText()));
        dlg->close();
        QVERIFY(lock(1, false));
    }
    QCOMPARE(s.asked(), 0);
    QCOMPARE(s.stored(), 0);

    QVERIFY(lock(2, true));
    ContextActionDialog* dlg = s.action(ContextActionKind::Vary, 1);
    QVERIFY(dlg && dlg->createButton()->isEnabled());
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QTRY_COMPARE_WITH_TIMEOUT(s.waiting(), 1, 20000);
    QCOMPARE(s.asked(), 1);
    dlg->close();

    // While the second of three alternatives is under way: its answer is judged as before, and the third is not asked for.
    s.model.bodies = {answer(42)};
    s.holdFrom = 3;
    dlg = s.action(ContextActionKind::Vary, 3);
    QVERIFY(dlg && dlg->createButton()->isEnabled());
    Meanwhile person(s, {{[&] { return s.asked() == 3; }, [&] {
        QVERIFY(lock(1, true));
        s.holdFrom = 1000;
        s.answerHeld(answer(43));
    }}});
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QVERIFY2(person.done(), qPrintable(person.text()));
    QTest::qWait(300);
    QCOMPARE(s.asked(), 3);
    QVERIFY(s.stored() >= 2);  // the first alternative of this action is kept
    qInfo("%s", qPrintable(dlg->statusText()));
}

// MG-4740 SC-002: a lock outside the reach changes no byte of Vary's request.
void TestMg4443ActionsReachTheModel::lockElsewhereSameBytesOfVary() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    s.model.body = answer(41);
    QByteArray body[2];
    for (const bool locked : {false, true}) {
        QVERIFY(s.w->document()->apply(QStringLiteral("lock"), [&](Composition& c) {
            c.sections[2].locked = locked;  // the chorus; the marked notes lie in the verse
            return okStatus();
        }) || !locked);
        const int asked = s.asked();
        ContextActionDialog* dlg = s.action(ContextActionKind::Vary, 1);
        QVERIFY(dlg);
        dlg->findChild<QSpinBox*>(QStringLiteral("contextActionSeed"))->setValue(7);  // the dialog offers one from the clock
        QVERIFY(dlg->createButton()->isEnabled());
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        QTRY_COMPARE_WITH_TIMEOUT(s.waiting(), locked ? 2 : 1, 20000);
        QCOMPARE(s.asked(), asked + 1);
        const QByteArray& raw = s.model.requests.back();
        body[locked] = raw.mid(raw.indexOf("\r\n\r\n") + 4);
        dlg->close();
    }
    QVERIFY(body[0].contains("a busier bass"));
    qsizetype at = 0;
    while (at < std::min(body[0].size(), body[1].size()) && body[0][at] == body[1][at]) ++at;
    QVERIFY2(body[1] == body[0], (body[0].mid(std::max<qsizetype>(0, at - 80), 160) + "\n   with the lock: " + body[1].mid(std::max<qsizetype>(0, at - 80), 160)).constData());
}

// MG-4740: another request has the connection. The lock is set while this one waits, and is asked for when its turn comes.
void TestMg4443ActionsReachTheModel::lockWhileItWaitsForItsTurn() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    const auto lock = [&](bool on) {
        return s.w->document()->apply(QStringLiteral("lock"), [&](Composition& c) {
            c.sections[1].locked = on;
            return okStatus();
        });
    };
    const auto song = findStudioAiConnection(s.w.get())->songConnection();
    QVERIFY2(song.provider, qPrintable(song.unavailable));
    ai::StructuredRequest req;
    req.model = song.model.toStdString();
    req.turns.push_back(ai::ChatTurn{"user", "a plan", {}, {}});
    req.maxTokens = 500;
    req.content = ai::SongContent::noSong();
    int asked = 0;
    for (const ContextActionKind kind : {ContextActionKind::Vary, ContextActionKind::Regenerate, ContextActionKind::Revise}) {
        s.holdFrom = ++asked;
        const auto other = QtConcurrent::run([p = song.provider, req] { return p->send(req); });
        QTRY_COMPARE_WITH_TIMEOUT(s.asked(), asked, 20000);
        ContextActionDialog* dlg = s.action(kind, 1);
        QVERIFY(dlg && dlg->createButton()->isEnabled());
        Meanwhile person(s, {{[&] { return dlg->requestRuns(); }, [] {}}, {after(500), [&] {
            QVERIFY(lock(true));
            s.holdFrom = 1000;
            s.answerHeld(answer(41));
        }}});
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        QVERIFY2(person.done(), qPrintable(person.text()));
        QVERIFY(QTest::qWaitFor([&] { return other.isFinished(); }, 20000));
        QTest::qWait(200);
        QCOMPARE(s.asked(), asked);
        QCOMPARE(s.stored(), 0);
        qInfo("%s", qPrintable(dlg->statusText()));
        QVERIFY2(dlg->statusText().contains("section 'verse' (bars 5-12)") && dlg->statusText().contains("Unlock it and ask again"), qPrintable(dlg->statusText()));
        dlg->close();
        QVERIFY(lock(false));
    }

    // The other way round: an action asks, and the plan of the AI song page waits.
    QVERIFY(s.w->composeWithAi());
    AiSongFlow* flow = s.w->studioShell()->aiSongFlow();
    composer::SongBrief brief;
    brief.prompt = "A calm piece for piano and bass in A minor.";
    s.w->findChild<BriefPanel*>()->setBrief(brief);
    s.holdFrom = ++asked;
    ContextActionDialog* dlg = s.action(ContextActionKind::Vary, 1);
    QVERIFY(dlg && dlg->createButton()->isEnabled());
    Meanwhile person(s, {{[&] { return s.asked() == asked; }, [&] { QVERIFY2(flow->askForPlan(), qPrintable(flow->statusText())); }},
                         {after(500), [&] {
                              QVERIFY(lock(true));
                              s.holdFrom = 1000;
                              s.answerHeld(answer(42));
                          }}});
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QVERIFY2(person.done(), qPrintable(person.text()));
    flow->waitForIdle();
    QCOMPARE(s.asked(), asked);
    qInfo("%s", qPrintable(flow->statusText()));
    QVERIFY2(flow->statusText().startsWith("Not asked:") && flow->statusText().contains("Unlock it and ask again"), qPrintable(flow->statusText()));
}

void TestMg4443ActionsReachTheModel::cancelStopsTheRest() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    s.model.body = answer(41);
    s.holdFrom = 2;
    ContextActionDialog* dlg = s.action(ContextActionKind::Vary, 3);
    QVERIFY(dlg);
    const auto cancel = [&] { realClick(dlg->findChild<QPushButton*>("contextActionCancel")); };
    {
        Meanwhile person(s, {{[&] { return s.asked() == 2; }, cancel}});
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        QVERIFY2(person.done(), qPrintable(person.text()));
    }
    QTest::qWait(300);
    QCOMPARE(s.asked(), 2);
    QCOMPARE(s.waiting(), 1);
    QVERIFY2(dlg->statusText().contains(QStringLiteral("1 of 3 alternatives stored")) &&
                 dlg->statusText().contains(QStringLiteral("You cancelled the rest after 2 request(s)")), qPrintable(dlg->statusText()));
    QVERIFY(dlg->isVisible());

    // Cancelled before any answer; then the same window can ask again.
    dlg = s.action(ContextActionKind::Revise, 1);
    QVERIFY(dlg);
    s.holdFrom = 3;
    {
        Meanwhile person(s, {{[&] { return s.asked() == 3; }, cancel}});
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        QVERIFY2(person.done(), qPrintable(person.text()));
    }
    QCOMPARE(s.waiting(), 1);
    QVERIFY2(dlg->statusText().contains(QStringLiteral("Cancelled after 1 request(s): no candidate was stored")), qPrintable(dlg->statusText()));
    s.holdFrom = 1000;
    s.model.body = answer(44);
    QVERIFY(dlg->refreshPreview() && dlg->createButton()->isEnabled());
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QCOMPARE(s.asked(), 4);
    QVERIFY2(s.waiting() == 2, qPrintable(dlg->statusText()));
}

void TestMg4443ActionsReachTheModel::oneActionAsks() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    s.holdFrom = 1;
    ContextActionDialog* first = s.action(ContextActionKind::Vary, 1);
    ContextActionDialog* second = s.action(ContextActionKind::Revise, 1);
    QVERIFY(first && second && first != second);
    Meanwhile person(s, {{[&] { return s.asked() == 1; }, [&] {
        QTest::mouseClick(second->createButton(), Qt::LeftButton);
        QVERIFY2(second->statusText().contains(QStringLiteral("another AI action is asking the model")), qPrintable(second->statusText()));
        QCOMPARE(s.asked(), 1);
        second->routeBox()->setCurrentIndex(0);  // the offline engine asks no model
        QVERIFY2(second->createCandidates(), qPrintable(second->statusText()));
        s.answerHeld(answer(41));
    }}});
    QTest::mouseClick(first->createButton(), Qt::LeftButton);
    QVERIFY2(person.done(), qPrintable(person.text()));
    QCOMPARE(s.asked(), 1);
    QVERIFY2(s.waiting() == 2, qPrintable(first->statusText()));
}

void TestMg4443ActionsReachTheModel::composeWithAiKeepsItsRequest() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    // The request of "Compose with AI", as its flow sends it: from a worker, through the connection that the window gives it.
    const auto song = findStudioAiConnection(s.w.get())->songConnection();
    QVERIFY2(song.provider, qPrintable(song.unavailable));
    ai::StructuredRequest req;
    req.model = song.model.toStdString();
    req.turns.push_back(ai::ChatTurn{"user", "a plan", {}, {}});
    req.maxTokens = 500;
    req.content = ai::SongContent::noSong();
    const auto ask = [&] { return QtConcurrent::run([p = song.provider, req] { return p->send(req); }); };

    // It runs, and an action is cancelled while it waits for its turn.
    s.holdFrom = 1;
    QFuture<ai::StructuredResponse> plan = ask();
    QTRY_COMPARE_WITH_TIMEOUT(s.asked(), 1, 20000);
    ContextActionDialog* dlg = s.action(ContextActionKind::Revise, 1);
    QVERIFY(dlg);
    {
        Meanwhile person(s, {{[&] { return dlg->requestRuns(); }, [] {}}, {after(500), [&] {
            QCOMPARE(s.asked(), 1);
            dlg->findChild<QPushButton*>("contextActionCancel")->click();
        }}});
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        QVERIFY2(person.done(), qPrintable(person.text()));
    }
    QVERIFY2(dlg->statusText().contains(QStringLiteral("Cancelled: nothing was sent")), qPrintable(dlg->statusText()));
    QTest::qWait(300);
    QVERIFY2(!plan.isFinished(), "Cancel in the action ended the request of Compose with AI");
    s.answerHeld(answer(41));
    QVERIFY(QTest::qWaitFor([&] { return plan.isFinished(); }, 20000));
    QVERIFY2(plan.result().ok, plan.result().failure.message.c_str());

    // The other way round: the action asks, and the plan's request is cancelled while it waits.
    s.holdFrom = 2;
    QVERIFY(dlg->refreshPreview());
    {
        Meanwhile person(s, {{[&] { return s.asked() == 2; }, [&] { plan = ask(); }},
                             {after(500), [&] { song.provider->cancel(); }},
                             {[&] { return plan.isFinished(); }, [&] {
                                 QVERIFY(!plan.result().ok && ai::failedBeforeSending(plan.result().failure));
                                 QVERIFY(dlg->requestRuns());
                                 s.answerHeld(answer(42));
                             }}});
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        QVERIFY2(person.done(), qPrintable(person.text()));
    }
    QCOMPARE(s.asked(), 2);
    QVERIFY2(s.waiting() == 1, qPrintable(dlg->statusText()));
}

void TestMg4443ActionsReachTheModel::closingTheWindowAsks() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    s.holdFrom = 1;
    QPointer<ContextActionDialog> dlg = s.action(ContextActionKind::Vary, 2);
    QVERIFY(dlg);
    bool closeReturned = false;  // a second close() inside the first one does nothing
    Meanwhile person(s, {{[&] { return s.asked() == 1; }, [&] { dlg->close(); closeReturned = true; }},
                         {[] { return question() != nullptr; }, [] {
                             isTheQuestion(question());
                             QTest::keyClick(question(), Qt::Key_Escape);
                         }},
                         {[&] { return closeReturned && question() == nullptr; }, [&] {
                             QVERIFY(dlg->isVisible() && dlg->requestRuns());
                             dlg->close();
                         }},
                         {[] { return question() != nullptr; }, [&] { s.answerHeld(answer(41)); }},  // it arrives while the question is open
                         {after(500), [] { press(question(), QStringLiteral("Stop the request and close")); }}});
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QVERIFY2(person.done(), qPrintable(person.text()));
    QTRY_VERIFY(!dlg || !dlg->isVisible());
    QTest::qWait(300);
    QCOMPARE(s.asked(), 1);
    QCOMPARE(s.waiting(), 1);
    QVERIFY(s.w->isVisible());
}

void TestMg4443ActionsReachTheModel::closingTheStudioAsks() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    s.model.body = answer(41);
    s.holdFrom = 2;
    ContextActionDialog* dlg = s.action(ContextActionKind::Vary, 3);
    QVERIFY(dlg);
    bool closeReturned = false;  // a second close() inside the first one does nothing
    Meanwhile person(s, {{[&] { return s.asked() == 2; }, [&] { s.w->close(); closeReturned = true; }},
                         {[] { return question() != nullptr; }, [] {
                             isTheQuestion(question());
                             QTest::keyClick(question(), Qt::Key_Escape);
                         }},
                         {[&] { return closeReturned && question() == nullptr; }, [&] {
                             QVERIFY(s.w->isVisible() && dlg->requestRuns());
                             s.w->close();
                         }},
                         {[] { return question() != nullptr; }, [] { press(question(), QStringLiteral("Stop the request and close")); }}});
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QVERIFY2(person.done(), qPrintable(person.text()));
    QTRY_VERIFY(!s.w->isVisible());
    QCOMPARE(s.asked(), 2);
    // The first answer is there when the song is opened again.
    s.w.reset();
    s.w = std::make_unique<MainWindow>(s.o);
    QVERIFY(s.w->document()->workspaceService());
    QCOMPARE(s.waiting(), 1);
}

// The person presses Close again at the moment the stop is under way: Cancel has just gone off, and the request hasn't ended.
class ClosesWhenCancelGoesOff : public QObject {
public:
    explicit ClosesWhenCancelGoesOff(ContextActionDialog* dlg) : dlg_(dlg) { cancel()->installEventFilter(this); }
    bool armed = false;
    int closes = 0, questions = 0;
    bool ranThen = false;

protected:
    bool eventFilter(QObject* o, QEvent* e) override {
        if (armed && o == cancel() && e->type() == QEvent::EnabledChange && !cancel()->isEnabled()) {
            armed = false;
            QTimer lookout;  // a second question would wait for an answer here
            connect(&lookout, &QTimer::timeout, this, [this] {
                if (QMessageBox* box = question()) {
                    ++questions;
                    box->reject();
                }
            });
            lookout.start(50);
            ranThen = dlg_->requestRuns();
            dlg_->close();
            ++closes;
        }
        return QObject::eventFilter(o, e);
    }

private:
    QPushButton* cancel() const { return dlg_->findChild<QPushButton*>("contextActionCancel"); }
    ContextActionDialog* dlg_;
};

void TestMg4443ActionsReachTheModel::aSecondCloseAsksNothing() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    s.holdFrom = 1;
    QPointer<ContextActionDialog> dlg = s.action(ContextActionKind::Vary, 2);
    QVERIFY(dlg);
    ClosesWhenCancelGoesOff again(dlg);
    // The first time with Escape: a close() inside a close() would do nothing.
    Meanwhile person(s, {{[&] { return s.asked() == 1; }, [&] { QTest::keyClick(dlg.data(), Qt::Key_Escape); }},
                         {[] { return question() != nullptr; }, [&] {
                             isTheQuestion(question());
                             again.armed = true;
                             press(question(), QStringLiteral("Stop the request and close"));
                         }}});
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QVERIFY2(person.done(), qPrintable(person.text()));
    QCOMPARE(again.closes, 1);
    QVERIFY(again.ranThen);
    QCOMPARE(again.questions, 0);
    QTRY_VERIFY(!dlg || !dlg->isVisible());
    QCOMPARE(s.asked(), 1);
    QCOMPARE(s.waiting(), 0);
    QVERIFY(s.w->isVisible());
}

// Here nobody has asked to close before, so only "the request was already stopped" keeps the question away.
void TestMg4443ActionsReachTheModel::aCloseAfterCancelAsksNothing() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    s.holdFrom = 1;
    QPointer<ContextActionDialog> dlg = s.action(ContextActionKind::Vary, 2);
    QVERIFY(dlg);
    ClosesWhenCancelGoesOff again(dlg);
    Meanwhile person(s, {{[&] { return s.asked() == 1; }, [&] {
        again.armed = true;
        QTest::mouseClick(dlg->findChild<QPushButton*>("contextActionCancel"), Qt::LeftButton);
    }}});
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QVERIFY2(person.done(), qPrintable(person.text()));
    QCOMPARE(again.closes, 1);
    QVERIFY(again.ranThen);
    QCOMPARE(again.questions, 0);
    QTRY_VERIFY(!dlg || !dlg->isVisible());
    QCOMPARE(s.asked(), 1);
    QCOMPARE(s.waiting(), 0);
    QVERIFY(s.w->isVisible());
}

void TestMg4443ActionsReachTheModel::standInClosesWithoutQuestion_data() {
    QTest::addColumn<bool>("studio");
    QTest::newRow("the action window") << false;
    QTest::newRow("the studio") << true;
}
void TestMg4443ActionsReachTheModel::standInClosesWithoutQuestion() {
    QFETCH(bool, studio);
    NamedWindowThread asInMain;
    const auto asked = std::make_shared<std::atomic<int>>(0);
    Studio s;
    s.standIn = [asked](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<PatientStandIn>(asked); };
    s.open();
    if (QTest::currentTestFailed()) return;
    QPointer<ContextActionDialog> dlg = s.action(ContextActionKind::Vary, 2);
    QVERIFY(dlg);
    QWidget* closed = studio ? static_cast<QWidget*>(s.w.get()) : dlg.data();
    Meanwhile person(s, {{[&] { return *asked == 1; }, [&] {
        closed->close();  // comes back at once, without a question; the window waits for the stand-in
        QVERIFY(dlg->requestRuns() && !dlg->paidRequestRuns());
    }}});
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QVERIFY2(person.done(), qPrintable(person.text()));
    QTRY_VERIFY(studio ? !s.w->isVisible() : (!dlg || !dlg->isVisible()));
    QCOMPARE(asked->load(), 1);
    QCOMPARE(s.asked(), 0);
}

void TestMg4443ActionsReachTheModel::unstoredAnswerKeepsItOpen_data() { standInClosesWithoutQuestion_data(); }
void TestMg4443ActionsReachTheModel::unstoredAnswerKeepsItOpen() {
    QFETCH(bool, studio);
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    s.holdFrom = 1;
    QPointer<ContextActionDialog> dlg = s.action(ContextActionKind::Vary, 2);
    QVERIFY(dlg);
    QWidget* closed = studio ? static_cast<QWidget*>(s.w.get()) : dlg.data();
    const QString other = QStringLiteral("mg4443_other");
    bool planted = false;
    Meanwhile person(s, {{[&] { return s.asked() == 1; }, [&] {
                              {  // another program: from now on the song takes no candidate
                                  QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), other);
                                  db.setDatabaseName(s.songFile());
                                  planted = db.open() && QSqlQuery(db).exec(QStringLiteral(
                                      "CREATE TRIGGER full BEFORE INSERT ON events WHEN NEW.kind = 'candidate.stored' BEGIN SELECT RAISE(ABORT, 'no space left'); END"));
                              }
                              QSqlDatabase::removeDatabase(other);
                              closed->close();
                          }},
                         {[] { return question() != nullptr; }, [&] { s.answerHeld(answer(41)); }},
                         {after(500), [] { press(question(), QStringLiteral("Stop the request and close")); }}});
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QVERIFY2(person.done(), qPrintable(person.text()));
    QVERIFY(planted);
    QTest::qWait(500);
    QCOMPARE(s.asked(), 1);
    QCOMPARE(s.waiting(), 0);
    QVERIFY2(dlg && dlg->isVisible(), "the window closed over an answer that is nowhere in the song");
    QVERIFY2(dlg->statusText().contains(QStringLiteral("no space left")), qPrintable(dlg->statusText()));
    QVERIFY(s.w->isVisible());
    if (studio) QCOMPARE(s.w->statusText(), QStringLiteral("Not closed: an AI answer isn't saved in the song."));
}

void TestMg4443ActionsReachTheModel::noSendWithoutConsentOrNetwork() {
    NamedWindowThread asInMain;
    {  // The network is switched off while the second of three alternatives is asked for.
        Studio s;
        s.open();
        if (QTest::currentTestFailed()) return;
        s.model.body = answer(41);
        s.holdFrom = 2;
        ContextActionDialog* dlg = s.action(ContextActionKind::Vary, 3);
        QVERIFY(dlg);
        Meanwhile person(s, {{[&] { return s.asked() == 2; }, [&] { s.w->models()->setNetworkMode(qt::NetworkMode::Offline); }}});
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        QVERIFY2(person.done(), qPrintable(person.text()));
        QTest::qWait(300);
        QCOMPARE(s.asked(), 2);
        QVERIFY2(s.waiting() == 1, qPrintable(dlg->statusText()));
    }
    // Claude is set up and network use was never allowed: the action asks, and No sends nothing.
    Studio s;
    s.setOptions();
    auto keys = std::make_shared<mgtest::AccountStore>();
    keys->items[QString::fromLatin1(qt::kClaudeCredentialTarget)] = mgtest::keyOf(mgtest::kStored);
    s.o.credentialStore = keys;
    {
        qt::ProviderSettings p;
        p.provider = qt::ProviderChoice::Claude;
        p.claudeModel = mgtest::kStudioModel;
        p.claudeEndpoint = QStringLiteral("http://127.0.0.1:%1").arg(s.model.port());
        p.limits.maxOutputTokens = 1000;
        qt::NetworkSettings n;
        n.mode = qt::NetworkMode::LocalOnly;
        QSettings ini(s.o.settingsFile, QSettings::IniFormat);
        qt::saveProviderSettings(ini, p);
        qt::saveNetworkSettings(ini, n);
    }
    s.w = std::make_unique<MainWindow>(s.o);
    int questions = 0;
    auto reply = qt::ConsentScope::None;
    s.w->setConsentPrompter([&](const qt::ConsentRequest&) {
        ++questions;
        return reply;
    });
    s.w->show();
    s.w->document()->setComposition(mgtest::modeSong(), QStringLiteral("seed"));
    QVERIFY(s.w->document()->flushAutosave());
    s.markTheBass();
    if (QTest::currentTestFailed()) return;
    ContextActionDialog* dlg = s.action(ContextActionKind::Regenerate, 1);
    QVERIFY(dlg && dlg->createButton()->isEnabled());
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QCOMPARE(questions, 1);
    QCOMPARE(s.asked(), 0);
    QVERIFY2(dlg->statusText().contains(QStringLiteral("no candidate was stored")), qPrintable(dlg->statusText()));
    // Yes: the same press sends one request (the stand-in's answer is no answer of Claude's, so nothing is stored).
    reply = qt::ConsentScope::Session;
    QVERIFY(dlg->refreshPreview());
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QCOMPARE(questions, 2);
    QCOMPARE(s.asked(), 1);
}

// MG-4338: a private mark stops an action on another part of the song: before its first request, although the preview was made without
// the mark, also in an imported song (the rights question is no way round it), and before the next request when the mark is set
// while the model works on the first one.
void TestMg4443ActionsReachTheModel::markedSongIsNeverSent() {
    NamedWindowThread asInMain;
    Studio s;
    s.open();
    if (QTest::currentTestFailed()) return;
    s.model.body = answer(41);
    const auto mark = [&] {  // bar 1 of all tracks, away from the selection
        ws::PrivateMarksChange change;
        change.add = PrivateMark{};
        change.add->kind = PrivateMarkKind::Bars;
        change.add->end = mgtest::kModeBar;
        QString why;
        QVERIFY2(s.w->document()->changePrivateMarks(change, &why), qPrintable(why));
    };
    const auto unmark = [&] {
        ws::PrivateMarksChange change;
        for (const auto& m : s.song().presentPrivateMarks().marks.marks) change.remove.push_back(m.id);
        QString why;
        QVERIFY2(s.w->document()->changePrivateMarks(change, &why), qPrintable(why));
    };
    // The mark comes while the model works on the first of three alternatives: no second request.
    ContextActionDialog* dlg = s.action(ContextActionKind::Vary, 3);
    QVERIFY(dlg);
    s.holdFrom = 1;
    {
        Meanwhile person(s, {{[&] { return s.asked() == 1; }, [&] {
                                  mark();
                                  s.holdFrom = 1000;
                                  s.answerHeld(answer(41));
                              }}});
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        QVERIFY2(person.done(), qPrintable(person.text()));
    }
    QTest::qWait(300);
    QCOMPARE(s.asked(), 1);
    dlg->close();
    unmark();
    if (QTest::currentTestFailed()) return;
    // The mark comes between the preview and the press.
    for (const bool imported : {false, true}) {
        if (imported) {
            Composition c = s.w->document()->comp();
            c.metadata["source"] = "midi-import";
            s.w->document()->setComposition(c, QStringLiteral("imported"));
            QVERIFY(s.w->document()->flushAutosave());
            s.w->studioShell()->selection().clearNotes();  // choosing the same notes again would count as no change
            s.markTheBass();
            if (QTest::currentTestFailed()) return;
        }
        for (const ContextActionKind kind : {ContextActionKind::Regenerate, ContextActionKind::Vary, ContextActionKind::Revise}) {
            dlg = s.action(kind, 1);
            QVERIFY(dlg);
            dlg->setRightsRunner([](const QString&) { return true; });
            QVERIFY2(dlg->refreshPreview() && dlg->createButton()->isEnabled(), qPrintable(dlg->statusText()));
            mark();
            QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
            QTest::qWait(200);
            QCOMPARE(s.asked(), 1);
            QVERIFY2(dlg->statusText().contains(QStringLiteral("private")), qPrintable(dlg->statusText()));
            QVERIFY(!dlg->refreshPreview());
            QVERIFY2(dlg->statusText().contains(QStringLiteral("Not sent: parts of this song are marked private")), qPrintable(dlg->statusText()));
            dlg->close();
            unmark();
            if (QTest::currentTestFailed()) return;
        }
    }
    // Without a mark the same action asks the model.
    dlg = s.action(ContextActionKind::Regenerate, 1);
    QVERIFY(dlg);
    dlg->setRightsRunner([](const QString&) { return true; });
    QVERIFY(dlg->refreshPreview());
    QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
    QCOMPARE(s.asked(), 2);
}

MG_QTEST_MAIN(test_mg4443_actions_reach_the_model, TestMg4443ActionsReachTheModel)
#include "test_mg4443_actions_reach_the_model.moc"
