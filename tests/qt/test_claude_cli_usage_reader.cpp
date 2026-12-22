// MG-3662: the automatic usage reader on the studio's Claude Code route, with the fake claude printing planted usage
// reports. Nothing real runs; no credential is read.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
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
                      {"FAKE_CLAUDE_COUNT", tmp.filePath("starts.txt").toStdString()},  // MG-3908: one line per start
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
    // MG-3908: the fake's starts, one line each (its arguments joined by spaces).
    QStringList starts() const {
        QFile f(tmp.filePath("starts.txt"));
        if (!f.open(QIODevice::ReadOnly)) return {};
        return QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    }
    // The recorded argv (the fake records the arguments after its own name, the stand-in prefix).
    QStringList recordedArgs() const {
        QFile rec(tmp.filePath("rec.json"));
        if (!rec.open(QIODevice::ReadOnly)) return {};
        const QJsonArray a = QJsonDocument::fromJson(rec.readAll()).object().value("args").toArray();
        QStringList out;
        for (const auto& v : a) out << v.toString();
        return out;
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
        // MG-3908: exactly `-p /usage` after the fake's name; no other argument (none can be read as a prompt), never --bare.
        QCOMPARE(r.recordedArgs(), QStringList({"-p", "/usage"}));
        QCOMPARE(r.starts().size(), 1);
        const QStringList log = r.logLines();
        QCOMPARE(log.size(), 1);
        QVERIFY(log[0].contains("mg.cli_usage_reading/1") && log[0].contains("\"delivered\""));
        QVERIFY(!log[0].contains("Resets 3pm"));  // the report text is not kept
    }

    void weeklyStopAndFiveHourPause() {
        Rig r;
        r.open("usage_week100.txt");  // MG-3907: the weekly stop is 100%
        auto w = r.route->readUsage();
        QVERIFY(w.ok());
        QCOMPARE(QString::fromStdString(r.route->check(r.prepare(), w.value()).code), QString("cli.usage.weekly_stop"));
        Rig s79;
        s79.open("usage_week79.txt");  // MG-3907: 79% no longer stops
        auto w79 = s79.route->readUsage();
        QVERIFY(w79.ok());
        QCOMPARE(QString::fromStdString(s79.route->check(s79.prepare(), w79.value()).code), QString("allow"));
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
        QCOMPARE(r.starts().size(), 0);  // MG-3908: zero starts
        const QStringList log = r.logLines();
        QCOMPARE(log.size(), 1);
        QVERIFY(log[0].contains("ANTHROPIC_API_KEY") && !log[0].contains("sk-planted"));
    }

    // ---- MG-3908: planted cases over the fake (never the real claude; MG_NO_LIVE_CALLS=1 lets only the stand-in start) ----
    void plantedCasesMg3908() {
        qputenv("MG_NO_LIVE_CALLS", "1");
        struct Case {
            const char* fixture;
            const char* exitCode;
            const char* code;  // "" = a reading
        };
        const Case cases[] = {
            {"usage_week_only.txt", "0", ""},
            {"usage_ok.txt", "0", ""},
            {"usage_model_reply.txt", "0", "cli.usage.reader_model_reply_suspected"},
            {"usage_empty.txt", "0", "cli.usage.reader_failed"},
            {"usage_ok.txt", "2", "cli.usage.reader_failed"},
        };
        for (const Case& c : cases) {
            Rig r;
            r.open(c.fixture, c.exitCode);
            auto u = r.route->readUsage();
            QVERIFY2(QString(c.code).isEmpty() == u.ok(), c.fixture);
            if (!u.ok()) QCOMPARE(QString::fromStdString(u.error().code), QString(c.code));
            QCOMPARE(r.recordedArgs(), QStringList({"-p", "/usage"}));
            QCOMPARE(r.starts().size(), 1);  // the studio route never retries
            const QStringList log = r.logLines();
            QCOMPARE(log.size(), 1);
            const QJsonObject line = QJsonDocument::fromJson(log[0].toUtf8()).object();
            QCOMPARE(line.value("auth_mode").toString(), QString("subscription"));
            QCOMPARE(line.value("possible_send").toBool(false), QString(c.code) == "cli.usage.reader_model_reply_suspected");
            QVERIFY(!log[0].contains("I can help"));  // never the text
            // Research (MG-3908): its own line with the UTC time and the exit code.
            QVERIFY(line.value("at_utc").toString().endsWith("Z"));
            QCOMPARE(line.value("exit_code").toInt(-1), QString(c.exitCode).toInt());
            if (QString(c.fixture) == "usage_week_only.txt")
                QVERIFY(!u.value().fiveHourReported && u.value().weeklyPercent == 0);
            if (u.ok() && QString(c.fixture) == "usage_ok.txt") QVERIFY(u.value().fiveHourReported);
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_claude_cli_usage_reader, TestClaudeCliUsageReader)
#include "test_claude_cli_usage_reader.moc"
