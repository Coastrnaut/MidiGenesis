// MG-4999 (ruling 359, research JPEND XII sentences for MG-4080 AC-3): the studio's Claude Code route stops no healthy call for
// being silent. Only the fake claude (mg_core_tests fake_claude_cli) is started, never the real program.
//   ac01 limits equal: the shipped idle limit equals the shipped wall limit (600 s), and the no-output notice time is the
//        factory's 300 s;
//   ac01 silent reply kept: with the shipped limits scaled by 1/30 (20 s each), a stand-in that is silent for 5 s before
//        each of its three lines (longer than the old 120 s idle limit scaled the same way, 4 s) gives the whole reply, with
//        one start; the call record holds the system prompt only as its hash;
//   ac01 wall stop once: a stand-in that never writes is stopped at the wall limit (cli.timeout), counted once and not
//        started again.
// Nothing is sent again by itself in any case.
#include "mg_test_main.h"
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>
#include <chrono>
#include <thread>

#include "claude_cli_test_util.h"
#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/qt/cli_studio_route.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using namespace mg::test::cli;

namespace {

constexpr std::int64_t kT0 = 1800000000;
constexpr int kScale = 30;              // 600 s -> 20 s
constexpr int kOldIdleMs = 120000;      // the limit before MG-4999
const char* kSystem = "You edit songs. MG-4999 system words.";

struct Rig {
    QTemporaryDir tmp;
    std::int64_t t = kT0;
    std::unique_ptr<CliStudioRoute> route;
    QString project() const { return tmp.filePath("project"); }
    void open(const char* mode, int wallMs, int idleMs) {
        route = std::make_unique<CliStudioRoute>(tmp.filePath("settings/cli-route.json"), tmp.filePath("data"));
        route->setClock([this] { return t; });
        QVERIFY(route->load().ok());
        if (!route->state().chosen) QVERIFY(route->choose(true).ok());
        auto s = route->state().settings;
        s.model = "claude-opus-5-5";
        QVERIFY(route->setSettings(s).ok());
        CliProgram p;
        p.program = fakeProgram();
        p.prefixArgs = {fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_RECORD", tmp.filePath("fake-record.json").toStdString()},
                      {"FAKE_CLAUDE_FIXTURE", fixture("success.jsonl").toStdString()},
                      {"FAKE_CLAUDE_MODE", mode}};
        p.timeoutMs = wallMs;
        p.idleTimeoutMs = idleMs;
        route->setProgram(p);
        QVERIFY(route->recordConsent("proj-1").ok());
    }
    CliSendOutcome send() {
        auto p = route->prepare("proj-1", project(), "section_edit", kSystem, "make the chorus brighter", mg::ai::SongContent::noSong());
        if (!p) qWarning("prepare: %s", p.error().code.c_str());
        return route->send(p.ok() ? p.value() : CliSendPreview{}, UsageReading{40, 30, t, "entered"});
    }
};

std::string fixtureResultText(const char* name) {
    CliExpectations e;
    e.model = "claude-opus-5-5";
    return parseCliStream(readAll(fixture(name)).toStdString(), e, true).response.text;
}

}  // namespace

class TestClaudeCliMg4999IdleWall : public QObject {
    Q_OBJECT
private slots:
    void limitsEqual() {
        const CliProgram shipped;
        QCOMPARE(shipped.timeoutMs, 600000);
        QCOMPARE(shipped.idleTimeoutMs, shipped.timeoutMs);
        QCOMPARE(static_cast<std::int64_t>(shipped.noOutputMs), mg::ai::factory::kNoOutputSeconds * 1000);
        qInfo("mg4999 ac01: shipped idle limit %d ms == wall limit %d ms; notice after %d ms", shipped.idleTimeoutMs, shipped.timeoutMs, shipped.noOutputMs);
    }
    void silentReplyKept() {
        const CliProgram shipped;
        const int wall = shipped.timeoutMs / kScale, idle = shipped.idleTimeoutMs / kScale, oldIdle = kOldIdleMs / kScale;
        constexpr int kGapMs = 5000;
        QVERIFY2(kGapMs > oldIdle && 3 * kGapMs < wall, "the stand-in's silences are longer than the old idle limit and end before the wall limit");
        Rig r;
        r.open("slow:5000", wall, idle);
        const std::string expected = fixtureResultText("success.jsonl");
        QVERIFY(!expected.empty());
        const auto out = r.send();
        QVERIFY(out.started);
        QVERIFY2(out.response.ok, out.response.failure.code.c_str());
        QCOMPARE(QString::fromStdString(out.response.text), QString::fromStdString(expected));
        QCOMPARE(r.route->programStarts(), 1);
        // FR-006: the system prompt is in the record only as its hash.
        const std::string flags = out.callRecord["flags"].dump();
        QVERIFY2(flags.find("sha256:") != std::string::npos, flags.c_str());
        QVERIFY2(flags.find(kSystem) == std::string::npos, "the system prompt's text is not recorded");
        qInfo("mg4999 ac01: three silences of %d ms (old idle limit %d ms scaled) gave the whole reply, 1 start", kGapMs, oldIdle);
    }
    void wallStopOnce() {
        Rig r;
        r.open("silent_hang", 1500, 1500);
        const auto out = r.send();
        QVERIFY(out.started);
        QVERIFY(!out.response.ok);
        QCOMPARE(QString::fromStdString(out.response.failure.code), QString("cli.timeout"));
        QCOMPARE(out.callNumber, 1);
        std::this_thread::sleep_for(std::chrono::milliseconds(2000));  // nothing starts again by itself
        QCOMPARE(r.route->programStarts(), 1);
        qInfo("mg4999 ac01: a call silent to its wall limit ends with cli.timeout, counted once, not started again");
    }
};

MG_QTEST_MAIN(test_claude_cli_mg4999_idle_wall, TestClaudeCliMg4999IdleWall)
#include "test_claude_cli_mg4999_idle_wall.moc"
