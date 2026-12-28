// MG-1593 (CAP-0217 AC-1; carried MG-1588 AC-1): role tool turns and role tools off work in the composer session on main.
// Tools off sends no tool definitions and makes at most one provider turn per role, labelled as its own arm; tools on
// uses the chosen turns per role (kept in the resume record), labelled apart; the two refused combinations send nothing.
// Counting mock provider only (isMock true): nothing is sent over any network.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <mutex>

#include "composer_session.h"
#include "document.h"
#include "midigenesis/ai/provider.h"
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
    QTRY_VERIFY_WITH_TIMEOUT(!s.isRunning(), 120000);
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
}  // namespace

class TestRoleToolOption : public QObject {
    Q_OBJECT
private slots:
    void toolsOffIsItsOwnArm();
    void toolTurnsAreUsedAndKept();
    void refusedCombinationsSendNothing();
    void panelControl();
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
    auto* wsvc = doc.workspaceService();
    auto head = wsvc->snapshot("main");
    QVERIFY(head.ok());
    const ws::UtcTime t = ws::utcNow();
    ws::WorkspaceSessionRecord s{ws::processIdGenerator().next<ws::IdKind::Session>().value(), head->branch.id, ws::SessionMode::Guided,
                                 std::nullopt, "{}", ws::SessionStatus::Active, t, t};
    {  // let go at once: while a write is held, saving the song fails and a run waits (MG-4707)
        auto tx = wsvc->store().write();
        QVERIFY(tx.ok());
        QVERIFY(tx.value()->insertSession(s).ok() && tx.value()->commit().ok());
    }
    ComposerSessionService svc(&doc);
    svc.setDurableLoopSession(s.id);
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
    QVERIFY(mock->toolDefinitions.load() > 0);  // the tool-use arm offers tools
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

MG_QTEST_MAIN(test_role_tool_option, TestRoleToolOption)
#include "test_role_tool_option.moc"
