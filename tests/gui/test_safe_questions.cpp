// MG-4864 (ruling 299): Enter and Escape never spend, delete, stop paid work or give consent. The real question boxes open
// offscreen the way the person reaches them, with no injected answer. Each gets Enter, Escape, the refusing and the accepting
// answer; the requests of a stand-in that counts as paid are counted. listMatchesSource() holds one row for each question box of
// the program and compares it with the source. Stand-ins and temporary folders only: no provider, key store or personal file.
#include "mg_test_main.h"
#include <QApplication>
#include <QCheckBox>
#include <QDirIterator>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QTreeWidget>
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
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_verb_panel.h"
#include "api_verb_transport.h"
#include "approval_inbox_panel.h"
#include "brief_editor.h"
#include "brief_panel.h"
#include "claude_cli_test_util.h"
#include "cli_send_preview.h"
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
#include "midigenesis/workspace/workbench_bridge.h"
#include "prompt_history_panel.h"
#include "provider_studio.h"
#include "resume_choice.h"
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

// ---- the person's four answers ----
enum class Answer { Enter, Escape, No, Yes };
const Answer kAnswers[] = {Answer::Enter, Answer::Escape, Answer::No, Answer::Yes};
const char* nameOf(Answer a) {
    switch (a) {
    case Answer::Enter: return "Enter";
    case Answer::Escape: return "Escape";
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
        if (!w || !w->isVisible()) return;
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
        if (answer_ == Answer::Enter || answer_ == Answer::Escape) {  // to the widget that has the focus, as the window system does it
            QWidget* target = w->focusWidget() ? w->focusWidget() : w;
            QTest::keyClick(target, answer_ == Answer::Enter ? Qt::Key_Return : Qt::Key_Escape);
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
    const char* opened;  // the test here that answers the real box, or "" when only the source is compared
};
const Question kQuestions[] = {
    {"gui/ai_answer_box.cpp", "The AI's answer isn't saved", "back", Kind::Risky, ""},
    {"gui/ai_answer_box.cpp", "Delete the reply", "No", Kind::Risky, ""},
    {"gui/ai_connection.cpp", "Use Claude for this request?", "No", Kind::Risky, "claudeAfterLocalFailure"},
    {"gui/ai_verb_panel.cpp", "The AI is still working", "keep", Kind::Risky, ""},
    {"gui/ai_verb_panel.cpp", "Imported song", "No", Kind::Risky, "importedSongInTheAiPanel"},
    {"gui/api_verb_transport.cpp", "Claude API for this song", "No", Kind::Risky, "apiConsent"},
    {"gui/brief_editor.cpp", "Personal details in the brief", "cancel", Kind::Risky, ""},
    {"gui/brief_editor.cpp", "Send a repair request?", "No", Kind::Risky, "repairRequest"},
    {"gui/cli_send_preview.cpp", "Allow Claude Code (subscription)?", "deny", Kind::Risky, "cliConsent"},
    {"gui/cli_send_preview.cpp", "The AI is still working", "keep", Kind::Risky, ""},  // test_cli_send_preview answers it
    {"gui/compare_dock.cpp", "Accept the candidate", "No", Kind::Risky, ""},
    {"gui/composer_session.cpp", "Imported song", "No", Kind::Risky, "importedSongInTheComposerSession"},
    {"gui/composer_session.cpp", "Start a new composer session", "No", Kind::Risky, ""},
    {"gui/composer_session.cpp", "Answer lost", "cancel", Kind::Risky, "answerLost"},
    {"gui/context_action_dialog.cpp", "The AI is still working", "keep", Kind::Risky, ""},
    {"gui/context_action_dialog.cpp", "Imported song", "No", Kind::Risky, "importedSongInAnAiAction"},
    {"gui/experiment_monitor_panel.cpp", "title", "No", Kind::Risky, ""},
    {"gui/export_assistant_dialog.cpp", "Replace existing files?", "cancel", Kind::Risky, ""},
    {"gui/factory_run_page.cpp", "Rerun an uncertain cell?", "No", Kind::Risky, "rerunCell"},
    {"gui/factory_run_page.cpp", "A factory run is going", "No", Kind::Risky, "closeDuringRun"},
    {"gui/keys_panel.cpp", "Remove key", "keep", Kind::Risky, "removeKey"},
    {"gui/lock_warning_box.cpp", "Locked material affected", "cancel", Kind::Risky, ""},
    {"gui/mainwindow.cpp", "Settings file damaged", "message", Kind::Message, ""},
    {"gui/mainwindow.cpp", "Unsaved changes", "none", Kind::KeepsWork, ""},  // Save is the first button
    {"gui/mainwindow.cpp", "New song", "Save", Kind::KeepsWork, ""},
    {"gui/mainwindow.cpp", "Recover", "Yes", Kind::KeepsWork, ""},  // No keeps the journal and offers it again
    {"gui/mainwindow.cpp", "Restore backup", "message", Kind::Message, ""},
    {"gui/mainwindow.cpp", "Export portable archive", "message", Kind::Message, ""},
    {"gui/mainwindow.cpp", "Export portable archive", "message", Kind::Message, ""},
    {"gui/mainwindow.cpp", "Import portable archive", "message", Kind::Message, ""},
    {"gui/mainwindow.cpp", "Backup status", "message", Kind::Message, ""},
    {"gui/mainwindow.cpp", "About MidiGenesis", "message", Kind::Message, ""},
    {"gui/mainwindow.cpp", "Recover song", "recover", Kind::KeepsWork, ""},  // Escape opens read-only
    {"gui/mainwindow.cpp", "Replace bundle", "cancelButton", Kind::Risky, ""},
    {"gui/mainwindow.cpp", "title", "Cancel", Kind::Risky, ""},      // private parts
    {"gui/mainwindow.cpp", "title", "Save", Kind::KeepsWork, ""},    // unsaved changes
    {"gui/mainwindow.cpp", "Song text", "none", Kind::Message, ""},  // Ok only
    {"gui/mainwindow.cpp", "Import MIDI", "Cancel", Kind::Risky, ""},
    {"gui/mainwindow.cpp", "Restore version", "No", Kind::Risky, ""},
    {"gui/mainwindow.cpp", "Promote candidate", "No", Kind::Risky, ""},
    {"gui/mainwindow.cpp", "Changes not saved", "qobject_cast<QPushButton*>(retry)", Kind::KeepsWork, ""},  // tries the save again
    {"gui/mainwindow.cpp", "New song", "qobject_cast<QPushButton*>(newSong ? newSong : cancel)", Kind::KeepsWork, ""},  // the open song stays
    {"gui/mainwindow.cpp", "The AI is still working", "keep", Kind::Risky, ""},
    {"gui/mainwindow.cpp", "The AI's answer isn't saved", "back", Kind::Risky, ""},
    {"gui/panels.cpp", "Delete composition", "No", Kind::Risky, ""},
    {"gui/preference_feedback_panel.cpp", "Reset choices", "No", Kind::Risky, ""},
    {"gui/private_marks_panel.cpp", "windowTitle()", "no", Kind::Risky, ""},
    {"gui/prompt_history_panel.cpp", "Delete this request?", "No", Kind::Risky, "eraseRequest"},
    {"gui/provider_studio.cpp", "Delete transcripts", "No", Kind::Risky, ""},
    {"gui/recovery_prompt.cpp", "Discard recovery journal", "keep", Kind::Risky, ""},
    {"gui/recovery_prompt.cpp", "Edits that were not saved", "putBack", Kind::KeepsWork, ""},
    {"gui/recovery_prompt.cpp", "Discard unsaved edits", "keep", Kind::Risky, ""},
    {"gui/revision_request_panel.cpp", "Send again", "No", Kind::Risky, ""},
    {"gui/role_config_panel.cpp", "Consent needed", "No", Kind::Risky, ""},
    {"gui/session_controls_bar.cpp", "Cancel run", "No", Kind::Risky, ""},
    {"gui/session_controls_bar.cpp", "Promote draft", "No", Kind::Risky, ""},
    {"gui/side_by_side_panel.cpp", "Promote candidate", "No", Kind::Risky, ""},
    {"gui/storage_dialog.cpp", "Remove candidates", "No", Kind::Risky, "removeCandidates"},
    {"gui/storage_dialog.cpp", "Remove candidates", "No", Kind::Risky, ""},  // test_studio_storage answers the second question
    {"gui/template_panel.cpp", "Replace the brief?", "No", Kind::Risky, ""},
    {"gui/track_manager_panel.cpp", "Remove track", "no", Kind::Risky, ""},
    {"gui/transcript_controls.cpp", "Delete transcripts", "No", Kind::Risky, ""},
};
const std::set<QString> kRefusing{"No", "Cancel", "cancel", "cancelButton", "keep", "deny", "back", "no"};

// The question boxes in one source file, as "file | title | preset".
QStringList boxesIn(const QString& file, QString text) {
    QStringList lines = text.split(QLatin1Char('\n'));
    for (QString& line : lines)
        if (const auto at = line.indexOf(QStringLiteral("//")); at >= 0 && !line.contains(QStringLiteral("://"))) line.truncate(at);
    text = lines.join(QLatin1Char('\n'));
    static const QRegularExpression start(QStringLiteral(
        R"(QMessageBox::(question|warning|information|critical|about)\s*\(|(?:new\s+QMessageBox|make_unique<QMessageBox>|QMessageBox\s+\w+)\s*[({])"));
    static const QRegularExpression words(QStringLiteral(R"re(tr\("([^"]*)")re"));
    static const QRegularExpression preset(QStringLiteral(R"([.>]setDefaultButton\(([^;]*)\);)"));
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
        QString answer = QStringLiteral("none");
        if (call == QLatin1String("question")) {
            if (args.size() > 4) answer = args[4].trimmed();
        } else if (!call.isEmpty()) {
            answer = QStringLiteral("message");
        } else {
            const qsizetype end = i + 1 < found.size() ? found[i + 1].capturedStart() : text.size();
            if (const auto m = preset.match(text.mid(at, std::min<qsizetype>(end - at, 2500))); m.hasMatch()) answer = m.captured(1);
        }
        out << QStringLiteral("%1 | %2 | %3").arg(file, tr.hasMatch() ? tr.captured(1) : second, answer.remove(QStringLiteral("QMessageBox::")));
    }
    return out;
}

// "file | title | preset" as the line of kQuestions that a builder copies.
QString rowsOf(const QStringList& boxes) {
    QStringList out;
    for (const QString& box : boxes) {
        const QStringList part = box.split(QStringLiteral(" | "));
        out << QStringLiteral("    {\"%1\", \"%2\", \"%3\", Kind::%4, \"\"},")
                   .arg(part.value(0), part.value(1), part.value(2), part.value(2) == QLatin1String("message") ? QStringLiteral("Message") : QStringLiteral("Risky"));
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
    void claudeAfterLocalFailure();
    void apiConsent();
    void cliConsent();
    void consentDialogOfTheComposerSession();
    void consentDialogOfTheStudio();
    void consentDialogOfTheProviderStudio();
    void answerLost();
    void repairRequest();
    void rerunCell();
    void factoryAskWindow();
    void resumeChoice();
    void localModelOffer();
    void removeCandidates();
    void eraseRequest();
    void removeKey();
    void closeDuringRun();
    void heldRejectKey();
    void listMatchesSource();

private:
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
        QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning(), 120000);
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
        QTRY_VERIFY_WITH_TIMEOUT(!panel->isRunning(), 120000);
        QVERIFY2(started, qPrintable(panel->statusText()));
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
    QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning(), 120000);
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
        QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning(), 120000);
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
    std::ofstream(fac::attemptFolder(f.run, 3, 2) / "record.json") << R"({"state":"sending"})";  // sent, and no outcome came
    for (const Answer a : kAnswers) {
        f.page->refresh();
        f.page->cells()->selectRow(2);
        const int before = gGate.sends;
        Person person(a, QStringLiteral("Rerun cell 3 now?"));
        const bool rerun = f.page->rerunSelected();
        ONE_QUESTION(person, a);
        QCOMPARE(rerun, a == Answer::Yes);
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
            else QTest::keyClick(view.focusWidget() ? view.focusWidget() : &view, answer == Answer::Enter ? Qt::Key_Return : Qt::Key_Escape);
            if (view.running()) (void)view.waitIdle(60000);
        };
        press(a, view.approveButton());
        QVERIFY2(gGate.sends == (a == Answer::Yes ? 4 : 0), qPrintable(QStringLiteral("%1: %2 sends; %3").arg(nameOf(a)).arg(gGate.sends).arg(view.statusText())));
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
        QTest::keyClick(panel.table(), Qt::Key_Delete);
        ONE_QUESTION(person, a);
        QVERIFY2(vault->has(label) == (a != Answer::Yes), nameOf(a));
        QCOMPARE(vault->keys.size(), std::size_t(a == Answer::Yes ? 1 : 2));
        if (a != Answer::Yes) QVERIFY2(panel.statusText().contains(QStringLiteral("was not removed")), qPrintable(panel.statusText()));
    }
}

// Three songs, one at a time; the window is closed while the first is being sent.
void TestSafeQuestions::closeDuringRun() {
    FactoryWindow f;
    QVERIFY2(f.page->plan() && f.page->approve(), qPrintable(f.page->runStateText()));
    gGate.sends = 0;
    gGate.release = false;
    struct Release {  // also when a check below fails: the run's thread is waited for
        ~Release() { gGate.release = true; }
    } release;
    QVERIFY2(f.page->start(), qPrintable(f.page->runStateText()));
    QTRY_COMPARE_WITH_TIMEOUT(gGate.sends.load(), 1, 30000);
    for (const Answer a : kAnswers) {
        Person person(a, QStringLiteral("Stop the run and close?"));
        f.panel->close();
        ONE_QUESTION(person, a);
        QVERIFY(f.panel->isVisible());  // after Yes it closes when the song that was sent has ended
        QVERIFY2(fs::exists(f.run / "STOP") == (a == Answer::Yes), nameOf(a));
        QCOMPARE(gGate.sends.load(), 1);
    }
    gGate.release = true;
    QTRY_VERIFY_WITH_TIMEOUT(!f.panel->isVisible(), 30000);
    QCOMPARE(gGate.sends.load(), 1);
    QVERIFY(!fs::exists(fac::attemptFolder(f.run, 2, 1)) && !fs::exists(fac::attemptFolder(f.run, 3, 1)));
}

// Three plans wait. One press of the reject key, held down (two repeats), rejects one.
void TestSafeQuestions::heldRejectKey() {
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
    for (const bool repeat : {false, true, true}) QTest::simulateEvent(list, true, Qt::Key_R, Qt::AltModifier, QStringLiteral("r"), repeat);
    QTest::simulateEvent(list, false, Qt::Key_R, Qt::AltModifier, QStringLiteral("r"), false);
    QCOMPARE(decided().size(), std::size_t{1});
    QVERIFY(decided().front() == orch::DecisionChoice::Reject);
}

// ---- the list ----

void TestSafeQuestions::listMatchesSource() {
    QStringList listed, inSource;
    for (const Question& q : kQuestions) {
        listed << QStringLiteral("%1 | %2 | %3").arg(QLatin1String(q.file), QLatin1String(q.title), QLatin1String(q.preset));
        QVERIFY2(q.kind != Kind::Risky || kRefusing.count(QLatin1String(q.preset)), qPrintable(listed.last()));
        if (*q.opened) QVERIFY2(metaObject()->indexOfSlot(QByteArray(q.opened) + "()") >= 0, q.opened);
    }
    const QDir src(QStringLiteral(MG_SRC_DIR));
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
                                       "answer that sends, allows, deletes and stops nothing):\n%1\nRemove from kQuestions:\n%2")
                            .arg(rowsOf(unknown), rowsOf(gone))));
}

MG_QTEST_MAIN(test_safe_questions, TestSafeQuestions)
#include "test_safe_questions.moc"
