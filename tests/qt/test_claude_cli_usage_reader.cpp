// MG-3662: the automatic usage reader on the studio's Claude Code route, with the fake claude printing planted usage
// reports. Nothing real runs; no credential is read.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

#include "claude_cli_test_util.h"
#include "midigenesis/ai/cli_send_guard.h"
#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/qt/cli_studio_route.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using namespace mg::test::cli;

namespace {
struct Rig {
    QTemporaryDir tmp;
    std::unique_ptr<CliStudioRoute> route;
    std::int64_t t = 1'800'000'000;

    CliProgram program(const char* fixtureName, const char* exitCode = "0", const char* mode = "usage") const {
        CliProgram p;
        p.program = fakeProgram();
        p.prefixArgs = {fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_RECORD", tmp.filePath("rec.json").toStdString()},
                      {"FAKE_CLAUDE_FIXTURE", fixture(fixtureName).toStdString()},
                      {"FAKE_CLAUDE_MODE", mode},
                      {"FAKE_CLAUDE_USAGE_EXIT", exitCode}};
        return p;
    }
    void open(const char* fixtureName = "usage_ok.txt", const char* exitCode = "0", const char* mode = "usage") {
        route = std::make_unique<CliStudioRoute>(tmp.filePath("settings/cli-route.json"), tmp.filePath("data"));
        route->setClock([this] { return t; });
        QVERIFY(route->load().ok());
        QVERIFY(route->choose(true).ok());
        auto s = route->state().settings;
        s.model = "claude-opus-5-5";
        QVERIFY(route->setSettings(s).ok());
        route->setProgram(program(fixtureName, exitCode, mode));
        QVERIFY(route->recordConsent("proj-1").ok());
    }
    QStringList logLines() const {
        QFile f(route->usageLogFile());
        if (!f.open(QIODevice::ReadOnly)) return {};
        return QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    }
    CliSendPreview prepare() {
        auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song");
        return p.ok() ? p.value() : CliSendPreview{};
    }
};
}  // namespace

class TestClaudeCliUsageReader : public QObject {
    Q_OBJECT
private slots:
    void readingFeedsTheGuard() {
        Rig r;
        r.open("usage_ok.txt");
        auto u = r.route->readUsage(3);
        QVERIFY2(u.ok(), u.ok() ? "" : u.error().message.c_str());
        QCOMPARE(u.value().fiveHourPercent, 40.0);
        QCOMPARE(u.value().weeklyPercent, 50.0);
        QCOMPARE(QString::fromStdString(u.value().source), QString("claude /usage"));
        QCOMPARE(u.value().readAt, r.t);
        QCOMPARE(QString::fromStdString(r.route->check(r.prepare(), u.value()).code), QString("allow"));
        // The isolation flags were passed; never --bare.
        QFile rec(r.tmp.filePath("rec.json"));
        QVERIFY(rec.open(QIODevice::ReadOnly));
        const QByteArray recText = rec.readAll();
        QVERIFY(recText.contains("/usage") && recText.contains("--strict-mcp-config") && recText.contains("--no-session-persistence"));
        QVERIFY(!recText.contains("--bare"));
        const QStringList log = r.logLines();
        QCOMPARE(log.size(), 1);
        QVERIFY(log[0].contains("mg.cli_usage_reading/1") && log[0].contains("\"delivered\""));
        QVERIFY(!log[0].contains("Resets 3pm"));  // the report text is not kept
    }

    void weeklyStopAndFiveHourPause() {
        Rig r;
        r.open("usage_week79.txt");
        auto w = r.route->readUsage();
        QVERIFY(w.ok());
        QCOMPARE(QString::fromStdString(r.route->check(r.prepare(), w.value()).code), QString("cli.usage.weekly_stop"));
        Rig p;
        p.open("usage_session96.txt");
        auto s = p.route->readUsage();
        QVERIFY(s.ok());
        QCOMPARE(QString::fromStdString(p.route->check(p.prepare(), s.value()).code), QString("cli.usage.five_hour_pause"));
    }

    void failuresAreNamed() {
        Rig r;
        r.open("usage_malformed.txt");
        auto m = r.route->readUsage();
        QVERIFY(!m.ok());
        QCOMPARE(QString::fromStdString(m.error().code), QString("cli.usage.reader_failed"));
        QVERIFY(QString::fromStdString(m.error().message).contains("not found"));
        r.route->setProgram(r.program("usage_ok.txt", "3"));
        auto e = r.route->readUsage();
        QVERIFY(!e.ok() && QString::fromStdString(e.error().message).contains("exit 3"));
        r.route->setUsageReadTimeoutMs(1500);
        r.route->setProgram(r.program("usage_ok.txt", "0", "usage_hang"));
        auto h = r.route->readUsage();
        QVERIFY(!h.ok() && QString::fromStdString(h.error().message).contains("no answer"));
        // A failure leaves no reading: the guard refuses the send.
        r.route->setProgram(r.program("usage_ok.txt"));
        QCOMPARE(QString::fromStdString(r.route->check(r.prepare(), std::nullopt).code), QString("cli.usage.unknown"));
        r.route->setProgram(std::nullopt);
        auto missing = r.route->readUsage();
        QVERIFY(!missing.ok() && QString::fromStdString(missing.error().code) == "cli.usage.reader_failed");
        // One log line per attempt, in order.
        QCOMPARE(r.logLines().size(), 4);
    }

    void apiKeyVariableRefusesBeforeStart() {
        Rig r;
        r.open("usage_ok.txt");
        CliProgram prog = r.program("usage_ok.txt");
        prog.environmentSource = [] {
            auto m = cleanEnvironment();
            m["ANTHROPIC_API_KEY"] = "sk-planted-value-never-logged";
            return m;
        };
        r.route->setProgram(prog);
        auto u = r.route->readUsage();
        QVERIFY(!u.ok());
        QCOMPARE(QString::fromStdString(u.error().code), QString("cli.usage.api_key_set"));
        QVERIFY(!QFile::exists(r.tmp.filePath("rec.json")));  // nothing started
        const QStringList log = r.logLines();
        QCOMPARE(log.size(), 1);
        QVERIFY(log[0].contains("ANTHROPIC_API_KEY") && !log[0].contains("sk-planted"));
    }
};

MG_QTEST_GUILESS_MAIN(test_claude_cli_usage_reader, TestClaudeCliUsageReader)
#include "test_claude_cli_usage_reader.moc"
