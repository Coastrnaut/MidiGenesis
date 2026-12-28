// MG-4866: what the four AI windows and the composer session answer is announced to a screen reader, once, and only failures,
// refusals and limits interrupt. Alt+R never approves, releases, starts, resumes or repeats. The announcement events that the
// studio raises are counted; no screen reader runs. Stand-ins and temporary folders only: no provider, key store or personal file.
#include "mg_test_main.h"
#include <QComboBox>
#include <QAccessible>
#include <QApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QtGui/private/qguiapplication_p.h>
#include <QtTest>
#include <qpa/qplatformaccessibility.h>
#include <qpa/qplatformintegration.h>
#include <qpa/qwindowsysteminterface.h>

#include <atomic>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <vector>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_alerts.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "ai_verb_transport.h"
#include "brief_editor.h"
#include "claude_cli_test_util.h"
#include "cli_send_preview.h"
#include "composer_session.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "document.h"
#include "factory_ask_view.h"
#include "mainwindow.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/ai/factory_ask.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;
namespace fac = mg::ai::factory;
namespace fs = std::filesystem;

namespace {
struct Said {
    QString text;
    bool interrupts = false;
    QObject* from = nullptr;
};
std::vector<Said>* g_said = nullptr;
void record(QAccessibleEvent* e) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    if (!g_said || e->type() != QAccessible::Announcement) return;
    auto* a = static_cast<QAccessibleAnnouncementEvent*>(e);
    g_said->push_back({a->message(), a->politeness() == QAccessible::AnnouncementPoliteness::Assertive, e->object()});
#else
    Q_UNUSED(e);
#endif
}
// Everything announced while it lives.
class Listener {
public:
    Listener() { g_said = &said; }
    ~Listener() { g_said = nullptr; }
    Listener(const Listener&) = delete;
    Listener& operator=(const Listener&) = delete;
    QString all() const {
        QStringList out;
        for (const Said& s : said) out << (s.interrupts ? QStringLiteral("! ") : QStringLiteral("- ")) + s.text;
        return out.join(QStringLiteral(" | "));
    }
    std::vector<Said> said;
};
#define SAID_ONCE(listener, words, now)                                                               \
    do {                                                                                               \
        QVERIFY2((listener).said.size() == 1, qPrintable(QStringLiteral("said: ") + (listener).all())); \
        QCOMPARE((listener).said[0].text, words);                                                      \
        QCOMPARE((listener).said[0].interrupts, now);                                                  \
    } while (0)

std::string fixture(const std::string& rel) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/" + rel, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

// Answers every send with one prepared result.
class Prepared : public VerbTransport {
public:
    explicit Prepared(VerbSendResult r) : r_(std::move(r)) {}
    QString label() const override { return QStringLiteral("Prepared answer (mock)"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest&) override {
        ++calls;
        return r_;
    }
    void cancel() override {}
    std::atomic<int> calls{0};

private:
    VerbSendResult r_;
};
VerbSendResult result(const QString& which, const char* answerFile) {
    VerbSendResult r;
    r.callRecordId = "call-1";
    if (which == QStringLiteral("answer")) {
        r.ok = true;
        r.reply = fixture(answerFile);
    } else if (which == QStringLiteral("failure")) {
        r.failureCode = "test.failed";
        r.failureText = "the stand-in fails";
    } else if (which == QStringLiteral("cost limit")) {
        r.failureCode = "journal.over_pot";
        r.failureText = "pot 'studio' has no room for 60000 micro-USD";
    } else {
        r.cancelled = true;  // the person's Stop
        if (which == QStringLiteral("stopped, answer not saved")) {
            r.reply = "half an answer";
            r.unusedReply = true;
        }
        if (which == QStringLiteral("setting")) {
            r.failureCode = "route.cli.stopped_by_settings";
            r.failureText = "Offline was chosen";
        }
    }
    return r;
}
}  // namespace

class TestAiResultsAnnounced : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QPlatformIntegration* integration = QGuiApplicationPrivate::platformIntegration();
        QPlatformAccessibility* platform = integration ? integration->accessibility() : nullptr;
        QVERIFY(platform);
        platform->setActive(true);
        QVERIFY2(QAccessible::isActive(), "the platform accessibility could not be activated");
        QAccessible::installUpdateHandler(record);
    }
    void init() {
#if QT_VERSION < QT_VERSION_CHECK(6, 8, 0)
        if (qstrcmp(QTest::currentTestFunction(), "altRNeverSpends") != 0) QSKIP("this Qt has no announcement event");
#endif
    }
    void cleanupTestCase() { QAccessible::installUpdateHandler(nullptr); }
    void aiPanel_data() {
        results();
        QTest::newRow("cost limit") << true;
        QTest::newRow("stopped, answer not saved") << true;
    }
    void aiPanel();
    void aiPanelSendDidNothing();
    void aiPanelCannotApply();
    void briefPart_data() {
        results();
        QTest::newRow("cost limit") << true;
    }
    void briefPart();
    void briefPartSendDidNothing();
    void briefPartOffline();
    void batchWindow();
    void batchWindowThatCannotStart();
    void batchPilotWithoutSongs();
    void batchStopAfterThePilot();
    void batchWindowOutOfSight();
    void anotherProgramInFront();
    void sendWindowRefuses();
    void sendWindowLastCheckRefuses();
    void sendWindowKeepsEscape();
    void failedAction_data() {
        QTest::addColumn<QString>("code");
        QTest::newRow("failure") << QStringLiteral("test.stand_in");
        QTest::newRow("cost limit") << QStringLiteral("journal.over_pot");
    }
    void failedAction();
    void storedAction();
    void partlyRefusedAction();
    void composerRefusal();
    void composerRefusalBeforeOtherWords();
    void altRNeverSpends();

private:
    static void results() {
        QTest::addColumn<bool>("interrupts");
        QTest::newRow("answer") << false;
        QTest::newRow("failure") << true;
        QTest::newRow("stopped by the person") << false;
        QTest::newRow("setting") << true;
    }
    static QString which() { return QString::fromLatin1(QTest::currentDataTag()); }
};

void TestAiResultsAnnounced::aiPanel() {
    QFETCH(bool, interrupts);
    ws::MemoryWorkspaceStore store;
    auto song = ws::WorkspaceService::create(store, "said").take();
    QVERIFY(ws::chartproj::importChart(song, "main", fixture("ai_verbs/industrial-small.mgchart"), chart::Dialect::Industrial, "test", ws::Actor::user()).ok());
    AiVerbPanel panel(song, "main");
    auto t = std::make_shared<Prepared>(result(which(), "ai_verbs/replies/ask_answer.txt"));
    panel.setTransport(t);
    panel.setVerb(ai::verbs::Verb::Ask);
    ai::verbs::VerbScope scope;
    scope.occurrenceId = "s2";
    panel.setSelection(scope);
    panel.setSentence(QStringLiteral("why is the chorus weak?"));
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    QVERIFY2(panel.prepare(), qPrintable(panel.statusText()));
    panel.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&panel));
    auto* focus = panel.findChild<QWidget*>(QStringLiteral("aiVerbOccurrence"));  // not the list of verbs, which is off during a send
    QVERIFY(focus);
    focus->setFocus();
    QCOMPARE(QApplication::focusWidget(), focus);
    Listener heard;
    QVERIFY(panel.confirmSend());
    QVERIFY(QTest::qWaitFor([&] { return !panel.busy(); }, 10000));
    QCOMPARE(t->calls.load(), 1);
    SAID_ONCE(heard, panel.statusText(), interrupts);
    QCOMPARE(QApplication::focusWidget(), focus);
    if (which() == QStringLiteral("cost limit"))
        QCOMPARE(panel.statusText(), QStringLiteral("Nothing was sent (journal.over_pot): your cost limit has no room for this request. Raise the "
                                                    "limit in the Models panel, then press Prepare. The song is unchanged."));
}

// A paid answer that can't be applied: the person hears why.
void TestAiResultsAnnounced::aiPanelCannotApply() {
    ws::MemoryWorkspaceStore store;
    auto song = ws::WorkspaceService::create(store, "said").take();
    AiVerbPanel panel(song, "main");
    panel.setTransport(std::make_shared<Prepared>(result(QStringLiteral("answer"), "ai_verbs/replies/create_valid.txt")));
    panel.setVerb(ai::verbs::Verb::Create);
    panel.setSentence(QStringLiteral("an industrial metal song at 140 BPM with a half-time bridge"));
    panel.show();
    QVERIFY2(panel.prepare(), qPrintable(panel.statusText()));
    QVERIFY(panel.confirmSend());
    QVERIFY(QTest::qWaitFor([&] { return !panel.busy(); }, 10000));
    QVERIFY2(panel.preview()->applyEnabled(), qPrintable(panel.statusText()));
    {
        panel.setBeforeWrite([] { return QStringLiteral("The song could not be saved."); });
        Listener heard;
        QVERIFY(!panel.applyResult());
        SAID_ONCE(heard, panel.statusText(), true);
    }
    panel.setBeforeWrite({});
    auto head = song.snapshot("main").value();
    Composition c = head.envelope.score;
    c.metadata["test.changed"] = "yes";
    QVERIFY(song.commit({"main", head.token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::ManualEdit, "change", "change", {}}, ws::Actor::user()).ok());
    Listener heard;
    QVERIFY(!panel.applyResult());
    QVERIFY2(panel.statusText().startsWith(QStringLiteral("Apply refused (candidate.stale)")), qPrintable(panel.statusText()));
    SAID_ONCE(heard, panel.statusText(), true);
}

// The song changed after the preview: Send sends nothing, and the person hears why.
void TestAiResultsAnnounced::aiPanelSendDidNothing() {
    ws::MemoryWorkspaceStore store;
    auto song = ws::WorkspaceService::create(store, "said").take();
    QVERIFY(ws::chartproj::importChart(song, "main", fixture("ai_verbs/industrial-small.mgchart"), chart::Dialect::Industrial, "test", ws::Actor::user()).ok());
    AiVerbPanel panel(song, "main");
    auto t = std::make_shared<Prepared>(result(QStringLiteral("answer"), "ai_verbs/replies/ask_answer.txt"));
    panel.setTransport(t);
    panel.setVerb(ai::verbs::Verb::Ask);
    ai::verbs::VerbScope scope;
    scope.occurrenceId = "s2";
    panel.setSelection(scope);
    panel.setSentence(QStringLiteral("why is the chorus weak?"));
    QVERIFY2(panel.prepare(), qPrintable(panel.statusText()));
    auto head = song.snapshot("main").value();
    Composition c = head.envelope.score;
    c.metadata["test.changed"] = "yes";
    QVERIFY(song.commit({"main", head.token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::ManualEdit, "change", "change", {}}, ws::Actor::user()).ok());
    Listener heard;
    QVERIFY(!panel.confirmSend());
    QCOMPARE(t->calls.load(), 0);
    SAID_ONCE(heard, panel.statusText(), true);
}

void TestAiResultsAnnounced::briefPart() {
    QFETCH(bool, interrupts);
    ws::MemoryWorkspaceStore store;
    auto song = ws::WorkspaceService::create(store, "said").take();
    ProofEPanel panel(song);
    auto t = std::make_shared<Prepared>(result(which(), "proof_e/brief_industrial.json"));
    panel.setTransport(t);
    panel.setSentence(QStringLiteral("an industrial metal song at 140 BPM in drop D with a half-time bridge"));
    panel.show();
    QVERIFY(panel.prepareAiBrief());
    Listener heard;
    (void)panel.confirmSend();
    QCOMPARE(t->calls.load(), 1);
    SAID_ONCE(heard, panel.statusText(), interrupts);
}

// FR-003: the newest edits can't be stored, then a track is locked after the preview. Each Send does nothing and says why.
void TestAiResultsAnnounced::briefPartSendDidNothing() {
    ws::MemoryWorkspaceStore store;
    auto song = ws::WorkspaceService::create(store, "said").take();
    QVERIFY(ws::chartproj::importChart(song, "main", fixture("ai_verbs/industrial-small.mgchart"), chart::Dialect::Industrial, "test", ws::Actor::user()).ok());
    ProofEPanel panel(song);
    auto t = std::make_shared<Prepared>(result(QStringLiteral("answer"), "proof_e/brief_industrial.json"));
    panel.setTransport(t);
    panel.setSentence(QStringLiteral("an industrial metal song at 140 BPM in drop D with a half-time bridge"));
    panel.show();
    QVERIFY2(panel.prepareAiBrief(), qPrintable(panel.statusText()));
    {
        panel.setBeforeWrite([] { return QStringLiteral("The song could not be saved."); });
        Listener heard;
        QVERIFY(!panel.confirmSend());
        QCOMPARE(panel.statusText(), QStringLiteral("The song could not be saved. Nothing was sent."));
        SAID_ONCE(heard, panel.statusText(), true);
    }
    panel.setBeforeWrite({});
    auto head = song.snapshot("main").value();
    Composition c = head.envelope.score;
    QVERIFY(!c.tracks.empty());
    c.tracks[0].locked = true;
    QVERIFY(song.commit({"main", head.token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::LockChange, "lock", "lock", {}}, ws::Actor::user()).ok());
    Listener heard;
    QVERIFY(!panel.confirmSend());
    QVERIFY2(panel.statusText().startsWith(QStringLiteral("Nothing was sent (proof_e.locked)")), qPrintable(panel.statusText()));
    SAID_ONCE(heard, panel.statusText(), true);
    QCOMPARE(t->calls.load(), 0);
}

// No AI: Write uses the local engines, and says so. Its Apply is refused twice; each time the person hears why.
void TestAiResultsAnnounced::briefPartOffline() {
    ws::MemoryWorkspaceStore store;
    auto song = ws::WorkspaceService::create(store, "said").take();
    ProofEPanel panel(song);
    panel.setTransport(nullptr);
    panel.setSentence(QStringLiteral("an industrial metal song at 140 BPM in drop D with a half-time bridge"));
    panel.show();
    QVERIFY2(panel.localBrief(), qPrintable(panel.statusText()));
    {
        Listener heard;
        QVERIFY2(panel.write(), qPrintable(panel.statusText()));
        QVERIFY(panel.offlineResult());
        SAID_ONCE(heard, panel.statusText(), false);
    }
    {
        panel.setBeforeWrite([] { return QStringLiteral("The song could not be saved."); });
        Listener heard;
        QVERIFY(!panel.apply());
        SAID_ONCE(heard, panel.statusText(), true);
    }
    panel.setBeforeWrite({});
    auto head = song.snapshot("main").value();
    Composition c = head.envelope.score;
    c.metadata["test.changed"] = "yes";
    QVERIFY(song.commit({"main", head.token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::ManualEdit, "change", "change", {}}, ws::Actor::user()).ok());
    Listener heard;
    QVERIFY(!panel.apply());
    SAID_ONCE(heard, panel.statusText(), true);
}

namespace {
const char* const kSongReply = R"({"text":"SONG \"x\"\nEND OF SONG\n"})";
const char* const kNoReply = R"({"failure":{"kind":"malformed"}})";
FactoryAskView::Env batchEnv(const QTemporaryDir& d, const char* reply = kSongReply) {
    const fs::path root(d.path().toStdWString());
    std::ofstream(root / "mock.json") << R"({"schema":"mg.factory.mock/1","default":)" << reply << R"(,"briefs":{}})";
    FactoryAskView::Env env;
    env.runsFolder = d.filePath(QStringLiteral("runs"));
    env.arm = [root] {
        return fac::parseArm(Json::parse(R"({"schema":"mg.factory.arm/1","route":"mock","model":"mock-model","mock":"mock.json"})").take(), root);
    };
    env.author = QStringLiteral("tester");
    return env;
}
}  // namespace

void TestAiResultsAnnounced::batchWindow() {
    QTemporaryDir d;
    auto env = batchEnv(d);
    env.resolve = [](const fac::Arm& arm, const fs::path&) { return fac::makeMockRoute(arm); };
    FactoryAskView view(env);
    const auto request = ai::parseBatchRequest("make 5 funk songs");
    QVERIFY(request.ok() && request.value());
    QVERIFY2(view.plan(*request.value()), qPrintable(view.statusText()));
    view.show();
    for (QPushButton* go : {view.approveButton(), view.releaseButton()}) {
        Listener heard;
        go->click();
        QVERIFY(view.waitIdle(60000));
        QCOMPARE(view.runState(), go == view.approveButton() ? QStringLiteral("waiting_for_release") : QStringLiteral("done"));
        SAID_ONCE(heard, view.statusText(), false);
    }
}

void TestAiResultsAnnounced::batchWindowThatCannotStart() {
    QTemporaryDir d;
    auto env = batchEnv(d);
    env.resolve = [](const fac::Arm&, const fs::path&) {
        return Result<std::unique_ptr<fac::Route>>::fail("factory.route_unavailable", "no route in this test");
    };
    FactoryAskView view(env);
    const auto request = ai::parseBatchRequest("make 5 funk songs");
    QVERIFY(request.ok() && request.value());
    QVERIFY2(view.plan(*request.value()), qPrintable(view.statusText()));
    view.show();
    Listener heard;
    view.approveButton()->click();
    QVERIFY(view.waitIdle(60000));
    SAID_ONCE(heard, view.statusText(), true);
}

// Every pilot song failed: the pilot isn't called done, and that interrupts.
void TestAiResultsAnnounced::batchPilotWithoutSongs() {
    QTemporaryDir d;
    auto env = batchEnv(d, kNoReply);
    env.resolve = [](const fac::Arm& arm, const fs::path&) { return fac::makeMockRoute(arm); };
    FactoryAskView view(env);
    const auto request = ai::parseBatchRequest("make 5 funk songs");
    QVERIFY(request.ok() && request.value());
    QVERIFY2(view.plan(*request.value()), qPrintable(view.statusText()));
    view.show();
    Listener heard;
    view.approveButton()->click();
    QVERIFY(view.waitIdle(60000));
    QVERIFY2(view.runState() == QStringLiteral("waiting_for_release"), qPrintable(view.statusText()));
    QVERIFY2(view.statusText().startsWith(QStringLiteral("The pilot has ended, but 4 of its 4 songs did not arrive.")), qPrintable(view.statusText()));
    SAID_ONCE(heard, view.statusText(), true);
}

// Stop while nothing is being made has a visible, spoken result; one that can't be written is said as a fault.
void TestAiResultsAnnounced::batchStopAfterThePilot() {
    QTemporaryDir d;
    auto env = batchEnv(d);
    env.resolve = [](const fac::Arm& arm, const fs::path&) { return fac::makeMockRoute(arm); };
    FactoryAskView view(env);
    const auto request = ai::parseBatchRequest("make 5 funk songs");
    QVERIFY(request.ok() && request.value());
    QVERIFY2(view.plan(*request.value()), qPrintable(view.statusText()));
    view.show();
    view.approveButton()->click();
    QVERIFY(view.waitIdle(60000));
    {
        Listener heard;
        QVERIFY(view.stop());
        QCOMPARE(view.statusText(), QStringLiteral("The batch is stopped. No further song is sent until you press Resume."));
        SAID_ONCE(heard, view.statusText(), false);
    }
    QDirIterator it(d.filePath(QStringLiteral("runs")), {QStringLiteral("run.json")}, QDir::Files, QDirIterator::Subdirectories);
    QVERIFY(it.hasNext());
    QVERIFY(QFile::remove(it.next()));  // the run folder can't take the note any more
    Listener heard;
    QVERIFY(view.stop());  // MG-4852: it holds in this studio all the same
    QVERIFY2(view.statusText().contains(QStringLiteral("It holds in this studio only")), qPrintable(view.statusText()));
    SAID_ONCE(heard, view.statusText(), true);
}

// Another program is in front and the source is hidden: a window of the studio that shows is the source.
void TestAiResultsAnnounced::anotherProgramInFront() {
    QWidget shown, hidden;
    shown.show();
    QVERIFY(QTest::qWaitForWindowExposed(&shown));
    QWindowSystemInterface::handleFocusWindowChanged(nullptr);
    QTRY_VERIFY(!QApplication::activeWindow());
    Listener heard;
    announce(&hidden, AlertLevel::Polite, QStringLiteral("All songs are done."));
    SAID_ONCE(heard, QStringLiteral("All songs are done."), false);
    QCOMPARE(heard.said[0].from, static_cast<QObject*>(&shown));
}

// The batch window is no longer shown when the pilot ends: the window in use says it.
void TestAiResultsAnnounced::batchWindowOutOfSight() {
    QTemporaryDir d;
    auto env = batchEnv(d);
    env.resolve = [](const fac::Arm& arm, const fs::path&) { return fac::makeMockRoute(arm); };
    QWidget inUse;
    FactoryAskView view(env);
    const auto request = ai::parseBatchRequest("make 5 funk songs");
    QVERIFY(request.ok() && request.value());
    QVERIFY2(view.plan(*request.value()), qPrintable(view.statusText()));
    view.show();
    Listener heard;
    view.approveButton()->click();
    view.hide();
    inUse.show();
    inUse.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&inUse));
    QVERIFY(view.waitIdle(60000));
    SAID_ONCE(heard, view.statusText(), false);
    QCOMPARE(heard.said[0].from, static_cast<QObject*>(&inUse));
}

namespace {
// The Claude Code route with the fake program, allowed for the project "proj-1".
struct FakeRoute {
    QTemporaryDir d;
    qt::CliStudioRoute route{d.filePath("cli-route.json"), d.filePath("data")};
    bool open(const std::string& mode) {
        using namespace mg::test::cli;
        if (!route.choose(true).ok()) return false;
        auto settings = route.state().settings;
        settings.model = "claude-opus-5-5";
        if (!route.setSettings(settings).ok()) return false;
        qt::CliProgram p;
        p.program = fakeProgram();
        p.prefixArgs = {fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_MODE", mode}, {"FAKE_CLAUDE_COUNT", d.filePath("starts.txt").toStdString()}};
        p.timeoutMs = 60000;
        p.idleTimeoutMs = 60000;
        route.setProgram(p);
        return route.recordConsent("proj-1").ok();
    }
    qt::CliSendPreview prepared() {
        return route.prepare("proj-1", d.filePath("project"), "create", "", "a funk song", ai::SongContent::noSong()).value();
    }
};
}  // namespace

void TestAiResultsAnnounced::sendWindowRefuses() {
    FakeRoute f;
    QVERIFY(f.open("slow:50"));
    CliSendPreviewDialog dlg(f.route, f.prepared());
    dlg.setAutoUsageRead(false);
    dlg.enterReading(99.5, 100);  // the week is used up
    dlg.show();
    Listener heard;
    const QString code = dlg.pressSend();
    QVERIFY2(code != QStringLiteral("allow"), qPrintable(code));
    QCOMPARE(f.route.programStarts(), 0);
    SAID_ONCE(heard, dlg.statusText(), true);
}

// FR-003: the last check before the send refuses (the song has changed, a lock is in the way): the reason is said.
void TestAiResultsAnnounced::sendWindowLastCheckRefuses() {
    FakeRoute f;
    QVERIFY(f.open("slow:50"));
    CliSendPreviewDialog dlg(f.route, f.prepared());
    dlg.setAutoUsageRead(false);
    dlg.enterReading(12, 34);
    dlg.setLastCheck([] { return Status::fail("ai.verb.locked", "track 'Lead' is locked"); });
    dlg.show();
    Listener heard;
    QCOMPARE(dlg.pressSend(), QStringLiteral("ai.verb.locked"));
    QCOMPARE(f.route.programStarts(), 0);
    SAID_ONCE(heard, QStringLiteral("ai.verb.locked: track 'Lead' is locked"), true);
}

void TestAiResultsAnnounced::sendWindowKeepsEscape() {
    FakeRoute f;
    QVERIFY(f.open("slow:1500"));
    CliSendPreviewDialog dlg(f.route, f.prepared());
    dlg.setAutoUsageRead(false);
    dlg.enterReading(12, 34);
    dlg.show();
    QVERIFY(QTest::qWaitForWindowExposed(&dlg));
    QCOMPARE(dlg.pressSend(), QStringLiteral("allow"));
    QVERIFY(dlg.sendRuns());
    {
        Listener heard;
        QTest::keyClick(&dlg, Qt::Key_Escape);
        SAID_ONCE(heard, QStringLiteral("Claude Code is still working. Press Stop to stop it."), false);
    }
    QVERIFY(dlg.isVisible());
    QTRY_VERIFY_WITH_TIMEOUT(!dlg.sendRuns(), 30000);
}

namespace {
// Regenerate for bars 1 to 4 of the first track, the way the studio opens it.
struct Action {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> song;
    QWidget host;
    QWidget editor{&host};
    std::unique_ptr<ContextAiActions> acts;
    QStringList posted;

    ContextActionDialog* open(orch::ContextProviderSeam seam, orch::ContextActionKind kind = orch::ContextActionKind::Regenerate) {
        song.emplace(ws::WorkspaceService::create(store, "action", ids).take());
        auto bridge = ws::DocumentBridge::attach(*song).take();
        if (!bridge.edit(mgtest::modeSong(), "seed").ok()) return nullptr;
        const StableId track = song->snapshot("main").value().envelope.score.tracks[0].id;
        acts = std::make_unique<ContextAiActions>([this]() -> ws::WorkspaceService* { return &*song; }, &host);
        acts->attach(&editor, orch::ContextSurface::Timeline, [track] {
            orch::EditorContext c;
            c.surface = orch::ContextSurface::Timeline;
            c.fromBar = 1;
            c.toBar = 4;
            c.tracks = {track};
            return c;
        });
        QObject::connect(acts.get(), &ContextAiActions::statusPosted, acts.get(), [this](const QString& t) { posted << t; });
        if (seam) acts->setProviderSeam(std::move(seam), QStringLiteral("pp_0011223344556677"), QStringLiteral("mock-model"), true);
        host.show();
        return acts->openAction(&editor, kind, orch::ContextTargetKind::Section);
    }
};
}  // namespace

void TestAiResultsAnnounced::failedAction() {
    QFETCH(QString, code);
    Action a;
    int sends = 0;
    ContextActionDialog* dlg = a.open([&sends, code](const orch::ContextProviderCall&) -> Result<orch::ContextProviderReply> {
        ++sends;
        return Error{code.toStdString(), "the stand-in answers nothing"};
    });
    QVERIFY(dlg);
    dlg->routeBox()->setCurrentIndex(dlg->routeBox()->findData(int(orch::ContextRoute::Provider)));
    QCOMPARE(int(dlg->preview()->request.route), int(orch::ContextRoute::Provider));
    Listener heard;
    QVERIFY(!dlg->createCandidates());
    QVERIFY(sends > 0);
    SAID_ONCE(heard, dlg->statusText(), true);
    QVERIFY2(a.posted.isEmpty(), qPrintable(a.posted.join(QStringLiteral(" | "))));  // no "its candidates wait in Approvals"
}

void TestAiResultsAnnounced::storedAction() {
    Action a;
    ContextActionDialog* dlg = a.open({});  // the offline engine
    QVERIFY(dlg);
    Listener heard;
    QVERIFY2(dlg->createCandidates(), qPrintable(dlg->statusText()));
    // The studio's status bar announces what is posted, so the window itself says nothing more.
    QCOMPARE(a.posted, QStringList{QStringLiteral("AI action stored; its candidates wait in Approvals.")});
    QVERIFY2(heard.said.empty(), qPrintable(heard.all()));
}

// One of three paid answers is stored and two are refused: the window says so, and the studio doesn't say that all is stored.
void TestAiResultsAnnounced::partlyRefusedAction() {
    Action a;
    ContextActionDialog* dlg = a.open([](const orch::ContextProviderCall&) -> Result<orch::ContextProviderReply> {
        orch::NotePatch good, outside;
        good.add = {orch::NoteAdd{"Bass", 45, mgtest::kModeBar + 1200, 240, 90}};
        outside.add = {orch::NoteAdd{"Bass", 45, 15 * mgtest::kModeBar, 240, 90}};  // bar 16; bars 1 to 4 were asked for
        orch::ContextProviderReply r;
        r.roleResults = {orch::roleResultDocument("mock", {}, good), orch::roleResultDocument("mock", {}, outside), orch::roleResultDocument("mock", {}, outside)};
        return r;
    }, orch::ContextActionKind::Vary);
    QVERIFY(dlg);
    dlg->routeBox()->setCurrentIndex(dlg->routeBox()->findData(int(orch::ContextRoute::Provider)));
    Listener heard;
    QVERIFY2(dlg->createCandidates(), qPrintable(dlg->statusText()));
    QVERIFY2(dlg->statusText().contains(QStringLiteral("Refused: 2 answer")), qPrintable(dlg->statusText()));
    SAID_ONCE(heard, dlg->statusText(), true);
    QVERIFY2(a.posted.isEmpty(), qPrintable(a.posted.join(QStringLiteral(" | "))));
}

// A refusal in a running session stands in front of the session's own line; only the refusal is said.
void TestAiResultsAnnounced::composerRefusalBeforeOtherWords() {
    QWidget w;
    w.show();
    AlertCenter alerts(&w, {});
    Listener heard;
    const QString why = QStringLiteral("Not rejected: orch.state.unknown.");
    alerts.onComposer(why + QStringLiteral(" Session completed (offline): 1 change(s) await your approval."), {}, 0, 1, why);
    SAID_ONCE(heard, why, true);
}

void TestAiResultsAnnounced::composerRefusal() {
    QTemporaryDir d;
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    MainWindow w(o);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    ComposerSessionService* svc = w.composerSession()->service();
    ComposerSessionService::StartParams p;
    p.toolTurns = 99;  // "Not started: ...", which the first words didn't cover
    p.useTools = true;
    for (int i = 0; i < 2; ++i) {  // the second time with the same words
        Listener heard;
        QVERIFY(!svc->startFromBrief(p));
        QVERIFY2(svc->statusText().startsWith(QStringLiteral("Not started:")), qPrintable(svc->statusText()));
        SAID_ONCE(heard, svc->statusText(), true);
        emit svc->updated();  // a mere refresh says nothing
        QCOMPARE(int(heard.said.size()), 1);
    }
}

// Every underlined letter R and every written Alt+R of the program. A new one turns this red until somebody has looked at it: Alt+R
// rejects, or it does something harmless (a field, a menu, a refresh, a button that asks first).
void TestAiResultsAnnounced::altRNeverSpends() {
    static const QSet<QString> looked{
        "&Refresh", "&Refresh list", "&Reason", "Reject &reason", "&Role", "&Role:", "Agent &role:", "&Roles", "&Results", "&Review", "&Route:",
        "&Retention:", "&Request limit:", "&Rank", "Gen&re", "T&racks", "T&rack manager", "Loop to ba&r", "Pool p&roblems:",
        "Changed &rows only", "Include my preference &reasons", "Fold &right panels", "Sta&rt screen...", "P&repare send...",
        "&Restore Backup as New Workspace...", "&Redo", "Res&tore version...", "&Record", "&Recover", "Open &read-only", "&Reuse in the brief",
        "&Register planner...", "&Regenerate selection", "AI &Regenerate",  // menu, and a toolbar button that opens a window
        "&Reset all", "&Reset to automatic",
        "Delete the &reply...", "&Remove...", "&Remove the mark..."};  // each asks first
    static const QRegularExpression text(QStringLiteral("\"((?:[^\"\\\\]|\\\\.)*)\"")), underlined(QStringLiteral("&[Rr]")),
        key(QStringLiteral("(?:ALT|AltModifier)[^;]*Key_R\\b|\"Alt\\+R\""));
    QStringList unknown, keys, written;
    int files = 0;
    for (QDirIterator it(QStringLiteral(MG_SRC_DIR "/gui"), {QStringLiteral("*.cpp"), QStringLiteral("*.h")}, QDir::Files); it.hasNext();) {
        QFile f(it.next());
        QVERIFY(f.open(QIODevice::ReadOnly | QIODevice::Text));
        ++files;
        const QStringList lines = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'));
        for (const QString& line : lines) {
            const QString where = it.fileName() + QStringLiteral(": ") + line.trimmed();
            if (line.trimmed().startsWith(QStringLiteral("//"))) continue;
            for (auto m = text.globalMatch(line); m.hasNext();) {
                const QString t = m.next().captured(1);
                if (t.contains(underlined) && !looked.contains(t)) unknown << where;
                if (t.contains(QStringLiteral("(Alt+R)"))) written << t;
            }
            if (line.contains(key) && !line.contains(QStringLiteral("CTRL")) && !line.contains(QStringLiteral("{reject_,"))) keys << where;
        }
    }
    QVERIFY(files > 100);
    QVERIFY2(unknown.isEmpty(), qPrintable(unknown.join(QLatin1Char('\n'))));
    QVERIFY2(keys.isEmpty(), qPrintable(keys.join(QLatin1Char('\n'))));
    QCOMPARE(written, (QStringList{QStringLiteral("Reject (Alt+R)"), QStringLiteral("Reject (Alt+R)")}));  // approval inbox, candidate decisions
}

MG_QTEST_MAIN(test_ai_results_announced, TestAiResultsAnnounced)
#include "test_ai_results_announced.moc"
