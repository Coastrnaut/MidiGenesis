// MG-1593 (CAP-0217 AC-1; carried MG-1588 AC-1): role tool turns and role tools off work in the composer session on main.
// Tools off sends no tool definitions and makes at most one provider turn per role, labelled as its own arm; tools on
// uses the chosen turns per role (kept in the resume record), labelled apart; the two refused combinations send nothing.
// Counting mock provider only (isMock true): nothing is sent over any network.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <mutex>
#include "../core_standalone/session_mode_fixture.h"
#include "../support/role_recorder.h"
#include "composer_session.h"
#include "document.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/provider_handoff.h"
#include "midigenesis/orchestration/resume_routing.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;

namespace {
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Tool arms\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

// Answers every request with the role's JSON answer and counts the tool definitions it was offered.
class Counter final : public ai::ModelProvider {
public:
    std::string name() const override { return "counting-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        std::lock_guard<std::mutex> l(m_);
        ++calls;
        toolDefinitions += static_cast<int>(req.tools.size());
        ai::StructuredResponse r;
        r.isMock = true;
        r.providerName = name();
        r.ok = true;
        r.text = R"({"commentary":"Checked the song."})";
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        r.usage = {20, 7, 0, 0, true};
        return r;
    }
    std::atomic<int> calls{0}, toolDefinitions{0};

private:
    std::mutex m_;
};

void waitIdle(ComposerSessionService& s) {
    QTRY_VERIFY_WITH_TIMEOUT(!s.isRunning() && !s.endNotToldYet(), 120000);
    QCoreApplication::processEvents();
}
bool logHas(const orch::Coordinator* c, const std::string& text) {
    for (const auto& e : c->log().entries())
        if (e.message == text) return true;
    return false;
}
int armNotes(const orch::Coordinator* c) {
    int n = 0;
    for (const auto& e : c->log().entries()) n += e.message.rfind("arm: ", 0) == 0 ? 1 : 0;
    return n;
}
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("roles.mgworkspace");
    return o;
}
// A run of the Session tab from a brief with this stand-in.
// Ruling 613: a lead composer set to offline by its own settings stages the offline plan and the run sends nothing (the chosen,
// announced path, not a fallback), so `othersAsk` is false there.
void runWith(MainWindow& w, const std::shared_ptr<mgtest::RoleRecorder>& ai, bool othersAsk = true) {
    ComposerSessionService* svc = w.composerSession()->service();
    svc->setProviderSupplier([ai] { return ComposerSessionService::ProviderAccess{ai, {}, {}}; });
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.providerCalls = 32;
    p.roles = orch::aiSongSessionRoles();
    p.roles.push_back("lead_composer");
    QVERIFY2(svc->startFromBrief(p), qPrintable(svc->statusText()));
    waitIdle(*svc);
    if (othersAsk)
        QVERIFY2(!ai->sent().empty(), qPrintable(svc->statusText()));  // the other roles ask in any case
    else
        QVERIFY2(ai->sent().empty() && svc->statusText().contains(QStringLiteral("plan is staged")), qPrintable(svc->statusText()));
}

}  // namespace

class TestRoleToolOption : public QObject {
    Q_OBJECT
private slots:
    void toolsOffIsItsOwnArm();
    void toolTurnsAreUsedAndKept();
    void refusedCombinationsSendNothing();
    void panelControl();
    void offlineRoleSendsNothing();
    void handedOffRoleSendsNothing();
    void unreadableSettingsStopTheRun();
    void allRolesOfflineAskNothing();
    void anotherModelAsksNothing();
};

void TestRoleToolOption::toolsOffIsItsOwnArm() {
    StudioDocument doc;
    ComposerSessionService svc(&doc);
    auto mock = std::make_shared<Counter>();
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = false;
    p.providerCalls = 32;
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), p, mock), qPrintable(svc.statusText()));
    waitIdle(svc);
    QVERIFY(mock->calls.load() >= 1);
    QCOMPARE(mock->toolDefinitions.load(), 0);  // no tool definitions
    for (const auto& o : svc.coordinator()->roleOutcomes()) {
        QVERIFY2(o.calls <= 1, o.role.c_str());  // one turn per role
        QVERIFY(!o.toolLoop);
    }
    QVERIFY(svc.toolPolicy() == nullptr);
    QVERIFY(logHas(svc.coordinator(), "arm: tools off (no tool definitions, one turn per role)"));
    QCOMPARE(armNotes(svc.coordinator()), 1);
}

void TestRoleToolOption::toolTurnsAreUsedAndKept() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    // A durable session so the run keeps a resume record (MG-611 follow-up).
    // A whole one: from a session that can't be loaded no request leaves (MG-5313).
    orch::SessionService sessions(doc.workspaceService()->store());
    const auto session = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
    QVERIFY(session.ok());
    ComposerSessionService svc(&doc);
    svc.setDurableLoopSession(session.value());
    auto mock = std::make_shared<Counter>();
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = true;
    p.toolTurns = 3;
    p.providerCalls = 32;
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), p, mock), qPrintable(svc.statusText()));
    waitIdle(svc);
    QVERIFY(svc.toolPolicy() != nullptr);
    QCOMPARE(svc.toolPolicy()->turns(), 3);
    QVERIFY2(mock->toolDefinitions.load() > 0, qPrintable(svc.statusText()));  // the tool-use arm offers tools
    QVERIFY(logHas(svc.coordinator(), "arm: tool use, up to 3 turns per role"));
    QCOMPARE(armNotes(svc.coordinator()), 1);
    const auto rec = doc.draft(QStringLiteral("composer.resume"));
    QVERIFY(rec.has_value());
    auto j = Json::parse(rec->toStdString());
    QVERIFY(j.ok());
    QCOMPARE(j.value()["params"]["tool_turns"].asInt(), 3);
    QVERIFY(j.value()["params"]["use_tools"].asBool());
}

void TestRoleToolOption::refusedCombinationsSendNothing() {
    StudioDocument doc;
    ComposerSessionService svc(&doc);
    auto mock = std::make_shared<Counter>();
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.providerCalls = 32;
    // 1. tools on with turns outside 2..8
    for (int turns : {1, 9}) {
        p.useTools = true;
        p.toolTurns = turns;
        QVERIFY(!svc.startFromPlanText(QString::fromUtf8(kPlan), p, mock));
        QVERIFY2(svc.statusText().contains(QStringLiteral("tool turns must be 2..8")), qPrintable(svc.statusText()));
        QVERIFY(svc.coordinator() == nullptr);
    }
    // 2. tools off with turns other than the default
    p.useTools = false;
    p.toolTurns = 3;
    QVERIFY(!svc.startFromPlanText(QString::fromUtf8(kPlan), p, mock));
    QVERIFY2(svc.statusText().contains(QStringLiteral("tools off makes one turn per role")), qPrintable(svc.statusText()));
    QCOMPARE(mock->calls.load(), 0);  // nothing was sent
}

void TestRoleToolOption::panelControl() {
    StudioDocument doc;
    ComposerSessionPanel view(&doc);
    QSpinBox* turns = view.toolTurnsBox();
    QVERIFY(turns);
    QCOMPARE(turns->objectName(), QStringLiteral("sessionToolTurns"));
    QCOMPARE(turns->accessibleName(), QStringLiteral("Tool turns per role"));
    QCOMPARE(turns->minimum(), 2);
    QCOMPARE(turns->maximum(), 8);
    QCOMPARE(turns->value(), 4);
    QVERIFY(turns->isEnabled());
    view.toolsCheck()->setChecked(false);
    QVERIFY(!turns->isEnabled());
    view.toolsCheck()->setChecked(true);
    QVERIFY(turns->isEnabled());
}

// MG-1313 US1: a role saved as offline sends nothing in a run of the Session tab.
void TestRoleToolOption::offlineRoleSendsNothing() {
    for (const bool offline : {false, true}) {
        QTemporaryDir d;
        MainWindow w(opts(d));
        if (offline) QVERIFY(mgtest::saveOffline(w, QStringLiteral("lead_composer")));
        auto ai = std::make_shared<mgtest::RoleRecorder>();
        runWith(w, ai, !offline);
        if (QTest::currentTestFailed()) return;
        const QString named = QStringLiteral("Lead composer (set to offline)");
        QCOMPARE(w.composerSession()->findChild<QLabel*>("sessionPlan")->text().contains(named), offline);
        const auto draft = w.document()->draft(QString::fromUtf8(ws::kSessionDraftKey));  // FR-006: what the opened song names again
        QVERIFY(draft.has_value());
        const auto kept = ws::parseSessionRecord(draft->toStdString());
        QVERIFY(kept.ok());
        int listed = 0;
        for (const auto& o : kept.value().offlineRoles) listed += o.role == "lead_composer" && o.reason == "set to offline" ? 1 : 0;
        QCOMPARE(listed, offline ? 1 : 0);
        QVERIFY2(offline ? ai->of("lead_composer") == 0 : ai->of("lead_composer") > 0,
                 qPrintable(QStringLiteral("offline %1: %2 request(s) of the lead composer").arg(offline).arg(ai->of("lead_composer"))));
    }
}

// MG-1313: a role whose tasks were handed to offline sends nothing in a later run on that session.
void TestRoleToolOption::handedOffRoleSendsNothing() {
    for (const bool handedOff : {false, true}) {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.document()->setComposition(mgtest::modeSong(), QStringLiteral("seed"));
        QVERIFY(w.document()->flushAutosave());
        ws::WorkspaceService& song = *w.document()->workspaceService();
        ws::IdGenerator ids;
        orch::SessionService sessions(song.store(), ids);
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
        QVERIFY2(sid.ok(), sid.ok() ? "" : sid.error().code.c_str());
        const auto view = sessions.load(sid.value());
        QVERIFY(view.ok());
        std::string bass;
        for (const auto& t : view.value().tasks)
            if (t.key == "bass@s01") {
                bass = t.record.role;
                QVERIFY(orch::ResumeRouter(song.store(), ids).switchProvider(t.record.id, "pp_00112233aabbccdd", true, ws::Actor::user()).ok());
            }
        QCOMPARE(bass, std::string("bass_specialist"));
        if (handedOff) {
            const auto done = orch::applyHandoff(song, sessions, {sid.value(), bass, {}}, {"offline", "", ""}, "", true, orch::TaskActor::user(), ids);
            QVERIFY2(done.ok(), done.ok() ? "" : done.error().message.c_str());
        }
        w.composerSession()->service()->setDurableLoopSession(sid.value());
        auto ai = std::make_shared<mgtest::RoleRecorder>();
        // A run on that session: a run from a brief makes a session of its own (MG-4749), so it is started from a plan here.
        ComposerSessionService* svc = w.composerSession()->service();
        svc->setProviderSupplier([ai] { return ComposerSessionService::ProviderAccess{ai, {}, {}}; });
        ComposerSessionService::StartParams p;
        p.useProvider = true;
        p.providerCalls = 32;
        p.roles = orch::aiSongSessionRoles();
        std::string plan;
        for (const auto& e : mgl::modelExamples())
            if (e.id == "minimal_form") plan = e.text;
        QVERIFY2(svc->startFromPlanText(QString::fromStdString(plan), p), qPrintable(svc->statusText()));
        waitIdle(*svc);
        // A request names the role that asks, which may be a review for another role's turn (MG-1375: "Orchestrator with its review
        // Bass specialist"); the bass's own turn is what it handed over, so the requests of that turn are counted (outcome step).
        int ofBass = 0;
        QString all;
        for (const auto& o : svc->coordinator()->roleOutcomes()) {
            const std::string step = o.step.empty() ? o.role : o.step;
            if (step == bass) ofBass += o.calls;
            all += QString::fromStdString(step + "/" + o.role + " " + std::to_string(o.calls) + "; ");
        }
        QVERIFY2(handedOff ? ofBass == 0 : ofBass > 0,
                 qPrintable(QStringLiteral("handed off %1: %2 request(s) of the bass's turn; %3").arg(handedOff).arg(ofBass).arg(all)));
    }
}

// MG-1313 FR-003: settings that can't be read are not "nothing saved".
void TestRoleToolOption::unreadableSettingsStopTheRun() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    ws::WorkspaceService& song = *w.document()->workspaceService();
    ws::IdGenerator ids;
    {
        auto tx = song.store().write();
        QVERIFY(tx.ok());
        QVERIFY(tx.value()->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().value(), orch::kRoleConfigEvent, song.info().id.str(), "{}", ws::UtcTime{1}}).ok());
        QVERIFY(tx.value()->commit().ok());
    }
    auto ai = std::make_shared<mgtest::RoleRecorder>();
    ComposerSessionService* svc = w.composerSession()->service();
    int asked = 0;
    svc->setProviderSupplier([&] {
        ++asked;
        return ComposerSessionService::ProviderAccess{ai, {}, {}};
    });
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    QVERIFY(!svc->startFromBrief(p));
    QVERIFY2(svc->statusText().contains(QStringLiteral("can't be read")) && svc->statusText().contains(QStringLiteral("Nothing was sent")),
             qPrintable(svc->statusText()));
    QVERIFY(asked == 0 && ai->sent().empty());
    p.useProvider = false;
    QVERIFY2(svc->startFromBrief(p), qPrintable(svc->statusText()));  // without the AI it runs
    waitIdle(*svc);
}

// MG-1313: when nobody would ask, no AI is taken and no consent question comes.
void TestRoleToolOption::allRolesOfflineAskNothing() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(mgtest::saveOffline(w, QStringLiteral("bass_specialist")));
    ComposerSessionService* svc = w.composerSession()->service();
    int asked = 0;
    svc->setProviderSupplier([&] {
        ++asked;
        return ComposerSessionService::ProviderAccess{std::make_shared<mgtest::RoleRecorder>(), {}, {}};
    });
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.roles = {"bass_specialist", "reviewer"};
    QVERIFY2(svc->startFromPlanText(QString::fromUtf8(kPlan), p), qPrintable(svc->statusText()));
    waitIdle(*svc);
    QCOMPARE(asked, 0);
    QCOMPARE(svc->providerModeText(), QStringLiteral("offline"));
    QVERIFY2(svc->roleNotice().contains(QStringLiteral("(set to offline)")), qPrintable(svc->roleNotice()));
}

// MG-1313 FR-009: the only role that would ask is saved for another model: no consent question, nothing sent, both models named.
void TestRoleToolOption::anotherModelAsksNothing() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    const auto before = ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://localhost:1234", "model-a", {});
    const auto now = ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://localhost:1234", "model-b", {});
    QVERIFY(before.ok() && now.ok());
    ai::ProviderProfileRegistry registry;
    QVERIFY(registry.add(before.value()).ok());
    orch::RoleConfiguration c = orch::defaultRoleConfiguration("bass_specialist");
    c.providerProfile = before.value().id;
    c.model = before.value().model;
    c.budget.maxRequests = 4;
    const auto saved = orch::RoleConfigService(w.document()->workspaceService()->store()).save(c, 0, orch::TaskActor::user(), true, registry, {});
    QVERIFY2(saved.ok(), saved.ok() ? "" : saved.error().message.c_str());
    ComposerSessionService* svc = w.composerSession()->service();
    auto ai = std::make_shared<mgtest::RoleRecorder>();
    qt::ConsentRequest to;
    to.destination = QStringLiteral("http://localhost:1234");
    to.model = QStringLiteral("model-b");
    svc->setProviderSupplier([ai, to, id = QString::fromStdString(now.value().id)] {
        ComposerSessionService::ProviderAccess a{ai, to, {}};
        a.model = to.model;
        a.profile = id;
        return a;
    });
    int questions = 0;
    qt::ConsentStore allowed(d.filePath("consent.ini"));
    svc->setConsent(&allowed, [&questions](const qt::ConsentRequest&) {
        ++questions;
        return qt::ConsentScope::Session;
    });
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.roles = {"bass_specialist", "reviewer"};
    QVERIFY2(svc->startFromPlanText(QString::fromUtf8(kPlan), p), qPrintable(svc->statusText()));
    waitIdle(*svc);
    QCOMPARE(questions, 0);
    QCOMPARE(int(ai->sent().size()), 0);
    QVERIFY2(svc->roleNotice().contains(QStringLiteral("saved for model-a; this run uses model-b. Choose the AI again in Role settings to use it")), qPrintable(svc->roleNotice()));
}

MG_QTEST_MAIN(test_role_tool_option, TestRoleToolOption)
#include "test_role_tool_option.moc"
