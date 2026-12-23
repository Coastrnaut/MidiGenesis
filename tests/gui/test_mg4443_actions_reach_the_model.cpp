// MG-4443: Regenerate, Vary and Revise on a selection reach the connected model in the studio as the program starts it. main()
// names its thread as the window's thread (jobs::registerUiThread), and the studio's transport refuses a provider request on that
// thread (net.ui_thread). The other tests of these actions don't name it, or use a stand-in in place of the transport.
//   - actionsReachTheModel: the thread is named as in main(). The person connects a local model from the start screen, marks Bass
//     notes, opens each action and presses "Create candidate". The model gets one request each time and its answer waits in Approvals.
//   - sameWayWithoutTheThread (control): the same steps in a program that doesn't name the thread. It shows that the stand-in, the
//     answer and the steps are right.
//   - composeReachesTheModel (control): the thread is named, and Generate > Compose, which asks from a job, reaches the same model.
// The model is a stand-in server on 127.0.0.1 behind the studio's real transport. No request can leave the computer.
#include "mg_test_main.h"
#include <QComboBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>
#include <vector>

#include "../core_standalone/session_mode_fixture.h"
#include "../support/studio_accounts.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "document.h"
#include "midigenesis/core/jobs.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/parallel_roles.h"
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
// A chat answer: one Bass note of `pitch` is added in bar 5.
QByteArray answer(int pitch) {
    NotePatch p;
    p.add = {NoteAdd{"Bass", pitch, 4 * mgtest::kModeBar + mgtest::kModeBar / 2, mgtest::kModeBar / 4, 90}};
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

    void open() {
        model.body = modelList();
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = d.filePath("song.mgworkspace");
        o.credentialStore = std::make_shared<mgtest::AccountStore>();
        w = std::make_unique<MainWindow>(o);
        auto* connection = findStudioAiConnection(w.get());
        QVERIFY(connection);
        connection->setDetectPorts({int(model.port())});
        w->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        w->document()->setComposition(mgtest::modeSong(), QStringLiteral("seed"));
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

        acts = w->findChild<ContextAiActions*>("contextAiActions");
        QVERIFY(acts);
        QVERIFY2(acts->providerAvailable(), "the actions offer the connected model");
        std::vector<StableId> bass;
        const auto snap = song().snapshot("main");
        QVERIFY(snap.ok());
        for (const auto& t : snap.value().envelope.score.tracks)
            if (t.name == "Bass")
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
    int waiting() const {  // changes that wait in Approvals
        SessionService sessions(song().store());
        const auto inbox = buildApprovalInbox(song(), sessions);
        int n = 0;
        if (inbox.ok())
            for (const auto& i : inbox.value().items) n += i.kind == InboxItemKind::Patch ? 1 : 0;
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

// Each action once, with one answer each.
void eachAction(Studio& s) {
    s.open();
    if (QTest::currentTestFailed()) return;
    int n = 0;
    for (const ContextActionKind kind : {ContextActionKind::Regenerate, ContextActionKind::Vary, ContextActionKind::Revise}) {
        const QByteArray name = QByteArray::fromStdString(std::string(contextActionName(kind)));
        ++n;
        s.model.body = answer(40 + n);
        ContextActionDialog* dlg = s.action(kind, 1);
        QVERIFY(dlg);
        QVERIFY2(dlg->createButton()->isEnabled(), qPrintable(name + ": " + dlg->statusText()));
        const QString before = dlg->statusText();
        QTest::mouseClick(dlg->createButton(), Qt::LeftButton);
        (void)QTest::qWaitFor([&] { return s.asked() == n && s.waiting() == n; }, dlg->statusText() == before ? 20000 : 2000);
        qInfo("mg4443 %s: %d request(s) at the model, %d change(s) in Approvals, the window says: %s", name.constData(), s.asked(), s.waiting(),
              qPrintable(dlg->statusText()));
        QVERIFY2(s.asked() == n, qPrintable(name + " did not reach the model: " + dlg->statusText()));
        QVERIFY2(s.waiting() == n, qPrintable(name + " stored nothing: " + dlg->statusText()));
        QVERIFY2(s.model.lastBody().contains("a busier bass"), "the request holds the person's words");
        dlg->close();
    }
}

}  // namespace

class TestMg4443ActionsReachTheModel : public QObject {
    Q_OBJECT
private slots:
    void actionsReachTheModel();
    void sameWayWithoutTheThread();
    void composeReachesTheModel();
};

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

MG_QTEST_MAIN(test_mg4443_actions_reach_the_model, TestMg4443ActionsReachTheModel)
#include "test_mg4443_actions_reach_the_model.moc"
