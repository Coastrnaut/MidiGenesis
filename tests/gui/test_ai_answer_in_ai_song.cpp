// MG-4378: in a song that an AI wrote as an MG Chart, the answers of the person's AI steps wait for the person like in any other
// song: a paid answer has a place. The steps go the person's way: the window, its buttons, a stand-in for the model.
//   - rolesOfAPlan: Compose with AI, the plan, "Approve plan and generate". The roles are asked as in a song without AI notes, each
//     answer waits, the song is unchanged; one is rejected, the studio is closed and opened again, one is approved, Undo.
//   - session: a composer session without a plan.
//   - actions: Regenerate, Vary (three alternatives) and Revise on marked AI notes, with a connected model and with the offline engine.
//   - varyPanel: three variants of a role's task; none is shown as interrupted.
//   - applyPlan: "Apply" in the MGL plan panel stores the person's version, keeps the name of the AI that wrote the notes, and still
//     refuses to change a locked note.
// No request can leave the computer: the stand-ins are in this process or listen on 127.0.0.1.
#include "mg_test_main.h"
#include <QAction>
#include <QComboBox>
#include <QDockWidget>
#include <QFile>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "../core_standalone/session_mode_fixture.h"
#include "../support/studio_accounts.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "composer_session.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "document.h"
#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/jobs.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/variant_jobs.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/session_record.h"
#include "mgl_editor.h"
#include "pianoroll_raster.h"  // LayeredRollWidget
#include "start_screen.h"
#include "studio_shell.h"
#include "variant_generation_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;
namespace cp = mg::ws::chartproj;

namespace {

constexpr const char* kWriter = "claude-test";

// The open song becomes one that an AI wrote as an MG Chart.
void writeTheChart(StudioDocument& doc) {
    QFile f(QStringLiteral(MG_FIXTURE_DIR "/ai_verbs/industrial-small.mgchart"));
    QVERIFY(f.open(QIODevice::ReadOnly));
    const auto made = cp::importChart(*doc.workspaceService(), "main", f.readAll().toStdString(), chart::Dialect::Industrial, kWriter, ws::Actor::user());
    QVERIFY2(made.ok(), made.ok() ? "" : made.error().message.c_str());
    QVERIFY(doc.followCommittedHead());
    QVERIFY(cp::holdsAiNotes(doc.comp()));
}
std::string hashOfMain(StudioDocument& doc) { return doc.workspaceService()->snapshot("main").value().token.contentHash; }
std::size_t versionsOfMain(StudioDocument& doc) { return doc.workspaceService()->history("main", 100).value().size(); }
std::size_t linesOf(StudioDocument& doc) { return doc.workspaceService()->branches().value().size(); }

const Track* bassOf(const Composition& song) {
    for (const auto& t : song.tracks)
        if (t.role == TrackRole::Bass) return &t;
    // A chart's lanes have no bass role (chart_smf: drums or other): the lane named for the bass that plays.
    for (const auto& t : song.tracks)
        if (!t.notes.empty() && t.name.find("bass") != std::string::npos) return &t;
    return nullptr;
}
// The AI's notes of the bass in bars 5 and 6.
std::vector<Note> markedNotes(const Composition& song) {
    std::vector<Note> out;
    const Track* bass = bassOf(song);
    const Tick from = song.timeMap.barToTick(4), to = song.timeMap.barToTick(6);
    if (bass)
        for (const auto& n : bass->notes)
            if (n.start >= from && n.start < to) out.push_back(n);
    return out;
}
// An answer that takes one of the AI's notes away and puts a higher one in its place.
NotePatch otherNote(const Composition& song, int higher) {
    const Note n = markedNotes(song).at(0);
    NotePatch p;
    p.remove = {n.id};
    p.add = {NoteAdd{bassOf(song)->name, n.pitch + higher, n.start, n.duration, n.velocity}};
    return p;
}

// Answers the plan first (if there is one) and then each role. It counts, and notes who was asked.
class Roles final : public ai::ModelProvider {
public:
    explicit Roles(std::string plan = {}) : plan_(std::move(plan)) {}
    std::string name() const override { return "scripted-roles-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        const std::lock_guard<std::mutex> l(m_);
        const bool plan = asked_.empty() && !plan_.empty();
        asked_.push_back(req.role);
        ai::StructuredResponse r;
        r.isMock = true;
        r.providerName = name();
        r.ok = true;
        r.text = plan ? plan_ : std::string(R"({"commentary":"Scripted answer."})");
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        r.usage = {20, 7, 0, 0, true};
        return r;
    }
    std::vector<std::string> asked() const {
        const std::lock_guard<std::mutex> l(m_);
        return asked_;
    }

private:
    std::string plan_;
    mutable std::mutex m_;
    std::vector<std::string> asked_;
};

int openRow(ComposerSessionService& s) {
    const auto rows = s.proposalRows();
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (rows[i].approvable) return static_cast<int>(i);
    return -1;
}
int openRows(ComposerSessionService& s) {
    int n = 0;
    for (const auto& r : s.proposalRows()) n += r.approvable ? 1 : 0;
    return n;
}
// Every change that waits in the session is stored in the song.
void allStored(StudioDocument& doc) {
    const auto text = doc.draft(QString::fromUtf8(ws::kSessionDraftKey));
    QVERIFY(text);
    const auto record = ws::parseSessionRecord(text->toStdString());
    QVERIFY(record.ok());
    int waiting = 0;
    for (const auto& p : record.value().proposals) {
        if (p.status != "staged" && p.status != "restaged") continue;
        ++waiting;
        QVERIFY2(p.candidateRevision && doc.workspaceService()->snapshotAt(p.candidateRevision->str()).ok(), p.id.c_str());
    }
    QVERIFY(waiting > 0);
}

MainWindow::Options optionsIn(const QTemporaryDir& d) {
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
    return o;
}
QWidget* page(MainWindow& w, const char* id) {
    auto* tabs = w.findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(id)) return tabs->widget(i);
    return nullptr;
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
std::string planText() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}

// Compose with AI up to the roles' answers, by the page's one button. `aiSong`: over the AI's song, else in a new song.
void composeByRoles(MainWindow& w, const std::shared_ptr<Roles>& model, bool aiSong, std::string* before) {
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    if (aiSong) writeTheChart(*w.document());
    if (QTest::currentTestFailed()) return;
    *before = hashOfMain(*w.document());
    AiSongFlow* flow = w.studioShell()->aiSongFlow();
    flow->setProviderSource([model] { return AiSongFlow::Connection{model, {}, {}}; });
    QVERIFY(w.composeWithAi());
    settle();
    composer::SongBrief brief;
    brief.prompt = "A warm evening song.";
    brief.tempo = 96;
    qobject_cast<BriefPanel*>(page(w, "brief"))->setBrief(brief);
    auto* panel = qobject_cast<AiSongFlowPanel*>(page(w, "ai_song"));
    QVERIFY(panel);
    panel->primaryButton()->click();
    flow->waitForIdle();
    settle();
    QVERIFY2(flow->step() == composer::AiFlowStep::Review, qPrintable(flow->statusText()));
    QCOMPARE(model->asked().size(), std::size_t{1});
    QVERIFY2(panel->primaryButton()->text().contains(QStringLiteral("Approve")), qPrintable(panel->primaryButton()->text()));
    panel->primaryButton()->click();
    flow->waitForIdle();
    settle();
    QVERIFY2(flow->step() == composer::AiFlowStep::Approve, qPrintable(flow->statusText()));
}

struct NamedWindowThread {  // as main() does it
    NamedWindowThread() { jobs::registerUiThread(); }
    ~NamedWindowThread() { jobs::unregisterUiThread(); }
};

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
const char* const kModel = "test/stand-in-27b";
QByteArray modelList() {
    return QByteArray(R"({"models":[{"type":"llm","publisher":"test","key":"MODEL","display_name":"Stand-in 27B",)"
                      R"("loaded_instances":[{"id":"MODEL","config":{"context_length":66048,"parallel":1}}],"max_context_length":262144,)"
                      R"("format":"gguf","capabilities":{"vision":false,"trained_for_tool_use":true}}]})")
        .replace("MODEL", kModel);
}
QByteArray chatAnswer(const NotePatch& patch) {
    Json message = Json::object();
    message["role"] = Json("assistant");
    message["content"] = Json(roleResultDocument("stand-in answer", {}, patch).dump());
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
    j["id"] = Json("stand-in");
    j["model"] = Json(kModel);
    j["choices"] = choices;
    j["usage"] = usage;
    return QByteArray::fromStdString(j.dump());
}
int waitingInApprovals(StudioDocument& doc) {
    ws::WorkspaceService& song = *doc.workspaceService();
    SessionService sessions(song.store());
    const auto inbox = buildApprovalInbox(song, sessions);
    int n = 0;
    if (inbox.ok())
        for (const auto& i : inbox.value().items) n += i.kind == InboxItemKind::Patch ? 1 : 0;
    return n;
}

}  // namespace

class TestAiAnswerInAiSong : public QObject {
    Q_OBJECT
private slots:
    void rolesOfAPlan();
    void session();
    void actions();
    void varyPanel();
    void applyPlan();
};

void TestAiAnswerInAiSong::rolesOfAPlan() {
    QVERIFY(!planText().empty());
    std::string before;
    // The same steps in a song without AI notes: who is asked there is asked here, each as often.
    const auto control = std::make_shared<Roles>(planText());
    {
        QTemporaryDir d;
        MainWindow w(optionsIn(d));
        composeByRoles(w, control, false, &before);
        if (QTest::currentTestFailed()) return;
        QVERIFY(openRows(*w.composerSession()->service()) > 0);
    }
    QTemporaryDir d;
    int open = 0;
    std::size_t versions = 0;
    {
        MainWindow w(optionsIn(d));
        const auto model = std::make_shared<Roles>(planText());
        composeByRoles(w, model, true, &before);
        if (QTest::currentTestFailed()) return;
        ComposerSessionService& s = *w.composerSession()->service();
        qInfo("mg4378 roles: %zu request(s), %d change(s) wait; %s", model->asked().size(), openRows(s), qPrintable(s.statusText()));
        QVERIFY2(model->asked() == control->asked(), "the roles are asked as in a song without AI notes");
        QVERIFY2(openRows(s) > 0, qPrintable(s.statusText()));
        allStored(*w.document());
        if (QTest::currentTestFailed()) return;
        QCOMPARE(hashOfMain(*w.document()), before);
        versions = versionsOfMain(*w.document());
        // Reject one: the song stays, and so does the line that holds the change.
        const std::size_t lines = linesOf(*w.document());
        QVERIFY2(s.rejectRow(openRow(s)), qPrintable(s.statusText()));
        QVERIFY(hashOfMain(*w.document()) == before && linesOf(*w.document()) >= lines);
        open = openRows(s);
        QVERIFY(open > 0);
        settle();
    }
    MainWindow w(optionsIn(d));
    const auto model = std::make_shared<Roles>();
    w.studioShell()->aiSongFlow()->setProviderSource([model] { return AiSongFlow::Connection{model, {}, {}}; });
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    settle();
    ComposerSessionService& s = *w.composerSession()->service();
    QVERIFY2(openRows(s) == open, qPrintable(s.statusText()));
    QVERIFY(model->asked().empty());
    QCOMPARE(hashOfMain(*w.document()), before);
    QVERIFY2(s.approveRow(openRow(s)), qPrintable(s.statusText()));
    QCOMPARE(versionsOfMain(*w.document()), versions + 1);
    QVERIFY(hashOfMain(*w.document()) != before);
    QCOMPARE(QString::fromStdString(w.document()->workspaceService()->snapshot("main").value().revision.author), QStringLiteral("user"));
    w.document()->undo();
    QCOMPARE(hashOfMain(*w.document()), before);
    QVERIFY(model->asked().empty());
}

void TestAiAnswerInAiSong::session() {
    std::vector<std::string> asked;
    for (const bool aiSong : {false, true}) {
        QTemporaryDir d;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(d.path()).ok());
        if (aiSong) writeTheChart(doc);
        if (QTest::currentTestFailed()) return;
        const std::string before = hashOfMain(doc);
        const std::size_t versions = versionsOfMain(doc);
        ComposerSessionService s(&doc);
        const auto model = std::make_shared<Roles>();
        s.setProviderSupplier([model]() -> ComposerSessionService::ProviderAccess { return {model, {}, {}}; });
        ComposerSessionService::StartParams p;
        p.useProvider = true;
        p.useTools = false;
        p.providerCalls = p.maxSteps = 32;
        p.durationSeconds = 30;
        // The roles of "Compose with AI": the analysts of the default session may find nothing to change in the plan's song (MG-4378 scenario 5
        // is about a role that changes something).
        p.roles = orch::aiSongSessionRoles();
        p.roles.insert(p.roles.begin(), orch::kLeadComposerRole);
        QVERIFY2(s.startFromBrief(p), qPrintable(s.statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(!s.isRunning(), 120000);
        settle();
        // The plan first; its approval starts the roles.
        for (int part = 0; part < 2; ++part) {
            QVERIFY2(openRows(s) > 0, qPrintable(s.statusText()));
            allStored(doc);
            if (QTest::currentTestFailed()) return;
            if (part == 0) {
                QVERIFY(hashOfMain(doc) == before && versionsOfMain(doc) == versions);
                QVERIFY2(s.approveRow(openRow(s)), qPrintable(s.statusText()));
                QTRY_VERIFY_WITH_TIMEOUT(!s.isRunning(), 120000);
                settle();
            }
        }
        qInfo("mg4378 session: %zu request(s), %d change(s) wait", model->asked().size(), openRows(s));
        if (aiSong) QVERIFY2(model->asked() == asked, "the roles are asked as in a song without AI notes");
        asked = model->asked();
    }
}

void TestAiAnswerInAiSong::actions() {
    const NamedWindowThread asInMain;
    mgtest::NoWayOut noWayOut;
    QTemporaryDir d;
    mgtest::MockHttpServer model;
    model.body = modelList();
    MainWindow w(optionsIn(d));
    auto* connection = findStudioAiConnection(&w);
    QVERIFY(connection);
    connection->setDetectPorts({int(model.port())});
    connection->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a model on this computer
    w.setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    writeTheChart(*w.document());
    if (QTest::currentTestFailed()) return;
    StartScreenDialog* start = w.studioShell()->openStartScreen();
    QVERIFY(start);
    start->composeAiButton()->click();
    auto* offer = shown<LocalModelOfferDialog>(&w);
    QVERIFY2(offer, "the local model is offered");
    offer->useButton()->click();
    QTRY_VERIFY_WITH_TIMEOUT(!start->isVisible(), 10000);

    const Composition song = w.document()->workspaceService()->snapshot("main").value().envelope.score;
    const auto marked = markedNotes(song);
    QVERIFY(marked.size() >= 2);
    std::vector<StableId> ids;
    for (const auto& n : marked) ids.push_back(n.id);
    auto* acts = w.findChild<ContextAiActions*>("contextAiActions");
    QVERIFY(acts && acts->providerAvailable());
    QVERIFY(w.studioShell()->selection().setNotes(ids));

    const std::string before = hashOfMain(*w.document());
    const auto requests = [&] {
        int n = 0;
        for (const QByteArray& r : model.requests) n += r.startsWith("POST ") ? 1 : 0;
        return n;
    };
    int higher = 0;
    QStringList faults;  // a red action doesn't hide the next ones
    for (const bool connected : {true, false})
        for (const ContextActionKind kind : {ContextActionKind::Regenerate, ContextActionKind::Vary, ContextActionKind::Revise}) {
            const int count = kind == ContextActionKind::Vary ? 3 : 1;
            const QString name = QString::fromStdString(std::string(contextActionName(kind))) + (connected ? ", model" : ", offline engine");
            model.bodies.clear();
            for (int i = 0; i < count; ++i) model.bodies << chatAnswer(otherNote(song, ++higher));
            ContextActionDialog* dlg = acts->openAction(w.studioShell()->layeredRoll(), kind, ContextTargetKind::Selection);
            QVERIFY(dlg);
            dlg->routeBox()->setCurrentIndex(connected ? 1 : 0);
            if (dlg->countBox()->isEnabled()) dlg->countBox()->setValue(count);
            if (connected) dlg->wordsBox()->setPlainText(QStringLiteral("a busier bass"));
            QVERIFY2(dlg->createButton()->isEnabled(), qPrintable(name + ": " + dlg->statusText()));
            const int asked = requests(), waiting = waitingInApprovals(*w.document());
            QTest::mouseClick(dlg->createButton(), Qt::LeftButton);  // returns when the action has ended
            settle();
            const int sent = requests() - asked, came = waitingInApprovals(*w.document()) - waiting;
            qInfo("mg4378 %s: %d request(s), %d change(s) in Approvals; %s", qPrintable(name), sent, came, qPrintable(dlg->statusText()));
            if (sent != (connected ? count : 0)) faults << QStringLiteral("%1: %2 request(s)").arg(name).arg(sent);
            // The offline engine may find fewer different alternatives than asked for.
            if (connected ? came != count : came < 1) faults << QStringLiteral("%1: %2 change(s) wait: %3").arg(name).arg(came).arg(dlg->statusText());
            if (hashOfMain(*w.document()) != before) faults << name + ": the song changed";
            dlg->close();
        }
    QVERIFY2(faults.isEmpty(), qPrintable(faults.join(QStringLiteral("; "))));
}

void TestAiAnswerInAiSong::varyPanel() {
    QTemporaryDir d;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(d.path()).ok());
    writeTheChart(doc);
    if (QTest::currentTestFailed()) return;
    ws::WorkspaceService& song = *doc.workspaceService();
    const std::string before = hashOfMain(doc);
    const Composition score = doc.comp();
    SessionService sessions(song.store());
    const auto id = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
    QVERIFY(id.ok());
    VariantJobService jobs(song, sessions);
    VariantGenerationPanel panel(jobs);
    std::atomic<int> asked{0};
    // A provider engine names an opaque provider profile id ('pp_' and 16 lowercase hex digits, task_assignment.cpp), as in
    // test_variant_generation_panel; "profile" is refused before anything runs (orch.variant.profile).
    panel.setEngine("claude", "pp_0011223344556677", "model", true, 10, [&](const VariantWork& w) -> Result<VariantProduct> {
        ++asked;
        VariantProduct out;
        out.roleResult = roleResultDocument("stand-in answer", {}, otherNote(score, 1 + w.index));
        out.requests = 1;
        return out;
    });
    panel.setProviderState(VariantGenerationPanel::ProviderState::Available, {});
    panel.setTask(mgtest::taskId(sessions, id.value(), "bass@s02"), "bass, verse, bars 5-12", {QString::fromStdString(bassOf(score)->name)});
    panel.findChild<QSpinBox*>("variantCount")->setValue(3);
    panel.findChild<QSpinBox*>("variantMaxRequests")->setValue(3);  // the person's request limit: 0 until set, so nothing would be asked
    QVERIFY2(panel.generate(), qPrintable(panel.statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 20000);
    QCOMPARE(asked.load(), 3);
    QCOMPARE(panel.rowCount(), 3);
    for (int row = 0; row < 3; ++row) {
        QVERIFY2(panel.rowText(row, 2).contains(QStringLiteral("stored")), qPrintable(panel.rowText(row, 2)));
        QVERIFY2(!panel.rowText(row, 3).isEmpty(), "the variant has its proposal");
    }
    QCOMPARE(hashOfMain(doc), before);
}

void TestAiAnswerInAiSong::applyPlan() {
    QTemporaryDir d;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(d.path()).ok());
    writeTheChart(doc);
    if (QTest::currentTestFailed()) return;
    const std::string before = hashOfMain(doc);
    MglEditorPanel panel(&doc);
    panel.setPlanText(QString::fromStdString(planText()));
    panel.show();
    const auto apply = [&] {  // Dry run, Apply, and Apply again when the panel asks about music that is not of a plan
        QTest::mouseClick(panel.findChild<QPushButton*>("mglPreviewButton"), Qt::LeftButton);
        QTest::mouseClick(panel.applyButton(), Qt::LeftButton);
        if (panel.confirmationPending()) QTest::mouseClick(panel.applyButton(), Qt::LeftButton);
    };
    // A locked note stays, also when the person applies the plan.
    const StableId locked = markedNotes(doc.comp()).at(0).id;
    const auto lock = [&](bool on) {
        return doc.apply(QStringLiteral("lock"), [&](Composition& c) {
            for (auto& t : c.tracks)
                for (auto& n : t.notes)
                    if (n.id == locked) n.locked = on;
            return okStatus();
        });
    };
    QVERIFY(lock(true));
    QVERIFY(doc.flushAutosave(nullptr));
    const std::string withLock = hashOfMain(doc);
    apply();
    QVERIFY2(hashOfMain(doc) == withLock, qPrintable(panel.statusText()));
    QVERIFY(lock(false));
    QVERIFY(doc.flushAutosave(nullptr));
    QCOMPARE(hashOfMain(doc), before);

    const std::size_t versions = versionsOfMain(doc);
    apply();
    QVERIFY2(panel.statusText().startsWith(QStringLiteral("Applied")), qPrintable(panel.statusText()));
    QCOMPARE(versionsOfMain(doc), versions + 1);
    const auto head = doc.workspaceService()->snapshot("main").value();
    QCOMPARE(QString::fromStdString(head.revision.author), QStringLiteral("user"));
    QVERIFY(head.token.contentHash != before);
    QCOMPARE(QString::fromStdString(head.envelope.score.metadata.at(cp::kWriterKey)), QString::fromLatin1(kWriter));
    doc.undo();
    QCOMPARE(hashOfMain(doc), before);
}

MG_QTEST_MAIN(test_ai_answer_in_ai_song, TestAiAnswerInAiSong)
#include "test_ai_answer_in_ai_song.moc"
