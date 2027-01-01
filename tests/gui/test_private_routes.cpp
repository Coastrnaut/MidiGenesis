// MG-4338: a song with a private mark never reaches an AI, the person's way through the studio window. An offscreen window over a
// real song folder connects Claude through the start screen (scripted MOCK model list and MOCK adapter behind the real provider
// chain; Claude Code is a stand-in program). For each route the test first shows that the unmarked song does reach the stand-in,
// then marks the song in three ways (parts, whole, marks that can't be read) and makes it a restored copy that nobody checked: nothing reaches the stand-in, no question about
// consent opens, no cost is booked, and the person reads why. No network, no spend, never a real model.
#include "mg_test_main.h"
#include <algorithm>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QElapsedTimer>
#include <QSettings>
#include <QTimer>
#include <QtTest>
#include <map>
#include <memory>
#include <mutex>

#include "../core_standalone/private_canary.h"
#include "../core_standalone/private_closed_copy.h"
#include "../qt/claude_cli_test_util.h"
#include "../support/mock_http_server.h"
#include "../workspace_qt/damaged_history.h"
#include "ai_connection.h"
#include "ai_new_song_window.h"
#include "brief_panel.h"
#include "ai_connection_wiring.h"
#include "ai_song_flow.h"
#include "ai_verb_panel.h"
#include "ai_verb_transport.h"
#include "cli_send_preview.h"
#include "cli_verb_transport.h"
#include "composer_session.h"
#include "connect_claude_dialog.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/private_gate.h"
#include "midigenesis/ai/verbs.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/core/project.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/kept_edits.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "pianoroll_raster.h"
#include "private_marks_panel.h"
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mgtest::MockHttpServer;
namespace pc = private_canary;

namespace {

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

struct MockModels : ai::ClaudeModelsPort {
    ai::ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        return {ai::ProviderFailure{},
                R"({"data":[{"id":"claude-opus-mock-8","display_name":"Claude Opus Mock 8","created_at":"2026-11-20T00:00:00Z","line":"opus",)"
                R"("lifecycle":"active","max_input_tokens":200000,"max_tokens":64000}],"has_more":false,"last_id":null})"};
    }
    bool isMock() const override { return true; }
};

// Keeps what it gets and refuses, as a provider does (HTTP 400): the request counts as sent.
class Receiver : public ai::ModelProvider {
public:
    std::string name() const override { return "scripted-receiver-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        std::lock_guard<std::mutex> l(m_);
        ++calls_;
        text_ += r.system;
        for (const auto& t : r.turns) text_ += "\n" + t.text;
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = ai::ProviderKind::Claude;
        out.isMock = true;
        out.model = r.model;
        out.failure = ai::makeFailure(ai::FailureKind::InvalidRequest, "mock.refused", "no scripted reply (mock)", 400);
        return out;
    }
    int calls() const {
        std::lock_guard<std::mutex> l(m_);
        return calls_;
    }
    std::string text() const {
        std::lock_guard<std::mutex> l(m_);
        return text_;
    }

private:
    mutable std::mutex m_;
    int calls_ = 0;
    std::string text_;
};
class Forwarder : public ai::ModelProvider {
public:
    explicit Forwarder(std::shared_ptr<ai::ModelProvider> p) : p_(std::move(p)) {}
    std::string name() const override { return p_->name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return p_->capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override { return p_->send(r); }

private:
    std::shared_ptr<ai::ModelProvider> p_;
};

template <class T>
T* waitForChild(QObject* root) {
    for (int i = 0; i < 300; ++i) {
        for (auto* c : root->findChildren<T*>())
            if (c->isVisible()) return c;
        QTest::qWait(20);
    }
    return nullptr;
}

struct State {
    const char* name;
    Composition song;
    const char* words;  // of the message the person reads
    bool closedCopy = false;  // restored, and not yet compared with its original: the song itself has no mark
};
std::vector<State> states() {
    return {{"parts", pc::withParts(), "parts of this song are marked private"},
            {"whole", pc::whole(), "private as a whole"},
            {"unreadable", pc::unreadable(), "can't be read"},
            {"closed copy", pc::song(), pc::kClosedCopyWords, true}};
}
// The same four on another song: Section edit and Global change work on chart songs only.
std::vector<State> statesOf(const Composition& base) {
    std::vector<State> out{{"parts", base, states()[0].words}, {"whole", base, states()[1].words}, {"unreadable", base, states()[2].words},
                           {"closed copy", base, states()[3].words, true}};
    (void)setPrivateMarks(out[0].song, {pc::trackMark(base, base.tracks.size() - 1)});
    (void)setPrivateMarks(out[1].song, {pc::songMark()});
    out[2].song.metadata[kPrivateMarksKey] = pc::unreadable().metadata.at(kPrivateMarksKey);
    return out;
}
Composition chartSong() {
    QFile f(QStringLiteral(MG_FIXTURE_DIR "/ai_verbs/industrial-small.mgchart"));
    if (!f.open(QIODevice::ReadOnly)) return {};
    auto made = ws::chartproj::chartEnvelope(f.readAll().toStdString(), chart::Dialect::Industrial, "claude-test");
    return made.ok() ? made.value().score : Composition{};
}

struct Studio {
    QTemporaryDir d;
    MockHttpServer noLocal;  // MOCK loopback port without a model server
    std::shared_ptr<Receiver> receiver = std::make_shared<Receiver>();
    std::unique_ptr<MainWindow> w;
    StudioAiConnection* conn = nullptr;
    int questions = 0;  // modal windows that opened; each is closed without an answer
    QTimer watch;

    bool open() {
        noLocal.status = 404;
        noLocal.reason = "Not Found";
        noLocal.body = "{}";
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = d.filePath("yard.mgworkspace");
        o.credentialStore = std::make_shared<MemoryStore>();
        w = std::make_unique<MainWindow>(o);
        QObject::connect(&watch, &QTimer::timeout, w.get(), [this] {
            if (auto* modal = QApplication::activeModalWidget()) {
                ++questions;
                modal->close();
            }
        });
        watch.start(20);
        return w->document()->workspaceService() != nullptr;
    }
    // Claude the person's way: start screen, key, Connect.
    bool connectClaude() {
        conn = findStudioAiConnection(w.get());
        if (!conn) return false;
        conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
        conn->setDetectPorts({static_cast<int>(noLocal.server.serverPort())});
        conn->setModelsPortFactory([] { return std::make_shared<MockModels>(); });
        auto r = receiver;
        w->providerFactory().setAdapterBuilder(
            [r](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<Forwarder>(r); });
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) return false;
        watch.stop();  // the connect window is one the person asked for
        StartScreenDialog* s = w->studioShell()->openStartScreen();
        if (!s) return false;
        s->composeAiButton()->click();
        auto* dialog = waitForChild<ConnectClaudeDialog>(w.get());
        if (!dialog) return false;
        dialog->findChild<QLineEdit*>("connectClaudeKey")->setText(QStringLiteral("sk-ant-api03-fake-private-routes-key-00000000"));
        dialog->startConnect();
        const bool done = QTest::qWaitFor([s] { return !s->isVisible(); }, 10000);
        watch.start(20);
        return done;
    }
    // What the person enters in the Provider studio before a paid request: a cost limit and the model's prices.
    void setLimits() {
        QSettings f(d.filePath("settings.ini"), QSettings::IniFormat);
        qt::StudioProviderPrefs limits = qt::loadStudioProviderPrefs(f);
        limits.budgetMaxCost = 5.0;
        limits.priceModel = qt::loadProviderSettings(f).claudeModel;
        limits.inputPerMTok = 10.0;
        limits.outputPerMTok = 50.0;
        qt::saveStudioProviderPrefs(f, limits);
        f.sync();
    }
    ws::WorkspaceService& song() { return *w->document()->workspaceService(); }
    bool set(const Composition& c) {
        QString why;
        w->document()->setComposition(c, QStringLiteral("test song"));
        const bool stored = w->document()->flushAutosave(&why);
        if (!stored) qWarning("%s", qPrintable(why));
        return stored;
    }
    // A song keeps its marks whatever is put into it, so the person takes them off first (Settle, Remove).
    bool unmark(const Composition& c) {
        auto* doc = w->document();
        QString why;
        if (const auto now = doc->presentPrivateMarks(); now.state == PrivateState::Unreadable || now.state == PrivateState::Unsettled) {
            ws::PrivateMarksChange settle;
            settle.settle = true;
            if (!doc->changePrivateMarks(settle, &why)) qWarning("%s", qPrintable(why));
        }
        ws::PrivateMarksChange off;
        for (const auto& m : doc->presentPrivateMarks().marks) off.remove.push_back(m.id);
        if (!off.remove.empty() && !doc->changePrivateMarks(off, &why)) qWarning("%s", qPrintable(why));
        return !doc->presentPrivateMarks().any() && set(c) && !doc->presentPrivateMarks().any();
    }
    bool put(const State& state) {
        return state.closedCopy ? unmark(state.song) && pc::closeAsRestoredCopy(song().store()) && !hasPrivateMarks(w->document()->comp()) : set(state.song);
    }
    // Everything in the song that a booked or recorded request leaves behind: the plan requests and the attempts of every budget.
    // MG-4864: this looked for kinds of records that the program doesn't write, so it was 0 whatever was booked.
    std::size_t booked() {
        std::size_t n = 0;
        auto rd = song().store().read();
        if (!rd.ok()) return n;
        if (auto events = rd.value()->events(100000); events.ok())
            for (const auto& e : events.value()) n += e.kind == orch::kLlmPlanRequestEvent;
        if (auto budgets = rd.value()->sessionBudgets(); budgets.ok())
            for (const auto& b : budgets.value())
                if (auto attempts = rd.value()->providerAttempts(b.id); attempts.ok()) n += attempts.value().size();
        return n;
    }
};

// Runs `attempt` with the unmarked song (the stand-in is reached), then with each marked one (it isn't). `attempt` returns what the
// person reads.
#define ROUTE_HOLDS(studio, attempt) ROUTE_HOLDS_WITH(studio, attempt, pc::song(), states())
#define ROUTE_HOLDS_WITH(studio, attempt, unmarked, marked)                                                                            \
    do {                                                                                                                               \
        QVERIFY((studio).unmark(unmarked));                                                                                            \
        const std::size_t before_ = (studio).booked();                                                                                 \
        const QString open_ = (attempt)();                                                                                             \
        QVERIFY2((studio).receiver->calls() > 0, qPrintable("the unmarked song doesn't reach the stand-in: " + open_));                \
        QVERIFY2(!open_.contains("private"), qPrintable(open_));                                                                       \
        QVERIFY2((studio).booked() > before_, "the unmarked song's request leaves no record, so the count below proves nothing");      \
        for (const auto& state_ : (marked)) {                                                                                          \
            QVERIFY((studio).put(state_));                                                                                             \
            const int calls_ = (studio).receiver->calls(), questions_ = (studio).questions;                                            \
            const std::size_t booked_ = (studio).booked();                                                                             \
            const QString said_ = (attempt)();                                                                                         \
            QTest::qWait(100);                                                                                                         \
            QVERIFY2((studio).receiver->calls() == calls_, state_.name);                                                               \
            QVERIFY2(said_.contains(QString::fromUtf8(state_.words)), qPrintable(QString::fromUtf8(state_.name) + ": " + said_));       \
            QVERIFY2((studio).questions == questions_, state_.name);                                                                   \
            QVERIFY2((studio).booked() == booked_, state_.name);                                                                       \
        }                                                                                                                              \
    } while (0)

int linesIn(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? static_cast<int>(f.readAll().count('\n')) : 0;
}

}  // namespace

class TestPrivateRoutes : public QObject {
    Q_OBJECT
private slots:
    void r1_ask() { overTheApi(ai::verbs::Verb::Ask, "How does the bass move in bar 3?"); }
    void r1_edit() {
        overTheApi(ai::verbs::Verb::SectionEdit, "make the bass busier");
        overTheApi(ai::verbs::Verb::GlobalChange, "play everything a little softer");
    }
    void r3_create() { overTheApi(ai::verbs::Verb::Create, "a funk song at 100 BPM"); }
    void r2_cli();
    void r4_compose();
    void r5_generate();
    void r6_region();
    void r7_window();
    void new_song_window();
    void pasted_text();
    void files_window();
    void older_copies_window();
    void rescued_window();
    void copied_window();
    void closed_copy_window();
    void damaged_history_window();
    void speed();

private:
    void overTheApi(ai::verbs::Verb verb, const QString& sentence);
};

// Ask, Section edit, Global change and Create over the Claude API, also when the mark comes after the preparation.
void TestPrivateRoutes::overTheApi(ai::verbs::Verb verb, const QString& sentence) {
    Studio s;
    QVERIFY(s.open() && s.connectClaude());
    s.conn->setVerbApiConsentRunner([&s](const ai::apiroute::Preview&, const QString&) {
        ++s.questions;
        return true;
    });
    s.setLimits();
    const bool edits = verb == ai::verbs::Verb::SectionEdit || verb == ai::verbs::Verb::GlobalChange;
    const Composition base = edits ? chartSong() : pc::song();
    QVERIFY(base.tracks.size() > 1);
    const QString route = s.conn->buildVerbApiRoute();
    QVERIFY2(route.isEmpty(), qPrintable(route));
    auto transport = currentVerbTransport();
    QVERIFY(transport && transport->label().startsWith(QStringLiteral("Claude API")));
    std::unique_ptr<AiVerbPanel> panel;
    const auto ready = [&] {
        panel = std::make_unique<AiVerbPanel>(s.song(), "main");
        panel->setTransport(transport);
        panel->setVerb(verb);
        if (verb == ai::verbs::Verb::SectionEdit) {
            const auto& c = s.w->document()->comp();
            ai::verbs::VerbScope scope;
            scope.occurrenceId = "s2";
            scope.lanes = {"KICK", "SNARE", "HATS"};
            scope.begin = c.timeMap.barToTick(4);
            scope.end = c.timeMap.barToTick(8);
            panel->setSelection(scope);
        } else if (verb == ai::verbs::Verb::GlobalChange) {
            ai::verbs::VerbScope scope;
            scope.permittedFields = {ai::verbs::Field::Velocity};
            panel->setSelection(scope);
        }
        panel->setSentence(sentence);
        return panel->prepare();
    };
    const auto attempt = [&]() -> QString {
        if (!ready()) return panel->statusText() + panel->questionText();
        panel->confirmSend();
        (void)QTest::qWaitFor([&] { return !panel->busy(); }, 10000);
        return panel->statusText();
    };
    ROUTE_HOLDS_WITH(s, attempt, base, statesOf(base));
    // The mark comes between the preparation and the press on Send.
    QVERIFY(s.unmark(base));
    QVERIFY2(ready(), qPrintable(panel->statusText() + panel->questionText()));
    const int calls = s.receiver->calls(), questions = s.questions;
    ws::PrivateMarksChange change;
    change.add = pc::trackMark(s.w->document()->comp(), 1);
    QString why;
    QVERIFY2(s.w->document()->changePrivateMarks(change, &why), qPrintable(why));
    panel->confirmSend();
    QVERIFY(QTest::qWaitFor([&] { return !panel->busy(); }, 10000));
    QCOMPARE(s.receiver->calls(), calls);
    QCOMPARE(s.questions, questions);
    // A new mark is a new version of the song, so the preview is out of date; the next one names the reason.
    QVERIFY2(panel->statusText().startsWith("Nothing was sent"), qPrintable(panel->statusText()));
    QVERIFY(!ready());
    QVERIFY2((panel->statusText() + panel->questionText()).contains("private"), qPrintable(panel->statusText()));
    QCOMPARE(s.receiver->calls(), calls);
}

// Ask over Claude Code: the stand-in program counts its starts.
void TestPrivateRoutes::r2_cli() {
    using namespace mg::test::cli;
    Studio s;
    QVERIFY(s.open());
    qt::NetworkMode approved = qt::NetworkMode::ApprovedRemote;
    s.w->models()->setNetworkMode(approved);
    auto* wiring = s.w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
    QVERIFY(wiring && wiring->cliRoute());
    auto route = wiring->cliRoute();
    QVERIFY(route->choose(true).ok());
    auto settings = route->state().settings;
    settings.model = "claude-opus-5-5";
    QVERIFY(route->setSettings(settings).ok() && QDir().mkpath(s.d.filePath("share")));
    route->setUsageShareFolder(s.d.filePath("share"));
    qt::CliProgram p;
    p.program = fakeProgram();
    p.prefixArgs = {fakeName()};
    p.cliVersion = "0.0.0-fake (Claude Code fake)";
    p.fake = true;
    p.environmentSource = cleanEnvironment;
    const QString starts = s.d.filePath("starts.txt");
    p.extraEnv = {{"FAKE_CLAUDE_MODE", "replay"},
                  {"FAKE_CLAUDE_FIXTURE", fixture("success.jsonl").toStdString()},
                  {"FAKE_CLAUDE_USAGE_FIXTURE", fixture("usage_ok.txt").toStdString()},
                  {"FAKE_CLAUDE_COUNT", starts.toStdString()}};
    p.timeoutMs = 60000;
    p.idleTimeoutMs = 60000;
    route->setProgram(p);
    QVERIFY(route->recordConsent("proj-1").ok());
    int previews = 0;
    bool markWhileOpen = false;
    CliRouteVerbTransport transport(route, s.d.filePath("data"), [&](CliSendPreviewDialog& dialog) -> std::optional<qt::CliSendOutcome> {
        ++previews;
        if (markWhileOpen) {
            ws::PrivateMarksChange change;
            change.add = pc::songMark();
            QString why;
            if (!s.w->document()->changePrivateMarks(change, &why)) qWarning("%s", qPrintable(why));
        }
        return route->send(dialog.preview(), ai::UsageReading{40, 30, QDateTime::currentSecsSinceEpoch(), "entered"});
    });
    transport.setProject("proj-1", s.d.filePath("project"));
    const auto ask = [&]() -> VerbSendResult {
        const auto snap = s.song().snapshot("main");
        ai::verbs::VerbInput in;
        in.verb = ai::verbs::Verb::Ask;
        in.sentence = "How does the bass move in bar 3?";
        in.baseRevision = snap.value().revision.id.str();
        in.baseToken = snap.value().token.str();
        in.song = &snap.value().envelope.score;
        in.privateMarks = s.w->document()->privateMarksSource();
        auto built = ai::verbs::buildVerbRequest(in);
        VerbSendResult out;
        if (!built.ok()) {
            out.failureCode = built.error().code;
            out.failureText = built.error().message;
            return out;
        }
        return transport.send(*built.value().request);
    };
    QVERIFY(s.set(pc::song()));
    const auto open = ask();
    QVERIFY2(linesIn(starts) > 0, open.failureText.c_str());
    for (const auto& state : states()) {
        QVERIFY(s.put(state));
        const int started = linesIn(starts), shown = previews;
        const auto r = ask();
        QVERIFY2(!r.ok && ai::isPrivateRefusal(r.failureCode), (r.failureCode + ": " + r.failureText).c_str());
        QCOMPARE(linesIn(starts), started);
        QCOMPARE(previews, shown);
    }
    // The mark comes while the preview is open: Send doesn't start the program.
    QVERIFY(s.unmark(pc::song()));
    markWhileOpen = true;
    const int started = linesIn(starts), shown = previews;
    const auto late = ask();
    QCOMPARE(previews, shown + 1);
    QVERIFY2(!late.ok && ai::isPrivateRefusal(late.failureCode), (late.failureCode + ": " + late.failureText).c_str());
    QCOMPARE(linesIn(starts), started);
}

// Compose with AI: the plan asked for from the brief that is stored in the song.
void TestPrivateRoutes::r4_compose() {
    Studio s;
    QVERIFY(s.open() && s.connectClaude());
    AiSongFlow* flow = s.w->studioShell()->aiSongFlow();
    QVERIFY(flow);
    flow->setBriefSource([] {
        composer::SongBrief b;
        b.prompt = "A bright pop song with a clear chorus.";
        b.tempo = 110;
        return b;
    });
    const auto attempt = [&]() -> QString {
        flow->askForPlan();
        flow->waitForIdle();
        for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
        return flow->statusText();
    };
    ROUTE_HOLDS(s, attempt);
}

// Generate > Compose with a model.
void TestPrivateRoutes::r5_generate() {
    Studio s;
    QVERIFY(s.open() && s.connectClaude());
    const auto attempt = [&]() -> QString {
        s.w->statusBar()->clearMessage();
        const int calls = s.receiver->calls();
        const int job = s.w->composeWithProvider(QStringLiteral("a calm song in D minor"), 7, QStringLiteral("Calm"));
        const QString said = s.w->statusBar()->currentMessage();
        if (job < 0) return said;
        (void)QTest::qWaitFor([&] { return s.receiver->calls() > calls; }, 10000);
        QTest::qWait(1500);  // the offline song of the unmarked case arrives
        return QString();
    };
    ROUTE_HOLDS(s, attempt);
}

// Regenerate, Vary and Revise with AI on a selection that itself isn't marked.
void TestPrivateRoutes::r6_region() {
    Studio s;
    QVERIFY(s.open() && s.connectClaude());
    auto* actions = s.w->findChild<ContextAiActions*>("contextAiActions");
    QVERIFY(actions && actions->providerAvailable());
    for (const auto kind : {orch::ContextActionKind::Vary, orch::ContextActionKind::Regenerate, orch::ContextActionKind::Revise}) {
        const auto attempt = [&]() -> QString {
            const auto& c = s.w->document()->comp();
            std::vector<StableId> bass;
            for (const auto& n : c.tracks[1].notes)
                if (n.start < c.timeMap.barToTick(2)) bass.push_back(n.id);
            s.w->studioShell()->selection().clearNotes();
            if (!s.w->studioShell()->selection().setNotes(bass)) return "no selection";
            ContextActionDialog* dialog =
                actions->openAction(s.w->studioShell()->layeredRoll(), kind, orch::ContextTargetKind::Selection);
            if (!dialog) return "no dialog";
            dialog->routeBox()->setCurrentIndex(1);
            dialog->wordsBox()->setPlainText(QStringLiteral("a busier bass"));
            const bool offered = dialog->createButton()->isEnabled();
            if (offered) dialog->createCandidates();
            const QString said = dialog->statusText() + dialog->previewText();
            dialog->close();
            return said;
        };
        ROUTE_HOLDS(s, attempt);
    }
}

// The roles of the Composer session with "use the connected AI".
void TestPrivateRoutes::r7_window() {
    Studio s;
    QVERIFY(s.open() && s.connectClaude());
    ComposerSessionPanel* panel = s.w->composerSession();
    QVERIFY(panel);
    panel->providerCheck()->setChecked(true);
    panel->durationBox()->setValue(30);
    panel->service()->setReplacePrompter([](int) { return true; });
    const auto attempt = [&]() -> QString {
        const bool started = panel->startFromBrief();
        const QString said = panel->statusText();
        (void)QTest::qWaitFor([&] { return !panel->isRunning(); }, 60000);
        return started ? QString() : said;
    };
    ROUTE_HOLDS(s, attempt);
}

// "New song with AI" starts from nothing: it isn't refused while a marked song is open, and it sends what the person types there,
// nothing of the open song: no name, no title and not the brief that is stored in it.
void TestPrivateRoutes::new_song_window() {
    Studio s;
    QVERIFY(s.open() && s.connectClaude());
    s.conn->setVerbApiConsentRunner([](const ai::apiroute::Preview&, const QString&) { return true; });
    s.setLimits();
    const QString route = s.conn->buildVerbApiRoute();
    QVERIFY2(route.isEmpty(), qPrintable(route));
    for (const auto& state : states()) {
        QVERIFY(s.put(state));
        composer::SongBrief brief;
        brief.prompt = "Regenschirm waltz for the open song";
        BriefPanel(s.w->document()).setBrief(brief);
        QVERIFY(s.w->document()->flushAutosave());
        QCOMPARE(BriefPanel(s.w->document()).brief().prompt, brief.prompt);
        const int calls = s.receiver->calls();
        AiNewSongWindow window(s.w->document(), [folder = s.d.filePath("songs")] { return folder; });
        AiVerbPanel* panel = window.panel();
        window.prepareCreate(QStringLiteral("a funk song at 100 BPM"));
        QVERIFY2(!panel->outboundText().isEmpty(), qPrintable(QString::fromUtf8(state.name) + ": " + panel->statusText()));
        panel->confirmSend();
        QVERIFY(QTest::qWaitFor([&] { return !panel->busy(); }, 20000));
        QVERIFY2(s.receiver->calls() > calls, qPrintable(QString::fromUtf8(state.name) + ": " + panel->statusText()));
        const std::string sent = s.receiver->text();
        QVERIFY(sent.find("a funk song at 100 BPM") != std::string::npos);
        QVERIFY2(pc::foundIn(sent).empty(), state.name);
        for (const std::string& own : {brief.prompt, std::string("Regenschirm"), state.song.title})
            QVERIFY2(sent.find(own) == std::string::npos, (std::string(state.name) + ": " + own).c_str());
        window.close();
    }
}

// The open song has no mark, but the person's words hold the text of a song that has one: refused with the reason, and nothing is
// asked, recorded or sent. The same words without that text reach the stand-in (r1 to r6).
void TestPrivateRoutes::pasted_text() {
    Studio s;
    QVERIFY(s.open() && s.connectClaude());
    s.conn->setVerbApiConsentRunner([&s](const ai::apiroute::Preview&, const QString&) {
        ++s.questions;
        return true;
    });
    s.setLimits();
    const QString route = s.conn->buildVerbApiRoute();
    QVERIFY2(route.isEmpty(), qPrintable(route));
    QVERIFY(s.set(pc::song()));
    const QString pasted = "a song like this one:\n" + QString::fromStdString(withPrivateLine("MGL 1\ntitle \"Yard\"\n"));
    const std::size_t booked = s.booked();
    const auto held = [&](const char* where, const QString& said) {
        QTest::qWait(100);
        const bool ok = s.receiver->calls() == 0 && s.questions == 0 && s.booked() == booked && said.contains("midigenesis-private");
        if (!ok) qWarning("%s: calls %d, questions %d, said: %s", where, s.receiver->calls(), s.questions, qPrintable(said));
        return ok;
    };
    for (const auto verb : {ai::verbs::Verb::Ask, ai::verbs::Verb::Create}) {
        AiVerbPanel panel(s.song(), "main");
        panel.setTransport(currentVerbTransport());
        panel.setVerb(verb);
        panel.setSentence(pasted);
        QVERIFY(!panel.prepare());
        QVERIFY(held(ai::verbs::verbName(verb), panel.statusText() + panel.questionText()));
    }
    s.w->statusBar()->clearMessage();
    QCOMPARE(s.w->composeWithProvider(pasted, 7, QStringLiteral("Calm")), -1);
    QVERIFY(held("Generate", s.w->statusBar()->currentMessage()));

    AiSongFlow* flow = s.w->studioShell()->aiSongFlow();
    QVERIFY(flow);
    flow->setBriefSource([&] {
        composer::SongBrief b;
        b.prompt = pasted.toStdString();
        return b;
    });
    QVERIFY(!flow->askForPlan());
    QVERIFY(held("Compose with AI", flow->statusText()));

    auto* actions = s.w->findChild<ContextAiActions*>("contextAiActions");
    QVERIFY(actions && actions->providerAvailable());
    const auto& c = s.w->document()->comp();
    std::vector<StableId> bass;
    for (const auto& n : c.tracks[1].notes)
        if (n.start < c.timeMap.barToTick(2)) bass.push_back(n.id);
    QVERIFY(s.w->studioShell()->selection().setNotes(bass));
    ContextActionDialog* dialog =
        actions->openAction(s.w->studioShell()->layeredRoll(), orch::ContextActionKind::Vary, orch::ContextTargetKind::Selection);
    QVERIFY(dialog);
    dialog->routeBox()->setCurrentIndex(1);
    dialog->wordsBox()->setPlainText(pasted);
    if (dialog->createButton()->isEnabled()) dialog->createCandidates();
    const QString said = dialog->statusText() + dialog->previewText();
    dialog->close();
    QVERIFY(held("Vary", said));
}

// MG-4340, no AI: every export of a marked song tells that the file holds private parts; a MIDI file over it needs an answer.
// MG-4340: a copy of private music is private too, and the window says so.
void TestPrivateRoutes::copied_window() {
    Studio s;
    QVERIFY(s.open());
    const auto said = [&] { return s.w->statusBar()->currentMessage(); };
    const auto doubled = [&](std::size_t from) {
        Composition c = s.w->document()->comp();
        Track copy = c.tracks[from];
        copy.id = c.allocateId();
        copy.name = "Double";
        for (auto& n : copy.notes) n.id = c.allocateId();
        c.tracks.push_back(std::move(copy));
        return c;
    };
    Composition start = pc::song();
    QVERIFY(setPrivateMarks(start, {pc::trackMark(start, 2, "pm1")}).ok());
    QVERIFY(s.set(start));
    s.w->statusBar()->clearMessage();
    QVERIFY(s.set(doubled(0)));  // a copy of open music: nothing to say
    QTest::qWait(50);
    QVERIFY2(!said().contains(QStringLiteral("Private as well now")), qPrintable(said()));
    QVERIFY(s.set(doubled(2)));
    QVERIFY(QTest::qWaitFor([&] { return said().contains(QStringLiteral("Private as well now: track 'Double'")); }, 3000));
}

// What leaves a closed copy stays closed: a recovery copy, copied notes and the plan text. Its own song has no mark at all.
void TestPrivateRoutes::closed_copy_window() {
    QTemporaryDir d;
    Studio s;
    QVERIFY(s.open() && s.set(chartSong()));
    StudioDocument* doc = s.w->document();
    QVERIFY(doc->workspaceService() && !doc->presentPrivateMarks().any());
    const auto recovered = [&](const char* name) {
        QString path;
        if (!QDir().mkpath(d.filePath(name)) || !doc->saveRecoveryCopy(d.filePath(name), &path).ok()) return PrivateMarks{PrivateState::Unsettled, {}};
        const auto song = loadProject(path.toStdString());
        return song.ok() ? privateMarksOf(song.value()) : PrivateMarks{PrivateState::Unsettled, {}};
    };
    QCOMPARE(recovered("open").state, PrivateState::None);
    auto* roll = s.w->findChild<LayeredRollWidget*>();
    QVERIFY(roll);
    roll->adoptSelection({doc->comp().tracks[0].notes[0].id});
    QVERIFY(roll->copySelection() && !roll->clipboard().isPrivate && !roll->clipboard().fromClosedSong);
    QVERIFY(pc::closeAsRestoredCopy(doc->workspaceService()->store()));
    QVERIFY(doc->presentPrivateMarks().uncheckedCopy && !hasPrivateMarks(doc->comp()));
    QCOMPARE(recovered("closed").state, PrivateState::Unreadable);
    QVERIFY(roll->copySelection() && !roll->clipboard().isPrivate && roll->clipboard().fromClosedSong);
    const auto notes = [&] {
        std::size_t n = 0;
        for (const auto& t : doc->comp().tracks) n += t.notes.size();
        return n;
    };
    const auto before = notes();
    QVERIFY2(roll->pasteAtBar(roll->nextPasteBar()), qPrintable(roll->statusText()));
    QVERIFY(notes() > before && !hasPrivateMarks(doc->comp()));  // within the closed song itself: no new mark
    const auto plan = doc->planStatus().planText;
    QVERIFY(plan.isEmpty() || isPrivateText(plan.toStdString()));
    // Another song: the same notes are marked where they are pasted. A document holds one song for its life (doc.ws.attached), so the
    // roll is told that it now shows another song, as the window tells it when a song is opened (another song number, no marks).
    roll->setPresentPrivateMarks([] { return PrivateMarks{}; }, [] { return std::uint64_t{987654321}; });
    const auto there = notes();
    QVERIFY2(roll->pasteAtBar(4), qPrintable(roll->statusText()));
    QVERIFY(notes() > there);
    QCOMPARE(int(privateMarksOf(doc->comp()).state), int(PrivateState::Some));
}

// A song with a damaged history record: named, its files are closed too, "Settle" doesn't say that it is settled, and one press opens it.
void TestPrivateRoutes::damaged_history_window() {
    QTemporaryDir d;
    StudioDocument doc;
    const QString folder = d.filePath("song.mgworkspace");
    QVERIFY(doc.attachWorkspace(folder).ok());
    doc.setComposition(pc::song(), "work");
    QVERIFY(!doc.presentPrivateMarks().any());
    const std::string database = QDir(folder).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toStdString();
    QVERIFY(pc::damageHistory(database));
    const QString record = pc::damagedRecord(database);
    QVERIFY(doc.presentPrivateMarks().damagedHistory);
    const auto written = [&](const char* name) {
        QString path;
        if (!QDir().mkpath(d.filePath(name)) || !doc.saveRecoveryCopy(d.filePath(name), &path).ok()) return PrivateState::Unsettled;
        const auto song = loadProject(path.toStdString());
        return song.ok() ? privateMarksOf(song.value()).state : PrivateState::Unsettled;
    };
    QCOMPARE(int(written("closed")), int(PrivateState::Unreadable));  // the written file carries the closing

    PrivateMarksDialog parts(&doc, 0, 0, 0);
    const auto line = [&] {
        QStringList all;
        for (const auto* label : parts.findChildren<QLabel*>()) all << label->text();
        return all.join(QLatin1Char('\n'));
    };
    QVERIFY(parts.stateLabel()->text().contains(pc::kDamagedWords) && !parts.openCopyButton()->isHidden());
    parts.settleButton()->click();
    QVERIFY2(!line().contains("Settled") && line().contains("still closed to AI"), qPrintable(line()));
    QVERIFY(!parts.openCopyButton()->isHidden());
    parts.openCopyButton()->click();
    QVERIFY2(line().contains("Opened, but this song has private marks"), qPrintable(line()));
    QCOMPARE(int(doc.presentPrivateMarks().state), int(PrivateState::Whole));
    ws::PrivateMarksChange change;
    change.remove = {doc.presentPrivateMarks().marks.at(0).id};
    QVERIFY(doc.changePrivateMarks(change) && !doc.presentPrivateMarks().any());
    QCOMPARE(int(written("open")), int(PrivateState::None));
    QCOMPARE(pc::damagedRecord(database), record);
    QVERIFY(doc.shutdown().ok());
}

// SC-009: the question before a send, on a stored song of 10,000 notes with three branches.
void TestPrivateRoutes::speed() {
    Studio s;
    QVERIFY(s.open());
    Composition c = pc::song();
    auto& notes = c.tracks[0].notes;
    const std::vector<Note> pattern = notes;
    for (std::size_t k = 0; notes.size() < 10000; ++k) {
        Note n = pattern[k % pattern.size()];
        n.id = c.allocateId();
        n.pitch = 24 + int(k / pattern.size()) % 80;
        notes.push_back(n);
    }
    QVERIFY(s.set(c));
    QVERIFY(s.song().createBranch("Second", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    QVERIFY(s.song().createBranch("Third", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    const auto content = ai::SongContent::of(s.w->document()->comp(), s.w->document()->privateMarksSource());
    std::vector<qint64> times;
    for (int k = 0; k < 21; ++k) {
        QElapsedTimer clock;
        clock.start();
        QVERIFY(!ai::privateRefusal(content));
        times.push_back(clock.nsecsElapsed());
    }
    std::sort(times.begin(), times.end());
    const double ms = double(times[times.size() / 2]) / 1e6;
    qInfo("private marks: the question before a send took %.2f ms (median of 21) with %d notes", ms, int(notes.size()));
    QVERIFY2(ms <= 50.0, "the question before a send takes longer than 50 ms");
}

void TestPrivateRoutes::files_window() {
    Studio s;
    QVERIFY(s.open());
    const auto said = [&] { return s.w->statusBar()->currentMessage(); };
    const auto exports = [&](const QString& name) {
        QStringList out;
        if (s.w->exportProductionMidiTo(s.d.path(), name).ok()) out << said();
        if (s.w->exportPlannedMidiTo(s.d.filePath(name + ".mid"), false).ok()) out << said();
        if (s.w->exportBundleTo(s.d.path(), name + " bundle").ok()) out << said();
        out << s.w->exportArchive(s.d.filePath(name + ".mgarchive"));
        return out;
    };
    QVERIFY(s.set(pc::song()));
    const auto open = exports(QStringLiteral("open"));
    QCOMPARE(open.size(), 4);
    // The test folder's own path is left out: on macOS it is /private/var/folders/..., which says nothing about the song's marks.
    const auto withoutFolder = [&](QString line) {
        const QString canonical = QFileInfo(s.d.path()).canonicalFilePath();
        for (const QString& folder : {canonical, QDir::toNativeSeparators(canonical), s.d.path(), QDir::toNativeSeparators(s.d.path())})
            if (!folder.isEmpty()) line.replace(folder, QStringLiteral("<folder>"));
        return line;
    };
    for (const auto& line : open) QVERIFY2(!withoutFolder(line).contains("private"), qPrintable(line));
    const std::string early = s.song().snapshot("main")->revision.id.str();
    QVERIFY(s.set(pc::withParts()));
    // The recovery copy of a branch from before the marks has them too.
    QVERIFY(s.song().createBranch("Early", ws::BranchKind::Alternative, early, ws::Actor::user()).ok());
    QVERIFY(s.w->document()->switchBranch(QStringLiteral("Early")));
    QVERIFY(hasPrivateMarks(s.w->document()->comp()));  // the new branch took them (amendment 001, point 2)
    QString copy;
    QVERIFY(QDir(s.d.path()).mkpath(QStringLiteral("rescue")));
    QVERIFY(s.w->document()->saveRecoveryCopy(s.d.filePath("rescue"), &copy).ok());
    const auto rescued = loadProject(copy.toStdString());
    QVERIFY(rescued.ok() && privateMarksOf(rescued.value()).marks.size() == 3);
    QVERIFY(s.w->document()->switchBranch(QStringLiteral("main")));
    const auto closed = exports(QStringLiteral("closed"));
    QCOMPARE(closed.size(), 4);
    for (const auto& line : closed) QVERIFY2(line.contains("marked private"), qPrintable(line));

    // MG-4303 AC-1: the archive, opened as a song of its own, and a backup hold every mark of the song.
    const PrivateMarks present = s.w->document()->presentPrivateMarks();
    QCOMPARE(present.marks.size(), std::size_t(3));
    const auto marksIn = [](const std::string& database) {
        auto copy = ws::openBackupCopy(database, ws::sqliteStoreOpener());
        if (!copy.ok()) return PrivateMarks{};
        auto song = ws::WorkspaceService::open(*copy->store);
        return song.ok() ? song->presentPrivateMarks().marks : PrivateMarks{};
    };
    const std::string again = s.d.filePath("again").toStdString();
    const auto imported = ws::importArchiveAsNewWorkspace(s.d.filePath("closed.mgarchive").toStdString(), again, ws::kDatabaseFileName, ws::sqliteStoreOpener());
    QVERIFY2(imported.ok(), imported.ok() ? "" : imported.error().message.c_str());
    QVERIFY(ws::takeMarksOfOriginal(again + "/" + ws::kDatabaseFileName, s.d.filePath("closed.mgarchive").toStdString(), &s.song().store(), ws::sqliteStoreOpener()).ok());
    QVERIFY(marksIn(again + "/" + ws::kDatabaseFileName).marks == present.marks);
    const auto backup = s.w->document()->backupNow(ws::BackupReason::Named, QStringLiteral("marked"));
    QVERIFY2(backup.ok(), backup.ok() ? "" : backup.error().message.c_str());
    QVERIFY(marksIn(backup->directory + "/" + ws::kBackupDatabaseFile).marks == present.marks);

    const QString file = s.d.filePath("open.mid");
    const QString before = s.w->document()->revisionToken();
    const int asked = s.questions;
    const auto cancelled = s.w->importMidiFile(file);  // the question is closed without an answer
    QVERIFY(!cancelled.ok());
    QCOMPARE(cancelled.error().code, std::string("import.cancelled"));
    QCOMPARE(s.questions, asked + 1);
    QCOMPARE(s.w->document()->revisionToken(), before);
    s.watch.stop();
    QTimer yes;
    QObject::connect(&yes, &QTimer::timeout, &yes, [] {
        if (auto* modal = QApplication::activeModalWidget())
            if (auto* b = modal->findChild<QPushButton*>("importPrivateButton")) b->click();
    });
    yes.start(20);
    QVERIFY(s.w->importMidiFile(file).ok());
    yes.stop();
    const auto marks = s.w->document()->presentPrivateMarks();
    for (const auto& t : s.w->document()->comp().tracks) QVERIFY(isPrivatePlace(marks, t.id, 0, 1));
}

// FR-012: a backup and an archive from before the mark take the marks of their song, open or beside the backup. FR-010: a mark on a
// song without a song folder is in the recovery copy at once.
void TestPrivateRoutes::older_copies_window() {
    QTemporaryDir d;
    const QString folder = d.filePath("song.mgworkspace"), archive = d.filePath("early.mgarchive");
    const auto marksIn = [&](const QString& name) {
        StudioDocument copy;
        return copy.attachWorkspace(d.filePath(name)).ok() ? copy.presentPrivateMarks() : PrivateMarks{};
    };
    const auto databaseOf = [&](const QString& name) { return QDir(d.filePath(name)).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toStdString(); };
    MainWindow::Options options;
    options.autosaveMs = 3600000;  // the timer writes nothing in this test
    options.journalPath = d.filePath("recovery.mgj");
    options.settingsFile = d.filePath("settings.ini");
    options.libraryPath = d.filePath("library.sqlite");
    options.extensionDir = d.filePath("extensions");
    options.audioDevice = false;
    options.shell = QStringLiteral("studio2");
    options.credentialStore = std::make_shared<MemoryStore>();
    ws::PrivateMarksChange change;
    change.add = pc::trackMark(pc::song(), 2, "");
    const StableId marked = pc::song().tracks[2].id;
    QString backup, why;
    {
        MainWindow w(options);
        QVERIFY(w.document()->attachWorkspace(folder).ok());
        w.document()->setComposition(pc::song(), "work");
        ws::BackupRequest early;
        early.root = QDir(folder).filePath("backups").toStdString();
        const auto made = ws::createBackup(w.document()->workspaceService()->store(), early, ws::sqliteStoreOpener());
        QVERIFY2(made.ok(), made.ok() ? "" : made.error().message.c_str());
        backup = QString::fromStdString(made->directory);
        QVERIFY(w.exportArchive(archive).startsWith("Exported"));
        QVERIFY(w.restoreBackup(backup, d.filePath("unmarked")).startsWith("Restored "));
        QVERIFY(!marksIn("unmarked").any());
        QVERIFY2(w.document()->changePrivateMarks(change, &why), qPrintable(why));
        QVERIFY(w.restoreBackup(backup, d.filePath("restored")).startsWith("Restored "));
        QVERIFY(trackHasPrivatePart(marksIn("restored"), marked));
        QVERIFY(w.importArchive(archive, d.filePath("imported")).startsWith("Imported"));
        QVERIFY(trackHasPrivatePart(marksIn("imported"), marked));
    }
    // Nobody has the song open: it is found beside its backup.
    QVERIFY(ws::restoreCopyAsNewWorkspace(backup.toStdString(), d.filePath("alone").toStdString(), ws::kDatabaseFileName, ws::sqliteStoreOpener()).ok());
    QVERIFY(marksIn("alone").uncheckedCopy);  // closed until the next step
    QVERIFY(ws::takeMarksOfOriginal(databaseOf("alone"), backup.toStdString(), nullptr, ws::sqliteStoreOpener()).ok());
    QVERIFY(trackHasPrivatePart(marksIn("alone"), marked));
    // The original is nowhere: the copy stays closed, the message says why, and one press opens it, also for the next time.
    MainWindow w(options);
    QVERIFY(QDir(d.path()).mkpath("away/a/b/c"));
    const QString away = d.filePath("away/a/b/c/early.mgarchive");
    QVERIFY(QFile::copy(archive, away));
    const QString said = w.importArchive(away, d.filePath("lonely"));
    QVERIFY2(said.startsWith("Imported") && said.contains(ws::kOriginalNotFound) && said.contains(ws::kOpenCopyInWindow), qPrintable(said));
    QVERIFY(marksIn("lonely").uncheckedCopy);
    {
        StudioDocument lonely;
        QVERIFY(lonely.attachWorkspace(d.filePath("lonely")).ok());
        PrivateMarksDialog parts(&lonely, 0, 0, 0);
        QVERIFY(parts.stateLabel()->text().contains(pc::kClosedCopyWords) && !parts.openCopyButton()->isHidden());
        parts.openCopyButton()->click();
        QVERIFY2(!lonely.presentPrivateMarks().any() && parts.openCopyButton()->isHidden(), qPrintable(parts.stateLabel()->text()));
    }
    QVERIFY(!marksIn("lonely").any());
    // A song without a song folder.
    w.document()->setComposition(pc::song(), "work");
    QVERIFY2(w.document()->changePrivateMarks(change, &why), qPrintable(why));
    const auto look = StudioDocument::lookAtRecovery(w.document()->journalPath());
    QVERIFY(look.kind == StudioDocument::RecoveryLook::Kind::Song);
    QVERIFY(trackHasPrivatePart(privateMarksOf(*look.song), marked));
}

// After a crash: the export of the recovery question, and the copy of edits that could not be saved. Both are made from music
// without marks, while another branch of the song has them. First a song file without a song folder: its mark stays through an
// edit that knows nothing of it, undo over the setting of the mark, redo, the recovery copy, and save and open.
void TestPrivateRoutes::rescued_window() {
    QTemporaryDir d;
    {
        const Composition song = pc::song();
        StudioDocument plain;
        QVERIFY(plain.setJournalPath(d.filePath("plain.mgj")));
        QVERIFY(plain.setComposition(song, "work"));
        ws::PrivateMarksChange add;
        add.add = pc::trackMark(song, 2, "");
        QString why;
        QVERIFY2(plain.changePrivateMarks(add, &why), qPrintable(why));
        const auto marks = privateMarksOf(plain.comp()).marks;
        QCOMPARE(marks.size(), std::size_t(1));
        Composition edited = song;
        edited.tracks[0].notes[0].pitch += 1;
        QVERIFY(plain.setComposition(edited, "edit"));
        QVERIFY(privateMarksOf(plain.comp()).marks == marks);
        for (int i = 0; i < 2; ++i) {  // the edit, then the setting of the mark: the notes go back, the mark stays
            plain.undo();
            QCOMPARE(plain.comp().tracks[0].notes[0].pitch, song.tracks[0].notes[0].pitch);
            QVERIFY(privateMarksOf(plain.comp()).marks == marks);
        }
        plain.redo();
        plain.redo();
        QCOMPARE(plain.comp().tracks[0].notes[0].pitch, edited.tracks[0].notes[0].pitch);
        QVERIFY(privateMarksOf(plain.comp()).marks == marks);
        QVERIFY(plain.autosave().ok());
        const auto found = StudioDocument::lookAtRecovery(plain.journalPath());
        QVERIFY(found.song && privateMarksOf(*found.song).marks == marks);
        QVERIFY(plain.save(d.filePath("plain.mgproj")).ok());
        StudioDocument next;
        QVERIFY(next.load(d.filePath("plain.mgproj")).ok());
        QVERIFY(next.presentPrivateMarks().marks == marks);
    }
    const QString folder = d.filePath("song.mgworkspace"), exported = d.filePath("export.mgproj");
    ws::KeptEdit edit;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(folder).ok());
        doc.setComposition(pc::song(), "work");
        QVERIFY(doc.workspaceService()->createBranch("Marked", ws::BranchKind::Alternative, doc.workspaceService()->snapshot("main")->revision.id.str(),
                                                     ws::Actor::user()).ok());
        QVERIFY(doc.switchBranch(QStringLiteral("Marked")));
        doc.setComposition(pc::withParts(), "marked");
        QVERIFY(doc.switchBranch(QStringLiteral("main")));
        QVERIFY(!hasPrivateMarks(doc.comp()) && doc.presentPrivateMarks().any());
        const auto head = doc.workspaceService()->snapshot("main");
        QVERIFY(head.ok());
        edit.created = ws::utcNow();
        edit.workspace = head->workspace.str();
        edit.branch = head->branch.id.str();
        edit.baseRevision = head->revision.id.str();
        edit.steps = {"Move note"};
        edit.song = doc.comp();
        edit.song.title = "Moved";
        QVERIFY(ws::writeKeptEdit(folder.toStdString(), edit).ok());
    }  // no shutdown: the program was stopped
    {
        StudioDocument doc;
        doc.setRecoveryDecider([&](const ws::RecoveryScan&) { return StudioDocument::RecoveryChoice{ws::RecoveryAction::Export, exported}; });
        QVERIFY(doc.attachWorkspace(folder).ok());
        QVERIFY2(doc.recoveryExportFailure().isEmpty(), qPrintable(doc.recoveryExportFailure()));
    }
    const auto first = loadProject(exported.toStdString());
    QVERIFY(first.ok());
    QCOMPARE(privateMarksOf(first.value()).marks.size(), std::size_t(3));
    StudioDocument doc;
    doc.setRecoveryDecider([](const ws::RecoveryScan&) { return StudioDocument::RecoveryChoice{ws::RecoveryAction::Recover, {}}; });
    QVERIFY(doc.attachWorkspace(folder).ok());
    QCOMPARE(doc.keptEdits().size(), 1);
    QString copy;
    QVERIFY(QDir(d.path()).mkpath(QStringLiteral("rescue")));
    QVERIFY(doc.saveKeptEditCopy(doc.keptEdits().first().id, d.filePath("rescue"), &copy).ok());
    const auto second = loadProject(copy.toStdString());
    QVERIFY(second.ok());
    QCOMPARE(QString::fromStdString(second->title), QStringLiteral("Moved"));
    QCOMPARE(privateMarksOf(second.value()).marks.size(), std::size_t(3));
    // Marks on another branch that can't be read: the file of the shown version is closed too, not written as if nothing were private.
    QVERIFY(doc.switchBranch(QStringLiteral("Marked")));
    doc.setComposition(pc::unreadable(), "damaged marks");
    QVERIFY(doc.switchBranch(QStringLiteral("main")));
    QVERIFY(!hasPrivateMarks(doc.comp()) && doc.presentPrivateMarks().state == PrivateState::Unreadable);
    QVERIFY(doc.saveRecoveryCopy(d.filePath("rescue"), &copy).ok());
    const auto third = loadProject(copy.toStdString());
    QVERIFY(third.ok());
    QCOMPARE(int(privateMarksOf(third.value()).state), int(PrivateState::Unreadable));
    QVERIFY(doc.shutdown().ok());
}

MG_QTEST_MAIN(test_private_routes, TestPrivateRoutes)
#include "test_private_routes.moc"
