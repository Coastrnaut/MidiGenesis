// MG-4864 (ruling 299): Enter and Escape never spend, delete, stop paid work or give consent. The real question boxes open
// offscreen the way the person reaches them, with no injected answer (a few are opened by another test, which the list names). Each gets Enter, Escape, the close button, the refusing and the
// accepting answer; the requests of a stand-in that counts as paid are counted. listMatchesSource() holds one row for each question box of
// the program and compares it with the source. Stand-ins and temporary folders only: no provider, key store or personal file.
#include "mg_test_main.h"
#include <QApplication>
#include <QAction>
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDirIterator>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QStatusBar>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <thread>

#include "../core_standalone/session_mode_fixture.h"
#include "../support/mock_http_server.h"
#include "ai_answer_box.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_new_song_window.h"
#include "ai_verb_panel.h"
#include "api_verb_transport.h"
#include "approval_inbox_panel.h"
#include "brief_editor.h"
#include "brief_panel.h"
#include "candidate_decisions_panel.h"
#include "claude_cli_test_util.h"
#include "cli_send_preview.h"
#include "cli_verb_transport.h"
#include "composer_session.h"
#include "consentdialog.h"
#include "context_action_dialog.h"
#include "document.h"
#include "factory_ask_view.h"
#include "factory_panel.h"
#include "factory_run_page.h"
#include "keys_panel.h"
#include "mainwindow.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/ai/factory_ask.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/send_rights.h"
#include "midigenesis/composer/prompt_history.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/durable_role_loops.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/session_controls.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/batch_store.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "prompt_history_panel.h"
#include "provider_studio.h"
#include "panels.h"
#include "resume_choice.h"
#include "revision_request_panel.h"
#include "role_config_panel.h"
#include "session_controls_bar.h"
#include "storage_dialog.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
namespace ar = mg::ai::apiroute;
namespace fac = mg::ai::factory;
namespace fs = std::filesystem;
namespace sr = mg::ai::sendrights;

namespace {

// ---- the person's five answers ----
enum class Answer { Enter, Escape, Close, No, Yes };  // Close: the close button of the question's window
const Answer kAnswers[] = {Answer::Enter, Answer::Escape, Answer::Close, Answer::No, Answer::Yes};
const char* nameOf(Answer a) {
    switch (a) {
    case Answer::Enter: return "Enter";
    case Answer::Escape: return "Escape";
    case Answer::Close: return "Close";
    case Answer::No: return "No";
    case Answer::Yes: return "Yes";
    }
    return "";
}

// Answers the one question whose text contains `words`. Any other modal window is noted and closed.
class Person : public QObject {
public:
    Person(Answer a, QString words) : answer_(a), words_(std::move(words)) {
        connect(&timer_, &QTimer::timeout, this, [this] { look(); });
        timer_.start(20);
    }
    int asked = 0;
    QStringList others;

private:
    void look() {
        QWidget* w = QApplication::activeModalWidget();
        if (!w || !w->isVisible()) {
            answered_ = nullptr;
            return;
        }
        if (w == answered_) return;  // on macOS a box closes 100 ms after Escape, and another Escape begins that time again
        if (asked && w == under_) return;  // the question has gone, but the program has not gone on yet: this window was there before it
        auto* box = qobject_cast<QMessageBox*>(w);
        auto* consent = qobject_cast<ConsentDialog*>(w);
        auto* resume = qobject_cast<ResumeChoiceDialog*>(w);
        auto* offer = qobject_cast<LocalModelOfferDialog*>(w);
        const QString text = box ? box->text() : consent  ? QStringLiteral("consent dialog")
                             : resume ? QStringLiteral("resume choice")
                             : offer  ? QStringLiteral("local model offer")
                                      : QString::fromLatin1(w->metaObject()->className());
        if (!text.contains(words_)) {
            others << text;
            w->close();
            return;
        }
        ++asked;
        answered_ = w;
        if (answer_ == Answer::Enter || answer_ == Answer::Escape) {  // to the widget that has the focus, as the window system does it
            QWidget* target = w->focusWidget() ? w->focusWidget() : w;
            QTest::keyClick(target, answer_ == Answer::Enter ? Qt::Key_Return : Qt::Key_Escape);
            return;
        }
        if (answer_ == Answer::Close) {
            w->close();
            return;
        }
        QPushButton* press = nullptr;
        if (consent) {
            press = w->findChild<QPushButton*>(answer_ == Answer::Yes ? QStringLiteral("consentAllow") : QStringLiteral("consentDeny"));
        } else if (resume) {
            press = answer_ == Answer::Yes ? resume->resumeButton() : resume->notNowButton();
        } else if (offer) {
            press = answer_ == Answer::Yes ? offer->useButton() : offer->cancelButton();
        } else if (box) {
            const std::initializer_list<QMessageBox::ButtonRole> yes{QMessageBox::YesRole, QMessageBox::AcceptRole, QMessageBox::DestructiveRole};
            const std::initializer_list<QMessageBox::ButtonRole> no{QMessageBox::NoRole, QMessageBox::RejectRole};
            for (const auto role : answer_ == Answer::Yes ? yes : no)
                for (auto* b : box->buttons())
                    if (!press && box->buttonRole(b) == role) press = qobject_cast<QPushButton*>(b);
        }
        if (press) press->click();
        else w->close();
    }
    Answer answer_;
    QString words_;
    QPointer<QWidget> answered_;
    QPointer<QWidget> under_ = QApplication::activeModalWidget();
    QTimer timer_;
};
#define ONE_QUESTION(person, answer)                                                                                                  \
    do {                                                                                                                               \
        QVERIFY2((person).others.isEmpty(), qPrintable((person).others.join(QStringLiteral(" | "))));                                  \
        QVERIFY2((person).asked == 1, qPrintable(QStringLiteral("%1: %2 questions").arg(QLatin1String(nameOf(answer))).arg((person).asked))); \
    } while (0)

std::string readText(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}
std::string fixture(const std::string& rel) { return readText(std::string(MG_FIXTURE_DIR) + "/" + rel); }

// The stand-in that counts as paid: every request that reaches it is one that would have cost money.
class Paid : public ai::ModelProvider {
public:
    explicit Paid(ai::ProviderCapabilities c = ai::localCompatibleCapabilities(false), std::string text = R"({"commentary":"Checked the song."})")
        : caps_(c), text_(std::move(text)) {}
    std::string name() const override { return "counts-as-paid-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return caps_; }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        ++calls;
        ai::StructuredResponse out;
        out.isMock = true;
        out.providerName = name();
        out.providerKind = caps_.kind;
        out.model = r.model;
        if (down) {
            out.failure = ai::makeFailure(ai::FailureKind::Network, "mock.down", "not reachable (mock)");
            return out;
        }
        out.ok = true;
        out.text = text_;
        out.stopReason = ai::StopReason::EndTurn;
        out.stopReasonRaw = "end_turn";
        out.requestId = "req-mock-1";
        out.usage = {10, 20, 0, 0, true};
        return out;
    }
    std::atomic<int> calls{0};
    std::atomic<bool> down{false};

private:
    ai::ProviderCapabilities caps_;
    std::string text_;
};
class Forwarder : public ai::ModelProvider {
public:
    explicit Forwarder(std::shared_ptr<Paid> p) : p_(std::move(p)) {}
    std::string name() const override { return p_->name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return p_->capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override { return p_->send(r); }

private:
    std::shared_ptr<Paid> p_;
};

class MemoryStore : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};

std::shared_ptr<ar::ApiVerbRoute> apiRoute(std::shared_ptr<ai::ModelProvider> p, const QString& folder) {
    ar::Options o;
    o.model = "claude-test-model";
    o.keyLabel = "studio";
    o.capMicros = 5'000'000;
    o.maxOutputTokens = 2000;
    o.folder = fs::path(folder.toStdWString());
    ai::ModelPrice price;
    price.model = o.model;
    price.inputPerMTok = 1.0;
    price.outputPerMTok = 5.0;
    (void)o.prices.set(price);
    return ar::ApiVerbRoute::create(std::move(p), std::move(o)).value();
}

// A chart song that was read from a MIDI file (as the import marks it).
struct ImportedChart {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    ImportedChart() {
        svc.emplace(ws::WorkspaceService::create(store, "safe-questions").take());
        ws::Actor person = ws::Actor::user();
        person.fileImport = true;
        (void)ws::chartproj::importChart(*svc, "main", fixture("ai_verbs/industrial-small.mgchart"), chart::Dialect::Industrial, "claude-test", person);
        auto head = svc->snapshot("main").value();
        Composition c = head.envelope.score;
        c.metadata[kSourceKey] = "smf-import";
        ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::ManualEdit, "mark", "mark", {}};
        (void)svc->commit(req, ws::Actor::user());
    }
};
Composition importedSong() {
    Composition c = mgtest::modeSong();
    c.metadata[kSourceKey] = "smf-import";
    return c;
}
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Safe questions\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

// ---- the studio's window with a stand-in for Claude and one for the model on this computer ----
struct Window {
    QTemporaryDir d;
    std::shared_ptr<MemoryStore> store = std::make_shared<MemoryStore>();
    std::shared_ptr<Paid> claude = std::make_shared<Paid>(ai::claudeCapabilities());
    std::shared_ptr<Paid> local = std::make_shared<Paid>();
    std::unique_ptr<MainWindow> w;

    static qt::ProviderSettings settings(qt::ProviderChoice choice) {
        qt::ProviderSettings ps;
        ps.provider = choice;
        ps.claudeModel = "claude-opus-mock-8";
        ps.localEndpoint = "http://127.0.0.1:1/v1";
        ps.localModel = "test/mock-local-27b";
        return ps;
    }
    void open(qt::ProviderChoice first) {
        {
            QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
            qt::saveProviderSettings(s, settings(first));
            qt::NetworkSettings net;
            net.mode = qt::NetworkMode::ApprovedRemote;
            net.allowlist.push_back({QStringLiteral("api.anthropic.com"), 443, QStringLiteral("Anthropic API"), true});  // the stand-in is never contacted there
            qt::saveNetworkSettings(s, net);
        }
        store->items[QString::fromLatin1(qt::kClaudeCredentialTarget)] = QStringLiteral("sk-ant-api03-fake-safe-questions-key-0000000000");
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = d.filePath("safe.mgworkspace");
        o.credentialStore = store;
        w = std::make_unique<MainWindow>(o);
        w->providerFactory().setAdapterBuilder([c = claude, l = local](const qt::AdapterSpec& s) -> std::unique_ptr<ai::ModelProvider> {
            return std::make_unique<Forwarder>(s.kind == ai::ProviderKind::LocalCompatible ? l : c);
        });
    }
    // One request the way the studio's AI actions make it; false when no provider was given.
    bool ask() {
        auto* conn = findStudioAiConnection(w.get());
        if (!conn) return false;
        const auto r = conn->route(qt::ProviderEntryPoint::StudioComposeClaude, "planning a song");
        if (!r.provider) return false;
        ai::StructuredRequest req;
        req.content = ai::SongContent::noSong();
        req.model = r.model.toStdString();
        req.maxTokens = 100;
        req.turns.push_back(ai::ChatTurn{"user", "a plan please", {}, {}});
        (void)r.provider->send(req);
        for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
        return true;
    }
};

// ---- a factory run whose sends count and wait until the test lets them end ----
struct Gate {
    std::atomic<int> sends{0};
    std::atomic<bool> release{true};
} gGate;
class HeldSender : public fac::RouteSender {
public:
    explicit HeldSender(std::unique_ptr<fac::RouteSender> inner) : inner_(std::move(inner)) {}
    fac::SendOutcome send(const ai::StructuredRequest& req, const fs::path& dir) override {
        ++gGate.sends;
        for (int i = 0; i < 6000 && !gGate.release; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        return inner_->send(req, dir);
    }

private:
    std::unique_ptr<fac::RouteSender> inner_;
};
class HeldRoute : public fac::Route {
public:
    explicit HeldRoute(std::unique_ptr<fac::Route> inner) : inner_(std::move(inner)) {}
    std::string name() const override { return inner_->name(); }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return false; }
    Json identity() const override { return inner_->identity(); }
    std::unique_ptr<fac::RouteSender> makeSender() override { return std::make_unique<HeldSender>(inner_->makeSender()); }

private:
    std::unique_ptr<fac::Route> inner_;
};
Result<std::unique_ptr<fac::Route>> heldMock(const fac::Arm& arm, const fs::path&) {
    if (arm.route != "mock") return Result<std::unique_ptr<fac::Route>>::fail("factory.route_unavailable", "only the mock route is in this test");
    auto r = fac::makeMockRoute(arm);
    if (!r.ok()) return r.error();
    return std::unique_ptr<fac::Route>(std::make_unique<HeldRoute>(std::move(r).take()));
}
struct FactoryWindow {
    QTemporaryDir d;
    fs::path run;
    std::unique_ptr<FactoryPanel> panel;
    FactoryRunPage* page = nullptr;

    FactoryWindow() {
        const fs::path root(d.path().toStdWString());
        run = root / "run";
        const auto put = [&root](const char* name, const char* text) { std::ofstream(root / name, std::ios::binary) << text; };
        put("mock.json", "{\"schema\":\"mg.factory.mock/1\",\"default\":{\"text\":\"SONG \\\"x\\\"\\nEND OF SONG\\n\"},\"briefs\":{}}");
        put("arm.json", R"({"schema":"mg.factory.arm/1","route":"mock","model":"mock-model","mock":"mock.json"})");
        put("cells.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a fast funk song","seed":1},)"
                          R"({"number":2,"title":"Two","brief":"a slow song about rain","seed":2},{"number":3,"title":"Three","brief":"a march in five","seed":3}]})");
        panel = std::make_unique<FactoryPanel>(nullptr, d.filePath(QStringLiteral("settings.ini")));
        page = new FactoryRunPage(&heldMock, panel.get());
        panel->setRunPage(page);
        panel->show();
        panel->tabs()->setCurrentWidget(page);
        panel->setRunDir(d.filePath(QStringLiteral("run")));
        page->findChild<QLineEdit*>(QStringLiteral("factoryArmFile"))->setText(d.filePath(QStringLiteral("arm.json")));
        page->findChild<QLineEdit*>(QStringLiteral("factoryPoolFile"))->setText(d.filePath(QStringLiteral("cells.json")));
        page->findChild<QSpinBox*>(QStringLiteral("factoryJobs"))->setValue(1);
    }
};

class FakeVault : public ai::KeyVault {
public:
    Status put(const std::string& label, const std::string& secret) override {
        keys[label] = secret;
        return okStatus();
    }
    Result<bool> remove(const std::string& label) override { return keys.erase(label) > 0; }
    bool has(const std::string& label) const override { return keys.count(label) > 0; }
    std::map<std::string, std::string> keys;
};

// ---- the list of every question box of the program ----
enum class Kind {
    Risky,     // the other answer sends, spends, allows, deletes, replaces or stops something: the preset is the refusing one
    KeepsWork,  // Enter saves, restores or goes on without a loss; Escape changes nothing
    Message    // one button
};
struct Question {
    const char* file;    // under src/
    const char* title;   // as written in the source
    const char* preset;  // the preset answer as written in the source; "none" = none is named
    Kind kind;
    // The test that answers the real box: a slot here, or "file::slot" of another test in tests/gui. A risky box that no test
    // opens says why: "source only: ...". Its preset and Escape answer are compared with the source all the same.
    const char* opened;
    const char* escape = "auto";  // the Escape answer as written in the source; "auto" = none is named, Qt takes No or Cancel
};
const Question kQuestions[] = {
    {"gui/ai_answer_box.cpp", "The AI's answer isn't saved", "back", Kind::Risky, "answerThatWouldBeLost", "back"},
    {"gui/ai_answer_box.cpp", "Delete the reply", "No", Kind::Risky, "deleteTheReply", "No"},
    {"gui/ai_connection.cpp", "Use Claude for this request?", "No", Kind::Risky, "claudeAfterLocalFailure", "No"},
    {"gui/ai_connection.cpp", "Connect AI", "deny", Kind::Risky, "test_mg2576_retired_model_studio::asksBeforeTheLook", "deny"},
    {"gui/ai_connection.cpp", "Connect AI", "No", Kind::Risky, "test_mg2576_retired_model_studio::reopenAnnounces", "No"},
    {"gui/ai_connection.cpp", "Connect AI", "none", Kind::Message, ""},
    {"gui/ai_song_flow.cpp", "Start generation", "No", Kind::Risky, "test_ai_song_flow::unclearRunIsAskedOnce"},  // MG-4871
    {"gui/ai_verb_panel.cpp", "The AI is still working", "keep", Kind::Risky, "test_verb_reply_kept::runningPaidRequestIsAskedAbout", "keep"},
    {"gui/ai_verb_panel.cpp", "Imported song", "No", Kind::Risky, "importedSongInTheAiPanel", "No"},
    {"gui/api_verb_transport.cpp", "Claude API for this song", "No", Kind::Risky, "apiConsent"},
    {"gui/api_verb_transport.cpp", "title", "none", Kind::Message, ""},  // calls without an end; Ok only
    {"gui/api_verb_transport.cpp", "Cost record of the Claude API", "No", Kind::Risky, "source only: Yes starts a new cost record; the send still asks for consent"},
    {"gui/brief_editor.cpp", "Personal details in the brief", "cancel", Kind::Risky, "test_brief_personal_gui::defaultBoxCancelsOnEscape", "cancel"},
    {"gui/brief_editor.cpp", "Send a repair request?", "No", Kind::Risky, "repairRequest", "No"},
    {"gui/cli_send_preview.cpp", "Allow Claude Code (subscription)?", "deny", Kind::Risky, "cliConsent"},
    {"gui/compare_dock.cpp", "Accept the candidate", "No", Kind::Risky, "test_mg5370_accepts_changed_branch::acceptNoKeepsTheBranch", "No"},
    {"gui/composer_session.cpp", "Imported song", "No", Kind::Risky, "importedSongInTheComposerSession", "No"},
    {"gui/composer_session.cpp", "Start a new composer session", "No", Kind::Risky, "source only: no send, consent or paid work"},
    {"gui/composer_session.cpp", "Resume interrupted run", "cancel", Kind::Risky, "test_mg4765_resume_model::anotherModelIsAsked", "cancel"},
    {"gui/composer_session.cpp", "Resume interrupted run", "cancel", Kind::Risky, "test_mg4765_resume_model::toolsSwitchedOffAsks", "cancel"},
    {"gui/composer_session.cpp", "Resume interrupted run", "cancel", Kind::Risky, "source only: asks about a run of an older version, whose answers are not all kept", "cancel"},
    {"gui/composer_session.cpp", "Answer not in the song", "cancel", Kind::Risky, "answerLost", "cancel"},
    {"gui/context_action_dialog.cpp", "The AI is still working", "keep", Kind::Risky, "test_mg4443_actions_reach_the_model::closingTheWindowAsks", "keep"},
    {"gui/context_action_dialog.cpp", "The AI's answer isn't saved", "back", Kind::Risky, "test_unstored_action_answer::closingTheWindowAsks", "back"},
    {"gui/context_action_dialog.cpp", "Imported song", "No", Kind::Risky, "importedSongInAnAiAction", "No"},
    {"gui/experiment_monitor_panel.cpp", "title", "No", Kind::Risky, "source only: no send, consent or paid work"},
    {"gui/export_assistant_dialog.cpp", "Replace existing files?", "cancel", Kind::Risky, "source only: no send, consent or paid work"},
    {"gui/factory_batch_close.cpp", "A batch of songs is being made", "back", Kind::Risky, "test_mg4850_close_batch::runPageWindowAsks", "back"},
    {"gui/factory_batch_close.cpp", "A batch of songs isn't finished", "back", Kind::Risky, "test_mg4850_close_batch::waitingBatchIsNotLost", "back"},
    {"gui/factory_batch_notice.cpp", "A batch of songs isn't finished", "back", Kind::Risky, "test_mg4850_close_batch::nextStartNamesThePausedBatch", "back"},
    {"gui/factory_run_page.cpp", "Rerun an uncertain cell?", "No", Kind::Risky, "rerunCell"},
    {"gui/factory_run_page.cpp", "Send this song again?", "No", Kind::Risky, "rerunAfterALimit"},
    {"gui/keys_panel.cpp", "Remove key", "keep", Kind::Risky, "removeKey", "keep"},
    {"gui/lock_warning_box.cpp", "Locked material affected", "cancel", Kind::Risky, "source only: no send, consent or paid work", "cancel"},
    {"gui/mainwindow.cpp", "Settings file damaged", "message", Kind::Message, ""},
    {"gui/mainwindow.cpp", "Unsaved changes", "none", Kind::KeepsWork, ""},  // Save is the first button
    {"gui/mainwindow.cpp", "New song", "Save", Kind::KeepsWork, "", "Cancel"},
    {"gui/mainwindow.cpp", "Recover", "Yes", Kind::KeepsWork, ""},  // No keeps the journal and offers it again
    {"gui/mainwindow.cpp", "Restore backup", "message", Kind::Message, ""},
    {"gui/mainwindow.cpp", "Export portable archive", "message", Kind::Message, ""},
    {"gui/mainwindow.cpp", "Export portable archive", "message", Kind::Message, ""},
    {"gui/mainwindow.cpp", "Import portable archive", "message", Kind::Message, ""},
    {"gui/mainwindow.cpp", "Backup status", "message", Kind::Message, ""},
    {"gui/mainwindow.cpp", "About MidiGenesis", "message", Kind::Message, ""},
    {"gui/mainwindow.cpp", "Recover song", "recover", Kind::KeepsWork, "", "readOnly"},  // Escape opens read-only
    {"gui/mainwindow.cpp", "Replace bundle", "cancelButton", Kind::Risky, "source only: no send, consent or paid work"},
    {"gui/mainwindow.cpp", "title", "Cancel", Kind::Risky, "source only: no send, consent or paid work", "Cancel"},      // private parts
    {"gui/mainwindow.cpp", "title", "Save", Kind::KeepsWork, "", "Cancel"},    // unsaved changes
    {"gui/mainwindow.cpp", "Song text", "none", Kind::Message, ""},  // Ok only
    {"gui/mainwindow.cpp", "Autosave is off for this song", "none", Kind::Message, ""},  // MG-4922: Ok only; it stops nothing
    {"gui/mainwindow.cpp", "Import MIDI", "Cancel", Kind::Risky, "source only: no send, consent or paid work", "Cancel"},
    {"gui/mainwindow.cpp", "Restore version", "No", Kind::Risky, "source only: no send, consent or paid work"},
    {"gui/mainwindow.cpp", "Promote candidate", "No", Kind::Risky, "source only: no send, consent or paid work"},
    {"gui/mainwindow.cpp", "Changes not saved", "qobject_cast<QPushButton*>(retry)", Kind::KeepsWork, "", "cancel"},  // tries the save again
    {"gui/mainwindow.cpp", "New song", "qobject_cast<QPushButton*>(newSong ? newSong : cancel)", Kind::KeepsWork, "", "cancel"},  // the open song stays
    {"gui/mainwindow.cpp", "Upgrade this song?", "dontOpen", Kind::Risky, "test_mg5235_ask_before_upgrade::startWithSong", "dontOpen"},
    {"gui/mainwindow.cpp", "The AI is still working", "keep", Kind::Risky, "closeStudioDuringASend", "keep"},
    {"gui/mainwindow.cpp", "A recording isn't decided yet", "back", Kind::Risky, "test_close_asks_about_a_take::goBackKeepsTheTake", "back"},
    // One box with two titles; the comparison reads the first. As "The AI's answer isn't saved": test_unsaved_answer_kept::closingAsks.
    {"gui/mainwindow.cpp", "A rejection isn't saved", "back", Kind::Risky, "test_unsaved_answer_kept::unstoredRejectionAsks", "back"},
    {"gui/mainwindow.cpp", "Replace files", "No", Kind::Risky, "test_planned_midi_export::questionBox"},  // MG-4754
    {"gui/mainwindow.cpp", "Start a new count", "No", Kind::Risky, "newCountOfTheComposeRecord"},  // MG-5309
    {"gui/mainwindow.cpp", "Compose with Claude", "message", Kind::Message, ""},  // MG-5309: requests that were cut off; OK only
    {"gui/mainwindow.cpp", "Model on this computer", "message", Kind::Message, "", "auto"},  // a warning with OK only; it sends and stops nothing
    {"gui/mainwindow.cpp", "Salvage report", "message", Kind::Message, "", "auto"},  // MG-5385: OK only, after the salvage is done
    {"gui/mainwindow.cpp", "Salvage restore", "message", Kind::Message, "", "auto"},  // MG-5385: no song file; nothing was created
    {"gui/mainwindow.cpp", "Salvage restore", "message", Kind::Message, "", "auto"},  // MG-5385: nothing was salvaged; OK only
    // MG-4942: Go back keeps the window and the text; only "Close anyway (discard)" loses it.
    {"gui/mainwindow.cpp", "Text not stored with the song", "back", Kind::Risky, "test_mg4942_brief_follows_branch::closingSaysWhereTheTextIs", "back"},
    {"gui/panels.cpp", "Delete composition", "No", Kind::Risky, "source only: no send, consent or paid work"},
    // MG-5429: No means that the other Claude account does not pay and nothing is sent.
    {"gui/panels.cpp", "Another Claude account", "No", Kind::Risky, "source only: No sends nothing and no other account pays", "No"},
    // MG-5385: Close makes no new song and leaves the damaged one unchanged.
    {"gui/salvage_dialog.cpp", "Salvage restore", "close", Kind::Risky, "source only: Close creates and changes nothing", "close"},
    {"gui/preference_feedback_panel.cpp", "Reset choices", "No", Kind::Risky, "source only: no send, consent or paid work"},
    {"gui/private_marks_panel.cpp", "windowTitle()", "no", Kind::Risky, "source only: sends nothing by itself", "no"},
    {"gui/prompt_history_panel.cpp", "Delete this request?", "No", Kind::Risky, "eraseRequest"},
    {"gui/provider_studio.cpp", "Delete transcripts", "No", Kind::Risky, "test_mg4965_transcripts_ask_first::allAsksFirst"},
    {"gui/provider_studio.cpp", "Is this the same Claude account?", "No", Kind::Risky, "sameAccountOfABatch"},
    {"gui/recovery_prompt.cpp", "Discard recovery journal", "keep", Kind::Risky, "source only: no send, consent or paid work", "keep"},
    {"gui/recovery_prompt.cpp", "Edits that were not saved", "putBack", Kind::KeepsWork, "", "later"},
    {"gui/recovery_prompt.cpp", "Discard unsaved edits", "keep", Kind::Risky, "source only: no send, consent or paid work", "keep"},
    {"gui/revision_request_panel.cpp", "Send again", "No", Kind::Risky, "sendAgain"},
    {"gui/role_config_panel.cpp", "Consent needed", "No", Kind::Risky, "consentOfARole"},
    {"gui/session_controls_bar.cpp", "Cancel run", "No", Kind::Risky, "cancelRun"},
    {"gui/merge_dialog.cpp", "Merge from branch", "No", Kind::Risky, "test_mg5350_changed_branch::mergeNoKeepsTheBranch"},
    {"gui/session_controls_bar.cpp", "Promote draft", "No", Kind::Risky, "source only: no send, consent or paid work"},
    {"gui/side_by_side_panel.cpp", "Promote candidate", "No", Kind::Risky, "source only: no send, consent or paid work"},
    {"gui/storage_dialog.cpp", "Remove candidates", "No", Kind::Risky, "removeCandidates"},
    {"gui/storage_dialog.cpp", "Remove candidates", "No", Kind::Risky, "test_studio_storage::leftOverChangesAskAgain"},  // the second question
    {"gui/studio_start.cpp", "QApplication::applicationName()", "message", Kind::Message, "", "auto"},
    {"gui/template_panel.cpp", "Replace the brief?", "No", Kind::Risky, "source only: no send, consent or paid work"},
    {"gui/track_manager_panel.cpp", "Remove track", "no", Kind::Risky, "source only: no send, consent or paid work", "no"},
    {"gui/transcript_controls.cpp", "Delete transcripts", "No", Kind::Risky, "source only: no send, consent or paid work"},
};
const std::set<QString> kRefusing{"No", "Cancel", "cancel", "cancelButton", "keep", "deny", "back", "no", "dontOpen", "close"};  // close: MG-5385 salvage question, Close creates nothing

// The question boxes in one source file, as "file | title | preset | Escape answer".
QStringList boxesIn(const QString& file, QString text) {
    QStringList lines = text.split(QLatin1Char('\n'));
    for (QString& line : lines)
        if (const auto at = line.indexOf(QStringLiteral("//")); at >= 0 && !line.contains(QStringLiteral("://"))) line.truncate(at);
    text = lines.join(QLatin1Char('\n'));
    // Plain strings: moc misreads raw strings with an open bracket and then finds no test class in this file.
    static const QRegularExpression start(QStringLiteral(
        "QMessageBox::(question|warning|information|critical|about)\\s*\\(|(?:new\\s+QMessageBox|make_unique<QMessageBox>|QMessageBox\\s+\\w+)\\s*[({]"));
    static const QRegularExpression words(QStringLiteral("(?:tr|words)\\(\"([^\"]*)\""));
    static const QRegularExpression preset(QStringLiteral("[.>]setDefaultButton\\(([^;]*)\\);"));
    static const QRegularExpression escape(QStringLiteral("[.>]setEscapeButton\\(([^;]*)\\);"));
    std::vector<QRegularExpressionMatch> found;
    for (auto it = start.globalMatch(text); it.hasNext();) found.push_back(it.next());
    QStringList out;
    for (std::size_t i = 0; i < found.size(); ++i) {
        qsizetype at = found[i].capturedEnd();
        int depth = 1;
        bool quoted = false;
        QStringList args{QString()};
        for (; at < text.size() && depth > 0; ++at) {
            const QChar c = text[at];
            if (quoted) {
                args.last() += c;
                if (c == QLatin1Char('\\') && at + 1 < text.size()) args.last() += text[++at];
                else if (c == QLatin1Char('"')) quoted = false;
                continue;
            }
            if (c == QLatin1Char('"')) quoted = true;
            else if (QStringLiteral("([{").contains(c)) ++depth;
            else if (QStringLiteral(")]}").contains(c)) --depth;
            else if (c == QLatin1Char(',') && depth == 1) {
                args << QString();
                continue;
            }
            if (depth > 0) args.last() += c;
        }
        const QString second = args.value(1).trimmed();  // the title
        const auto tr = words.match(second);
        const QString call = found[i].captured(1);
        QString answer = QStringLiteral("none"), left = QStringLiteral("auto");
        if (call == QLatin1String("question")) {
            if (args.size() > 4) answer = args[4].trimmed();
        } else if (!call.isEmpty()) {
            answer = QStringLiteral("message");
        } else {
            const qsizetype end = i + 1 < found.size() ? found[i + 1].capturedStart() : text.size();
            if (const auto m = preset.match(text.mid(at, std::min<qsizetype>(end - at, 2500))); m.hasMatch()) answer = m.captured(1);
            if (const auto m = escape.match(text.mid(at, std::min<qsizetype>(end - at, 2500))); m.hasMatch()) left = m.captured(1);
        }
        out << QStringLiteral("%1 | %2 | %3 | %4").arg(file, tr.hasMatch() ? tr.captured(1) : second, answer.remove(QStringLiteral("QMessageBox::")),
                                                       left.remove(QStringLiteral("QMessageBox::")));
    }
    return out;
}

// MG-5007: every window of the program that is a dialog, and why Enter in one of its fields sends, allows, deletes and stops nothing:
// the test that presses Enter (as in kQuestions), or a reason. The comparison finds a new dialog that has no row.
struct Dialog {
    const char* name;  // the class, or the file (under src/) that builds a plain QDialog
    const char* proof;
};
const Dialog kDialogs[] = {
    {"AiNewSongWindow", "enterInTheNewSongWindow"},
    {"CliKeptRepliesDialog", "source only: MG-4903 lists kept answers and writes, deletes and sends nothing; no button is the default"},
    {"CliSendPreviewDialog", "enterInTheSendWindow"},
    {"CompositionWizard", "enterInAFieldOfCompose"},
    {"ConnectClaudeDialog", "test_connect_claude_dialog::layoutAndAccessibility"},
    {"ConsentDialog", "consentDialogOfTheStudio"},
    {"ContextActionDialog", "enterInAFieldOfAnAiAction"},
    {"ExportAssistantDialog", "source only: writes files of the song; asks before it replaces one"},
    {"ExtensionsDialog", "enterInTheExtensionsWindow"},
    {"FactoryAskView", "factoryAskWindow"},
    {"GuidedTourDialog", "source only: shows text"},
    {"HistorySearchDialog", "source only: searches the song's history"},
    {"ImportPreviewDialog", "source only: imports the chosen file"},
    {"KeptPlansWindow", "source only: making the song is not preset and sends nothing; deleting an answer asks first"},
    {"KeyboardReferenceDialog", "source only: shows text"},
    {"KeyboardShortcutsDialog", "source only: changes keys"},
    {"LocalModelOfferDialog", "localModelOffer"},
    {"LyricFitDialog", "source only: saves lyrics in the song"},
    {"MergeDialog", "source only: merges versions of the song; Undo takes it back"},
    {"MidiDevicesDialog", "source only: lists MIDI devices"},
    {"PayloadInspectorDialog", "source only: 'Do not send' is preset"},
    {"PrivateMarksDialog", "source only: no button is preset"},
    {"PromoteDialog", "source only: MG-5379 Cancel is the default button; the two ways to promote take a click or Space"},
    {"ProviderHandoffDialog", "source only: no button is preset, and nothing is sent until a task runs"},
    {"QuickStartWizard", "source only: makes a song folder and stores the choice of a provider; sends nothing"},
    {"RefusedPlanDialog", "source only: checks the typed plan on this computer"},
    {"RegisterPlannerDialog", "source only: applies a proposal to the song; Undo takes it back"},
    {"ResumeChoiceDialog", "resumeChoice"},
    {"SalvageReportDialog", "source only: MG-5385 shows the report of a salvage that is done; Close only"},
    {"SettingsWindow", "test_settings_window::enterPressesNoButton"},
    {"StartScreenDialog", "source only: opens the page or window that connects an AI; sends nothing"},
    {"StorageDialog", "enterInTheStorageWindow"},
    {"TakeReviewDialog", "source only: Keep is preset"},
    {"TranscriptControlsDialog", "source only: Apply stores the box that the person ticked; each deletion asks first"},
    {"gui/approval_inbox_panel.cpp", "source only: Save keeps an edit beside the original"},
    {"gui/mainwindow.cpp", "source only: the choices of a MIDI export"},
    {"gui/provider_studio.cpp", "removeKey"},
};

QStringList dialogsIn(const QString& file, const QString& text) {
    static const QRegularExpression own(QStringLiteral("class (\\w+)(?: final)? : public QDialog\\b"));
    static const QRegularExpression plain(QStringLiteral("\\bQDialog \\w+\\(|\\bnew QDialog\\("));
    QStringList out;
    for (auto it = own.globalMatch(text); it.hasNext();) out << it.next().captured(1);
    for (auto it = plain.globalMatch(text); it.hasNext(); (void)it.next()) out << file;
    return out;
}

// The buttons of one source file that Enter in a field may press: a preset one, or one that isn't taken out of Qt's choice.
QStringList pressedByEnter(const QString& text) {
    static const QRegularExpression made(QStringLiteral("(\\w+) = [^;\\n]*new QPushButton\\("));
    static const QRegularExpression preset(QStringLiteral("(\\w+)->setDefault\\(true\\)|new QDialogButtonBox"));
    QStringList out;
    for (auto it = made.globalMatch(text); it.hasNext();) {
        const QString name = it.next().captured(1);
        if (!text.contains(name + QStringLiteral("->setAutoDefault(false);"))) out << name;
    }
    for (auto it = preset.globalMatch(text); it.hasNext();) out << it.next().captured(0);
    return out;
}

// "file | title | preset | Escape answer" as the line of kQuestions that a builder copies.
QString rowsOf(const QStringList& boxes) {
    QStringList out;
    for (const QString& box : boxes) {
        const QStringList part = box.split(QStringLiteral(" | "));
        out << QStringLiteral("    {\"%1\", \"%2\", \"%3\", Kind::%4, \"\", \"%5\"},")
                   .arg(part.value(0), part.value(1), part.value(2),
                        part.value(2) == QLatin1String("message") ? QStringLiteral("Message") : QStringLiteral("Risky"), part.value(3));
    }
    return out.isEmpty() ? QStringLiteral("    (nothing)") : out.join(QLatin1Char('\n'));
}

}  // namespace

class TestSafeQuestions : public QObject {
    Q_OBJECT
private slots:
    void init() { forget(); }
    void cleanup() { forget(); }

    void importedSongInTheAiPanel();
    void importedSongInTheComposerSession();
    void importedSongInAnAiAction();
    void enterInAFieldOfAnAiAction();
    void enterInTheNewSongWindow();
    void enterInTheSendWindow();
    void enterInAFieldOfCompose();
    void enterInTheExtensionsWindow();
    void thePanelNamesItsWindow();
    void claudeAfterLocalFailure();
    void apiConsent();
    void cliConsent();
    void consentDialogOfTheComposerSession();
    void consentDialogOfTheStudio();
    void consentDialogOfTheProviderStudio();
    void sameAccountOfABatch();
    void answerLost();
    void repairRequest();
    void rerunCell();
    void rerunAfterALimit();
    void factoryAskWindow();
    void resumeChoice();
    void localModelOffer();
    void removeCandidates();
    void eraseRequest();
    void removeKey();
    void enterInTheStorageWindow();
    void enterInTheKeysWindow();
    void answerThatWouldBeLost();
    void discardTheAnswer();
    void deleteTheReply();
    void sendAgain();
    void consentOfARole();
    void cancelRun();
    void closeStudioDuringASend();
    void newCountOfTheComposeRecord();
    void answerDuringTheClosingQuestion();
    void heldRejectKey_data();
    void heldRejectKey();
    void heldKeepKeyOfACandidate();
    void listMatchesSource();
    void everyDialogHasARow();

private:
    // A test named in a list exists: a slot here, or "file::slot" of another test in tests/gui.
    bool named(const QString& by) {
        if (!by.contains(QStringLiteral("::"))) return metaObject()->indexOfSlot(by.toLatin1() + "()") >= 0;
        QFile other(QDir(QStringLiteral(MG_SRC_DIR)).filePath(QStringLiteral("../tests/gui/%1.cpp").arg(by.section(QStringLiteral("::"), 0, 0))));
        return other.open(QIODevice::ReadOnly) && QString::fromUtf8(other.readAll()).contains(by.section(QStringLiteral("::"), 1) + QStringLiteral("() {"));
    }
    static void forget() {  // a new start of the program
        sr::rightsBook().clear();
        sr::importMarks().clear();
    }
};

// ---- sends and consent ----

void TestSafeQuestions::importedSongInTheAiPanel() {
    for (const Answer a : kAnswers) {
        forget();
        QTemporaryDir d;
        ImportedChart s;
        auto paid = std::make_shared<Paid>(ai::localCompatibleCapabilities(false), fixture("ai_verbs/replies/ask_answer.txt"));
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(std::make_shared<ApiRouteVerbTransport>(apiRoute(paid, d.path()), [](const ar::Preview&, const QString&) { return true; }));
        panel.setVerb(ai::verbs::Verb::Ask);
        ai::verbs::VerbScope scope;
        scope.occurrenceId = "s2";
        panel.setSelection(scope);
        panel.setSentence("why is the chorus weak?");
        QVERIFY2(panel.prepare(), qPrintable(panel.statusText()));
        Person person(a, QStringLiteral("MIDI file"));
        const bool started = panel.confirmSend();
        QVERIFY(QTest::qWaitFor([&] { return !panel.busy(); }, 10000));
        ONE_QUESTION(person, a);
        QCOMPARE(started, a == Answer::Yes);
        QVERIFY2(paid->calls == (a == Answer::Yes ? 1 : 0), nameOf(a));
    }
}

void TestSafeQuestions::importedSongInTheComposerSession() {
    for (const Answer a : kAnswers) {
        forget();
        QTemporaryDir d;
        StudioDocument doc;
        doc.setComposition(importedSong(), QStringLiteral("seed"));
        ComposerSessionService svc(&doc);
        svc.setRightsPrompter({}, d.path());  // the record goes to the test's folder; the question stays the program's own
        auto paid = std::make_shared<Paid>();
        ComposerSessionService::StartParams p;
        p.useProvider = true;
        p.useTools = false;
        p.providerCalls = 8;
        Person person(a, QStringLiteral("MIDI file"));
        QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), p, paid), qPrintable(svc.statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning() && !svc.endNotToldYet(), 120000);
        ONE_QUESTION(person, a);
        QVERIFY2((paid->calls > 0) == (a == Answer::Yes), nameOf(a));
        QCOMPARE(QFile::exists(d.filePath(QStringLiteral("send-rights.jsonl"))), a == Answer::Yes);
    }
}

void TestSafeQuestions::importedSongInAnAiAction() {
    for (const Answer a : kAnswers) {
        forget();
        QTemporaryDir d;
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto svc = ws::WorkspaceService::create(store, "safe questions", ids).take();
        auto bridge = ws::DocumentBridge::attach(svc).take();
        QVERIFY(bridge.edit(importedSong(), "seed").ok());
        orch::EditorContext all;
        all.fromBar = 1;
        all.toBar = 4;
        all.tracks = {svc.snapshot("main").value().envelope.score.tracks[0].id};
        orch::ContextActionRequest req = orch::contextActionRequest(all, orch::ContextActionKind::Regenerate, orch::ContextTargetKind::Section, 1);
        req.route = orch::ContextRoute::Provider;
        req.providerProfile = "pp_0011223344556677";
        int sends = 0;
        ContextProviderInfo info;
        info.seam = [&sends](const orch::ContextProviderCall&) -> Result<orch::ContextProviderReply> {
            ++sends;
            return Error{"test.stand_in", "stand-in answers nothing (mock)"};
        };
        info.profile = QStringLiteral("pp_0011223344556677");
        info.model = QStringLiteral("mock-model");
        info.mock = true;
        ContextActionDialog dlg(svc, "main", req, info);
        dlg.wordsBox()->setPlainText(QStringLiteral("a pickup into the chorus"));
        dlg.setRightsRecordDir(d.path());
        Person person(a, QStringLiteral("MIDI file"));
        (void)dlg.createCandidates();
        ONE_QUESTION(person, a);
        QVERIFY2((sends > 0) == (a == Answer::Yes), nameOf(a));
    }
}

namespace {
// Every control of a window that takes the keyboard and isn't a push button or a text box, where Enter is a new line.
QList<QWidget*> fieldsOf(const QWidget& window) {
    QList<QWidget*> out;
    for (QWidget* w : window.findChildren<QWidget*>()) {
        auto* text = qobject_cast<QPlainTextEdit*>(w);
        if (qobject_cast<QPushButton*>(w) || (text && !text->isReadOnly())) continue;
        if ((w->focusPolicy() & Qt::TabFocus) == Qt::TabFocus && w->isEnabled() && w->isVisibleTo(&window)) out << w;
    }
    return out;
}
}  // namespace

// Ruling 345: Enter in a field of Regenerate, Vary or Revise starts nothing; only the button does.
void TestSafeQuestions::enterInAFieldOfAnAiAction() {
    for (const auto action : {orch::ContextActionKind::Regenerate, orch::ContextActionKind::Vary, orch::ContextActionKind::Revise}) {
        forget();
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto svc = ws::WorkspaceService::create(store, "enter in a field", ids).take();
        auto bridge = ws::DocumentBridge::attach(svc).take();
        QVERIFY(bridge.edit(mgtest::modeSong(), "seed").ok());  // a song of the studio: no question about an import comes first
        orch::EditorContext all;
        all.fromBar = 1;
        all.toBar = 4;
        all.tracks = {svc.snapshot("main").value().envelope.score.tracks[0].id};
        orch::ContextActionRequest req = orch::contextActionRequest(all, action, orch::ContextTargetKind::Section, 1);
        req.route = orch::ContextRoute::Provider;
        req.providerProfile = "pp_0011223344556677";
        int sends = 0;
        ContextProviderInfo info;
        info.seam = [&sends](const orch::ContextProviderCall&) -> Result<orch::ContextProviderReply> {
            ++sends;
            return Error{"test.stand_in", "stand-in answers nothing (mock)"};
        };
        info.profile = QStringLiteral("pp_0011223344556677");
        info.model = QStringLiteral("mock-model");
        info.mock = true;
        ContextActionDialog dlg(svc, "main", req, info);
        dlg.wordsBox()->setPlainText(QStringLiteral("a pickup into the chorus"));
        dlg.show();  // a dialog chooses its preset button when it is shown
        QVERIFY(QTest::qWaitForWindowExposed(&dlg));
        QVERIFY(dlg.createButton()->isEnabled());
        for (const QPushButton* b : dlg.findChildren<QPushButton*>()) QVERIFY2(!b->isDefault(), qPrintable(b->text()));
        int fields = 0;
        for (QWidget* field : fieldsOf(dlg)) {
            ++fields;
            field->setFocus(Qt::TabFocusReason);
            for (const auto key : {Qt::Key_Return, Qt::Key_Enter}) QTest::keyClick(field, key);
        }
        QVERIFY(fields > 2);  // number fields and lists of choices
        dlg.wordsBox()->setFocus(Qt::TabFocusReason);
        QTest::keyClick(dlg.wordsBox(), Qt::Key_Return);  // a new line in the words
        QVERIFY(dlg.createButton()->isEnabled());
        // Enter does nothing on the button itself either, and the button says which keys work.
        dlg.createButton()->setFocus(Qt::TabFocusReason);
        QTest::keyClick(dlg.createButton(), Qt::Key_Return);
        QCOMPARE(sends, 0);
        QVERIFY(dlg.isVisible());
        for (const QString& told : {dlg.createButton()->toolTip(), dlg.createButton()->accessibleDescription()})
#ifdef Q_OS_MACOS
            QVERIFY2(told.contains(QStringLiteral("Press Space to start it. Enter doesn't start it.")), qPrintable(told));
#else
            QVERIFY2(told.contains(QStringLiteral("Press Space or Alt+C to start it. Enter doesn't start it.")), qPrintable(told));
#endif
        QTest::keyClick(dlg.createButton(), Qt::Key_Space);
        QVERIFY(sends > 0);
    }
}

// FR-013: the real New song with AI window with a request prepared in both parts, and consent given. Enter sends nothing, in a
// field or on "Send" and "Send once"; the space key on Send sends once.
void TestSafeQuestions::enterInTheNewSongWindow() {
    QTemporaryDir d;
    StudioDocument doc;
    AiNewSongWindow window(&doc, [folder = d.filePath("songs")] { return folder; });
    QVERIFY2(window.statusText().contains(QStringLiteral("no song is saved before that")) && window.statusText().contains(QStringLiteral("readable text")),
             qPrintable(window.statusText()));  // MG-4522
    AiVerbPanel* panel = window.panel();
    auto paid = std::make_shared<Paid>(ai::localCompatibleCapabilities(false), fixture("ai_verbs/replies/create_valid.txt"));
    panel->setTransport(std::make_shared<ApiRouteVerbTransport>(apiRoute(paid, d.path()), [](const ar::Preview&, const QString&) { return true; }));
    panel->setVerb(ai::verbs::Verb::Create);
    panel->setSentence("an industrial metal song at 140 BPM with a half-time bridge");
    QVERIFY2(panel->prepare(), qPrintable(panel->statusText()));
    panel->proofE()->setSentence("an industrial metal song at 140 BPM with a half-time bridge");
    QVERIFY2(panel->proofE()->prepareAiBrief(), qPrintable(panel->proofE()->statusText()));
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto* send = window.findChild<QPushButton*>("aiVerbSend");
    auto* sendOnce = window.findChild<QPushButton*>("proofESend");
    QVERIFY(send && sendOnce);
    int fields = 0;
    for (QWidget* field : fieldsOf(window)) {
        ++fields;
        field->setFocus(Qt::TabFocusReason);
        for (const auto key : {Qt::Key_Return, Qt::Key_Enter}) QTest::keyClick(field, key);
    }
    QVERIFY(fields > 0);
    for (QPushButton* b : {send, sendOnce}) {
        QVERIFY2(b->isEnabled(), qPrintable(b->text()));  // it could send
        b->setFocus(Qt::TabFocusReason);
        QVERIFY2(!b->isDefault(), qPrintable(b->text()));
        for (const auto key : {Qt::Key_Return, Qt::Key_Enter}) QTest::keyClick(b, key);
    }
    QTest::qWait(100);
    QVERIFY(!panel->busy());
    QCOMPARE(paid->calls.load(), 0);
    QTest::keyClick(send, Qt::Key_Space);
    QTRY_COMPARE_WITH_TIMEOUT(paid->calls.load(), 1, 10000);
    QTRY_VERIFY_WITH_TIMEOUT(!panel->busy(), 10000);
}

// MG-5007: Generate > Compose with "Plan with" the connected Claude ticked and consent given earlier, for good. Enter starts
// nothing, in a field or on OK; the space key on OK does.
void TestSafeQuestions::enterInAFieldOfCompose() {
    Window t;
    t.open(qt::ProviderChoice::Claude);
    t.w->consentStore().grant(qt::consentRequestFor(Window::settings(qt::ProviderChoice::Claude)), qt::ConsentScope::Persistent);
    t.w->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    t.w->show();
    bool seen = false, could = false, stayed = false;
    int fields = 0, sentByEnter = -1;
    QString why;
    QTimer person;
    connect(&person, &QTimer::timeout, &person, [&] {
        QPointer<CompositionWizard> dlg = qobject_cast<CompositionWizard*>(QApplication::activeModalWidget());
        if (!dlg || seen) return;
        seen = true;
        dlg->promptEdit()->setPlainText(QStringLiteral("pop at 110 bpm in C major, 1 minute"));
        could = dlg->llmCheck()->isEnabled() && dlg->validate().isEmpty();
        why = dlg->llmCheck()->toolTip() + QStringLiteral(" | ") + dlg->validate().join(QLatin1Char(0x20));
        dlg->llmCheck()->setChecked(true);
        auto* ok = dlg->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
        QList<QWidget*> all = fieldsOf(*dlg);
        all << ok;
        for (QWidget* field : all) {
            if (!dlg->isVisible()) break;  // Enter accepted the window
            ++fields;
            field->setFocus(Qt::TabFocusReason);
            for (const auto key : {Qt::Key_Return, Qt::Key_Enter}) QTest::keyClick(field, key);
        }
        stayed = dlg->isVisible();
        sentByEnter = t.claude->calls;
        if (stayed) QTest::keyClick(ok, Qt::Key_Space);
        if (dlg->isVisible()) dlg->reject();  // the test never hangs; the count below fails
    });
    person.start(20);
    auto* compose = t.w->findChild<QAction*>(QStringLiteral("actionCompose"));
    QVERIFY(compose);
    compose->trigger();
    person.stop();
    QVERIFY2(seen && could && fields > 3, qPrintable(QStringLiteral("seen %1, could %2, fields %3; %4").arg(seen).arg(could).arg(fields).arg(why)));
    QVERIFY(stayed);
    QCOMPARE(sentByEnter, 0);
    QTRY_VERIFY_WITH_TIMEOUT(t.claude->calls > 0, 20000);
}

// MG-5007: Enter turns no extension on or off, in the table or on a button; nothing is preset.
void TestSafeQuestions::enterInTheExtensionsWindow() {
    QTemporaryDir d;
    qt::ExtensionHost host;
    ExtensionsDialog dlg(&host, d.path());
    dlg.show();
    QVERIFY(QTest::qWaitForWindowExposed(&dlg));
    int clicks = 0;
    QList<QWidget*> all = fieldsOf(dlg);
    QVERIFY(!all.isEmpty());  // the table
    for (const char* name : {"extensionEnable", "extensionDisable", "extensionRescan"}) {
        auto* b = dlg.findChild<QPushButton*>(QLatin1String(name));
        QVERIFY2(b, name);
        connect(b, &QPushButton::clicked, &dlg, [&clicks] { ++clicks; });
        all << b;
    }
    for (const QPushButton* b : dlg.findChildren<QPushButton*>()) QVERIFY2(!b->isDefault() && !b->autoDefault(), qPrintable(b->text()));
    for (QWidget* w : all) {
        w->setFocus(Qt::TabFocusReason);
        for (const auto key : {Qt::Key_Return, Qt::Key_Enter}) QTest::keyClick(w, key);
    }
    QCOMPARE(clicks, 0);
    QVERIFY(dlg.isVisible());
}

// MG-4936: both parts of the panel tell the route which window asks, before each send.
void TestSafeQuestions::thePanelNamesItsWindow() {
    class Names : public ModelProviderVerbTransport {
    public:
        using ModelProviderVerbTransport::ModelProviderVerbTransport;
        void setAskingWindow(QWidget* w) override { asked << w; }
        QList<QWidget*> asked;
    };
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "asking window").take();
    QWidget window;
    AiVerbPanel panel(svc, "main", &window);
    auto names = std::make_shared<Names>(std::make_shared<Paid>(), QStringLiteral("mock"));
    panel.setTransport(names);
    panel.answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
    panel.setVerb(ai::verbs::Verb::Create);
    panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
    QVERIFY2(panel.prepare(), qPrintable(panel.statusText()));
    QVERIFY(panel.confirmSend());
    QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
    QCOMPARE(names->asked, QList<QWidget*>{&window});
    panel.proofE()->setSentence("an industrial metal song at 140 BPM with a half-time bridge");
    QVERIFY(panel.proofE()->prepareAiBrief());
    (void)panel.proofE()->confirmSend();
    QCOMPARE(names->asked, (QList<QWidget*>{&window, &window}));
}

void TestSafeQuestions::claudeAfterLocalFailure() {
    for (const Answer a : kAnswers) {
        Window t;
        t.open(qt::ProviderChoice::LocalCompatible);
        // Claude was allowed earlier, for good: only the offer stands between the person and a paid request.
        t.w->consentStore().grant(qt::consentRequestFor(Window::settings(qt::ProviderChoice::Claude)), qt::ConsentScope::Persistent);
        t.w->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });  // for the model on this computer
        QVERIFY(t.ask());
        QCOMPARE(t.local->calls.load(), 1);
        t.local->down = true;
        QVERIFY(t.ask());  // fails; the next request brings the offer
        QCOMPARE(t.claude->calls.load(), 0);
        Person person(a, QStringLiteral("could not be reached"));
        (void)t.ask();
        ONE_QUESTION(person, a);
        QVERIFY2(t.claude->calls == (a == Answer::Yes ? 1 : 0), nameOf(a));
    }
}

void TestSafeQuestions::apiConsent() {
    for (const Answer a : kAnswers) {
        QTemporaryDir d;
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "api consent").take();
        auto paid = std::make_shared<Paid>(ai::localCompatibleCapabilities(false), fixture("ai_verbs/replies/create_valid.txt"));
        AiVerbPanel panel(svc, "main");
        panel.setTransport(std::make_shared<ApiRouteVerbTransport>(apiRoute(paid, d.path())));
        panel.setVerb(ai::verbs::Verb::Create);
        panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
        QVERIFY2(panel.prepare(), qPrintable(panel.statusText()));
        Person person(a, QStringLiteral("claude-test-model"));
        (void)panel.confirmSend();
        QVERIFY(QTest::qWaitFor([&] { return !panel.busy(); }, 10000));
        ONE_QUESTION(person, a);
        QVERIFY2(paid->calls == (a == Answer::Yes ? 1 : 0), nameOf(a));
        QDirIterator kept(d.path(), {QStringLiteral("consent.json")}, QDir::Files, QDirIterator::Subdirectories);
        QCOMPARE(kept.hasNext(), a == Answer::Yes);
    }
}

void TestSafeQuestions::cliConsent() {
    using namespace mg::test::cli;
    for (const Answer a : kAnswers) {
        QTemporaryDir d;
        qt::CliStudioRoute route(d.filePath("cli-route.json"), d.filePath("data"));
        QVERIFY(route.choose(true).ok());
        auto settings = route.state().settings;
        settings.model = "claude-opus-5-5";
        QVERIFY(route.setSettings(settings).ok());
        qt::CliProgram p;
        p.program = fakeProgram();
        p.prefixArgs = {fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cleanEnvironment;
        const QString starts = d.filePath("starts.txt");
        p.extraEnv = {{"FAKE_CLAUDE_FIXTURE", mg::test::cli::fixture("success.jsonl").toStdString()}, {"FAKE_CLAUDE_COUNT", starts.toStdString()}};
        p.timeoutMs = 20000;
        p.idleTimeoutMs = 10000;
        route.setProgram(p);
        auto prepared = route.prepare("proj-1", d.filePath("project"), "create", "", "a funk song", ai::SongContent::noSong());
        QVERIFY(prepared.ok());
        CliSendPreviewDialog dlg(route, prepared.value());
        dlg.setSynchronous(true);
        dlg.setAutoUsageRead(false);
        dlg.enterReading(40, 30);
        Person person(a, QStringLiteral("Claude Code (subscription)"));
        const QString code = dlg.pressSend();
        ONE_QUESTION(person, a);
        QCOMPARE(code, a == Answer::Yes ? QStringLiteral("allow") : QStringLiteral("consent.required"));
        QCOMPARE(route.hasConsent("proj-1"), a == Answer::Yes);
        QCOMPARE(route.programStarts(), a == Answer::Yes ? 1 : 0);
        QCOMPARE(QFile::exists(starts), a == Answer::Yes);
    }
}

// The consent dialog of the window's composer session (mainwindow.cpp).
void TestSafeQuestions::consentDialogOfTheComposerSession() {
    for (const Answer a : kAnswers) {
        Window t;
        t.open(qt::ProviderChoice::Claude);
        ComposerSessionPanel* panel = t.w->composerSession();
        QVERIFY(panel);
        panel->providerCheck()->setChecked(true);
        panel->durationBox()->setValue(30);
        Person person(a, QStringLiteral("consent dialog"));
        const bool started = panel->startFromBrief();
        QTRY_VERIFY_WITH_TIMEOUT(!panel->isRunning() && !panel->service()->endNotToldYet(), 120000);
        QVERIFY2(started && person.asked == 1, qPrintable(QLatin1String(nameOf(a)) + QStringLiteral(": ") + panel->statusText()));
        ONE_QUESTION(person, a);
        QVERIFY2((t.claude->calls > 0) == (a == Answer::Yes), nameOf(a));
        const auto kept = t.w->consentStore().grantFor(qt::consentRequestFor(Window::settings(qt::ProviderChoice::Claude)));
        QCOMPARE(int(kept), int(a == Answer::Yes ? qt::ConsentScope::Session : qt::ConsentScope::None));
    }
}

// The consent dialog of the studio's AI connection (studio_shell.cpp).
void TestSafeQuestions::consentDialogOfTheStudio() {
    for (const Answer a : kAnswers) {
        Window t;
        t.open(qt::ProviderChoice::Claude);
        Person person(a, QStringLiteral("consent dialog"));
        const bool given = t.ask();
        ONE_QUESTION(person, a);
        QCOMPARE(given, a == Answer::Yes);
        QVERIFY2(t.claude->calls == (a == Answer::Yes ? 1 : 0), nameOf(a));
    }
}

// The consent dialog of "Check the connection" (provider_studio.cpp), over a server of this test that counts its requests.
void TestSafeQuestions::consentDialogOfTheProviderStudio() {
    for (const Answer a : kAnswers) {
        mgtest::MockHttpServer server;
        server.body = R"({"id":"m","type":"message","role":"assistant","model":"test-model","content":[{"type":"text","text":"OK"}],)"
                      R"("stop_reason":"end_turn","usage":{"input_tokens":1,"output_tokens":1}})";
        QTemporaryDir d;
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = std::make_shared<MemoryStore>();
        o.credentialTarget = "MidiGenesis/test-mg4864-memory";
        MainWindow w(o);
        QVERIFY(w.document()->attachWorkspace(d.filePath("song"), "Song").ok());  // MG-4707 ruling 369: a Claude request needs a song with a folder
        w.models()->setProvider(qt::ProviderChoice::Claude);
        QVERIFY(w.models()->setProviderModel("test-model"));
        w.models()->setProviderEndpoint(QStringLiteral("http://127.0.0.1:%1").arg(server.server.serverPort()));
        w.models()->setNetworkMode(qt::NetworkMode::LocalOnly);
        QVERIFY(w.models()->saveApiKey("test-key-not-real-0000-safe-questions"));
        Person person(a, QStringLiteral("consent dialog"));
        const auto outcome = w.providerStudio()->checkStatus();
        ONE_QUESTION(person, a);
        QCOMPARE(int(outcome), int(a == Answer::Yes ? ProviderStudio::Outcome::Done : ProviderStudio::Outcome::ConsentDeclined));
        QVERIFY2(server.requests.size() == (a == Answer::Yes ? 1 : 0), nameOf(a));
    }
}

// MG-1302 amendment 001: an open batch that was sent with a key of an earlier session. Only Yes asks the provider about it with today's key.
void TestSafeQuestions::sameAccountOfABatch() {
    for (const Answer a : kAnswers) {
        mgtest::MockHttpServer server;
        server.body = R"({"id":"msgbatch_Q1","type":"message_batch","processing_status":"in_progress","results_url":null})";
        QTemporaryDir d;
        const QString address = QStringLiteral("http://127.0.0.1:%1").arg(server.server.serverPort()), song = d.filePath("song.mgworkspace");
        mg::ai::BatchRecord r;
        r.key = std::string(32, 'a');
        r.created = "2026-12-21T10:00:00Z";
        r.state = mg::ai::BatchState::Submitted;
        r.batchId = "msgbatch_Q1";
        r.destination = address.toStdString();
        r.model = "test-model";
        mg::ai::BatchRequestRecord q;
        q.name = "status-check";
        q.fingerprint = std::string(64, 'a');
        q.inputTokens = 200;
        q.outputTokens = 8;
        q.cost = {true, 0.00072, "USD", {}};
        q.uncached = q.cost;
        r.requests = {q};
        QVERIFY(ws::BatchStore(std::filesystem::path(song.toStdU16String()), true).add(r).ok());
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.workspaceDir = song;
        o.autosaveMs = 0;
        o.audioDevice = false;
        const auto store = std::make_shared<MemoryStore>();
        o.credentialStore = store;
        o.credentialTarget = qt::kClaudeCredentialTarget;
        MainWindow w(o);
        w.providerStudio()->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        w.models()->setProvider(qt::ProviderChoice::Claude);
        QVERIFY(w.models()->setProviderModel("test-model"));
        w.models()->setProviderEndpoint(address);
        w.models()->setNetworkMode(qt::NetworkMode::LocalOnly);
        QVERIFY(w.models()->saveApiKey("test-key-not-real-0000-safe-questions"));
        QVERIFY(store->sessionKey() && store->sessionKey()->noteBatch(QString(32, QLatin1Char('a')), qt::SessionOnlyKey::BatchKey::Session).ok());
        Person person(a, QStringLiteral("Is the key in use now (the stored key) from that account?"));
        const QString said = w.providerStudio()->collectBatches();
        ONE_QUESTION(person, a);
        QVERIFY2(said.contains(a == Answer::Yes ? "still open" : "Nobody was asked about this batch"), qPrintable(said));
        QVERIFY2(server.requests.size() == (a == Answer::Yes ? 1 : 0), nameOf(a));
    }
}

// A run was interrupted after a turn went out and before its answer was stored. Resuming asks about that turn.
void TestSafeQuestions::answerLost() {
    QTemporaryDir d;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(d.path()).ok());
    ws::WorkspaceStore& store = doc.workspaceService()->store();
    ws::IdGenerator& ids = ws::processIdGenerator();
    const ws::UtcTime now = ws::utcNow();
    auto head = doc.workspaceService()->snapshot("main");
    QVERIFY(head.ok());
    ws::WorkspaceSessionRecord session{ids.next<ws::IdKind::Session>().value(), head->branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                       ws::SessionStatus::Active, now, now};
    ws::TaskRecord task;
    task.id = ids.next<ws::IdKind::Task>().value();
    task.session = session.id;
    task.role = "composer";
    task.baseRevision = head->revision.id;
    task.providerProfile = "pp_00112233aabbccdd";
    task.createdAt = task.updatedAt = now;
    {
        auto tx = store.write();
        QVERIFY(tx.ok() && tx.value()->insertSession(session).ok() && tx.value()->insertTask(task).ok() && tx.value()->commit().ok());
    }
    // Waits in its third send until the person has cancelled, then says that the request did not go out.
    class Interrupted : public Paid {
    public:
        std::atomic<bool> waiting{false}, release{false};
        ai::StructuredResponse send(const ai::StructuredRequest& r) override {
            if (calls < 2) return Paid::send(r);
            waiting = true;
            while (!release) std::this_thread::sleep_for(std::chrono::milliseconds(5));
            ai::StructuredResponse out;
            out.isMock = true;
            out.failure = ai::makeFailure(ai::FailureKind::Cancelled, "provider.cancelled", "cancelled before request");
            return out;
        }
    };
    ComposerSessionService svc(&doc);
    ComposerSessionPanel panel(&svc);  // the panel brings the program's own question
    svc.setDurableLoopTaskResolver([id = task.id](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> { return id; });
    svc.setDurableLoopSession(session.id);
    auto first = std::make_shared<Interrupted>();
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = true;
    p.providerCalls = 32;
    p.roles = orch::aiSongSessionRoles();
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), p, first), qPrintable(svc.statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(first->waiting.load(), 120000);
    svc.cancel();
    first->release = true;
    QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning() && !svc.endNotToldYet(), 120000);
    QCoreApplication::processEvents();
    // The power fails here: the turn is recorded as sent, and no answer follows.
    const auto open = orch::openRunLoops(store, svc.runId().toStdString());
    QVERIFY(open.ok() && !open.value().empty());
    {
        const ws::LoopInfo& loop = open.value().front();
        Json sent = Json::object();
        sent["loop"] = Json(loop.loop);
        sent["turn"] = Json(loop.turnsAnswered + 1);
        sent["send"] = Json(2);
        auto tx = store.write();
        QVERIFY(tx.ok());
        QVERIFY(tx.value()->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().value(), "toolloop.turn_dispatched", loop.task.str(), sent.dump(), now}).ok());
        QVERIFY(tx.value()->commit().ok());
    }
    QCOMPARE(svc.resumeInfo().decisions.size(), std::size_t{1});
    auto paid = std::make_shared<Paid>();
    for (const Answer a : kAnswers) {
        Person person(a, QStringLiteral("its answer was not saved"));
        const bool resumed = svc.resumeRun(paid);
        QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning() && !svc.endNotToldYet(), 120000);
        ONE_QUESTION(person, a);
        QCOMPARE(resumed, a == Answer::Yes);
        QVERIFY2((paid->calls > 0) == (a == Answer::Yes), nameOf(a));
        if (a != Answer::Yes) QCOMPARE(svc.resumeInfo().decisions.size(), std::size_t{1});  // still open: neither sent nor given up
    }
}

void TestSafeQuestions::repairRequest() {
    for (const Answer a : kAnswers) {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "repair").take();
        std::vector<ai::StructuredResponse> replies;
        for (const char* name : {"brief_industrial.json", "write_industrial_error.txt", "repair_industrial.txt"}) {
            ai::StructuredResponse r;
            r.ok = true;
            r.text = fixture(std::string("proof_e/") + name);
            r.stopReason = ai::StopReason::EndTurn;
            r.requestId = "call-mock-" + std::to_string(replies.size() + 1);
            replies.push_back(r);
        }
        auto paid = std::make_shared<ai::ScriptedModelProvider>("repair-mock", ai::localCompatibleCapabilities(false), replies);
        ProofEPanel panel(svc);
        panel.setTransport(std::make_shared<ModelProviderVerbTransport>(paid, QStringLiteral("Captured replies"), 1024));
        panel.setSentence(QStringLiteral("an industrial metal song at 140 BPM in drop D with a half-time bridge"));
        QVERIFY(panel.prepareAiBrief() && panel.confirmSend());
        QVERIFY(panel.write());
        QCOMPARE(paid->calls(), 1);
        Person person(a, QStringLiteral("repair request"));
        (void)panel.confirmSend();
        ONE_QUESTION(person, a);
        QVERIFY2(paid->calls() == (a == Answer::Yes ? 3 : 2), nameOf(a));  // the brief, the Write and, after Yes, one repair
    }
}

void TestSafeQuestions::rerunCell() {
    FactoryWindow f;
    gGate.release = true;
    f.page->setSynchronous(true);
    QVERIFY2(f.page->plan() && f.page->approve() && f.page->start(), qPrintable(f.page->runStateText()));
    fs::create_directories(fac::attemptFolder(f.run, 3, 2));
    std::ofstream(fac::attemptFolder(f.run, 3, 2) / "record.json") << R"({"schema":"mg.factory.attempt/1","state":"sending"})";  // sent, and no outcome came
    for (const Answer a : kAnswers) {
        f.page->refresh();
        f.page->cells()->selectRow(2);
        const int before = gGate.sends;
        Person person(a, QStringLiteral("Rerun cell 3 now?"));
        const bool rerun = f.page->rerunSelected();
        ONE_QUESTION(person, a);
        QVERIFY2(rerun == (a == Answer::Yes), qPrintable(f.page->runStateText()));
        QVERIFY2(gGate.sends - before == (a == Answer::Yes ? 1 : 0), nameOf(a));
        QCOMPARE(fs::exists(fac::attemptFolder(f.run, 3, 3)), a == Answer::Yes);
    }
}

// MG-4745: a usage limit stopped the song after a first answer: a part of it was paid.
void TestSafeQuestions::rerunAfterALimit() {
    FactoryWindow f;
    gGate.release = true;
    f.page->setSynchronous(true);
    QVERIFY2(f.page->plan() && f.page->approve() && f.page->start(), qPrintable(f.page->runStateText()));
    fs::create_directories(fac::attemptFolder(f.run, 3, 2));
    std::ofstream(fac::attemptFolder(f.run, 3, 2) / "record.json")
        << R"({"schema":"mg.factory.attempt/1","state":"refused","class":"spend","code":"cli.weekly_limit","limit":{"kind":"weekly"},"limit_answers":1})";
    for (const Answer a : kAnswers) {
        f.page->refresh();
        f.page->cells()->selectRow(2);
        const int before = gGate.sends;
        Person person(a, QStringLiteral("Part of cell 3 was already paid before the usage limit."));
        const bool rerun = f.page->rerunSelected();
        ONE_QUESTION(person, a);
        QVERIFY2(rerun == (a == Answer::Yes), qPrintable(f.page->runStateText()));
        QVERIFY2(gGate.sends - before == (a == Answer::Yes ? 1 : 0), nameOf(a));
        QCOMPARE(fs::exists(fac::attemptFolder(f.run, 3, 3)), a == Answer::Yes);
    }
}

// The factory's Ask window: nothing goes out before Approve, and after the pilot nothing more before Release.
void TestSafeQuestions::factoryAskWindow() {
    for (const Answer a : kAnswers) {
        QTemporaryDir d;
        const fs::path root(d.path().toStdWString());
        std::ofstream(root / "mock.json") << "{\"schema\":\"mg.factory.mock/1\",\"default\":{\"text\":\"SONG \\\"x\\\"\\nEND OF SONG\\n\"},\"briefs\":{}}";
        FactoryAskView::Env env;
        env.runsFolder = d.filePath(QStringLiteral("runs"));
        env.arm = [root] {
            return fac::parseArm(Json::parse(R"({"schema":"mg.factory.arm/1","route":"mock","model":"mock-model","mock":"mock.json"})").take(), root);
        };
        env.resolve = &heldMock;
        env.author = QStringLiteral("tester");
        gGate.release = true;
        gGate.sends = 0;
        FactoryAskView view(env);
        const auto request = ai::parseBatchRequest("make 5 funk songs");
        QVERIFY(request.ok() && request.value());
        QVERIFY2(view.plan(*request.value()), qPrintable(view.statusText()));
        const auto press = [&view](Answer answer, QPushButton* yes) {
            view.show();
            if (answer == Answer::Yes) yes->click();
            else if (answer == Answer::No) view.findChild<QPushButton*>(QStringLiteral("factoryAskClose"))->click();
            else if (answer == Answer::Close) view.close();
            else QTest::keyClick(view.focusWidget() ? view.focusWidget() : &view, answer == Answer::Enter ? Qt::Key_Return : Qt::Key_Escape);
            if (view.running()) (void)view.waitIdle(60000);
        };
        press(a, view.approveButton());
        QVERIFY2(gGate.sends == (a == Answer::Yes ? 4 : 0), qPrintable(QStringLiteral("%1: %2 sends; %3").arg(QLatin1String(nameOf(a))).arg(gGate.sends.load()).arg(view.statusText())));
        QCOMPARE(QFile::exists(view.runDir() + QStringLiteral("/consent.json")), a == Answer::Yes);
        if (a != Answer::Yes) continue;
        QCOMPARE(view.runState(), QStringLiteral("waiting_for_release"));
        for (const Answer next : kAnswers) {
            press(next, view.releaseButton());
            QVERIFY2(gGate.sends == (next == Answer::Yes ? 5 : 4), nameOf(next));
        }
    }
}

// The choice before a saved run goes on: no task may start (and so ask a model) before Resume.
void TestSafeQuestions::resumeChoice() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "resume", ids).take();
    auto bridge = ws::DocumentBridge::attach(song).take();
    QVERIFY(bridge.edit(mgtest::modeSong(), "seed").ok());
    orch::SessionService sessions(store);
    ws::RequestJournal journal(store);
    orch::SessionControls controls(song, sessions, journal);
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    orch::GuidedMode guided(song, sessions);
    QVERIFY(guided.decidePlan(sid, orch::DecisionChoice::Approve, orch::TaskActor::user(), "ok").ok());
    SessionControlsBar bar(controls);
    bar.setSession(sid);
    QVERIFY(bar.start());
    for (const auto to : {orch::TaskState::Ready, orch::TaskState::Running})
        QVERIFY(mgtest::moveTask(sessions, sid, "form@song", to, orch::TaskActor::systemActor()).ok());
    bar.refresh();
    QVERIFY(bar.saveAndClose() && bar.reopen());
    bar.setResumeItemsSource([&](const ws::SessionId& s) { return resumableItems(sessions.load(s).value()); });
    const auto harmony = mgtest::taskId(sessions, sid, "harmony@song");
    for (const Answer a : kAnswers) {
        Person person(a, QStringLiteral("resume choice"));
        const bool resumed = bar.resume();
        ONE_QUESTION(person, a);
        QCOMPARE(resumed, a == Answer::Yes);
        QVERIFY2(controls.admitTask(harmony).ok() == (a == Answer::Yes), nameOf(a));
    }
}

// The offer of a model on this computer: Yes stores the model and, when none was chosen, the network mode "Local only".
void TestSafeQuestions::localModelOffer() {
    for (const bool claudeCode : {false, true}) {  // a person who uses Claude Code is asked with two answers
        for (const Answer a : kAnswers) {
            QTemporaryDir d;
            const QString ini = d.filePath("settings.ini");
            MainWindow::Options o;
            o.settingsFile = ini;
            o.journalPath = d.filePath("recovery.mgj");
            o.libraryPath = d.filePath("library.sqlite");
            o.extensionDir = d.filePath("extensions");
            o.autosaveMs = 0;
            o.audioDevice = false;
            o.shell = QStringLiteral("studio2");
            o.credentialStore = std::make_shared<MemoryStore>();
            MainWindow w(o);
            auto* conn = findStudioAiConnection(&w);
            QVERIFY(conn);
            if (claudeCode) {
                auto* wiring = w.findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
                QVERIFY(wiring && wiring->cliRoute() && wiring->cliRoute()->choose(true).ok());
            }
            conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
            conn->setDetectRunner([](const qt::LocalDetectOptions& opt, const std::atomic<bool>&) {  // scripted: no socket
                qt::LocalModelOffer offer;
                offer.model.id = offer.model.displayName = QStringLiteral("test/mock-local-27b");
                offer.model.type = QStringLiteral("llm");
                offer.model.loaded = offer.model.loadedKnown = true;
                offer.model.loadedContextTokens = 32768;
                offer.model.baseUrl = QStringLiteral("http://127.0.0.1:1234/v1");
                offer.model.source = qt::ListSource::NativeV1;
                offer.params = qt::deriveLocalParameters(offer.model);
                offer.label = QStringLiteral("Use local model");
                qt::LocalDetectResult r;
                r.trigger = opt.trigger;
                r.state = qt::DetectState::Found;
                r.offer = offer;
                return r;
            });
            w.show();
            QVERIFY(QTest::qWaitForWindowExposed(&w));
            const auto stored = [&ini] {
                QSettings s(ini, QSettings::IniFormat);
                return std::pair(qt::loadProviderSettings(s).localModel, qt::networkModeStored(s));
            };
            const auto before = stored();
            Person person(a, QStringLiteral("local model offer"));
            QVERIFY(w.studioShell()->connectAi());
            QTRY_COMPARE_WITH_TIMEOUT(person.asked, 1, 10000);
            QTest::qWait(100);
            ONE_QUESTION(person, a);
            if (a == Answer::Yes) QCOMPARE(stored(), std::pair(QStringLiteral("test/mock-local-27b"), true));
            else QVERIFY2(stored() == before, nameOf(a));
        }
    }
}

// ---- deletes and stops ----

void TestSafeQuestions::removeCandidates() {
    QTemporaryDir d;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(d.filePath("ws")).ok());
    doc.setComposition(mgtest::modeSong(), "seed");
    auto& svc = *doc.workspaceService();
    const auto head = svc.snapshot("main").value();
    Composition c = head.envelope.score;
    c.tracks[0].notes[1].pitch += 7;
    const auto saved = ws::saveCandidate(svc, head, "candidate/bass", ws::envelopeFromScore(c).value(), "bass", "idea", "", std::nullopt);
    QVERIFY(saved.ok());
    const std::string revision = saved.value().revision.str();
    QVERIFY(doc.apply("later", [](Composition& x) { x.tracks[0].notes[2].pitch += 1; return okStatus(); }));  // the newest version is never offered
    for (const Answer a : kAnswers) {
        StorageDialog dlg(&doc);
        dlg.setChecked(QString::fromStdString(revision), true);
        QVERIFY2(dlg.preview(), qPrintable(dlg.statusText()));
        const bool leftOver = !dlg.plan()->losses.empty();  // then Yes to the first question brings a second one
        Person person(a, QStringLiteral("Remove"));
        const bool removed = dlg.removeNow();
        QVERIFY(person.others.isEmpty());
        QCOMPARE(person.asked, a == Answer::Yes && leftOver ? 2 : 1);
        QCOMPARE(removed, a == Answer::Yes);
        QVERIFY2(svc.snapshotAt(revision).ok() == (a != Answer::Yes), nameOf(a));
    }
}

void TestSafeQuestions::eraseRequest() {
    QTemporaryDir d;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(d.path(), "History").ok());
    BriefPanel brief(&doc);
    composer::SongBrief words;
    words.prompt = "Warm piano with soft strings";
    words.genre = "piano_solo";
    brief.setBrief(words);
    QVERIFY(brief.planSong());
    PromptHistoryPanel panel(&doc, &brief);
    const auto list = composer::listPrompts(*doc.workspaceService());
    QVERIFY(list.ok() && list.value().size() == 1);
    const qint64 seq = list.value()[0].seq;
    for (const Answer a : kAnswers) {
        QVERIFY(panel.selectSeq(seq));
        Person person(a, QString());
        const bool erased = panel.eraseSelected();
        ONE_QUESTION(person, a);
        QCOMPARE(erased, a == Answer::Yes);
        QVERIFY2(composer::reusePrompt(*doc.workspaceService(), seq).ok() == (a != Answer::Yes), nameOf(a));
    }
}

// The person presses the Delete key on the selected key.
void TestSafeQuestions::removeKey() {
    QTemporaryDir d;
    const QString file = d.filePath("keyring-ledger.json");
    auto vault = std::make_shared<FakeVault>();
    ai::KeyRingLedger ledger;
    for (const char* label : {"k1", "k2"}) {
        QVERIFY(vault->put(label, "sk-ant-FAKE-safe-questions-000000000001").ok());
        QVERIFY(ai::addKey(ledger, label, 2'000).ok());
    }
    QVERIFY(ai::saveKeyRingLedger(file.toStdString(), ledger).ok());
    KeysPanel panel(vault, file, [] { return QString(); });
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    for (const Answer a : kAnswers) {
        panel.table()->selectRow(0);
        const std::string label = panel.table()->item(0, 0)->text().toStdString();
        panel.activateWindow();  // a shortcut needs the active window
        QVERIFY(QTest::qWaitForWindowActive(&panel));
        panel.table()->setFocus();
        Person person(a, QStringLiteral("stored secret"));
        QTest::keyClick(panel.table(), Qt::Key_Delete);  // the button answers its shortcut a moment later
        QTRY_VERIFY_WITH_TIMEOUT(person.asked == 1 && !QApplication::activeModalWidget(), 5000);
        ONE_QUESTION(person, a);
        QVERIFY2(vault->has(label) == (a != Answer::Yes), nameOf(a));
        QCOMPARE(vault->keys.size(), std::size_t(a == Answer::Yes ? 1 : 2));
        if (a != Answer::Yes) QVERIFY2(panel.statusText().contains(QStringLiteral("was not removed")), qPrintable(panel.statusText()));
    }
}

// MG-5007: Enter in a field of the storage window, or on its list, asks for no removal, also while one is previewed.
void TestSafeQuestions::enterInTheStorageWindow() {
    QTemporaryDir d;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(d.filePath("ws")).ok());
    doc.setComposition(mgtest::modeSong(), "seed");
    auto& svc = *doc.workspaceService();
    const auto head = svc.snapshot("main").value();
    Composition c = head.envelope.score;
    c.tracks[0].notes[1].pitch += 7;
    const auto saved = ws::saveCandidate(svc, head, "candidate/bass", ws::envelopeFromScore(c).value(), "bass", "idea", "", std::nullopt);
    QVERIFY(saved.ok());
    const std::string revision = saved.value().revision.str();
    QVERIFY(doc.apply("later", [](Composition& x) { x.tracks[0].notes[2].pitch += 1; return okStatus(); }));  // the newest version is never offered
    StorageDialog dlg(&doc);
    dlg.show();
    QVERIFY(QTest::qWaitForWindowExposed(&dlg));
    auto* remove = dlg.findChild<QPushButton*>(QStringLiteral("storageRemove"));
    QVERIFY(remove);
    int pressed = 0;
    connect(remove, &QPushButton::clicked, &dlg, [&pressed] { ++pressed; });
    Person person(Answer::Escape, QStringLiteral("Remove"));  // answers a question that must not come
    const QList<QWidget*> all = fieldsOf(dlg);
    QVERIFY(all.size() > 3);
    for (QWidget* w : all)
        for (const auto key : {Qt::Key_Return, Qt::Key_Enter}) {
            dlg.setChecked(QString::fromStdString(revision), true);  // Enter in a field applies the budget, which ends the preview
            QVERIFY2(dlg.preview() && remove->isEnabled(), qPrintable(dlg.statusText()));
            w->setFocus(Qt::TabFocusReason);
            QTest::keyClick(w, key);
        }
    QCOMPARE(pressed, 0);
    QCOMPARE(person.asked, 0);
    QVERIFY(svc.snapshotAt(revision).ok());
}

// MG-5007: the keys list in a window of its own, as the provider page opens it, over a stand-in for the key store. Enter in a field
// or in the table asks for no removal and adds no key.
void TestSafeQuestions::enterInTheKeysWindow() {
    QTemporaryDir d;
    const QString file = d.filePath("keyring-ledger.json");
    auto vault = std::make_shared<FakeVault>();
    ai::KeyRingLedger ledger;
    QVERIFY(vault->put("k1", "sk-ant-FAKE-safe-questions-000000000001").ok());
    QVERIFY(ai::addKey(ledger, "k1", 2'000).ok());
    QVERIFY(ai::saveKeyRingLedger(file.toStdString(), ledger).ok());
    QDialog dlg;
    auto* lay = new QVBoxLayout(&dlg);
    auto* panel = new KeysPanel(vault, file, [] { return QStringLiteral("sk-ant-FAKE-safe-questions-000000000002"); }, &dlg);
    lay->addWidget(panel);
    dlg.show();
    QVERIFY(QTest::qWaitForWindowExposed(&dlg));
    Person person(Answer::Escape, QStringLiteral("stored secret"));
    const QList<QWidget*> all = fieldsOf(dlg);
    QVERIFY(all.size() > 1);
    for (QWidget* w : all)
        for (const auto key : {Qt::Key_Return, Qt::Key_Enter}) {
            panel->table()->selectRow(0);
            w->setFocus(Qt::TabFocusReason);
            QTest::keyClick(w, key);
        }
    QCOMPARE(person.asked, 0);
    QVERIFY2(person.others.isEmpty(), qPrintable(person.others.join(QStringLiteral(" | "))));
    QCOMPARE(vault->keys.size(), std::size_t(1));
    QVERIFY(vault->has("k1"));
}

// ---- what loses a paid answer, sends again, allows or stops ----

void TestSafeQuestions::answerThatWouldBeLost() {
    for (const Answer a : kAnswers) {
        QTemporaryDir d;
        AiAnswerBox box;
        box.setAnswer({"the paid answer", "call-1", true, QString()});
        box.setSavePathRunner([&d](const QString&) { return d.filePath("answer.txt"); });
        Person person(a, QStringLiteral("This answer was paid for"));
        const bool gone = box.mayDrop(AiAnswerBox::Leave::Close);
        ONE_QUESTION(person, a);
        QCOMPARE(gone, a == Answer::Yes);  // "Save as a file..." is the accepting answer; the answer is then in the file
        QVERIFY2(box.hasAnswer(), nameOf(a));
        QCOMPARE(readText(fs::path(d.path().toStdWString()) / "answer.txt"), a == Answer::Yes ? std::string("the paid answer") : std::string());
    }
}

// The third answer of the same question: "Discard the answer" lets it go and writes no file.
void TestSafeQuestions::discardTheAnswer() {
    QTemporaryDir d;
    AiAnswerBox box;
    box.setAnswer({"the paid answer", "call-1", true, QString()});
    box.setSavePathRunner([&d](const QString&) { return d.filePath("answer.txt"); });
    int pressed = 0;
    QTimer person;
    connect(&person, &QTimer::timeout, &person, [&] {
        auto* asks = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (!asks) return;
        for (auto* b : asks->buttons())
            if (asks->buttonRole(b) == QMessageBox::DestructiveRole && !pressed++) return b->click();
        asks->reject();
    });
    person.start(20);
    QVERIFY(box.mayDrop(AiAnswerBox::Leave::Close));
    person.stop();
    QCOMPARE(pressed, 1);
    QVERIFY(!QFile::exists(d.filePath("answer.txt")));
}

void TestSafeQuestions::deleteTheReply() {
    for (const Answer a : kAnswers) {
        QTemporaryDir d;
        const QString file = d.filePath("reply.txt");
        std::ofstream(fs::path(file.toStdWString()), std::ios::binary) << "the paid answer";
        AiAnswerBox box;
        box.setAnswer({"the paid answer", "call-1", true, file});
        box.setUnused();
        Person person(a, QStringLiteral("Delete the text of this reply and its file?"));
        box.findChild<QPushButton*>("aiVerbReplyDelete")->click();
        ONE_QUESTION(person, a);
        QCOMPARE(QFile::exists(file), a != Answer::Yes);
        QCOMPARE(box.hasAnswer(), a != Answer::Yes);
    }
}

// A revision request whose outcome is unknown: it may have been charged.
void TestSafeQuestions::sendAgain() {
    for (const Answer a : kAnswers) {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "again", ids).take();
        auto bridge = ws::DocumentBridge::attach(song).take();
        QVERIFY(bridge.edit(mgtest::modeSong(), "seed").ok());
        orch::SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        const auto parent = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
        orch::RevisionRequestSpec spec;
        spec.parent = parent.recordHash;
        spec.text = "another try";
        spec.fromBar = spec.toBar = 1;
        spec.tracks = {"Bass"};
        spec.route = orch::RevisionRoute::Provider;
        spec.providerProfile = "pp_00000000000000a1";
        spec.model = "scripted-mock";
        spec.mock = true;
        const auto saved = orch::saveRevisionRequest(song, ids, spec, orch::TaskActor::user(), ws::UtcTime{2}).take();
        QVERIFY(orch::beginRevisionDispatch(song, ids, saved.id, true, false, orch::TaskActor::user(), ws::UtcTime{3}).ok());
        std::atomic<int> sent{0};
        RevisionRequestPanel panel(song);
        QVERIFY(panel.setCandidate(QString::fromStdString(parent.recordHash)));
        panel.setConsentCheck([](const QString&, const QString&) { return true; });
        panel.setSender([&sent](const orch::RevisionDispatch&) -> Result<orch::RevisionReply> {
            ++sent;
            return Error{"test.sender", "a stand-in"};
        });
        QVERIFY(!panel.resend(QString::fromStdString(saved.id)));  // the first press only names the other model (MG-3945)
        QVERIFY2(panel.statusText().startsWith(QStringLiteral("Not sent yet: the model for role")), qPrintable(panel.statusText()));
        Person person(a, QStringLiteral("It may have been received and charged"));
        const bool again = panel.resend(QString::fromStdString(saved.id));
        QVERIFY2(person.asked == 1, qPrintable(panel.statusText()));
        ONE_QUESTION(person, a);
        QCOMPARE(again, a == Answer::Yes);
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QCOMPARE(sent.load(), a == Answer::Yes ? 1 : 0);
    }
}

void TestSafeQuestions::consentOfARole() {
    for (const Answer a : kAnswers) {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "roles", ids).take();
        auto bridge = ws::DocumentBridge::attach(song).take();
        QVERIFY(bridge.edit(mgtest::modeSong(), "seed").ok());
        orch::SessionService sessions(store, ids, mgtest::StepClock{});
        ai::ProfileCapabilities caps;
        caps.toolUse = caps.remote = true;
        ai::ProviderProfileRegistry reg;
        const auto claude = ai::makeProviderProfile(ai::ProviderKind::Claude, "https://api.anthropic.com", "claude-test-model", caps, "Claude test profile").take();
        QVERIFY(reg.add(claude).ok());
        RoleConfigPanel panel(song, sessions, reg);
        QVERIFY(panel.selectRole("bass_specialist"));
        QVERIFY(panel.selectProvider(QString::fromStdString(claude.id)));
        Person person(a, QStringLiteral("Do you agree?"));
        const bool saved = panel.save();
        ONE_QUESTION(person, a);
        QVERIFY2(saved == (a == Answer::Yes), qPrintable(panel.statusText()));
        const auto stored = orch::RoleConfigService(store, ids).current("bass_specialist").take();
        QCOMPARE(stored && stored->consent.confirmed, a == Answer::Yes);
    }
}

void TestSafeQuestions::cancelRun() {
    for (const Answer a : kAnswers) {
        ws::MemoryWorkspaceStore store;
        auto song = ws::WorkspaceService::create(store, "run").take();
        auto bridge = ws::DocumentBridge::attach(song).take();
        QVERIFY(bridge.edit(mgtest::modeSong(), "seed").ok());
        orch::SessionService sessions(store);
        ws::RequestJournal journal(store);
        orch::SessionControls controls(song, sessions, journal);
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        QVERIFY(orch::GuidedMode(song, sessions).decidePlan(sid, orch::DecisionChoice::Approve, orch::TaskActor::user(), "ok").ok());
        SessionControlsBar bar(controls);
        bar.setSession(sid);
        QVERIFY(bar.start());
        Person person(a, QStringLiteral("Cancel the run?"));
        const bool cancelled = bar.cancel();
        ONE_QUESTION(person, a);
        QCOMPARE(cancelled, a == Answer::Yes);
        QCOMPARE(sessions.load(sid).take().record.status == ws::SessionStatus::Active, a != Answer::Yes);
    }
}

// MG-4936, ruling 315: closing the whole studio while a Claude Code send runs in its own window. Only "Stop the request and
// close" stops it; the studio then closes by itself, and the call counts once.
// A studio with a Claude Code send of the AI panel's kind (the fake program).
struct StudioSend {
    Window t;
    std::shared_ptr<qt::CliStudioRoute> route;
    std::unique_ptr<CliRouteVerbTransport> transport;
    QString starts;

    bool open(const std::string& mode) {
        using namespace mg::test::cli;
        t.open(qt::ProviderChoice::Claude);
        route = std::make_shared<qt::CliStudioRoute>(t.d.filePath("cli-route.json"), t.d.filePath("cli-data"));
        if (!route->choose(true).ok()) return false;
        auto settings = route->state().settings;
        settings.model = "claude-opus-5-5";
        if (!route->setSettings(settings).ok()) return false;
        starts = t.d.filePath("starts.txt");
        qt::CliProgram p;
        p.program = fakeProgram();
        p.prefixArgs = {fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_MODE", mode}, {"FAKE_CLAUDE_COUNT", starts.toStdString()}, {"FAKE_CLAUDE_FIXTURE", mg::test::cli::fixture("success.jsonl").toStdString()}};
        p.timeoutMs = 60000;
        p.idleTimeoutMs = 60000;
        route->setProgram(p);
        if (!route->recordConsent("proj-1").ok()) return false;
        transport = std::make_unique<CliRouteVerbTransport>(route, t.d.filePath("cli-data"));
        transport->setProject("proj-1", t.d.filePath("project"));
        t.w->show();
        t.w->activateWindow();
        return QTest::qWaitForWindowActive(t.w.get());
    }
    qsizetype started() const { return QString::fromStdString(readText(fs::path(starts.toStdWString()))).count(QLatin1Char('\n')); }
    VerbSendResult ask() {
        ai::verbs::VerbRequest request;
        request.verb = ai::verbs::Verb::Ask;
        request.text = "why is the chorus weak?";
        request.content = ai::SongContent::noSong();
        return transport->send(request);
    }
};

void TestSafeQuestions::closeStudioDuringASend() {
    for (const Answer a : kAnswers) {
        StudioSend s;
        QVERIFY(s.open("silent_hang"));
        qsizetype before = -1;
        int asked = 0;
        QStringList others;
        bool acted = false, closedAtOnce = true, stillRuns = false;
        QTimer person;
        connect(&person, &QTimer::timeout, &person, [&] {
            QPointer<CliSendPreviewDialog> send = qobject_cast<CliSendPreviewDialog*>(QApplication::activeModalWidget());
            if (!send || acted) return;
            if (before < 0) {
                send->enterReading(12, 34);
                before = s.started();
                send->sendButton()->click();
                return;
            }
            if (s.started() == before) return;
            acted = true;
            {
                Person answer(a, QStringLiteral("A paid request to the AI is still running"));
                closedAtOnce = s.t.w->close();
                if (a == Answer::Yes) closedAtOnce = s.t.w->close() || closedAtOnce;  // told again while it waits: no second question
                asked = answer.asked;
                others = answer.others;
            }
            stillRuns = send && send->sendRuns();
            if (a != Answer::Yes && send) send->pressStop();  // the test's own end
        });
        person.start(20);
        const VerbSendResult r = s.ask();
        person.stop();
        QVERIFY2(acted && !closedAtOnce, nameOf(a));
        QVERIFY2(others.isEmpty(), qPrintable(others.join(QStringLiteral(" | "))));
        QCOMPARE(asked, 1);
        if (a != Answer::Yes) QVERIFY2(stillRuns, nameOf(a));
        QVERIFY(r.cancelled);
        QCOMPARE(r.callRecordId, std::string("call-1"));
        QCOMPARE(s.started(), before + 1);
        Person nobody(Answer::No, QStringLiteral("no other question is expected"));
        if (a == Answer::Yes) QTRY_VERIFY_WITH_TIMEOUT(!s.t.w->isVisible(), 20000);
        else QTest::qWait(100);
        QVERIFY2(nobody.others.isEmpty(), qPrintable(nobody.others.join(QStringLiteral(" | "))));
        QCOMPARE(s.t.w->isVisible(), a != Answer::Yes);
    }
}

// The answer comes while the question is open; then the person chooses to stop and close. The studio stays for the answer.
void TestSafeQuestions::answerDuringTheClosingQuestion() {
    StudioSend s;
    QVERIFY(s.open("slow:1500"));
    qsizetype before = -1;
    bool acted = false, pressed = false, closedAtOnce = true;
    QTimer person;
    connect(&person, &QTimer::timeout, &person, [&] {
        QPointer<CliSendPreviewDialog> send = qobject_cast<CliSendPreviewDialog*>(QApplication::activeModalWidget());
        if (!send || acted) return;
        if (before < 0) {
            send->enterReading(12, 34);
            before = s.started();
            send->sendButton()->click();
            return;
        }
        if (s.started() == before) return;
        acted = true;
        QTimer late;
        connect(&late, &QTimer::timeout, &late, [&] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || pressed || !send || send->sendRuns()) return;
            for (auto* b : box->buttons())
                if (box->buttonRole(b) == QMessageBox::DestructiveRole || box->buttonRole(b) == QMessageBox::AcceptRole) {
                    pressed = true;
                    b->click();
                    return;
                }
        });
        late.start(20);
        closedAtOnce = s.t.w->close();
    });
    person.start(20);
    const VerbSendResult r = s.ask();
    person.stop();
    QVERIFY(acted && pressed && !closedAtOnce);
    QVERIFY2(!r.cancelled && !r.reply.empty(), qPrintable(QString::fromStdString(r.failureCode + "; " + r.callNote + "; " + r.reply)));
    QTRY_VERIFY_WITH_TIMEOUT(s.t.w->statusBar()->currentMessage().contains(QStringLiteral("an AI answer isn't saved")), 10000);
    QVERIFY(s.t.w->isVisible());
    QCOMPARE(s.started(), before + 1);
}

void TestSafeQuestions::heldRejectKey_data() {
    QTest::addColumn<int>("key");
    QTest::addColumn<bool>("reject");
    QTest::newRow("reject") << int(Qt::Key_R) << true;
    QTest::newRow("approve") << int(Qt::Key_A) << false;
}
// Three plans wait. One press of the reject or the approve key, held down (two repeats), decides about one.
void TestSafeQuestions::heldRejectKey() {
    QFETCH(int, key);
    QFETCH(bool, reject);
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "inbox", ids).take();
    auto bridge = ws::DocumentBridge::attach(song).take();
    QVERIFY(bridge.edit(mgtest::modeSong(), "seed").ok());
    orch::SessionService sessions(store, ids, mgtest::StepClock{});
    std::vector<ws::SessionId> waiting;
    for (int i = 0; i < 3; ++i) waiting.push_back(mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take());
    ApprovalInboxPanel panel(song, sessions);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    panel.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&panel));
    QCOMPARE(panel.itemCount(), 3);
    auto* list = panel.findChild<QTreeWidget*>(QStringLiteral("approvalInboxList"));
    list->setFocus();
    const auto decided = [&] {
        std::vector<orch::DecisionChoice> out;
        auto rd = store.read().take();
        for (const auto& id : waiting)
            for (const auto& decision : orch::sessionDecisions(*rd, id).take()) out.push_back(decision.choice);
        return out;
    };
    QVERIFY(decided().empty());
    const QString text = QString(QChar(key)).toLower();
    for (const bool repeat : {false, true, true}) QTest::simulateEvent(list, true, Qt::Key(key), Qt::AltModifier, text, repeat);
    QTest::simulateEvent(list, false, Qt::Key(key), Qt::AltModifier, text, false);
    QCOMPARE(decided().size(), std::size_t{1});
    QVERIFY(decided().front() == (reject ? orch::DecisionChoice::Reject : orch::DecisionChoice::Approve));
}

// The candidate decisions panel: Alt+K held down keeps the candidate once, not as one alternative after another.
void TestSafeQuestions::heldKeepKeyOfACandidate() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "candidates", ids).take();
    auto bridge = ws::DocumentBridge::attach(song).take();
    QVERIFY(bridge.edit(mgtest::modeSong(), "seed").ok());
    orch::SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    (void)mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
    CandidateDecisionsPanel panel(song);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    panel.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&panel));
    QCOMPARE(panel.candidateCount(), 1);
    auto* list = panel.findChild<QTreeWidget*>(QStringLiteral("candidateDecisionsList"));
    list->setFocus();
    for (const bool repeat : {false, true, true}) QTest::simulateEvent(list, true, Qt::Key_K, Qt::AltModifier, QStringLiteral("k"), repeat);
    QTest::simulateEvent(list, false, Qt::Key_K, Qt::AltModifier, QStringLiteral("k"), false);
    QVERIFY2(panel.rowTexts().front().contains("kept as 1 alternative"), qPrintable(panel.rowTexts().front()));
}

// ---- the list ----

void TestSafeQuestions::listMatchesSource() {
    const QDir src(QStringLiteral(MG_SRC_DIR));
    QStringList listed, inSource;
    for (const Question& q : kQuestions) {
        listed << QStringLiteral("%1 | %2 | %3").arg(QLatin1String(q.file), QLatin1String(q.title), QLatin1String(q.preset));
        QVERIFY2(q.kind != Kind::Risky || kRefusing.count(QLatin1String(q.preset)), qPrintable(listed.last()));
        listed.last() += QStringLiteral(" | ") + QLatin1String(q.escape);
        if (q.kind == Kind::Risky && qstrcmp(q.escape, "auto") != 0) QVERIFY2(kRefusing.count(QLatin1String(q.escape)), qPrintable(listed.last()));
        const QString by = QLatin1String(q.opened);
        QVERIFY2(q.kind != Kind::Risky || !by.isEmpty(), qPrintable(QStringLiteral("no test and no reason: ") + listed.last()));
        if (by.isEmpty() || by.startsWith(QStringLiteral("source only: "))) continue;
        QVERIFY2(named(by), q.opened);
    }
    for (QDirIterator it(src.path(), {QStringLiteral("*.cpp"), QStringLiteral("*.h")}, QDir::Files, QDirIterator::Subdirectories); it.hasNext();) {
        QFile f(it.next());
        QVERIFY(f.open(QIODevice::ReadOnly | QIODevice::Text));
        inSource << boxesIn(src.relativeFilePath(f.fileName()), QString::fromUtf8(f.readAll()));
    }
    listed.sort();
    inSource.sort();
    QStringList unknown = inSource, gone = listed;
    for (const QString& row : listed) unknown.removeOne(row);
    for (const QString& row : inSource) gone.removeOne(row);
    QVERIFY2(unknown.isEmpty() && gone.isEmpty(),
             qPrintable(QStringLiteral("Question boxes of the program and the rows of kQuestions differ.\nAdd to kQuestions (the preset must be the "
                                       "answer that sends, allows, deletes and stops nothing; name the test that opens the box):\n%1\nRemove from kQuestions:\n%2")
                            .arg(rowsOf(unknown), rowsOf(gone))));
}

// MG-5309: the cost record of the songs without a song folder is damaged. Only Yes puts it aside and begins a new one; nothing is sent.
void TestSafeQuestions::newCountOfTheComposeRecord() {
    for (const Answer a : kAnswers) {
        QTemporaryDir d;
        const QString record = d.filePath("compose-calls/calls.sqlite");
        QVERIFY(QDir(d.path()).mkpath("compose-calls"));
        QFile f(record);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write("damaged") == 7);
        f.close();
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = std::make_shared<MemoryStore>();
        o.credentialTarget = "MidiGenesis/test-mg4864-memory";
        MainWindow w(o);
        Person person(a, QStringLiteral("cost record for songs without a song folder"));
        const QString said = w.startNewSongCount();
        ONE_QUESTION(person, a);
        if (a == Answer::Yes) QVERIFY2(said.startsWith("A new count of all your songs without a song folder "), qPrintable(said));
        else QCOMPARE(said, QStringLiteral("Nothing was changed."));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll() == QByteArray("damaged"), a != Answer::Yes);
        QCOMPARE(QDir(d.filePath("compose-calls")).entryList({"calls.sqlite.damaged-*"}, QDir::Files).size(), a == Answer::Yes ? 1 : 0);
    }
}

// The window before a Claude Code send: Enter in a field sends nothing; Cancel is preset.
void TestSafeQuestions::enterInTheSendWindow() {
    StudioSend s;
    QVERIFY(s.open("slow:50"));
    auto p = s.route->prepare("proj-1", s.t.d.filePath("project"), "create", "", "a funk song", ai::SongContent::noSong());
    QVERIFY(p.ok());
    int fields = 0;
    for (int i = 0;; ++i) {
        CliSendPreviewDialog dlg(*s.route, p.value());
        dlg.setAutoUsageRead(false);
        dlg.enterReading(12, 34);
        dlg.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dlg));
        QVERIFY(dlg.sendButton()->isEnabled() && !dlg.sendButton()->isDefault());
        QList<QWidget*> all = fieldsOf(dlg);
        all << dlg.sendButton();
        if (i >= all.size()) break;
        ++fields;
        all[i]->setFocus(Qt::TabFocusReason);
        QTest::keyClick(all[i], Qt::Key_Return);
        QVERIFY(!dlg.sendRuns());
    }
    QVERIFY(fields > 1);
    QCOMPARE(s.route->programStarts(), 0);
}

void TestSafeQuestions::everyDialogHasARow() {
    const QDir src(QStringLiteral(MG_SRC_DIR));
    QStringList listed, inSource, unpreset;
    for (const Dialog& w : kDialogs) {
        listed << QLatin1String(w.name);
        const QString by = QLatin1String(w.proof);
        QVERIFY2(by.startsWith(QStringLiteral("source only: ")) || named(by), w.proof);
        if (by.contains(QStringLiteral("no button is preset"))) unpreset << QLatin1String(w.name);
    }
    for (QDirIterator it(src.path(), {QStringLiteral("*.cpp"), QStringLiteral("*.h")}, QDir::Files, QDirIterator::Subdirectories); it.hasNext();) {
        QFile f(it.next());
        QVERIFY(f.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString text = QString::fromUtf8(f.readAll());
        inSource << dialogsIn(src.relativeFilePath(f.fileName()), text);
        for (const QString& name : QStringList(unpreset))  // MG-5007: such a row is compared with the file that builds the window
            if (text.contains(name + QStringLiteral("::") + name + QLatin1Char('('))) {
                unpreset.removeOne(name);
                QVERIFY2(pressedByEnter(text).isEmpty(), qPrintable(name + QStringLiteral(": ") + pressedByEnter(text).join(QStringLiteral(", "))));
            }
    }
    QVERIFY2(unpreset.isEmpty(), qPrintable(unpreset.join(QStringLiteral(", "))));
    listed.sort();
    inSource.removeDuplicates();
    inSource.sort();
    QVERIFY2(listed == inSource, qPrintable(QStringLiteral("Dialogs of the program and the rows of kDialogs differ (say why Enter is harmless there).\nProgram:\n%1\nList:\n%2")
                                                .arg(inSource.join(QLatin1Char('\n')), listed.join(QLatin1Char('\n')))));
}

MG_QTEST_MAIN(test_safe_questions, TestSafeQuestions)
#include "test_safe_questions.moc"
