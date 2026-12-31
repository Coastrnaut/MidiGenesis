// MG-4803: a paid answer of an AI verb on the Claude API counts as kept only once it was kept; what was not kept is named once
// when the song (or the New song with AI window) opens. Offscreen, a scripted stand-in only: no network, no real model.
// A stop of the program is played by deleting the panel or the window without its closing question: the record on disk is then
// as after a kill, because every line is written before the call that writes it returns.
#include "mg_test_main.h"
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QScopeGuard>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <atomic>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>

#include "../support/make_song_folder.h"
#include "ai_answer_box.h"
#include "ai_new_song_window.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "api_verb_transport.h"
#include "brief_editor.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/transcripts.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
namespace v = mg::ai::verbs;
namespace ar = mg::ai::apiroute;

namespace {
std::string fixture(const std::string& rel) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/" + rel, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

// The scripted provider reported as a real one, so that its answers count as paid. Nothing real is called.
class Paid : public ai::ScriptedModelProvider {
public:
    using ai::ScriptedModelProvider::ScriptedModelProvider;
    bool isMock() const override { return false; }
};

std::shared_ptr<Paid> paid(const std::string& text, int answers = 1) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = ai::StopReason::EndTurn;
    r.requestId = "req-stand-in";
    r.usage.reported = true;
    r.usage.inputTokens = 1000;
    r.usage.outputTokens = 2000;
    return std::make_shared<Paid>("api-stand-in", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>(static_cast<std::size_t>(answers), r));
}

// Counts as paid. Runs until it is stopped; then part of the answer has arrived.
class SlowPaid : public ai::ScriptedModelProvider {
public:
    SlowPaid() : ScriptedModelProvider("api-stand-in", ai::localCompatibleCapabilities(false), {}) {}
    bool isMock() const override { return false; }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++sends;
        for (int i = 0; i < 2000 && !stopped; ++i) QThread::msleep(10);
        ai::StructuredResponse r;
        r.text = "half of a song";
        r.failure = ai::makeFailure(ai::FailureKind::Cancelled, "ai.cancelled", "stopped");
        return r;
    }
    void cancel() override { stopped = true; }
    void resetCancel() override {}
    std::atomic<bool> stopped{false};
    std::atomic<int> sends{0};
};

// One answer after the other.
std::shared_ptr<Paid> paidInOrder(const std::vector<std::string>& texts) {
    std::vector<ai::StructuredResponse> script;
    for (const std::string& t : texts) {
        ai::StructuredResponse r;
        r.ok = true;
        r.text = t;
        r.stopReason = ai::StopReason::EndTurn;
        r.usage.reported = true;
        r.usage.inputTokens = 1000;
        r.usage.outputTokens = 2000;
        script.push_back(r);
    }
    return std::make_shared<Paid>("api-stand-in", ai::localCompatibleCapabilities(false), script);
}
std::string proofFile(const std::string& name) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/proof_e/" + name, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::filesystem::path pathOf(const QString& p) { return std::filesystem::path(p.toStdWString()); }

std::shared_ptr<ar::ApiVerbRoute> route(std::shared_ptr<ai::ModelProvider> p, const QString& folder, bool failWrites = true) {
    ar::Options o;
    o.model = "claude-test-model";
    o.keyLabel = "studio";
    o.capMicros = 5'000'000;
    o.maxOutputTokens = 2000;
    o.folder = pathOf(folder);
    // Join of gate 13: an answer whose file MG-5231 wrote is offered again when its song opens and never named as not kept;
    // these tests show what MG-4803 names when that file is missing (storedAnswerNotNamed: the normal path, file written).
    o.failAnswerWritesForTest = failWrites;
    ai::ModelPrice price;
    price.model = o.model;
    price.inputPerMTok = 1.0;
    price.outputPerMTok = 5.0;
    (void)o.prices.set(price);
    return ar::ApiVerbRoute::create(std::move(p), std::move(o)).value();
}

std::shared_ptr<ApiRouteVerbTransport> apiTransport(std::shared_ptr<ai::ModelProvider> p, const QString& folder, bool failWrites = true) {
    return std::make_shared<ApiRouteVerbTransport>(route(std::move(p), folder, failWrites), [](const ar::Preview&, const QString&) { return true; });
}

bool sendWith(AiVerbPanel& panel, std::shared_ptr<VerbTransport> t, v::Verb verb, const QString& sentence) {
    panel.setTransport(std::move(t));
    panel.setVerb(verb);
    panel.setSentence(sentence);
    return panel.prepare() && panel.confirmSend() && QTest::qWaitFor([&] { return !panel.busy(); }, 20000);
}
const QString kSong = QStringLiteral("an industrial metal song at 140 BPM with a half-time bridge");

// The `way` of every answer line of a song's record, in order, and the whole record.
QByteArray recordOf(const QString& folder, const std::string& project) {
    QFile f(QDir(folder).filePath(QStringLiteral("projects/%1/calls.jsonl").arg(QString::fromStdString(ar::projectKey(project)))));
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
QStringList waysOf(const QString& folder, const std::string& project) {
    QStringList out;
    for (const QByteArray& line : recordOf(folder, project).split('\n')) {
        if (line.trimmed().isEmpty()) continue;
        const auto j = Json::parse(line.toStdString());
        if (j.ok() && j.value()["event"].asString() == "answer" && j.value()["way"].isString())  // MG-5231's answer lines carry no way
            out << QString::fromStdString(j.value()["way"].asString());
    }
    return out;
}
std::size_t notKept(const QString& folder, const std::string& project) { return ar::openCallsOf(pathOf(folder), project).answersNotKept.size(); }

struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    explicit Song(const std::string& title = "paid-answers", bool chart = false) {
        svc.emplace(ws::WorkspaceService::create(store, title).take());
        if (!chart) return;
        ws::Actor person = ws::Actor::user();
        person.fileImport = true;
        (void)ws::chartproj::importChart(*svc, "main", fixture("industrial-small.mgchart"), chart::Dialect::Industrial, "claude-test", person);
    }
    std::string id() const { return svc->info().id.str(); }
};

MainWindow::Options options(QTemporaryDir& d, bool asks, const QString& shell = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceRecoveryPrompt = asks;
    if (!shell.isEmpty()) o.shell = shell;
    return o;
}
void recoverWithoutAsking(MainWindow& w) {
    w.document()->setRecoveryDecider([](const ws::RecoveryScan&) { return StudioDocument::RecoveryChoice{ws::RecoveryAction::Recover, {}}; });
}

struct Notices {
    std::vector<std::pair<QString, QString>> shown;
    Notices() {
        setOpenCallsNoticeSink([this](const QString& t, const QString& b) { shown.emplace_back(t, b); });
    }
    ~Notices() { setOpenCallsNoticeSink({}); }
};
}  // namespace

class TestMg4803PaidAnswerKept : public QObject {
    Q_OBJECT
private slots:
    // US1 through the real window: the song of the window, its own record folder, the notice, OK, and never again.
    void lostAnswerNamedOnce() {
        QTemporaryDir d;
        Notices box;
        const QString song = d.filePath("song.mgworkspace"), api = d.filePath("claude-api");
        auto p = paid(fixture("replies/create_valid.txt"));
        std::string id;
        {
            QVERIFY(mgtest::newSongFolder(song, QStringLiteral("Lost")));
            MainWindow w(options(d, false));
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Lost")).ok());
            ws::WorkspaceService* svc = w.document()->workspaceService();
            id = svc->info().id.str();
            auto panel = std::make_unique<AiVerbPanel>(*svc, "main");
            QVERIFY(sendWith(*panel, apiTransport(p, api), v::Verb::Create, kSong));
            QVERIFY(panel->preview()->applyEnabled());  // the paid song waits for Apply
            QCOMPARE(p->calls(), 1);
            panel.reset();
            ws::Actor person = ws::Actor::user();
            person.fileImport = true;  // a question needs a song
            QVERIFY(ws::chartproj::importChart(*svc, "main", fixture("industrial-small.mgchart"), chart::Dialect::Industrial, "claude-test", person).ok());
            panel = std::make_unique<AiVerbPanel>(*svc, "main");
            auto ask = paid(fixture("replies/ask_answer.txt"));
            QVERIFY(sendWith(*panel, apiTransport(ask, api), v::Verb::Ask, QStringLiteral("which parts play in the bridge?")));
            QVERIFY2(panel->statusText().startsWith(QStringLiteral("Answered.")), qPrintable(panel->statusText()));
            QCOMPARE(ask->calls(), 1);
            panel.reset();                              // the program stops here
            w.close();
        }
        const QByteArray record = recordOf(api, id);
        QVERIFY2(record.contains("\"answer\":\"arrived\""), record.constData());
        QVERIFY(!record.contains("SECTION") && !record.contains("industrial metal"));  // FR-008
        QCOMPARE(waysOf(api, id), QStringList());
        {  // another song says nothing about it
            MainWindow w(options(d, true));
            recoverWithoutAsking(w);
            QVERIFY(mgtest::newSongFolder(d.filePath("other.mgworkspace"), QStringLiteral("Other")));
            QVERIFY(w.openSongWorkspace(d.filePath("other.mgworkspace"), QStringLiteral("Other")).ok());
            QCOMPARE(int(box.shown.size()), 0);
            w.close();
        }
        for (int i = 0; i < 2; ++i) {  // a window that asks no questions: a status line each time, nothing marked
            MainWindow w(options(d, false));
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Lost")).ok());
            QVERIFY2(w.statusBar()->currentMessage().endsWith(QStringLiteral("2 answer(s) of the Claude API for this song have no record that they were kept.")),
                     qPrintable(w.statusBar()->currentMessage()));
            QCOMPARE(w.openApiCallCount(), std::size_t(0));  // it has a known outcome
            QCOMPARE(recordOf(api, id), record);
            w.close();
        }
        for (int i = 0; i < 2; ++i) {  // named once; the sink stands for OK
            MainWindow w(options(d, true));
            recoverWithoutAsking(w);
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Lost")).ok());
            QCOMPARE(int(box.shown.size()), 1);
            w.close();
        }
        QCOMPARE(box.shown[0].first, QStringLiteral("Claude API answers with no record that they were kept"));
        const QString body = box.shown[0].second;
        QVERIFY2(body.contains(QStringLiteral("These requests for this song were answered, but there is no record that the answer was kept")), qPrintable(body));
        QVERIFY2(body.contains(QStringLiteral(" UTC - claude-test-model (key studio), cost 0.0110 USD")), qPrintable(body));
        QVERIFY(!body.contains(QStringLiteral("no known outcome")));
        QVERIFY2(body.contains(QStringLiteral("Look first in this song's candidates and draft lines, in a file that you saved, and in an AI window that is still open.")), qPrintable(body));
        QCOMPARE(int(body.count(QStringLiteral(" UTC - "))), 2);  // the song and the answer to the question
        QCOMPARE(waysOf(api, id), (QStringList{QStringLiteral("told"), QStringLiteral("told")}));
        QCOMPARE(p->calls(), 1);
    }

    // T043 (g14 reading, gap of 4): the product's normal path, MG-5231's file written. Closing the panel asks nothing and writes
    // `file` (FR-002); the song opened again shows no answers notice (FR-015, SC-002); MG-5231 offers the answer again instead.
    void storedAnswerNotNamed() {
        QTemporaryDir d;
        Notices box;
        const QString song = d.filePath("song.mgworkspace"), api = d.filePath("claude-api");
        auto p = paid(fixture("replies/create_valid.txt"));
        std::string id;
        {
            QVERIFY(mgtest::newSongFolder(song, QStringLiteral("Stored")));
            MainWindow w(options(d, false));
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Stored")).ok());
            ws::WorkspaceService* svc = w.document()->workspaceService();
            id = svc->info().id.str();
            auto panel = std::make_unique<AiVerbPanel>(*svc, "main");
            QVERIFY(sendWith(*panel, apiTransport(p, api, false), v::Verb::Create, kSong));
            QVERIFY(panel->preview()->applyEnabled());
            QVERIFY(panel->mayLoseReply());  // its whole answer is in MG-5231's file: nothing is asked
            panel->answersLetGo();
            panel.reset();
            w.close();
        }
        QCOMPARE(waysOf(api, id), QStringList{QStringLiteral("file")});
        QCOMPARE(notKept(api, id), std::size_t(0));
        for (int i = 0; i < 2; ++i) {
            MainWindow w(options(d, true));
            recoverWithoutAsking(w);
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Stored")).ok());
            QVERIFY2(w.statusBar()->currentMessage().contains(QStringLiteral("wasn't used")), qPrintable(w.statusBar()->currentMessage()));
            w.close();
        }
        QCOMPARE(int(box.shown.size()), 0);
        QCOMPARE(p->calls(), 1);
    }

    // SC-001 with a real stop: another process gets the answer and is killed before anything keeps it. The real notice box.
    void killedAfterTheAnswer() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace"), api = d.filePath("claude-api");
        std::string id;
        {
            QVERIFY(mgtest::newSongFolder(song, QStringLiteral("Killed")));
            MainWindow w(options(d, false));
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Killed")).ok());
            id = w.document()->workspaceService()->info().id.str();
            w.close();
        }
        QProcess child;
        child.setProcessChannelMode(QProcess::MergedChannels);
        child.start(QStringLiteral(MG_CORE_TESTS_EXE), {QStringLiteral("api_verb_route_check"), QStringLiteral("hold_answered"), api, QString::fromStdString(id)});
        QVERIFY(child.waitForStarted(30000));
        QByteArray said;
        const bool holding = QTest::qWaitFor([&] { said += child.readAll(); return said.contains("holding"); }, 60000);
        child.kill();
        QVERIFY(child.waitForFinished(30000));
        QVERIFY2(holding, said.constData());
        QCOMPARE(notKept(api, id), std::size_t(1));
        QStringList titles, bodies;
        QTimer look;
        connect(&look, &QTimer::timeout, this, [&] {
            auto* m = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!m) return;
            titles << m->windowTitle();
            bodies << m->text();
            m->accept();
        });
        look.start(20);
        for (int i = 0; i < 2; ++i) {  // named once
            MainWindow w(options(d, true));
            recoverWithoutAsking(w);
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Killed")).ok());
            w.close();
        }
        look.stop();
        QCOMPARE(int(bodies.size()), 1);
#ifndef Q_OS_MACOS  // a message box has no title there
        QCOMPARE(titles.front(), QStringLiteral("Claude API answers with no record that they were kept"));
#endif
        QVERIFY2(bodies.front().contains(QStringLiteral("(key studio), cost ")) && bodies.front().contains(QStringLiteral("mock, never charged")), qPrintable(bodies.front()));
        QCOMPARE(waysOf(api, id), QStringList{QStringLiteral("told")});
    }

    // FR-016 (MG-5277): the program stopped after it held an amount for a request and before it recorded the request, so nothing was
    // sent. The next opening gives the amount back and says so, once: in the status line of a window that asks nothing, else as a notice.
    void neverSentAmountNamedOnce() {
        for (const bool asks : {false, true}) {
            QTemporaryDir d;
            Notices box;
            const QString song = d.filePath("song.mgworkspace"), api = d.filePath("claude-api");
            QVERIFY(mgtest::newSongFolder(song, QStringLiteral("Never sent")));
            const auto opened = [&](std::string* id = nullptr) {  // the status line after an opening
                MainWindow w(options(d, asks));
                recoverWithoutAsking(w);
                if (!w.openSongWorkspace(song, QStringLiteral("Never sent")).ok()) return QStringLiteral("not opened");
                if (id) *id = w.document()->workspaceService()->info().id.str();
                const QString said = w.statusBar()->currentMessage();
                w.close();
                return said;
            };
            std::string id;
            (void)opened(&id);
            QVERIFY(!id.empty());
            QCOMPARE(int(box.shown.size()), 0);
            QProcess child;
            child.setProcessChannelMode(QProcess::MergedChannels);
            child.start(QStringLiteral(MG_CORE_TESTS_EXE), {QStringLiteral("api_verb_route_check"), QStringLiteral("reserve_stop"), api, QString::fromStdString(id)});
            QVERIFY(child.waitForStarted(30000) && child.waitForFinished(60000));
            QVERIFY2(child.exitCode() == 9, child.readAll().constData());  // it ended itself between its two writes
            QVERIFY(recordOf(api, id).isEmpty());
            QCOMPARE(ar::openCallsOf(pathOf(api), id).unlistedHeld, std::size_t(1));

            const QString line = QStringLiteral("amount(s) held for Claude API requests that were never sent no longer count against your cost limit.");
            const QString first = opened();
            QVERIFY2(first.contains(QStringLiteral("1 ") + line) == !asks, qPrintable(first));
            QCOMPARE(int(box.shown.size()), asks ? 1 : 0);
            if (asks) {
                QCOMPARE(box.shown[0].first, QStringLiteral("Claude API amounts given back"));
                QVERIFY2(box.shown[0].second.contains(QStringLiteral("These requests were never sent")), qPrintable(box.shown[0].second));
            }
            QCOMPARE(ar::openCallsOf(pathOf(api), id).unlistedHeld, std::size_t(0));
            QVERIFY(recordOf(api, id).isEmpty());  // the call record gets no line
            const QString second = opened();
            QVERIFY2(!second.contains(line), qPrintable(second));
            QCOMPARE(int(box.shown.size()), asks ? 1 : 0);
        }
    }

    // A request of a new song and a kill before its closing line. Join of gate 13: it is named at every opening of any song
    // (ruling 450, test_api_verb_route), so the start doesn't name it a second time; nothing is marked as told.
    void unclosedNewSongNotNamedAtStart() {
        QTemporaryDir d;
        Notices box;
        const QString api = d.filePath("claude-api");
        const std::string project = "ws_new_song_in_memory";
        QProcess child;
        child.setProcessChannelMode(QProcess::MergedChannels);
        child.start(QStringLiteral(MG_CORE_TESTS_EXE), {QStringLiteral("api_verb_route_check"), QStringLiteral("hold_open_no_stored_song"), api, QString::fromStdString(project)});
        QVERIFY(child.waitForStarted(30000));
        QByteArray said;
        const bool holding = QTest::qWaitFor([&] { said += child.readAll(); return said.contains("holding"); }, 60000);
        child.kill();
        QVERIFY(child.waitForFinished(30000));
        QVERIFY2(holding, said.constData());
        const QByteArray before = recordOf(api, project);
        {
            auto o = options(d, false, QStringLiteral("studio2"));
            o.journalPath = d.filePath(QStringLiteral("recovery-1.mgj"));
            auto w = MainWindow::launch(o, false);
            QTest::qWait(500);
            QCOMPARE(int(box.shown.size()), 0);
        }
        QCOMPARE(recordOf(api, project), before);  // nothing is marked as told
        QCOMPARE(ar::openCallsOf(pathOf(api), "another-song").calls.size(), std::size_t(1));  // the opening of a song names it
        {
            MainWindow w(options(d, false, QStringLiteral("studio3")));  // a window that asks no questions
            w.showNewSongAnswersNotKept();
            QVERIFY2(!w.statusBar()->currentMessage().contains(QStringLiteral("for a new song")), qPrintable(w.statusBar()->currentMessage()));
        }
        QCOMPARE(int(box.shown.size()), 0);
    }

    // The panel is closed, or goes away, while the paid request runs: what had arrived is on the record and is not called kept.
    void closedDuringTheRequest() {
        for (const bool asked : {true, false}) {
            QTemporaryDir d;
            const QString api = d.filePath("claude-api");
            Song s("running");
            auto slow = std::make_shared<SlowPaid>();
            auto panel = std::make_unique<AiVerbPanel>(*s.svc, "main");
            panel->setTransport(apiTransport(slow, api));
            panel->setVerb(v::Verb::Create);
            panel->setSentence(kSong);
            QVERIFY(panel->prepare() && panel->confirmSend());
            QTRY_COMPARE_WITH_TIMEOUT(slow->sends.load(), 1, 20000);
            if (asked) {
                panel->setStopQuestionRunner([](const QString&) { return true; });
                QVERIFY(!panel->mayLoseReply());  // it stops the request first
                QVERIFY(QTest::qWaitFor([&] { return !panel->busy(); }, 20000));
                QCOMPARE(notKept(api, s.id()), std::size_t(1));
                auto choice = AiAnswerBox::Choice::GoBack;
                panel->answerBox()->setDropRunner([&] { return choice; });
                QVERIFY(!panel->mayLoseReply());  // the part that arrived is asked about
                QCOMPARE(waysOf(api, s.id()), QStringList());
                choice = AiAnswerBox::Choice::Discard;
                QVERIFY(panel->mayLoseReply());
                panel.reset();  // closed
                QCOMPARE(waysOf(api, s.id()), QStringList{QStringLiteral("dropped")});
            } else {
                panel.reset();
                QCOMPARE(notKept(api, s.id()), std::size_t(1));
                QCOMPARE(waysOf(api, s.id()), QStringList());
            }
            QVERIFY(slow->stopped);
            QCOMPARE(slow->sends.load(), 1);
        }
    }

    // A Write with its repair: at the repair question the song of the first answer, and the brief, are already in the song and
    // recorded so. A stop at that question must not call them lost. The second answer has its own line.
    void firstAnswerRecordedBeforeTheRepairQuestion() {
        for (const bool inMemory : {false, true}) {
            QTemporaryDir d;
            const QString api = d.filePath("claude-api");
            Song s("repair");
            AiVerbPanel panel(*s.svc, "main");
            panel.setSongInMemory(inMemory);
            ProofEPanel* brief = panel.proofE();
            auto p = paidInOrder({proofFile("brief_industrial.json"), proofFile("write_industrial_error.txt"), proofFile("repair_industrial.txt")});
            panel.setTransport(apiTransport(p, api));
            QStringList atQuestion;
            std::size_t named = 99;
            brief->setRepairConfirm([&](const QString&) {
                atQuestion = waysOf(api, s.id());  // the record as a stop would leave it
                named = notKept(api, s.id());
                return true;
            });
            brief->setSentence(QStringLiteral("an industrial metal song at 140 BPM in drop D with a half-time bridge"));
            QVERIFY(brief->prepareAiBrief());
            QVERIFY2(brief->confirmSend(), qPrintable(brief->statusText()));
            QCOMPARE(notKept(api, s.id()), std::size_t(1));  // an AI brief is only in the window until the Write
            QVERIFY(brief->write());
            QVERIFY2(brief->confirmSend(), qPrintable(brief->statusText()));
            QCOMPARE(p->calls(), 3);
            const QString in = QStringLiteral("in_song");
            QCOMPARE(atQuestion, inMemory ? QStringList() : (QStringList{in, in}));
            QCOMPARE(named, inMemory ? std::size_t(2) : std::size_t(0));
            QCOMPARE(waysOf(api, s.id()), inMemory ? QStringList() : (QStringList{in, in, in}));  // one line per answer
            QCOMPARE(notKept(api, s.id()), inMemory ? std::size_t(3) : std::size_t(0));
        }
    }

    // "Discard the answer", and then a later question keeps the studio open: the answer is still there, so the record doesn't
    // call it dropped. It does once the studio closes.
    void discardedOnlyWhenTheStudioCloses() {
        QTemporaryDir d, songs;
        const QString api = d.filePath("claude-api");
        auto p = paid(fixture("replies/create_valid.txt"));
        MainWindow w(options(d, false, QStringLiteral("studio2")));
        w.show();
        int answer = 2, asked = 0;  // 2 = stay, 1 = close without saving
        w.setCloseDecider([&] { ++asked; return answer; });
        QVERIFY(w.document()->apply("a change", [](Composition& c) { c.title = "Changed"; return okStatus(); }));
        w.studioShell()->setNewSongFolder(songs.path());
        installApiVerbTransport([] { return true; }, [r = route(p, api)] { return r; }, [] {}, [](const ar::Preview&, const QString&) { return true; });
        const auto clear = qScopeGuard([] { clearVerbRoute("api"); });
        w.studioShell()->composePage()->promptEdit()->setPlainText(kSong);
        QVERIFY(w.studioShell()->composePage()->create() && w.studioShell()->newSongWindow());
        AiVerbPanel* panel = w.studioShell()->newSongWindow()->panel();
        QVERIFY(panel->confirmSend());
        QVERIFY(QTest::qWaitFor([&] { return !panel->busy() && panel->preview()->applyEnabled(); }, 20000));
        const auto named = ar::newSongAnswersNotKept(pathOf(api)).answersNotKept;
        QCOMPARE(named.size(), std::size_t(1));
        const auto dropped = [&] {  // the lines in the record of the window's own song
            QFile f(QDir(api).filePath(QStringLiteral("projects/%1/calls.jsonl").arg(QString::fromStdString(named.front().project))));
            return f.open(QIODevice::ReadOnly) ? int(f.readAll().count("\"way\":\"dropped\"")) : -1;
        };
        int let = 0;
        panel->answerBox()->setDropRunner([&] { ++let; return AiAnswerBox::Choice::Discard; });
        QVERIFY(!w.close());
        QCOMPARE(let, 1);
        QCOMPARE(asked, 1);
        QVERIFY(w.isVisible() && panel->answerBox()->hasAnswer());
        QCOMPARE(dropped(), 0);
        QCOMPARE(ar::newSongAnswersNotKept(pathOf(api)).answersNotKept.size(), std::size_t(1));  // a crash now would name it
        answer = 1;
        QVERIFY(w.close());
        QCOMPARE(let, 2);
        QCOMPARE(dropped(), 1);
        QCOMPARE(p->calls(), 1);
    }

    // US2-5: transcripts are on. The studio can't show their text, so the answer is named all the same, and the notice says why.
    void transcriptsDoNotCountAsKept() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s("transcripts");
        QVERIFY(ws::TranscriptVault(s.store).configure(true, 30).ok());
        ai::StructuredResponse r;
        r.ok = true;
        r.text = fixture("replies/create_valid.txt");
        r.stopReason = ai::StopReason::EndTurn;
        r.recordedExchange = 1;  // the chain of the studio kept the exchange in the song's record
        auto p = std::make_shared<Paid>("api-stand-in", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{r});
        {
            AiVerbPanel panel(*s.svc, "main");
            QVERIFY(sendWith(panel, apiTransport(p, api), v::Verb::Create, kSong));
            QVERIFY2(panel.answerBox()->whereText().contains(QStringLiteral("encrypted copy"), Qt::CaseInsensitive), qPrintable(panel.answerBox()->whereText()));
        }
        QCOMPARE(waysOf(api, s.id()), QStringList());
        const auto read = ar::openCallsOf(pathOf(api), s.id());
        QCOMPARE(read.answersNotKept.size(), std::size_t(1));
        const std::string text = ar::reopenNoticeText(read);
        QVERIFY(text.find("an encrypted copy in the song's transcripts can't be shown by the studio") != std::string::npos);
        QVERIFY(text.find(", cost unknown") != std::string::npos);  // this answer reported no usage
    }

    // The real New song with AI window: only a folder that was stored counts.
    void newSongWindowStoresOrNot() {
        for (const bool stored : {true, false}) {
            QTemporaryDir d;
            const QString api = d.filePath("claude-api"), songs = d.filePath("songs");
            if (!stored) {  // a file where the songs folder should be
                QFile f(songs);
                QVERIFY(f.open(QIODevice::WriteOnly));
            }
            StudioDocument doc;
            AiNewSongWindow win(&doc, [songs] { return songs; });  // the candidate takes the songs folder as a function
            win.panel()->setTransport(apiTransport(paid(fixture("replies/create_valid.txt")), api));
            win.prepareCreate(kSong);
            QVERIFY(win.panel()->confirmSend());
            QVERIFY(QTest::qWaitFor([&] { return !win.panel()->busy() && win.panel()->preview()->applyEnabled(); }, 20000));
            QCOMPARE(ar::newSongAnswersNotKept(pathOf(api)).answersNotKept.size(), std::size_t(1));
            (void)win.panel()->applyResult();
            QCOMPARE(win.savedFolder().isEmpty(), !stored);
            QCOMPARE(ar::newSongAnswersNotKept(pathOf(api)).answersNotKept.size(), stored ? std::size_t(0) : std::size_t(1));
        }
    }

    // US1-5: the song of the New song with AI window never had a folder; the next such window names it, a song does not.
    void lostNewSongNamedInItsWindow() {
        QTemporaryDir d, songs;
        Notices box;
        const QString api = d.filePath("claude-api");
        auto p = paid(fixture("replies/create_valid.txt"));
        const auto start = [&](MainWindow& w) {
            w.studioShell()->setNewSongFolder(songs.path());
            installApiVerbTransport([] { return true; }, [r = route(p, api)] { return r; }, [] {}, [](const ar::Preview&, const QString&) { return true; });
            w.studioShell()->composePage()->promptEdit()->setPlainText(kSong);
            return w.studioShell()->composePage()->create() && w.studioShell()->newSongWindow();
        };
        {
            auto w = std::make_unique<MainWindow>(options(d, false, QStringLiteral("studio2")));
            QVERIFY(start(*w));
            AiVerbPanel* panel = w->studioShell()->newSongWindow()->panel();
            QVERIFY(panel->confirmSend());
            QVERIFY(QTest::qWaitFor([&] { return !panel->busy() && panel->preview()->applyEnabled(); }, 20000));
        }  // the program stops at the preview
        QCOMPARE(p->calls(), 1);
        {
            MainWindow w(options(d, true, QStringLiteral("studio2")));
            recoverWithoutAsking(w);
            QVERIFY(start(w));
            QCOMPARE(int(box.shown.size()), 1);
            QCOMPARE(box.shown[0].first, QStringLiteral("Claude API answers with no record that they were kept"));
            QVERIFY2(box.shown[0].second.startsWith(QStringLiteral("These requests were made in the New song with AI window for a song that had no folder then.")),
                     qPrintable(box.shown[0].second));
            QVERIFY(box.shown[0].second.contains(QStringLiteral("cost 0.0110 USD")));
        }
        {
            MainWindow w(options(d, true, QStringLiteral("studio2")));
            recoverWithoutAsking(w);
            QVERIFY(start(w));
            QCOMPARE(int(box.shown.size()), 1);
        }
        clearVerbRoute("api");
        QCOMPARE(p->calls(), 1);
    }

    // US1-6: the person never opens that window again: the studio's start names it, once, and says where to look.
    void lostNewSongNamedAtStart() {
        QTemporaryDir d;
        Notices box;
        const QString api = d.filePath("claude-api");
        const std::string project = "ws_new_song_in_memory";
        auto r = route(paid(fixture("replies/create_valid.txt")), api);
        QVERIFY(r->grantConsent(project).ok());
        QVERIFY(r->send(project, "a sentence", ai::SongContent::noSong(), false).ok);  // no stored folder (ruling 450); the program stops here
        int starts = 0;
        const auto start = [&] {
            auto o = options(d, false, QStringLiteral("studio2"));  // launch() itself decides that it asks
            o.journalPath = d.filePath(QStringLiteral("recovery-%1.mgj").arg(++starts));
            return MainWindow::launch(o, false);
        };
        {
            auto w = start();
            QTRY_COMPARE_WITH_TIMEOUT(int(box.shown.size()), 1, 10000);
            QVERIFY(!w->studioShell()->newSongWindow());
        }
        QCOMPARE(box.shown[0].first, QStringLiteral("Claude API answers with no record that they were kept"));
        const QString body = box.shown[0].second;
        QVERIFY2(body.startsWith(QStringLiteral("These requests were made in the New song with AI window for a song that had no folder then.")), qPrintable(body));
        QVERIFY2(body.contains(QStringLiteral("cost 0.0110 USD")) && body.contains(QStringLiteral("Look first in your recent songs, in a file that you saved, and in a New song with AI window that is still open.")), qPrintable(body));
        QVERIFY2(QDir::fromNativeSeparators(body).contains(QDir::fromNativeSeparators(api) + QStringLiteral("/projects")), qPrintable(body));
        QCOMPARE(waysOf(api, project), QStringList{QStringLiteral("told")});
        {  // not again
            auto w = start();
            QTest::qWait(300);
            QCOMPARE(int(box.shown.size()), 1);
        }
        {  // a record that can't be read in full is said at each start, without a box
            QFile f(QDir(api).filePath(QStringLiteral("projects/%1/calls.jsonl").arg(QString::fromStdString(ar::projectKey(project)))));
            QVERIFY(f.open(QIODevice::Append) && f.write("{\"schema\": damaged\n") > 0);
            f.close();
            auto w = start();
            QTRY_VERIFY2_WITH_TIMEOUT(w->statusBar()->currentMessage().contains(QStringLiteral("1 record of Claude API requests can't be read in full")),
                                      qPrintable(w->statusBar()->currentMessage()), 10000);
            QCOMPARE(int(box.shown.size()), 1);
        }
    }

    // US2: every way to keep an answer, or to let it go, gives its line, and nothing is named.
    void keptAnswersNotNamed() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        {  // an edit is a candidate of the song before it is shown
            Song s("candidate", true);
            AiVerbPanel panel(*s.svc, "main");
            v::VerbScope pitches;
            pitches.permittedFields = {v::Field::Pitch};
            panel.setVerb(v::Verb::GlobalChange);
            panel.setSelection(pitches);
            QVERIFY(sendWith(panel, apiTransport(paid(fixture("replies/global_pitch.txt")), api), v::Verb::GlobalChange, QStringLiteral("raise the chorus bass by a whole step")));
            QVERIFY2(panel.keptCandidate().has_value(), qPrintable(panel.statusText()));
            QCOMPARE(waysOf(api, s.id()), QStringList{QStringLiteral("in_song")});
            QCOMPARE(notKept(api, s.id()), std::size_t(0));
        }
        {  // a new song: only Apply keeps it
            Song s("applied");
            AiVerbPanel panel(*s.svc, "main");
            QVERIFY(sendWith(panel, apiTransport(paid(fixture("replies/create_valid.txt")), api), v::Verb::Create, kSong));
            QCOMPARE(notKept(api, s.id()), std::size_t(1));
            QVERIFY2(panel.applyResult(), qPrintable(panel.statusText()));
            QCOMPARE(waysOf(api, s.id()), QStringList{QStringLiteral("in_song")});
            QCOMPARE(notKept(api, s.id()), std::size_t(0));
        }
        {  // an answer that can't be used: saved as a file, then closed
            Song s("saved");
            AiVerbPanel panel(*s.svc, "main");
            QVERIFY(sendWith(panel, apiTransport(paid(fixture("replies/create_unreadable.txt")), api), v::Verb::Create, kSong));
            QCOMPARE(notKept(api, s.id()), std::size_t(1));
            panel.answerBox()->setSavePathRunner([&](const QString&) { return d.filePath("answer.txt"); });
            QVERIFY(panel.answerBox()->save());
            QVERIFY(panel.mayLoseReply());
            QCOMPARE(waysOf(api, s.id()), QStringList{QStringLiteral("file")});
        }
        {  // "Go back" keeps it open; "Discard the answer" lets it go
            Song s("dropped");
            AiVerbPanel panel(*s.svc, "main");
            QVERIFY(sendWith(panel, apiTransport(paid(fixture("replies/create_unreadable.txt")), api), v::Verb::Create, kSong));
            auto choice = AiAnswerBox::Choice::GoBack;
            panel.answerBox()->setDropRunner([&] { return choice; });
            QVERIFY(!panel.mayLoseReply());
            QCOMPARE(notKept(api, s.id()), std::size_t(1));
            choice = AiAnswerBox::Choice::Discard;
            QVERIFY(panel.mayLoseReply());
            QCOMPARE(waysOf(api, s.id()), QStringList());  // the window is still there, and so is the answer
            panel.answersLetGo();
            QCOMPARE(waysOf(api, s.id()), QStringList{QStringLiteral("dropped")});
        }
    }

    // US3: a step that failed, or a song that is only in memory, writes no line; the line goes to the call's own song and route.
    void failedKeepIsNoLine() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api"), later = d.filePath("later-api");
        {  // the file can't be written
            Song s("no-file");
            AiVerbPanel panel(*s.svc, "main");
            QVERIFY(sendWith(panel, apiTransport(paid(fixture("replies/create_unreadable.txt")), api), v::Verb::Create, kSong));
            panel.answerBox()->setSavePathRunner([&](const QString&) { return d.filePath("no-such-folder/answer.txt"); });
            QVERIFY(!panel.answerBox()->save());
            QCOMPARE(waysOf(api, s.id()), QStringList());
            QCOMPARE(notKept(api, s.id()), std::size_t(1));
        }
        {  // the candidate can't be stored
            Song s("no-candidate", true);
            AiVerbPanel panel(*s.svc, "main");
            v::VerbScope pitches;
            pitches.permittedFields = {v::Field::Pitch};
            panel.setTransport(apiTransport(paid(fixture("replies/global_pitch.txt")), api));
            panel.setVerb(v::Verb::GlobalChange);
            panel.setSelection(pitches);
            panel.setSentence(QStringLiteral("raise the chorus bass by a whole step"));
            QVERIFY(panel.prepare());
            s.store.failNextCommitForTest();
            QVERIFY(panel.confirmSend() && QTest::qWaitFor([&] { return !panel.busy(); }, 20000));
            QVERIFY2(!panel.keptCandidate() && panel.statusText().contains(QStringLiteral("could not be kept")), qPrintable(panel.statusText()));
            QCOMPARE(waysOf(api, s.id()), QStringList());
            QCOMPARE(notKept(api, s.id()), std::size_t(1));
        }
        {  // a song in memory: applied is not kept; its folder makes it so
            Song s("in-memory");
            AiVerbPanel panel(*s.svc, "main");
            panel.setSongInMemory(true);
            panel.setSongStored(false);  // join of gate 13: as the New song with AI window does (ruling 450's marker)
            QString why = QStringLiteral("the disk is full");
            connect(&panel, &AiVerbPanel::resultApplied, &panel, [&] {
                if (why.isEmpty()) panel.answerStored(false);
                else (void)panel.answerNotStored(why);
            });
            QVERIFY(sendWith(panel, apiTransport(paid(fixture("replies/create_valid.txt")), api), v::Verb::Create, kSong));
            QVERIFY(panel.applyResult());
            QCOMPARE(waysOf(api, s.id()), QStringList());
            QCOMPARE(ar::newSongAnswersNotKept(pathOf(api)).answersNotKept.size(), std::size_t(1));
            panel.answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
            why.clear();
            // Join for gate 14: another song than the first answer's, so that its Apply changes the version (the same chart again
            // is refused as ws.service.noop).
            std::string second = fixture("replies/create_valid.txt");
            const std::size_t title = second.find("SONG \"Iron Sentence\"");
            QVERIFY(title != std::string::npos);
            second.replace(title, std::string("SONG \"Iron Sentence\"").size(), "SONG \"Iron Sentence Again\"");
            QVERIFY(sendWith(panel, apiTransport(paid(second), api), v::Verb::Create, kSong));
            QCOMPARE(waysOf(api, s.id()), QStringList{QStringLiteral("dropped")});  // the first answer, by the person's choice
            QVERIFY(panel.applyResult());
            QCOMPARE(waysOf(api, s.id()), (QStringList{QStringLiteral("dropped"), QStringLiteral("in_song")}));
            QVERIFY(ar::newSongAnswersNotKept(pathOf(api)).answersNotKept.empty());
        }
        {  // other AI settings while the answer waits: the line still goes to the record of its own call
            Song s("other-route");
            AiVerbPanel panel(*s.svc, "main");
            QVERIFY(sendWith(panel, apiTransport(paid(fixture("replies/create_unreadable.txt")), api), v::Verb::Create, kSong));
            panel.setTransport(apiTransport(paid("x"), later));
            panel.answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
            QVERIFY(panel.mayLoseReply());
            panel.answersLetGo();
            QCOMPARE(waysOf(api, s.id()), QStringList{QStringLiteral("dropped")});
            QVERIFY(recordOf(later, s.id()).isEmpty());
        }
    }

    // The brief part has its own boxes: an AI brief that nobody could use waits in one.
    void briefAnswersCountToo() {
        QTemporaryDir d;
        const QString api = d.filePath("claude-api");
        Song s("brief");
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(apiTransport(paid("this is no brief"), api));
        panel.proofE()->setSentence(QStringLiteral("a funk song at 104 BPM with a slap bass"));
        QVERIFY2(panel.proofE()->prepareAiBrief(), qPrintable(panel.proofE()->statusText()));
        QVERIFY(!panel.proofE()->confirmSend());
        QCOMPARE(notKept(api, s.id()), std::size_t(1));
        auto* box = panel.proofE()->findChild<AiAnswerBox*>(QStringLiteral("proofEAnswerBox1"));
        QVERIFY(box);
        box->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
        QVERIFY(panel.mayLoseReply());
        panel.answersLetGo();
        QCOMPARE(waysOf(api, s.id()), QStringList{QStringLiteral("dropped")});
        QCOMPARE(notKept(api, s.id()), std::size_t(0));
    }
};

MG_QTEST_MAIN(test_mg4803_paid_answer_kept, TestMg4803PaidAnswerKept)
#include "test_mg4803_paid_answer_kept.moc"
