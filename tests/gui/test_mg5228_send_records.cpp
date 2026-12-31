// MG-5228 (offscreen): a call record that could not be saved is said, kept and saved before the next send, and a Claude Code call
// that was cut off is named when its song is opened again. The Claude API is a scripted stand-in and Claude Code is the fake
// program; no real model, no key, no network. killedCallIsNamedOnce kills a child process of this program during a call.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "../support/make_song_folder.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "api_verb_transport.h"
#include "claude_cli_test_util.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/core/json.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::qt;
using namespace mg::test::cli;
namespace v = mg::ai::verbs;
namespace ar = mg::ai::apiroute;

namespace {

constexpr std::int64_t kT0 = 1800000000;

MainWindow::Options windowOptions(const QDir& d, bool asks) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceRecoveryPrompt = asks;
    return o;
}

// The notices that an opening shows, instead of their box.
struct Notices {
    std::vector<std::pair<QString, QString>> shown;
    Notices() {
        setOpenCallsNoticeSink([this](const QString& t, const QString& b) { shown.emplace_back(t, b); });
    }
    ~Notices() { setOpenCallsNoticeSink({}); }
};

// Opens the song of `d` once and gives its id and the text of the status bar.
struct Opened {
    std::string id;
    QString status;
    std::size_t apiCalls = 0;
};
Opened openSong(const QDir& d, bool asks) {
    Opened out;
    MainWindow w(windowOptions(d, asks));
    w.document()->setRecoveryDecider([](const ws::RecoveryScan&) { return StudioDocument::RecoveryChoice{ws::RecoveryAction::Recover, {}}; });
    if (!w.openSongWorkspace(d.filePath("song.mgworkspace"), QStringLiteral("Records")).ok()) return out;
    out.id = w.document()->workspaceService()->info().id.str();
    out.status = w.statusBar()->currentMessage();
    out.apiCalls = w.openApiCallCount();
    w.close();
    return out;
}

void setWritable(const QString& file, bool on) {
    QFile::setPermissions(file, on ? QFile::ReadOwner | QFile::WriteOwner : QFileDevice::Permissions(QFile::ReadOwner));
}

std::vector<std::string> eventsOf(const QString& file) {
    std::vector<std::string> out;
    for (const QByteArray& line : readAll(file).split('\n'))
        if (const auto j = Json::parse(line.toStdString()); j.ok() && !j.value()["event"].asString().empty()) out.push_back(j.value()["event"].asString());
    return out;
}

// --- Claude API -------------------------------------------------------------------------------------------------------------
class Script : public ai::ScriptedModelProvider {
public:
    using ai::ScriptedModelProvider::ScriptedModelProvider;
    std::function<void()> during;
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        if (during) during();
        return ai::ScriptedModelProvider::send(req);
    }
};
std::shared_ptr<Script> script(int replies) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = "CHART v1";
    r.stopReason = ai::StopReason::EndTurn;
    r.requestId = "req-stand-in";
    r.usage.reported = true;
    r.usage.inputTokens = 10;
    r.usage.outputTokens = 20;
    return std::make_shared<Script>("api-stand-in", ai::localCompatibleCapabilities(false),
                                    std::vector<ai::StructuredResponse>(static_cast<std::size_t>(replies), r));
}
std::shared_ptr<ar::ApiVerbRoute> apiRoute(std::shared_ptr<Script> p, const QString& folder) {
    ar::Options o;
    o.model = "claude-test-model";
    o.keyLabel = "studio";
    o.capMicros = 5'000'000;
    o.maxOutputTokens = 2000;
    o.folder = std::filesystem::path(folder.toStdWString());
    ai::ModelPrice price;
    price.model = o.model;
    price.inputPerMTok = 1.0;
    price.outputPerMTok = 5.0;
    (void)o.prices.set(price);
    return ar::ApiVerbRoute::create(std::move(p), std::move(o)).value();
}
QString apiRecord(const QString& folder, const std::string& id) {
    return QDir(folder).filePath(QStringLiteral("projects/%1/calls.jsonl").arg(QString::fromStdString(ar::projectKey(id))));
}

// --- Claude Code ------------------------------------------------------------------------------------------------------------
// The route on the data folder of the window, with settings of its own: a window opened here finds no chosen Claude Code.
struct Cli {
    QDir home;
    std::string id;
    std::int64_t t = kT0;
    std::unique_ptr<CliStudioRoute> route;

    Cli(const QDir& h, std::string songId) : home(h), id(std::move(songId)) {}
    QString data() const { return verbCliFolder(home.filePath("settings.ini")); }
    QString project() const { return QDir(data()).filePath("projects/" + QString::fromStdString(id)); }
    QString file(const char* name) const { return QDir(CliStudioRoute::providerFolder(project())).filePath(QString::fromLatin1(name)); }
    QString fakeRecord() const { return home.filePath("fake-record.json"); }
    QString settingsFile() const { return home.filePath("cli-settings/cli-route.json"); }

    bool open(const char* mode, const char* fixtureName = "success.jsonl") {
        route = std::make_unique<CliStudioRoute>(settingsFile(), data());
        route->setClock([this] { return t; });
        if (!route->load().ok() || !route->choose(true).ok()) return false;
        auto s = route->state().settings;
        s.model = "claude-opus-5-5";
        if (!route->setSettings(s).ok()) return false;
        CliProgram p;
        p.program = fakeProgram();
        p.prefixArgs = {fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_RECORD", fakeRecord().toStdString()},
                      {"FAKE_CLAUDE_FIXTURE", fixture(fixtureName).toStdString()},
                      {"FAKE_CLAUDE_MODE", mode}};
        p.timeoutMs = 60000;
        p.idleTimeoutMs = 30000;
        route->setProgram(p);
        return route->recordConsent(id).ok();
    }
    std::optional<CliSendOutcome> send() {
        const auto p = route->prepare(id, project(), "section_edit", "You edit songs.", "make the chorus brighter", ai::SongContent::noSong());
        if (!p.ok()) return std::nullopt;
        t += 5;
        return route->send(p.value(), ai::UsageReading{40, 30, t - 2, "entered"});
    }
    bool calledTheProgram() const { return QFile::exists(fakeRecord()); }
};

std::string startLine(const std::string& startId, int call, bool newSong) {
    Json j(JsonObject{{"schema", "mg.studio_cli_start/1"}, {"event", "start"}, {"id", startId}, {"call_number", call}, {"verb", "create"},
                      {"model", "claude-opus-5-5"}, {"cli_version", "0.0.0-fake"}, {"outbound_sha256", "00"}, {"mock", true},
                      {"at", "2026-12-29T10:0" + std::to_string(call % 10) + ":30Z"}});
    if (newSong) j["no_stored_song"] = Json(true);
    return j.dump();
}
void plant(const QString& file, const std::string& line) {
    QDir().mkpath(QFileInfo(file).absolutePath());
    std::ofstream(std::filesystem::path(file.toStdWString()), std::ios::binary | std::ios::app) << line << "\n";
}

}  // namespace

class TestMg5228SendRecords : public QObject {
    Q_OBJECT

    int runChild(const QDir& home, const std::string& id, const std::function<bool()>& ready) {
        for (const char* sub : {"user/AppData/Roaming", "user/AppData/Local", "tmp"})
            if (!home.mkpath(QString::fromLatin1(sub))) return -1;
        const auto native = [&home](const char* sub) { return QDir::toNativeSeparators(home.filePath(QString::fromLatin1(sub))); };
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("MG5228_HOME"), home.path());
        env.insert(QStringLiteral("MG5228_SONG"), QString::fromStdString(id));
        env.insert(QStringLiteral("MG_NO_LIVE_CALLS"), QStringLiteral("1"));
        env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
        for (const char* name : {"USERPROFILE", "HOME"}) env.insert(QString::fromLatin1(name), native("user"));
        env.insert(QStringLiteral("APPDATA"), native("user/AppData/Roaming"));
        env.insert(QStringLiteral("LOCALAPPDATA"), native("user/AppData/Local"));
        for (const char* name : {"TEMP", "TMP"}) env.insert(QString::fromLatin1(name), native("tmp"));
        QProcess p;
        p.setProcessEnvironment(env);
        p.setProcessChannelMode(QProcess::MergedChannels);
        p.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_mg5228_send_records"), QStringLiteral("child")});
        const bool reached = p.waitForStarted(30000) && QTest::qWaitFor([&] { return ready() || p.state() == QProcess::NotRunning; }, 60000) &&
                             p.state() == QProcess::Running;
        if (!reached) qWarning("the child: %s", p.readAll().constData());
        p.kill();
        p.waitForFinished(30000);
        return reached ? 0 : -1;
    }

private slots:
    // The child of killedCallIsNamedOnce: the stand-in answers slowly (and so ends by itself); this program is killed before that.
    void child() {
        const QString home = qEnvironmentVariable("MG5228_HOME");
        if (home.isEmpty()) QSKIP("a step of killedCallIsNamedOnce, run only in its child process");
        Cli cli(QDir(home), qEnvironmentVariable("MG5228_SONG").toStdString());
        QVERIFY(cli.open("slow:5000"));
        (void)cli.send();
        QFAIL("the program wasn't stopped during the call");
    }

    // US1: the record of a Claude API call can't be written: said beside the answer; the next ask reaches no model, also through
    // another route object; once the file can be written again the next ask goes out and the first call's lines are there, once.
    void apiLostRecordIsSaidAndHolds() {
        QTemporaryDir d;
        const QString folder = d.filePath("claude-api");
        ws::MemoryWorkspaceStore store;
        ws::WorkspaceService svc = ws::WorkspaceService::create(store, "records").take();
        const QString record = apiRecord(folder, svc.info().id.str());
        const auto p = script(2);
        int questions = 0;
        AiVerbPanel panel(svc, "main");
        const auto ask = [&] {
            panel.setTransport(std::make_shared<ApiRouteVerbTransport>(apiRoute(p, folder), [&](const ar::Preview&, const QString&) { ++questions; return true; }));
            panel.setVerb(v::Verb::Create);
            panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
            if (panel.prepare()) (void)panel.confirmSend();
            return QTest::qWaitFor([&] { return !panel.busy(); }, 30000);
        };
        p->during = [&] { setWritable(record, false); };
        QVERIFY(ask());
        QCOMPARE(p->calls(), 1);
        QVERIFY2(panel.statusText().contains(QStringLiteral("The answer is here, but the record of this call couldn't be saved.")), qPrintable(panel.statusText()));
        QCOMPARE(eventsOf(record), std::vector<std::string>{"open"});
        const int asked = questions;
        p->during = {};
        QVERIFY(ask());
        QCOMPARE(p->calls(), 1);
        QCOMPARE(questions, asked);  // refused before every question
        QVERIFY2(panel.statusText().contains(QStringLiteral("Not sent: the record of the last Claude API call could not be saved in ")), qPrintable(panel.statusText()));
        setWritable(record, true);
        QVERIFY(ask());
        QCOMPARE(p->calls(), 2);
        const auto events = eventsOf(record);  // the panel adds lines about where an answer is kept, so only these are counted
        QCOMPARE(std::count(events.begin(), events.end(), "open"), 2);
        QCOMPARE(std::count(events.begin(), events.end(), "close"), 2);
        QVERIFY(std::find(events.begin(), events.end(), "close") < std::find(events.begin() + 1, events.end(), "open"));
    }

    // FR-003: opening the song saves what was kept; the call that ended is not named as one with an unknown end.
    void openingSavesTheKeptLine() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        QVERIFY(mgtest::newSongFolder(d.filePath("song.mgworkspace"), QStringLiteral("Records")));
        const Opened first = openSong(d, false);
        QVERIFY(!first.id.empty());
        const QString folder = d.filePath("claude-api"), record = apiRecord(folder, first.id);
        const auto p = script(1);
        const auto route = apiRoute(p, folder);
        QVERIFY(route->grantConsent(first.id).ok());
        p->during = [&] { setWritable(record, false); };
        const auto sent = route->send(first.id, "Create a funk song.", ai::SongContent::noSong());
        setWritable(record, true);
        QVERIFY(sent.ok && sent.callRecordLost);
        QCOMPARE(eventsOf(record), std::vector<std::string>{"open"});
        const Opened again = openSong(d, false);  // a window that asks nothing, so the stored answer is not offered in a box
        QCOMPARE(again.id, first.id);
        QCOMPARE(again.apiCalls, std::size_t(0));
        QCOMPARE(eventsOf(record), (std::vector<std::string>{"open", "answer", "close"}));
        QCOMPARE(p->calls(), 1);
    }

    // FR-003: a line that was lost while the song was open is saved when the window closes, not only at the next opening.
    void closingSavesTheKeptLine() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        QVERIFY(mgtest::newSongFolder(d.filePath("song.mgworkspace"), QStringLiteral("Records")));
        MainWindow w(windowOptions(d, false));
        QVERIFY(w.openSongWorkspace(d.filePath("song.mgworkspace"), QStringLiteral("Records")).ok());
        const std::string id = w.document()->workspaceService()->info().id.str();
        const QString folder = d.filePath("claude-api"), record = apiRecord(folder, id);
        const auto p = script(1);
        const auto route = apiRoute(p, folder);
        QVERIFY(route->grantConsent(id).ok());
        p->during = [&] { setWritable(record, false); };
        const auto sent = route->send(id, "Create a funk song.", ai::SongContent::noSong());
        setWritable(record, true);
        QVERIFY(sent.ok && sent.callRecordLost);
        QCOMPARE(eventsOf(record), std::vector<std::string>{"open"});
        QVERIFY(w.close());
        QCOMPARE(eventsOf(record), (std::vector<std::string>{"open", "answer", "close"}));
        QCOMPARE(p->calls(), 1);
    }

    // FR-003: opening a song also saves the kept line of a Claude Code call, so that the call isn't named as one without a known end.
    void openingSavesTheKeptCliLine() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        QVERIFY(mgtest::newSongFolder(d.filePath("song.mgworkspace"), QStringLiteral("Records")));
        const std::string id = openSong(d, false).id;
        QVERIFY(!id.empty());
        Cli cli(d, id);
        QVERIFY(cli.open("replay"));
        const QString calls = cli.file("calls.jsonl");
        QVERIFY(QDir().mkpath(QFileInfo(calls).absolutePath()));
        {
            QFile empty(calls);
            QVERIFY(empty.open(QIODevice::WriteOnly));
        }
        setWritable(calls, false);
        const auto out = cli.send();
        setWritable(calls, true);
        QVERIFY(out && out->started && out->response.ok && out->callRecordLost);
        QVERIFY(readAll(calls).isEmpty());
        QCOMPARE(int(openCliCalls(cli.data(), id).calls.size()), 1);  // without the line it would be named

        // Held here past the window's end: the route's own last try, when it goes away, can't be what saved the line.
        const std::shared_ptr<CliStudioRoute> route = std::move(cli.route);
        MainWindow w(windowOptions(d, false));
        installAiConnectionStatus(&w, d.filePath("settings.ini"))->setCliRoute(route);
        QVERIFY(readAll(calls).isEmpty());
        QVERIFY(w.openSongWorkspace(d.filePath("song.mgworkspace"), QStringLiteral("Records")).ok());
        const auto line = Json::parse(readAll(calls).trimmed().toStdString());  // one line, so one record
        QVERIFY(line.ok());
        QCOMPARE(line.value()["start_id"].asString(), out->callRecord["start_id"].asString());
        QVERIFY(openCliCalls(cli.data(), id).calls.empty());
        QVERIFY2(!w.statusBar()->currentMessage().contains(QStringLiteral("Claude Code call")), qPrintable(w.statusBar()->currentMessage()));
        QCOMPARE(route->programStarts(), 1);
        w.close();
    }

    // US2: the studio is killed while Claude Code works. A window that asks nothing says it in the status line; the next one that
    // asks names the call, once. Nothing is started again.
    void killedCallIsNamedOnce() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        Notices notices;
        QVERIFY(mgtest::newSongFolder(d.filePath("song.mgworkspace"), QStringLiteral("Records")));
        const std::string id = openSong(d, true).id;
        QVERIFY(!id.empty());
        QVERIFY(notices.shown.empty());
        const Cli cli(d, id);
        QCOMPARE(runChild(d, id, [&] { return cli.calledTheProgram(); }), 0);
        QCOMPARE(eventsOf(cli.file("started.jsonl")), std::vector<std::string>{"start"});
        QVERIFY(!QFile::exists(cli.file("calls.jsonl")));
        QVERIFY(!readAll(cli.file("started.jsonl")).contains("chorus"));  // never the text

        const Opened quiet = openSong(d, false);
        QVERIFY2(quiet.status.contains(QStringLiteral("A Claude Code call has no known end.")), qPrintable(quiet.status));
        QVERIFY(notices.shown.empty());
        (void)openSong(d, true);
        QCOMPARE(int(notices.shown.size()), 1);
        QCOMPARE(notices.shown[0].first, QStringLiteral("A Claude Code call without a known end"));
        QVERIFY2(notices.shown[0].second.contains(QStringLiteral(" UTC - call 1 - claude-opus-5-5 - section_edit, mock")), qPrintable(notices.shown[0].second));
        QVERIFY(notices.shown[0].second.contains(QStringLiteral("It is listed only this once.")));
        QCOMPARE(eventsOf(cli.file("started.jsonl")), (std::vector<std::string>{"start", "told"}));
        const Opened last = openSong(d, true);
        QCOMPARE(int(notices.shown.size()), 1);
        QVERIFY(!last.status.contains(QStringLiteral("Claude Code call")));
        QVERIFY(!QFile::exists(cli.file("calls.jsonl")));
    }

    // FR-007: a window that opens the song read-only asks but notes nothing, so it doesn't promise that the call is listed only once.
    void readOnlyWindowMakesNoPromise() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        Notices notices;
        QVERIFY(mgtest::newSongFolder(d.filePath("song.mgworkspace"), QStringLiteral("Records")));
        MainWindow first(windowOptions(d, false));
        QVERIFY(first.openSongWorkspace(d.filePath("song.mgworkspace"), QStringLiteral("Records")).ok());
        const Cli cli(d, first.document()->workspaceService()->info().id.str());
        plant(cli.file("started.jsonl"), startLine("cut-off", 1, false));
        for (int i = 1; i <= 2; ++i) {
            MainWindow second(windowOptions(d, true));
            second.document()->setRecoveryDecider([](const ws::RecoveryScan&) { return StudioDocument::RecoveryChoice{ws::RecoveryAction::Recover, {}}; });
            QVERIFY(second.openSongWorkspace(d.filePath("song.mgworkspace"), QStringLiteral("Records")).ok());
            QVERIFY(second.document()->workspaceReadOnly());
            QCOMPARE(int(notices.shown.size()), i);
            QVERIFY2(!notices.shown.back().second.contains(QStringLiteral("only this once")), qPrintable(notices.shown.back().second));
            second.close();
        }
        QCOMPARE(eventsOf(cli.file("started.jsonl")), std::vector<std::string>{"start"});
        first.close();
    }

    // FR-005: no start record, no start; the call is not counted.
    void startNotSavedStartsNothing() {
        QTemporaryDir tmp;
        Cli cli(QDir(tmp.path()), "song-a");
        QVERIFY(cli.open("replay"));
        QVERIFY(QDir().mkpath(cli.file("started.jsonl")));  // a folder in its place: it can't be written
        const auto out = cli.send();
        QVERIFY(out && !out->started);
        QCOMPARE(QString::fromStdString(out->decision.code), QStringLiteral("persistence.paused"));
        QVERIFY2(QString::fromStdString(out->decision.message).startsWith(QStringLiteral("Not sent: the record of this Claude Code call could not be saved in ")),
                 out->decision.message.c_str());
        QCOMPARE(cli.route->programStarts(), 0);
        QCOMPARE(cli.route->state().personalCallsStarted, std::int64_t(0));
        QVERIFY(!cli.calledTheProgram());
    }

    // FR-006: a call that ended is never named, whatever stands around its line; records that can't be read are said, not guessed.
    void endedCallsAreNotNamed() {
        QTemporaryDir tmp;
        Cli cli(QDir(tmp.path()), "song-a");
        QVERIFY(cli.open("replay"));
        const auto out = cli.send();
        QVERIFY(out && out->started && out->response.ok);
        const auto start = Json::parse(readAll(cli.file("started.jsonl")).trimmed().toStdString());
        QVERIFY(start.ok());
        QCOMPARE(out->callRecord["start_id"].asString(), start.value()["id"].asString());
        QCOMPARE(start.value()["outbound_sha256"].asString(), out->callRecord["outbound_sha256"].asString());
        CliOpenCalls read = openCliCalls(cli.data(), cli.id);
        QVERIFY(read.calls.empty() && !read.unreadable);
        QVERIFY(cliOpenCallsText(read, true).empty());

        plant(cli.file("started.jsonl"), "{\"schema\":\"mg.studio_cli_start/1\",\"eve");  // damaged: costs only itself
        plant(cli.file("started.jsonl"), startLine("cut-off", 2, false));
        read = openCliCalls(cli.data(), cli.id);
        QCOMPARE(int(read.calls.size()), 1);
        QCOMPARE(read.calls[0].id, std::string("cut-off"));
        QVERIFY(!read.unreadable);

        QVERIFY(QFile::remove(cli.file("calls.jsonl")) && QDir().mkpath(cli.file("calls.jsonl")));  // can't be read
        read = openCliCalls(cli.data(), cli.id);
        QVERIFY(read.calls.empty() && read.unreadable);
    }

    // SC-004: a call that ended with an error ended too: its end is written with the start's id, and it is not named.
    void failedCallsAreNotNamed() {
        struct Case {
            const char* mode;
            const char* fixture;
        };
        for (const Case& c : {Case{"replay", "error_unknown.jsonl"}, Case{"exit:1", "net_fault_text.jsonl"}, Case{"exit:1", "net_fault_nothing.jsonl"},
                              Case{"exit_now:3", "success.jsonl"}}) {
            QTemporaryDir tmp;
            Cli cli(QDir(tmp.path()), "song-a");
            QVERIFY(cli.open(c.mode, c.fixture));
            const auto out = cli.send();
            QVERIFY2(out && out->started, c.fixture);
            QVERIFY2(!out->response.ok && !out->response.failure.code.empty(), c.fixture);
            QVERIFY(!out->callRecordLost);
            QCOMPARE(eventsOf(cli.file("started.jsonl")), std::vector<std::string>{"start"});
            const auto start = Json::parse(readAll(cli.file("started.jsonl")).trimmed().toStdString());
            const auto end = Json::parse(readAll(cli.file("calls.jsonl")).trimmed().toStdString());  // one line: the end as the file holds it
            QVERIFY2(start.ok() && end.ok(), c.fixture);
            QVERIFY(!start.value()["id"].asString().empty());
            QCOMPARE(end.value()["start_id"].asString(), start.value()["id"].asString());
            QCOMPARE(end.value()["failure_code"].asString(), out->response.failure.code);
            const CliOpenCalls read = openCliCalls(cli.data(), cli.id);
            QVERIFY2(read.calls.empty() && !read.unreadable, c.fixture);
        }
    }

    // FR-006: the start was recorded, then the counter could not be saved: nothing started, and nothing is named.
    void notStartedIsMarked() {
        QTemporaryDir tmp;
        Cli cli(QDir(tmp.path()), "song-a");
        QVERIFY(cli.open("replay"));
        setWritable(cli.settingsFile(), false);
        const auto out = cli.send();
        setWritable(cli.settingsFile(), true);
        QVERIFY(out && !out->started);
        QCOMPARE(QString::fromStdString(out->decision.code), QStringLiteral("cli.settings.write"));
        QVERIFY(!cli.calledTheProgram());
        QCOMPARE(eventsOf(cli.file("started.jsonl")), (std::vector<std::string>{"start", "not_started"}));
        QVERIFY(openCliCalls(cli.data(), cli.id).calls.empty());
    }

    // FR-007: a call that still runs is not named (another window opens the song meanwhile), nor after it ended.
    void runningCallIsNotNamed() {
        QTemporaryDir tmp;
        Cli cli(QDir(tmp.path()), "song-a");
        QVERIFY(cli.open("hang"));
        std::atomic<bool> looked{false}, named{true};
        std::thread other([&] {
            for (int i = 0; i < 1200 && !cli.calledTheProgram(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(25));
            looked = eventsOf(cli.file("started.jsonl")) == std::vector<std::string>{"start"};
            named = !openCliCalls(cli.data(), cli.id).calls.empty();
            cli.route->cancel();
        });
        const auto out = cli.send();
        other.join();
        QVERIFY(out && out->started);
        QVERIFY(looked.load());
        QVERIFY(!named.load());
        QVERIFY(openCliCalls(cli.data(), cli.id).calls.empty());
    }

    // FR-007: a call for a song without a folder is named at the next opening of any song; another song's call is not.
    void newSongCallIsNamed() {
        QTemporaryDir tmp;
        const QDir d(tmp.path());
        Notices notices;
        QVERIFY(mgtest::newSongFolder(d.filePath("song.mgworkspace"), QStringLiteral("Records")));
        const std::string id = openSong(d, true).id;
        QVERIFY(!id.empty());
        const Cli own(d, id), newSong(d, "new-song"), otherSong(d, "other-song");
        plant(own.file("started.jsonl"), startLine("own", 3, false));
        plant(newSong.file("started.jsonl"), startLine("new", 2, true));
        plant(otherSong.file("started.jsonl"), startLine("other", 1, false));
        (void)openSong(d, true);
        QCOMPARE(int(notices.shown.size()), 1);
        QCOMPARE(notices.shown[0].first, QStringLiteral("Claude Code calls without a known end"));
        const QString text = notices.shown[0].second;
        const auto newAt = text.indexOf(QStringLiteral("2026-12-29 10:02 UTC - call 2 - claude-opus-5-5 - create, in the New song window, mock"));
        const auto ownAt = text.indexOf(QStringLiteral("2026-12-29 10:03 UTC - call 3 - claude-opus-5-5 - create, mock"));
        QVERIFY2(newAt >= 0 && ownAt > newAt, qPrintable(text));  // oldest first
        QVERIFY2(!text.contains(QStringLiteral("call 1 ")), qPrintable(text));
        (void)openSong(d, true);
        QCOMPARE(int(notices.shown.size()), 1);
        QCOMPARE(eventsOf(otherSong.file("started.jsonl")), std::vector<std::string>{"start"});  // still there for its own song
    }
};

MG_QTEST_MAIN(test_mg5228_send_records, TestMg5228SendRecords)
#include "test_mg5228_send_records.moc"
