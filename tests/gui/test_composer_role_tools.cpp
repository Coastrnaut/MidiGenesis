// MG-611 composer role tools (offscreen, never shown): the composer session's "Let the AI use musical tools" switch is
// on by default with its cost note; with a tool-capable scripted mock provider the session's provider roles get a tool
// policy and the run log says a tool loop was offered (the mock is labelled a protocol test); switched off, no policy and
// no tools are sent; per-role switches from the Roles panel reach the policy; the Roles panel turns tools on by default
// for a tool-capable profile, off for offline, and shows the cost note. Scripted mock providers only: nothing is sent
// over any network.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QtTest>

#include <QTemporaryDir>

#include <mutex>

#include "../core_standalone/session_mode_fixture.h"
#include "composer_session.h"
#include "midigenesis/ai/privacy_summary.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/provider_profile.h"
#include "role_config_panel.h"

using namespace mg;
using namespace mg::gui;

#define WAIT_IDLE(p)                                       \
    do {                                                   \
        QTRY_VERIFY_WITH_TIMEOUT(!(p).isRunning(), 60000); \
        QCoreApplication::processEvents();                 \
    } while (0)

namespace {
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Tools fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

ai::StructuredResponse toolUse(const std::string& id, const std::string& tool, const std::string& input) {
    ai::StructuredResponse r;
    r.ok = true;
    r.toolCalls = {ai::ToolCall{id, tool, Json::parse(input).value()}};
    r.stopReason = ai::StopReason::ToolUse;
    r.stopReasonRaw = "tool_use";
    r.usage = {10, 5, 0, 0, true};
    return r;
}
ai::StructuredResponse endTurn(const std::string& text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = ai::StopReason::EndTurn;
    r.stopReasonRaw = "end_turn";
    r.usage = {20, 7, 0, 0, true};
    return r;
}
std::shared_ptr<ai::ScriptedModelProvider> scripted() {
    return std::make_shared<ai::ScriptedModelProvider>(
        "scripted-tools-mock", ai::localCompatibleCapabilities(false),
        std::vector<ai::StructuredResponse>{toolUse("c1", "song_summary", "{}"), endTurn(R"({"commentary":"Checked the song."})"),
                                            endTurn(R"({"commentary":"Fine."})"), endTurn(R"({"commentary":"Fine."})")});
}

// A theme and a patch whose notes are easy to find in a request.
const char* kNotesPlan =
    "MGL 1\nCOMPOSITION \"Scope fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\nTRACK LEAD { ROLE lead; THEME T }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n"
    "PATCH TRACK LEAD BARS 2..2 { NOTE F#6 AT BAR 2 BEAT 4 LENGTH 7/64 VELOCITY 113 }\n";

// Keeps every request; asks for the notes, the plan and the motifs once per tool loop, then ends the turn.
class AskingMock : public ai::ModelProvider {
public:
    explicit AskingMock(ai::ProviderCapabilities caps) : caps_(caps) {}
    std::string name() const override { return "asking-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return caps_; }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        std::lock_guard<std::mutex> lock(mutex_);
        requests_.push_back(req);
        if (req.tools.empty() || req.turns.size() > 1) return endTurn(R"({"commentary":"Done."})");
        auto r = toolUse("c1", "song_plan", "{}");
        r.toolCalls.push_back({"c2", "song_motifs", Json::object()});
        r.toolCalls.push_back({"c3", "song_notes", Json::parse(R"({"track":"LEAD","from_bar":1,"to_bar":2})").value()});
        return r;
    }
    std::vector<ai::StructuredRequest> requests() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return requests_;
    }

private:
    ai::ProviderCapabilities caps_;
    mutable std::mutex mutex_;
    std::vector<ai::StructuredRequest> requests_;
};

// The note data of kNotesPlan found in what the requests carry about the song (not in the tools' own descriptions).
QStringList noteDataIn(const std::vector<ai::StructuredRequest>& requests) {
    QStringList found;
    for (const auto& r : requests) {
        std::string s = r.system;
        for (const auto& t : r.turns) {
            s += "\n" + t.text;
            for (const auto& x : t.toolResults) s += "\n" + x.content;
        }
        for (const char* n : {"C5 E5 G5", "F#6 AT BAR", "7/64", "VELOCITY 113", "\"pitch\":", "\"velocity\":", "\"degrees\":", "\"durations\":"})
            if (s.find(n) != std::string::npos && !found.contains(QString::fromLatin1(n))) found << QString::fromLatin1(n);
    }
    return found;
}
}  // namespace

class TestComposerRoleTools : public QObject {
    Q_OBJECT
private slots:
    void toolsSwitchDefaultsOn() {
        StudioDocument doc;
        ComposerSessionPanel p(&doc);
        QVERIFY(p.toolsCheck() != nullptr);
        QVERIFY(p.toolsCheck()->isChecked());
        QVERIFY(p.toolsCheck()->text().contains("about 2x the cost"));
        QVERIFY(!p.toolsCheck()->accessibleName().isEmpty());
        QVERIFY(ComposerSessionService::toolCostNote().contains("more requests"));
    }

    void toolCapableProviderGetsToolLoop() {
        StudioDocument doc;
        ComposerSessionPanel p(&doc);
        auto mock = scripted();
        p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, {}, {}}; });
        p.service()->setRoleToolsDisabled([] { return std::set<std::string>{"mix_texture_reviewer"}; });
        p.providerCheck()->setChecked(true);
        p.callsBox()->setValue(8);
        QVERIFY(p.startFromPlan());
        WAIT_IDLE(p);
        const auto policy = p.service()->toolPolicy();
        QVERIFY(policy != nullptr);
        QVERIFY(policy->enabled && policy->registryTool);
        QVERIFY(policy->disabledRoles.count("mix_texture_reviewer") == 1);
        QVERIFY(!policy->allows("mix_texture_reviewer"));
        const QString log = p.logView()->toPlainText();
        QVERIFY2(log.contains("tool loop offered"), qPrintable(log));
        QVERIFY(log.contains("protocol test, not a real model"));
        QVERIFY(mock->calls() >= 1);
        QVERIFY(p.coordinator()->usage().providerCalls <= 8);
    }

    // MG-1227: in statistics-only mode the sentence is shown before consent and before the first request, no request of
    // the whole session (its prompts included) carries a note, and the session names the tools its roles work without.
    void statisticsOnlySessionSharesNoNotes() {
        for (const bool statisticsOnly : {true, false}) {
            QTemporaryDir dir;
            qt::ConsentStore consent(dir.filePath("s.ini"));
            StudioDocument doc;
            ComposerSessionPanel p(&doc);
            auto mock = std::make_shared<AskingMock>(ai::claudeCapabilities());  // a remote provider: consent is asked
            p.setPlanSupplier([] { return QString::fromUtf8(kNotesPlan); });
            qt::ConsentRequest request;
            request.providerName = "claude@api.anthropic.com";
            request.destination = "https://api.anthropic.com:443";
            request.model = "mock-model";
            request.statisticsOnly = statisticsOnly;
            p.setProviderSupplier([mock, request] { return ComposerSessionPanel::ProviderAccess{mock, request, {}}; });
            QString shown;
            std::size_t sentBefore = 0;
            p.setConsent(&consent, [&](const qt::ConsentRequest& r) {
                shown = qt::describeConsentRequest(r);
                sentBefore = mock->requests().size();
                return qt::ConsentScope::Session;
            });
            p.service()->setContentScopeSource([statisticsOnly] {
                return statisticsOnly ? orch::ContentScope::StatisticsOnly : orch::ContentScope::LiteralNotes;
            });
            p.providerCheck()->setChecked(true);
            p.callsBox()->setValue(8);
            QVERIFY(p.startFromPlan());
            WAIT_IDLE(p);
            QCOMPARE(shown.contains(QString::fromLatin1(ai::kStatisticsOnlyStatement)), statisticsOnly);
            QCOMPARE(sentBefore, std::size_t(0));
            const auto requests = mock->requests();
            QVERIFY(requests.size() >= 2);
            const QStringList found = noteDataIn(requests);
            const QString log = p.logView()->toPlainText();
            if (!statisticsOnly) {  // the control: the same session shares notes when the mode is off
                QVERIFY(!found.isEmpty());
                QVERIFY(p.service()->contentScopeNotice().isEmpty());
                continue;
            }
            QVERIFY2(found.isEmpty(), qPrintable(found.join(", ")));
            bool toolsOffered = false;
            for (const auto& r : requests)
                for (const auto& t : r.tools) {
                    toolsOffered = true;
                    QVERIFY2(t.name != "song_notes" && t.name != "song_plan" && t.name != "song_motifs" && t.name != "song_propose", t.name.c_str());
                }
            QVERIFY(toolsOffered);
            QVERIFY2(log.startsWith("Statistics only:") && log.contains("song.notes"), qPrintable(log));
        }
    }

    void switchedOffSendsNoTools() {
        StudioDocument doc;
        ComposerSessionPanel p(&doc);
        auto mock = scripted();
        p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        p.setProviderSupplier([mock] { return ComposerSessionPanel::ProviderAccess{mock, {}, {}}; });
        p.providerCheck()->setChecked(true);
        p.toolsCheck()->setChecked(false);
        QVERIFY(p.startFromPlan());
        WAIT_IDLE(p);
        QVERIFY(p.service()->toolPolicy() == nullptr);
        QVERIFY(!p.logView()->toPlainText().contains("tool loop offered"));
        QVERIFY(mock->lastRequest().tools.empty());
    }

    void offlineHasNoPolicy() {
        StudioDocument doc;
        ComposerSessionPanel p(&doc);
        p.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
        QVERIFY(p.startFromPlan());
        WAIT_IDLE(p);
        QVERIFY(p.service()->toolPolicy() == nullptr);
    }

    void rolesPanelDefaultsAndNote() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "roles", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        orch::SessionService sessions(store, ids, mgtest::StepClock{});
        ai::ProfileCapabilities caps;
        caps.toolUse = true;
        ai::ProviderProfileRegistry reg;
        auto local = ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://127.0.0.1:1234", "qwen-test-model", caps, "Local test profile").take();
        QVERIFY(reg.add(local).ok());
        RoleConfigPanel panel(song, sessions, reg);
        QVERIFY(panel.toolsNoteText().contains("about 2x the cost"));
        QVERIFY(panel.selectRole("melody_specialist"));
        QVERIFY(!panel.toolsEnabled());  // offline default
        QVERIFY(panel.selectProvider(QString::fromStdString(local.id)));
        QVERIFY(panel.toolsEnabled());  // tool-capable profile: on by default
        QVERIFY(panel.selectProvider(QString::fromUtf8(orch::kOfflineProfile)));
        QVERIFY(!panel.toolsEnabled());
    }
};

MG_QTEST_MAIN(test_composer_role_tools, TestComposerRoleTools)
#include "test_composer_role_tools.moc"
