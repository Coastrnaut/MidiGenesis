// MG-3910 cli.factory_reset_wait: `midigenesis_ws factory run|interleave --auto-usage --wait-for-reset` as a real process
// over the fake Claude Code program (absolute path; every record a mock; no model, no network). The planted usage report
// is a file this test replaces while the run waits. The timing rules are checked with a planted clock in
// core.factory_reset_wait; here the poll interval is one second (test option --fake-reset-poll-seconds).
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSaveFile>
#include <QDirIterator>
#include <QTemporaryDir>
#include <QThread>
#include <cstdio>
#include <string>

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const QString kWs = QStringLiteral(MG_WS_EXE);

QByteArray read(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
// Replaces a file in one step, so the fake never reads half a report; tried again while the fake has it open.
void write(const QString& path, const QByteArray& bytes) {
    for (int i = 0; i < 200; ++i) {
        QSaveFile f(path);
        if (f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() && f.commit()) return;
        QThread::msleep(20);
    }
    check(false, "could not write " + path.toStdString());
}

const QByteArray kFull = "Current session: 10%\nCurrent week (all models): 100%\n";
const QByteArray kReset = "Current session: 0%\nCurrent week (all models): 2%\n";
const QByteArray kModelReply = "I can help you check your usage. The /usage command shows how much of your plan is used.\n";

// One planted batch in its own folder.
struct Batch {
    QString dir, run, report, starts;

    Batch(const QString& root, const QString& name, int songs) : dir(root + "/" + name) {
        QDir().mkpath(dir);
        run = dir + "/run";
        report = dir + "/report.txt";
        starts = dir + "/starts.txt";
        write(dir + "/arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                                 R"J("max_tokens":8192,"pause_limit":90,"cli_version":"0.0.0-fake (Claude Code)"})J");
        QByteArray cells;
        for (int i = 1; i <= songs; ++i)
            cells += (i > 1 ? "," : "") + QStringLiteral(R"({"number":%1,"title":"Song %1","brief":"funk song %1","seed":%1})").arg(i).toUtf8();
        write(dir + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[)" + cells + "]}");
        write(report, kFull);
    }
    void start(QProcess& p, const QStringList& args) const {
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        for (const QString& k : env.keys())  // a developer's shell may carry credentials; none reach the runner
            if (k.startsWith("ANTHROPIC_", Qt::CaseInsensitive) || k.startsWith("CLAUDE_", Qt::CaseInsensitive) ||
                k.startsWith("AWS_", Qt::CaseInsensitive) || k.startsWith("FAKE_CLAUDE_", Qt::CaseInsensitive))
                env.remove(k);
        env.remove("MG_BUILD_TOKEN_DIR");
        env.insert("HOME", dir);
        env.insert("USERPROFILE", dir);
        env.insert("MG_FACTORY_USAGE_RETRY_MS", "50");
        env.insert("FAKE_CLAUDE_FIXTURE", QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"));
        env.insert("FAKE_CLAUDE_USAGE_FIXTURE", report);
        env.insert("FAKE_CLAUDE_COUNT", starts);  // only the usage reader passes it on
        env.insert("FAKE_CLAUDE_RECORD", dir + "/received.json");  // only a send passes it on
        p.setProcessEnvironment(env);
        p.start(kWs, args);
    }
    // Runs a command to its end; returns "<exit code>\n<output>".
    QString command(const QStringList& args) const {
        QProcess p;
        start(p, args);
        p.waitForFinished(120000);
        return QString::number(p.exitCode()) + "\n" + p.readAllStandardOutput() + p.readAllStandardError();
    }
    void approve(const QString& planText, const QString& folder) const {
        const QString sha = planText.mid(planText.indexOf("plan sha256 ") + 12, 64);
        check(command({"factory", "consent", "--run", folder, "--plan-sha256", sha}).startsWith("0\n"), "consent recorded");
    }
    void plan() const {
        approve(command({"factory", "plan", "--arm", dir + "/arm.json", "--pool", dir + "/pool.json", "--run", run}), run);
    }
    QStringList waitArgs() const {
        return {"factory", "run", "--arm", dir + "/arm.json", "--pool", dir + "/pool.json", "--run", run, "--fake-claude",
                QStringLiteral(MG_FAKE_CLAUDE), "--auto-usage", "--wait-for-reset", "--fake-reset-poll-seconds", "1"};
    }
    // True once `folder` shows a wait with at least one poll made.
    static bool waiting(const QString& folder) {
        QElapsedTimer t;
        for (t.start(); t.elapsed() < 90000; QThread::msleep(50))
            if (QJsonDocument::fromJson(read(folder + "/status.json")).object().value("waiting").toObject().value("polls").toInt() >= 1) return true;
        return false;
    }
    int usageReads() const { return static_cast<int>(read(starts).split('\n').count("-p /usage")); }
    // The songs that reached the program: the starts in the event logs, and at least one when the fake received a request.
    int sends() const {
        int n = 0;
        for (QDirIterator it(dir, {"events.log"}, QDir::Files, QDirIterator::Subdirectories); it.hasNext();)
            n += static_cast<int>(read(it.next()).count("\tstart\t"));
        return (n > 0) == QFile::exists(dir + "/received.json") ? n : -1;
    }
};

int finish(QProcess& p, QString& out) {
    if (!p.waitForFinished(120000)) {
        p.kill();
        p.waitForFinished(5000);
        return -1;
    }
    out = QString::fromUtf8(p.readAllStandardOutput() + p.readAllStandardError());
    return p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -2;
}
}  // namespace

MG_TEST_MAIN_ARGS(factory_reset_wait, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString root = tmp.path();
    QString out;

    {  // weekly 100%, visible while it waits, then the reset: every song is sent once
        Batch b(root, "reset", 3);
        b.plan();
        QProcess p;
        b.start(p, b.waitArgs());
        check(Batch::waiting(b.run), "the run waits");
        const QString status = b.command({"factory", "status", "--run", b.run});
        const QString watch = b.command({"factory", "watch", "--run", b.run, "--once"});
        check(status.contains("run paused cli.usage.weekly_full") && status.contains("waiting for the usage reset since") && status.contains("at the latest until"),
              "status shows the wait");
        check(watch.startsWith("0\n") && watch.contains("waiting for the usage reset since"), "watch goes on during the wait");
        check(p.state() == QProcess::Running && b.sends() == 0, "nothing was sent while waiting; the runner lives");
        write(b.report, kReset);
        const int code = finish(p, out);
        check(code == 0 && out.contains("run done") && b.sends() == 3 && out.contains("(sends 3)"), "after the reset the three songs are sent once");
        const QByteArray events = read(b.run + "/events.log");
        check(events.count("\treset_resume\t") == 1 && events.count("\treset_poll\t") >= 2 && events.count("\tstart\t") == 3 && !events.contains("\tstop\t"),
              "the event log holds the polls, one boundary and three sends");
        check(read(b.run + "/usage-log.jsonl").trimmed().split('\n').size() == b.usageReads(), "every usage reading is one line of the usage log");
    }
    {  // STOP ends the wait
        Batch b(root, "stop", 1);
        b.plan();
        QProcess p;
        b.start(p, b.waitArgs());
        check(Batch::waiting(b.run), "stop: the run waits");
        (void)b.command({"factory", "stop", "--run", b.run});
        check(finish(p, out) == 5 && out.contains("factory.stop_file") && b.sends() == 0, "factory stop ends the wait, nothing sent");
    }
    {  // an answer that looks like a model reply ends the polling after exactly one start
        Batch b(root, "reply", 1);
        b.plan();
        QProcess p;
        b.start(p, b.waitArgs());
        check(Batch::waiting(b.run), "reply: the run waits");
        write(b.report, kModelReply);
        check(finish(p, out) == 4 && out.contains("factory.usage_unknown") && out.contains("cli.usage.reader_model_reply_suspected") &&
                  out.contains("no further usage reading is made"),
              "a model-like reply keeps the run paused and says so");
        check(read(b.run + "/usage-log.jsonl").count("possible_send") == 1 && b.sends() == 0, "it was asked once, nothing was sent");
    }
    {  // the longest wait
        Batch b(root, "expired", 1);
        b.plan();
        QProcess p;
        b.start(p, b.waitArgs() << "--fake-reset-max-wait-seconds" << "3");
        check(finish(p, out) == 4 && out.contains("factory.reset_wait_expired") && b.sends() == 0, "the longest wait ends paused, nothing sent");
    }
    {  // interleave: the position that is due waits, then both runs are sent
        Batch b(root, "interleave", 1);
        write(b.dir + "/il.json", R"({"schema":"mg.factory.interleave/1","order_seed":7,"runs":[)"
                                  R"({"name":"a","arm":"arm.json","pool":"pool.json","run":"ilA"},)"
                                  R"({"name":"b","arm":"arm.json","pool":"pool.json","run":"ilB"}]})");
        const QStringList il = {"factory", "interleave", "--plan", b.dir + "/il.json", "--out", b.dir + "/ilOut", "--fake-claude",
                                QStringLiteral(MG_FAKE_CLAUDE), "--auto-usage"};
        for (const QString& line : b.command(QStringList(il) << "--dry-run").split('\n'))
            if (line.startsWith("run ")) b.approve(line, b.dir + "/il" + line.section(' ', 1, 1).toUpper());
        QProcess p;
        b.start(p, QStringList(il) << "--wait-for-reset" << "--fake-reset-poll-seconds" << "1");
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < 90000 && !read(b.dir + "/ilA/status.json").contains("waiting") && !read(b.dir + "/ilB/status.json").contains("waiting"))
            QThread::msleep(50);
        check(b.sends() == 0, "interleave: nothing sent at the limit");
        write(b.report, kReset);
        check(finish(p, out) == 0 && out.contains("interleave done") && b.sends() == 2, "interleave: both positions sent after the reset");
    }
    {  // refusals: exit 2, cli.usage, nothing written
        Batch b(root, "refused", 1);
        const QStringList base = {"--arm", b.dir + "/arm.json", "--pool", b.dir + "/pool.json", "--run", b.run, "--fake-claude", QStringLiteral(MG_FAKE_CLAUDE)};
        const QStringList run = QStringList{"factory", "run"} + base;
        const QList<QStringList> wrong = {
            QStringList(run) << "--wait-for-reset",
            QStringList(run) << "--auto-usage" << "--reset-poll-minutes" << "10",
            QStringList(run) << "--auto-usage" << "--wait-for-reset" << "--reset-poll-minutes" << "4",
            QStringList(run) << "--auto-usage" << "--wait-for-reset" << "--reset-poll-minutes" << "121",
            QStringList(run) << "--auto-usage" << "--wait-for-reset" << "--reset-max-wait-hours" << "0",
            QStringList(run) << "--auto-usage" << "--wait-for-reset" << "--reset-max-wait-hours" << "193",
            QStringList(run) << "--auto-usage" << "--wait-for-reset" << "--reset-poll-minutes" << "120" << "--reset-max-wait-hours" << "1",
            QStringList{"factory", "rerun"} + base + QStringList{"--cell", "1", "--auto-usage", "--wait-for-reset"},
            {"factory", "run", "--arm", b.dir + "/arm.json", "--pool", b.dir + "/pool.json", "--run", b.run, "--auto-usage", "--wait-for-reset",
             "--fake-reset-poll-seconds", "1"},
        };
        for (const QStringList& args : wrong) {
            const QString said = b.command(args);
            check(said.startsWith("2\n") && said.contains("cli.usage") && !QDir(b.run).exists(),
                  "refused before anything is written: " + args.mid(8).join(' ').toStdString());
        }
        check(read(b.starts).isEmpty(), "a refused command starts no program");
        check(b.command({"factory", "--help"}).contains("--wait-for-reset"), "the help names the flag");
    }

    if (failures == 0) std::printf("factory_reset_wait: OK\n");
    return failures == 0 ? 0 : 1;
}
