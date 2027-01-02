// MG-3774: no live model call outside a consented run. With MG_NO_LIVE_CALLS=1 (CTest sets it for every test) every live
// route refuses before any process start or connection: the Claude Code program (send, usage reader, version probe),
// the Claude API, compatible HTTPS and local LM Studio HTTP. Planted stand-ins only: the fake claude (the test runner,
// which carries the planted marker), the loopback mock server, and a planted script without the marker that would only
// write a file if it were ever started. Nothing real runs; no credential is read.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <memory>

#include "claude_cli_test_util.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/qt/claude_cli.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/private_work_folder.h"
#include "midigenesis/qt/transport_counters.h"
#include "mock_http_server.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using namespace mg::test::cli;

namespace {

// Sets the switch for one scope and puts back the value CTest gave.
struct Switch {
    std::optional<std::string> before = platform::getEnv(kNoLiveCallsVariable);
    explicit Switch(bool on) {
        if (on) platform::setEnv(kNoLiveCallsVariable, "1");
        else platform::unsetEnv(kNoLiveCallsVariable);
    }
    ~Switch() {
        if (before) platform::setEnv(kNoLiveCallsVariable, *before);
        else platform::unsetEnv(kNoLiveCallsVariable);
    }
};

// A planted program without the marker: if it were ever started it would write started.txt and print a version.
QString plantedProgram(const QTemporaryDir& tmp) {
#ifdef _WIN32
    const QString path = tmp.filePath("claude-planted.cmd");
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return QString();
    f.write("@echo started> \"%~dp0started.txt\"\r\n@echo 9.9.9 (Claude Code)\r\n");
#else
    const QString path = tmp.filePath("claude-planted");
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return QString();
    f.write("#!/bin/sh\necho started > \"$(dirname \"$0\")/started.txt\"\necho \"9.9.9 (Claude Code)\"\n");
    (void)f.setPermissions(f.permissions() | QFileDevice::ExeOwner | QFileDevice::ExeUser);
#endif
    f.close();
    return path;
}

bool plantedStarted(const QTemporaryDir& tmp) { return QFileInfo::exists(tmp.filePath("started.txt")); }

ClaudeCliConfig fakeConfig(const QString& record) {
    ClaudeCliConfig c;
    c.program = fakeProgram();
    c.programPrefixArgs = {fakeName()};
    c.timeoutMs = 20000;
    c.idleTimeoutMs = 10000;
    c.environmentSource = cleanEnvironment;
    c.extraEnv = {{"FAKE_CLAUDE_RECORD", record.toStdString()},
                  {"FAKE_CLAUDE_FIXTURE", fixture("success.jsonl").toStdString()},
                  {"FAKE_CLAUDE_MODE", "replay"}};
    return c;
}

CliInvocation invocation() {
    CliInvocation inv;
    inv.model = "claude-opus-5-5";
    inv.systemPrompt = "You are a test system prompt.";
    inv.support.helpNotAsked = true;  // MG-4116: no help is asked in this test
    return inv;
}

struct RouteRig {
    QTemporaryDir tmp;
    std::unique_ptr<CliStudioRoute> route;
    std::int64_t t = 1'800'000'000;
    void open(const CliProgram& p) {
        route = std::make_unique<CliStudioRoute>(tmp.filePath("settings/cli-route.json"), tmp.filePath("data"));
        route->setClock([this] { return t; });
        QVERIFY(route->load().ok());
        QVERIFY(route->choose(true).ok());
        route->setProgram(p);
    }
    CliProgram fake(QStringList extraPrefix = {}) const {
        CliProgram p;
        p.program = fakeProgram();
        p.prefixArgs = QStringList{fakeName()} + extraPrefix;
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_RECORD", tmp.filePath("rec.json").toStdString()},
                      {"FAKE_CLAUDE_FIXTURE", fixture("usage_ok.txt").toStdString()},
                      {"FAKE_CLAUDE_MODE", "usage"},
                      {"FAKE_CLAUDE_USAGE_EXIT", "0"}};
        return p;
    }
    QString lastLogLine() const {
        QFile f(route->usageLogFile());
        if (!f.open(QIODevice::ReadOnly)) return {};
        const auto lines = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        return lines.isEmpty() ? QString() : lines.last();
    }
};

GuardedHttpRequest request(const QString& url, NetworkMode mode, const QString& allowHost = QString()) {
    GuardedHttpRequest r;
    r.url = url;
    r.network.mode = mode;
    if (!allowHost.isEmpty()) r.network.allowlist.push_back(AllowlistEntry{allowHost, 443, QStringLiteral("planted"), false});
    r.body = "{}";
    r.timeoutMs = 5000;
    return r;
}

}  // namespace

class TestClaudeCliLiveGuard : public QObject {
    Q_OBJECT
    const ConsentGiven consentGiven_;  // MG-4672: for the readings on the test's own thread
private slots:
    // AC-2: CTest gave this test the switch; the runner carries the marker the guard looks for.
    void ctestSetsTheSwitchAndRunnersCarryTheMarker() {
        QCOMPARE(QString::fromStdString(platform::getEnv(kNoLiveCallsVariable).value_or("")), QString("1"));
        QVERIFY(noLiveCalls());
        QVERIFY(cliProgramIsPlantedStandIn(fakeProgram()));
        QProcess p;
        p.start(fakeProgram(), {QStringLiteral("--planted-marker")});
        QVERIFY(p.waitForFinished(20000));
        QCOMPARE(QString::fromUtf8(p.readAllStandardOutput()).trimmed(), QString::fromStdString(plantedStandInMarker()));
        QTemporaryDir tmp;
        QVERIFY(!cliProgramIsPlantedStandIn(plantedProgram(tmp)));
    }

    // FR-004: one stderr line per refusal: code, route, target and reason; never prompt text, keys or environment values.
    void refusalLineOnStandardError() {
        QProcess p;
        p.start(fakeProgram(), {QStringLiteral("live_call_guard_check"), QStringLiteral("refusal-line")});
        QVERIFY(p.waitForFinished(20000));
        QCOMPARE(p.exitCode(), 0);
        const QString err = QString::fromUtf8(p.readAllStandardError()).trimmed();
        QCOMPARE(err.count(QLatin1Char('\n')), 0);
        QVERIFY2(err.startsWith("provider.live_refused route=claude_api target=api.anthropic.com:443: MG_NO_LIVE_CALLS=1 is set"),
                 qPrintable(err));
        QVERIFY(!err.contains("PATH") && !err.contains("prompt text"));
    }

    // AC-1: the Claude Code send route.
    void cliSendRefusedForAProgramWithoutTheMarker() {
        Switch on(true);
        QTemporaryDir tmp;
        ClaudeCliConfig c = fakeConfig(tmp.filePath("rec.json"));
        c.program = plantedProgram(tmp);
        c.programPrefixArgs = {};
        const CliRunResult r = runClaudeCli(c, invocation(), "a prompt that must never be sent");
        QCOMPARE(QString::fromStdString(r.failure.code), QString("provider.live_refused"));
        QVERIFY(r.failure.kind == FailureKind::PolicyRefused);  // a refusal, never a switch to another route
        QCOMPARE(QString::fromStdString(cliRunEndName(r.end)), QString("refused"));
        QVERIFY(!r.started);
        QVERIFY(!plantedStarted(tmp));
    }

    // MG-5149: a program that is gone (an update may be replacing it) gets its own reason, never the live-call refusal, in the
    // send and in the studio's check of the program; nothing is recorded for the path. A present file without the marker and a
    // folder are refused by the guard as before, and the stand-in put back at the missing path is accepted.
    void missingProgramIsNotALiveCallRefusal() {
        for (const bool on : {true, false}) {
            Switch s(on);
            QTemporaryDir tmp;
            ClaudeCliConfig c = fakeConfig(tmp.filePath("rec.json"));
            c.program = tmp.filePath("never-there.exe");
            const CliRunResult r = runClaudeCli(c, invocation(), "a prompt that must never be sent");
            QCOMPARE(QString::fromStdString(r.failure.code), QString("cli.binary_unreadable"));
            QVERIFY(!r.started && r.binarySha256.empty());
            const QString said = QString::fromStdString(r.failure.message);
            QVERIFY2(said.contains("wasn't found") && said.contains("may be updating") && !said.contains(tmp.path()), r.failure.message.c_str());

            CliProgram p;
            p.program = c.program;
            p.cliVersion = "9.9.9";
            p.environmentSource = cleanEnvironment;
            auto refusal = CliStudioRoute::confirmProgram(p, false);
            QVERIFY(refusal);
            QCOMPARE(QString::fromStdString(refusal->code), QString("cli.binary_unreadable"));
            QCOMPARE(QString::fromStdString(refusal->message), said);
            QVERIFY(!p.helpProbed && p.support.programSha256.empty() && p.cliVersion == "9.9.9");
        }
        Switch on(true);
        QTemporaryDir tmp;
        CliProgram p;
        p.cliVersion = "9.9.9";
        p.environmentSource = cleanEnvironment;
        const QString folder = tmp.filePath("program-folder.exe");
        QVERIFY(QDir().mkpath(folder));
        for (const QString& present : {folder, plantedProgram(tmp)}) {
            p.program = present;
            const auto refusal = CliStudioRoute::confirmProgram(p, false);
            QVERIFY(refusal);
            QCOMPARE(QString::fromStdString(refusal->code), QString("provider.live_refused"));
        }
        QVERIFY(!plantedStarted(tmp));
        p.program = tmp.filePath("back.exe");
        auto gone = CliStudioRoute::confirmProgram(p, false);
        QVERIFY(gone && gone->code == "cli.binary_unreadable");
        QVERIFY(QFile::copy(fakeProgram(), p.program));
        p.prefixArgs = {fakeName()};
        p.fake = true;  // no stored help
        const auto back = CliStudioRoute::confirmProgram(p, false);
        QVERIFY(!back || (back->code != "cli.binary_unreadable" && back->code != "provider.live_refused"));
    }

    // AC-1 / AC-4: the fake (a planted stand-in) runs the same with the switch on and off.
    void fakeSendUnchangedInBothSettings() {
        std::string outOn, outOff;
        std::vector<std::string> argsOn, argsOff;
        for (const bool on : {true, false}) {
            Switch s(on);
            QTemporaryDir tmp;
            const CliRunResult r = runClaudeCli(fakeConfig(tmp.filePath("rec.json")), invocation(), "p");
            QVERIFY2(r.failure.kind == FailureKind::None, r.failure.code.c_str());
            QVERIFY(r.started && QFileInfo::exists(tmp.filePath("rec.json")));
            (on ? outOn : outOff) = r.out;
            (on ? argsOn : argsOff) = r.args;
        }
        QVERIFY(outOn == outOff && !outOn.empty());
        QVERIFY(argsOn == argsOff);
    }

    // AC-1: the usage reader and the version probe start nothing without the marker.
    void usageReaderAndVersionProbeRefused() {
        Switch on(true);
        RouteRig rig;
        CliProgram p;
        p.program = plantedProgram(rig.tmp);
        p.cliVersion = "9.9.9";
        p.environmentSource = cleanEnvironment;
        rig.open(p);
        const auto u = rig.route->readUsage();
        QVERIFY(!u.ok());
        QCOMPARE(QString::fromStdString(u.error().code), QString("provider.live_refused"));
        QVERIFY(rig.lastLogLine().contains("provider.live_refused"));  // recorded in the usage log
        QVERIFY(!CliStudioRoute::findProgram(p.program));
        QVERIFY(!plantedStarted(rig.tmp));
    }

    // AC-4: with the switch off the version probe of the same planted program runs as before.
    void versionProbeUnchangedWhenOff() {
        Switch off(false);
        QTemporaryDir tmp;
        const QString path = plantedProgram(tmp);
        const auto found = CliStudioRoute::findProgram(path);
        QVERIFY(found);
        QCOMPARE(QString::fromStdString(found->cliVersion), QString("9.9.9"));
        QVERIFY(plantedStarted(tmp));
    }

    // MG-4816: no private folder: Claude Code is found but not started for --version, and the reason comes back instead of
    // "not found"; the studio's own look (ensureProgram) shows it too. Planted fault: 4816-reason-dropped.
    void noFolderIsNotReportedAsNotFound() {
        Switch off(false);
        RouteRig rig;
        const QString path = plantedProgram(rig.tmp), place = QFileInfo(rig.tmp.path()).canonicalFilePath() + "/common";
        QVERIFY(QDir().mkpath(place + "/.claude"));
        PrivateWorkFolder::setCommonPlaceForTest(place);
        const auto realPlaceAgain = qScopeGuard([] { PrivateWorkFolder::setCommonPlaceForTest({}); });
        const auto found = CliStudioRoute::lookForProgram(path);
        QVERIFY(!found.ok());
        QCOMPARE(QString::fromStdString(found.error().code), QString("cli.private_folder"));
        const QString said = QString::fromStdString(found.error().message);
        QVERIFY2(said.startsWith("Claude Code was found but not started: ") && said.contains(".claude"), qPrintable(said));
        QVERIFY(!CliStudioRoute::findProgram(path) && !plantedStarted(rig.tmp));
        CliProgram gone;  // the path is kept, the program is not: as after a restart
        gone.program = path;
        rig.open(gone);
        rig.route->setProgram(std::nullopt);
        QVERIFY(!rig.route->ensureProgram() && !plantedStarted(rig.tmp));
        QCOMPARE(rig.route->announcement(), said);
        const auto usage = rig.route->readUsage();
        QVERIFY(!usage.ok());
        QCOMPARE(QString::fromStdString(usage.error().message), said);
        const auto missing = CliStudioRoute::lookForProgram(rig.tmp.filePath("no-such-program"));
        QCOMPARE(QString::fromStdString(missing.error().message), QString::fromUtf8(kCliNotConnectedText));
    }

    // MG-3915 FR-001 (re-check G2): findProgram itself fills the effort support from the program's --help (the real
    // path; the factory's fake path probes separately). Without this a real effort arm would always be refused.
    void findProgramFillsEffortSupport() {
        Switch off(false);
        QTemporaryDir tmp;
#ifdef _WIN32
        const QString path = tmp.filePath("claude-effort.cmd");
        const QByteArray script = "@echo off\r\nif \"%~1\"==\"--help\" goto help\r\necho 9.9.9 (Claude Code)\r\nexit /b 0\r\n:help\r\n"
                                  "echo Usage: claude [options]\r\necho   -p, --print   Print the response\r\necho   --max-turns ^<n^>   Turn limit\r\n"
                                  "echo   --effort ^<level^>   Effort level for the current session\r\n"
                                  "echo                      (low, medium, high, xhigh, max)\r\nexit /b 0\r\n";
#else
        const QString path = tmp.filePath("claude-effort");
        const QByteArray script = "#!/bin/sh\nif [ \"$1\" = \"--help\" ]; then\n"
                                  "  printf '%s\\n' 'Usage: claude [options]' '  -p, --print   Print the response' '  --max-turns <n>   Turn limit'"
                                  " '  --effort <level>   Effort level for the current session'"
                                  " '                     (low, medium, high, xhigh, max)'\n  exit 0\nfi\necho \"9.9.9 (Claude Code)\"\n";
#endif
        {
            QFile f(path);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(script);
            f.close();
#ifndef _WIN32
            (void)f.setPermissions(f.permissions() | QFileDevice::ExeOwner | QFileDevice::ExeUser);
#endif
        }
        const auto found = CliStudioRoute::findProgram(path);
        QVERIFY(found);
        QCOMPARE(QString::fromStdString(found->cliVersion), QString("9.9.9"));
        QVERIFY(found->helpRead);
        QVERIFY(found->support.effort);
        QCOMPARE(found->support.effortLevels, (std::vector<std::string>{"low", "medium", "high", "xhigh", "max"}));
        QVERIFY(!found->support.maxTurns);  // FR-002: max-turns support is never taken from the listing
        // a help that does not list --effort is read, but leaves effort off (the factory then refuses an effort arm)
        const auto plain = CliStudioRoute::findProgram(plantedProgram(tmp));
        QVERIFY(plain);
        QVERIFY(plain->helpRead);
        QVERIFY(!plain->support.effort);
        QVERIFY(plain->support.effortLevels.empty());
    }

    // AC-1 / AC-4: the fake's usage report still reads under the switch, and the same reading without it.
    void fakeUsageReaderWorksInBothSettings() {
        for (const bool on : {true, false}) {
            Switch s(on);
            RouteRig rig;
            rig.open(rig.fake());
            const auto u = rig.route->readUsage();
            QVERIFY2(u.ok(), u.ok() ? "" : u.error().message.c_str());
            QCOMPARE(u.value().weeklyPercent, 50.0);
        }
    }

    // AC-3: a path-shaped prompt argument (what Git Bash made of /usage) is refused; the fake is not started.
    void usageReaderRefusesAPathShapedArgument() {
        RouteRig rig;
        rig.open(rig.fake({QStringLiteral("-p"), QStringLiteral("C:/Program Files/Git/usage")}));
        const auto u = rig.route->readUsage();
        QVERIFY(!u.ok());
        QCOMPARE(QString::fromStdString(u.error().code), QString("cli.usage.bad_argument"));
        QVERIFY(!QFileInfo::exists(rig.tmp.filePath("rec.json")));
        QVERIFY(rig.lastLogLine().contains("cli.usage.bad_argument"));
    }

    // AC-1: Claude API, compatible HTTPS and an unregistered loopback port: refused before any lookup or network object.
    void httpRoutesRefusedBeforeAnyConnection() {
        Switch on(true);
        std::atomic<bool> cancel{false};
        const TransportCounters before = transportCounters();
        const auto api = guardedPostJson(request("https://api.anthropic.com/v1/messages", NetworkMode::ApprovedRemote,
                                                 "api.anthropic.com"), cancel);
        QCOMPARE(api.decision.code, QString("provider.live_refused"));
        const auto compat = guardedPostJson(request("https://llm.example.org/v1/chat/completions", NetworkMode::ApprovedRemote,
                                                    "llm.example.org"), cancel);
        QCOMPARE(compat.decision.code, QString("provider.live_refused"));
        QVERIFY(!isPlantedHttpTarget("127.0.0.1", 1234));
        const auto local = guardedPostJson(request("http://127.0.0.1:1234/v1/chat/completions", NetworkMode::LocalOnly), cancel);
        QCOMPARE(local.decision.code, QString("provider.live_refused"));
        auto get = request("http://localhost:1234/v1/models", NetworkMode::LocalOnly);
        get.method = "GET";
        QCOMPARE(guardedPostJson(get, cancel).decision.code, QString("provider.live_refused"));
        const TransportCounters after = transportCounters();
        QCOMPARE(after.networkObjects, before.networkObjects);
        QCOMPARE(after.hostLookups, before.hostLookups);
        const auto f = transportFailure(api);
        QVERIFY(f && f->kind == FailureKind::PolicyRefused && f->code == "provider.live_refused");
        // Requests the networking policy refuses keep their own code.
        QCOMPARE(guardedPostJson(request("https://api.anthropic.com/v1/messages", NetworkMode::Offline), cancel).decision.code,
                 QString("net.offline"));
    }

    // AC-4: the planted mock server answers the same sends with the switch on and off.
    void mockServerSendsUnchangedInBothSettings() {
        int sentOn = 0, sentOff = 0;
        QByteArray bodyOn, bodyOff;
        for (const bool on : {true, false}) {
            Switch s(on);
            mgtest::MockHttpServer srv;
            srv.body = R"({"ok":true})";
            std::atomic<bool> cancel{false};
            for (int i = 0; i < 3; ++i) {
                const auto res = guardedPostJson(
                    request(QString("http://127.0.0.1:%1/v1/chat/completions").arg(srv.server.serverPort()), NetworkMode::LocalOnly), cancel);
                QVERIFY2(res.decision.allowed, qPrintable(res.decision.code));
                (on ? bodyOn : bodyOff) = res.body;
            }
            QTRY_COMPARE_WITH_TIMEOUT(srv.requests.size(), 3, 5000);
            (on ? sentOn : sentOff) = static_cast<int>(srv.requests.size());
        }
        QCOMPARE(sentOn, sentOff);
        QCOMPARE(bodyOn, bodyOff);
        QCOMPARE(bodyOn, QByteArray(R"({"ok":true})"));
    }
};

MG_QTEST_MAIN(test_claude_cli_live_guard, TestClaudeCliLiveGuard)
#include "test_claude_cli_live_guard.moc"
