// MG-5284 (FR-013, SC-001, SC-002, T030): a real stop of the program, on the user path. This program starts itself again as child
// processes (mg_studio_tests test_mg5284_real_stop child), one step each, on one song folder and one answers folder:
//   1. send:        a Create through the Claude API route (a scripted stand-in answers), killed right after the answer is stored;
//   2. apply-take:  the song opened, the answer brought back, Apply pressed, killed between the take and the store;
//   3. apply-store: opened again, brought back again, Apply pressed, killed after the store and before the used mark;
//   4. reopen:      opened again (twice): not offered, marked used once, the song changed once, one send in all.
// A kill is TerminateProcess (elsewhere _Exit) from a test seam of the route, so no clean-up runs. Each run has a home of its own
// (a new temporary folder given to the children as their user, data and temporary folders), MG_NO_LIVE_CALLS=1, offscreen. No real
// model, no network, and the studio itself is never started.
#include "mg_test_main.h"
#include <QDir>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryDir>
#include <QtTest>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "ai_answer_box.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "api_verb_transport.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;
namespace v = mg::ai::verbs;
namespace ar = mg::ai::apiroute;
namespace cp = mg::ws::chartproj;

namespace {

constexpr int kStopped = 77;  // the exit code of a child killed at a seam

[[noreturn]] void stopNow() {
#ifdef _WIN32
    TerminateProcess(GetCurrentProcess(), kStopped);
#endif
    std::_Exit(kStopped);
}

std::string fixture(const std::string& rel) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/" + rel, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}
std::string readFile(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

class Paid : public ai::ScriptedModelProvider {  // the scripted stand-in reported as a real provider; nothing real is called
public:
    using ai::ScriptedModelProvider::ScriptedModelProvider;
    bool isMock() const override { return false; }
};
std::shared_ptr<Paid> paid(std::vector<std::string> texts) {
    std::vector<ai::StructuredResponse> script;
    for (std::string& t : texts) {
        ai::StructuredResponse r;
        r.ok = true;
        r.text = std::move(t);
        r.stopReason = ai::StopReason::EndTurn;
        r.requestId = "req-stand-in";
        r.usage.reported = true;
        r.usage.inputTokens = 1000;
        r.usage.outputTokens = 2000;
        script.push_back(std::move(r));
    }
    return std::make_shared<Paid>("api-stand-in", ai::localCompatibleCapabilities(false), std::move(script));
}
std::shared_ptr<ApiRouteVerbTransport> transport(std::shared_ptr<Paid> p, const std::filesystem::path& folder, std::function<void()> afterStored = {}) {
    ar::Options o;
    o.model = "claude-test-model";
    o.keyLabel = "studio";
    o.capMicros = 5'000'000;
    o.maxOutputTokens = 2000;
    o.folder = folder;
    o.afterAnswerStoredForTest = std::move(afterStored);
    ai::ModelPrice price;
    price.model = o.model;
    price.inputPerMTok = 1.0;
    price.outputPerMTok = 5.0;
    (void)o.prices.set(price);
    return std::make_shared<ApiRouteVerbTransport>(ar::ApiVerbRoute::create(std::move(p), std::move(o)).value(),
                                                   [](const ar::Preview&, const QString&) { return true; });
}

// The song and the answers of one run, in the home given by the parent.
struct Place {
    std::filesystem::path home = std::filesystem::path(qEnvironmentVariable("MG5284_HOME").toStdWString());
    std::filesystem::path api() const { return home / "claude-api"; }
    std::string songFile() const { return (home / "song.mgworkspace").string(); }
};
struct OpenSong {
    std::unique_ptr<ws::SqliteWorkspaceStore> store;
    std::optional<ws::WorkspaceService> svc;
};
OpenSong openSong(const Place& at, bool create) {
    OpenSong s;
    auto store = ws::SqliteWorkspaceStore::open(at.songFile());
    if (!store.ok()) return s;
    s.store = std::move(store).take();
    auto svc = create ? ws::WorkspaceService::create(*s.store, "real stop") : ws::WorkspaceService::open(*s.store);
    if (svc.ok()) s.svc.emplace(std::move(svc).take());
    return s;
}
std::filesystem::path repliesOf(const Place& at, ws::WorkspaceService& svc) { return at.api() / "projects" / ar::projectKey(svc.info().id.str()) / "replies"; }
std::vector<std::string> linesOf(const Place& at, ws::WorkspaceService& svc, const std::string& event, const std::string& field = {}) {
    std::vector<std::string> out;
    std::istringstream in(readFile(at.api() / "projects" / ar::projectKey(svc.info().id.str()) / "calls.jsonl"));
    for (std::string line; std::getline(in, line);) {
        const auto j = Json::parse(line);
        if (j.ok() && j.value()["event"].asString() == event && (field.empty() || j.value()[field].isString()))
            out.push_back(field.empty() ? j.value()["id"].asString() : j.value()[field].asString());
    }
    return out;
}
std::size_t versions(ws::WorkspaceService& svc) {
    auto h = svc.history("main", 100);
    return h.ok() ? h.value().size() : 0;
}
std::size_t versionsWhenMade(const Place& at) { return static_cast<std::size_t>(std::atoi(readFile(at.home / "made.txt").c_str())); }
const char* const kBack = "An earlier answer from the Claude API (api-call-1) that you didn't use is back. You can review and apply it. Nothing was sent.";

}  // namespace

class TestMg5284RealStop : public QObject {
    Q_OBJECT

    // One step, in a child process only (the parent sets MG5284_STEP); else nothing.
    void step(const QString& name) {
        const Place at;
        const std::string reply = fixture("replies/create_valid.txt");
        if (name == QLatin1String("send")) {  // an empty song with a folder, and one Create sent; killed once the answer is stored
            OpenSong s = openSong(at, true);
            QVERIFY(s.svc);
            std::ofstream(at.home / "made.txt", std::ios::binary | std::ios::trunc) << versions(*s.svc);  // the song as it was made
            v::VerbInput in;
            in.privateMarks = [] { return mg::PrivateMarks{}; };
            in.verb = v::Verb::Create;
            in.sentence = "an industrial metal song at 140 BPM with a half-time bridge";
            auto built = v::buildVerbRequest(in);
            QVERIFY(built.ok() && built.value().request);
            v::VerbRequest req = *built.value().request;
            req.branch = s.svc->snapshot("main").value().branch.id.str();
            auto t = transport(paid({reply}), at.api(), stopNow);
            t->setProject(s.svc->info().id.str());
            t->setSongStored(true);
            (void)t->send(req);
            QFAIL("the program wasn't stopped after the answer was stored");
        }
        OpenSong s = openSong(at, false);
        QVERIFY(s.svc);
        auto q = paid({});  // any send at an opening or an Apply would be counted here
        if (name == QLatin1String("apply-take") || name == QLatin1String("apply-store")) {
            AiVerbPanel panel(*s.svc, "main");
            panel.setTransport(transport(q, at.api()));
            QVERIFY2(panel.answerBox()->hasAnswer() && panel.preview()->applyEnabled(), qPrintable(panel.statusText()));
            QVERIFY2(panel.statusText().contains(QString::fromLatin1(kBack)), qPrintable(panel.statusText()));
            QCOMPARE(versions(*s.svc), versionsWhenMade(at));  // the song is still as it was made
            if (name == QLatin1String("apply-take")) ar::setAfterTakeForTest(stopNow);
            else ar::setBeforeMarkForTest(stopNow);
            (void)panel.applyResult();
            QFAIL("the program wasn't stopped at Apply");
        }
        QCOMPARE(name, QStringLiteral("reopen"));
        for (int opening = 0; opening < 2; ++opening) {
            AiVerbPanel panel(*s.svc, "main");
            panel.setTransport(transport(q, at.api()));
            QVERIFY2(!panel.answerBox()->hasAnswer(), qPrintable(panel.statusText()));
            const auto replies = repliesOf(at, *s.svc);
            QVERIFY(std::filesystem::exists(replies / "api-call-1.used.txt") && !std::filesystem::exists(replies / "api-call-1.txt"));
            QCOMPARE(linesOf(at, *s.svc, "answer", "way"), std::vector<std::string>{"in_song"});  // the answer back no more, marked once
            QCOMPARE(versions(*s.svc), versionsWhenMade(at) + 1);  // the answer's chart once: the song changed once
            auto source = cp::chartSourceOf(s.svc->snapshot("main").value().envelope.score);
            QVERIFY(source.ok() && !source.value().empty());
            QCOMPARE(linesOf(at, *s.svc, "open"), std::vector<std::string>{"api-call-1"});  // one send in all
        }
        QCOMPARE(q->calls(), 0);
    }

    // Runs one step as a child process; returns its exit code (-1: it didn't start or end in time).
    int runStep(const QTemporaryDir& home, const QString& name, QString* output) {
        const QDir h(home.path());
        for (const char* sub : {"user/AppData/Roaming", "user/AppData/Local", "tmp"})
            if (!h.mkpath(QString::fromLatin1(sub))) return -1;
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("MG5284_HOME"), QDir::toNativeSeparators(home.path()));
        env.insert(QStringLiteral("MG5284_STEP"), name);
        env.insert(QStringLiteral("MG_NO_LIVE_CALLS"), QStringLiteral("1"));
        env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
        env.insert(QStringLiteral("USERPROFILE"), QDir::toNativeSeparators(h.filePath(QStringLiteral("user"))));
        env.insert(QStringLiteral("HOME"), QDir::toNativeSeparators(h.filePath(QStringLiteral("user"))));
        env.insert(QStringLiteral("APPDATA"), QDir::toNativeSeparators(h.filePath(QStringLiteral("user/AppData/Roaming"))));
        env.insert(QStringLiteral("LOCALAPPDATA"), QDir::toNativeSeparators(h.filePath(QStringLiteral("user/AppData/Local"))));
        env.insert(QStringLiteral("TEMP"), QDir::toNativeSeparators(h.filePath(QStringLiteral("tmp"))));
        env.insert(QStringLiteral("TMP"), QDir::toNativeSeparators(h.filePath(QStringLiteral("tmp"))));
        QProcess p;
        p.setProcessEnvironment(env);
        p.setProcessChannelMode(QProcess::MergedChannels);
        p.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_mg5284_real_stop"), QStringLiteral("child")});
        const bool ended = p.waitForStarted(30000) && p.waitForFinished(240000);
        *output = QString::fromLocal8Bit(p.readAll());
        if (!ended) {
            p.kill();
            p.waitForFinished(10000);
            return -1;
        }
        return p.exitCode();
    }

private slots:
    void child() {
        const QString name = qEnvironmentVariable("MG5284_STEP");
        if (name.isEmpty()) QSKIP("a step of realStopAndRestart, run only in its child process");
        step(name);
    }

    // FR-013, SC-001, SC-002: killed after the answer arrived, between the take and the store, and after the store; each time the
    // song is opened in a new process. One send, the answer back until it is in the song, the song changed once.
    void realStopAndRestart() {
        QTemporaryDir home;
        QVERIFY(home.isValid());
        QString out;
        for (const char* stop : {"send", "apply-take", "apply-store"}) {  // each killed at its seam, with nothing failed before it
            const int code = runStep(home, QString::fromLatin1(stop), &out);
            QVERIFY2(code == kStopped && !out.contains(QStringLiteral("FAIL!")), qPrintable(QString::fromLatin1(stop) + QStringLiteral(": exit ") + QString::number(code) + QLatin1Char('\n') + out));
        }
        const int code = runStep(home, QStringLiteral("reopen"), &out);
        QVERIFY2(code == 0, qPrintable(QStringLiteral("reopen: exit ") + QString::number(code) + QLatin1Char('\n') + out));
    }
};

MG_QTEST_MAIN(test_mg5284_real_stop, TestMg5284RealStop)
#include "test_mg5284_real_stop.moc"
