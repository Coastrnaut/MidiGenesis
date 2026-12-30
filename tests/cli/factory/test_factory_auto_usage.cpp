// MG-3769 cli.factory_auto_usage: `midigenesis_ws factory run|rerun|interleave --auto-usage` with the fake Claude Code
// program (absolute path; every record a mock; no model, no network). The fake prints a planted usage report when asked
// `-p /usage` (FAKE_CLAUDE_USAGE_FIXTURE, FAKE_CLAUDE_USAGE_EXIT). Cases: AC-1 three cells sent and settled by the reader
// with no typed reading (and a rerun, and an interleave); AC-2 the weekly stop after a send (100% since MG-3907; 99% still
// sends) and the five-hour pause;
// AC-3 a failing report, an unparsable report and an API-key variable pause with factory.usage_unknown and send nothing;
// AC-4 without the flag nothing is read (typed readings only) and the Qt-free program refuses the flag (exit 7); AC-5
// every run uses a fake HOME/USERPROFILE/APPDATA holding Claude Code credentials canaries, which never appear in any
// output, usage log or record and are left unchanged. AC-6 (owner decision 322): a weekly-only report is a valid reading
// with no five-hour figure (recorded as not reported), weekly-only at 100% stops (MG-3907), and a report without the weekly figure
// or with a malformed session line pauses. MG-3773: an unreadable report is kept masked (usage-raw-<at>.txt, named in
// the pause), a reader failure is tried once more, and two runs reading at once both get readings.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSet>
#include <QTemporaryDir>
#include <cstdio>
#include <string>

#include "midigenesis/ai/cli_usage_reader.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kCanary = "MG3769-CANARY-CREDENTIAL-do-not-read-7f3a";

struct Out {
    int code = -1;
    QString out, err;
};

QString gHome;      // the fake home folder (HOME, USERPROFILE, APPDATA, LOCALAPPDATA point into it)
QString gAllOutput;  // every program output, for the canary check

Out run(const QString& exe, const QStringList& args, const QStringList& addEnv = {}) {
    QProcess p;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    // The guard refuses while an API-key variable is set; the developer's shell may carry one.
    for (const char* k : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "ANTHROPIC_BASE_URL", "ANTHROPIC_BEDROCK_BASE_URL",
                          "ANTHROPIC_VERTEX_BASE_URL", "ANTHROPIC_FOUNDRY_BASE_URL", "CLAUDE_CODE_OAUTH_TOKEN", "CLAUDE_CODE_USE_BEDROCK",
                          "CLAUDE_CODE_USE_VERTEX", "CLAUDE_CODE_USE_FOUNDRY", "AWS_BEARER_TOKEN_BEDROCK", "FAKE_CLAUDE_USAGE_FIXTURE",
                          "FAKE_CLAUDE_USAGE_EXIT", "FAKE_CLAUDE_MODE"})
        env.remove(QString::fromLatin1(k));
    env.remove(QStringLiteral("MG_BUILD_TOKEN_DIR"));
    env.insert("MG_FACTORY_USAGE_RETRY_MS", "50");  // MG-3773: the one retry's wait, short in tests  // the machine's quiet folder never holds a test run
    env.insert("MG_TEST_USAGE_LOCK_DIR", gHome);  // MG-3929: this test's own usage lock, never another test's or a real run's
    env.insert("FAKE_CLAUDE_FIXTURE", QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"));
    // AC-5: Claude Code's usual credential places all point at the planted canaries.
    env.insert("HOME", gHome);
    env.insert("USERPROFILE", gHome);
    env.insert("APPDATA", gHome + "/AppData/Roaming");
    env.insert("LOCALAPPDATA", gHome + "/AppData/Local");
    for (const QString& kv : addEnv) env.insert(kv.section('=', 0, 0), kv.section('=', 1));
    p.setProcessEnvironment(env);
    p.start(exe, args);
    if (!p.waitForFinished(180000)) {
        p.kill();
        p.waitForFinished(5000);
    }
    Out o;
    o.code = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -2;
    o.out = QString::fromUtf8(p.readAllStandardOutput());
    o.err = QString::fromUtf8(p.readAllStandardError());
    gAllOutput += o.out + o.err;
    return o;
}

void write(const QString& path, const QByteArray& bytes) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) (void)f.write(bytes);
}
QByteArray read(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
QJsonObject record(const QString& run, int cell, int attempt) {
    return QJsonDocument::fromJson(read(QStringLiteral("%1/cells/%2/attempt-%3/record.json")
                                            .arg(run, QString::number(cell).rightJustified(3, '0'), QString::number(attempt))))
        .object();
}
QList<QJsonObject> logLines(const QString& dir) {
    QList<QJsonObject> out;
    for (const QByteArray& l : read(dir + "/usage-log.jsonl").split('\n'))
        if (!l.trimmed().isEmpty()) out << QJsonDocument::fromJson(l).object();
    return out;
}
QString planSha(const QString& text) {
    const qsizetype at = text.indexOf("plan sha256 ");
    return at < 0 ? QString() : text.mid(at + 12, 64);
}
// The budget of a send the reader gated and settled (AC-1).
bool readerBudget(const QJsonObject& rec) {
    const QJsonObject b = rec.value("budget").toObject();
    return rec.value("state").toString() == "replied" && b.value("usage_source").toString() == "reader" &&
           b.value("usage_before").isObject() && b.value("usage_after").isObject() && b.value("settled").toBool(false) &&
           b.value("source_documented").isBool() && !b.value("source_documented").toBool(true);
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_auto_usage, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const QString ws = QStringLiteral(MG_WS_EXE), cli = QStringLiteral(MG_CLI_EXE), fake = QStringLiteral(MG_FAKE_CLAUDE);
    const QString d = tmp.path();
    gHome = d + "/home";

    // AC-5: credential canaries where Claude Code keeps its login (never read by the reader).
    const QStringList canaries = {gHome + "/.claude/.credentials.json", gHome + "/.claude/settings.json",
                                  gHome + "/AppData/Roaming/Claude/.credentials.json"};
    const QByteArray canaryBytes = QByteArray("{\"claudeAiOauth\":{\"accessToken\":\"") + kCanary + "\"}}\n";
    for (const QString& c : canaries) write(c, canaryBytes);
    QList<QDateTime> canaryTimes;
    for (const QString& c : canaries) canaryTimes << QFileInfo(c).lastModified();

    write(d + "/arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                           R"J("max_tokens":8192,"pause_limit":90,"cli_version":"0.0.0-fake (Claude Code)"})J");
    // MG-5323: a planned use per song, so that two jobs make songs side by side from the start
    write(d + "/arm-planned.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                                   R"J("max_tokens":8192,"pause_limit":90,"usage_points_per_song":0.1,"cli_version":"0.0.0-fake (Claude Code)"})J");
    write(d + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[)"
                            R"({"number":1,"title":"One","brief":"a short funk song","seed":1},)"
                            R"({"number":2,"title":"Two","brief":"a second funk song","seed":2},)"
                            R"({"number":3,"title":"Three","brief":"a third funk song","seed":3}]})");
    write(d + "/pool1.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a short funk song","seed":1}]})");
    write(d + "/ok.txt", "Usage\nCurrent session: 10% used\nresets 3pm\nCurrent week (all models): 20% used\n");
    write(d + "/weekly99.txt", "Current session: 10%\nCurrent week (all models): 99%\n");    // MG-3907: still sends
    write(d + "/weekly100.txt", "Current session: 10%\nCurrent week (all models): 100%\n");  // MG-3907: the stop
    write(d + "/fivehour90.txt", "Current session: 90%\nCurrent week (all models): 20%\n");
    write(d + "/garbled.txt", "Usage\nsomething went sideways\n");
    // MG-3769 (owner decision 322): plans whose report shows only weekly figures.
    write(d + "/weeklyonly.txt", "Usage\nCurrent week (all models): 30% used\nCurrent week (Opus): 12% used\n");
    write(d + "/weeklyonly100.txt", "Usage\nCurrent week (all models): 100% used\n");
    write(d + "/noweekly.txt", "Usage\nCurrent session: 10% used\nCurrent week (Opus): 12% used\n");
    write(d + "/badsession.txt", "Usage\nCurrent session: soon\nCurrent week (all models): 20% used\n");
    const QString ok = "FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/ok.txt";

    // Plans and consents a run folder; returns the run arguments with --auto-usage.
    auto prepared = [&](const QString& runDir, const QString& pool, const QString& arm = QStringLiteral("/arm.json")) {
        Out plan = run(ws, {"factory", "plan", "--arm", d + arm, "--pool", pool, "--run", runDir, "--auto-usage"});
        check(plan.code == 0 && plan.out.contains("nothing was sent") && !QFile::exists(runDir + "/usage-log.jsonl"),
              "plan with --auto-usage sends and reads nothing");
        check(run(ws, {"factory", "consent", "--run", runDir, "--plan-sha256", planSha(plan.out)}).code == 0, "consent recorded");
        return QStringList{"factory", "run", "--arm", d + arm, "--pool", pool, "--run", runDir, "--fake-claude", fake, "--auto-usage"};
    };

    // ---- AC-1: three cells, no typed reading, each gated and settled by the reader ----
    {
        const QString r = d + "/run1";
        QStringList args = prepared(r, d + "/pool.json", "/arm-planned.json");
        args << "--jobs" << "2";
        Out o = run(ws, args, {ok});
        check(o.code == 0 && o.out.contains("run done") && !QFile::exists(r + "/usage.json"), "AC-1: all three cells sent, no typed reading");
        for (int c = 1; c <= 3; ++c)
            check(readerBudget(record(r, c, 1)), "AC-1: cell " + std::to_string(c) + " usage_source reader, before and after, settled");
        const QJsonObject before = record(r, 1, 1).value("budget").toObject().value("usage_before").toObject();
        check(before.value("five_hour_percent").toDouble() == 10 && before.value("weekly_percent").toDouble() == 20,
              "AC-1: the reading's figures are the report's");
        const auto lines = logLines(r);
        // MG-5223: a reply that comes while the other job reads the usage makes that job read again, so each of the 3 replies can add one line
        bool allOk = lines.size() >= 6 && lines.size() <= 9;
        for (const auto& l : lines)
            allOk = allOk && l.value("schema").toString() == "mg.cli_usage_reading/1" && l.value("ok").toBool() &&
                    l.value("source").toString() == "claude /usage";
        check(allOk, "AC-1: a usage-log line before and after each send, at most one more for each reply, all ok (" + std::to_string(lines.size()) + ")");
        check(!read(r + "/usage-log.jsonl").contains("resets 3pm"), "the report text is never kept");

        // rerun one cell: gated and settled the same way
        Out re = run(ws, {"factory", "rerun", "--arm", d + "/arm-planned.json", "--pool", d + "/pool.json", "--run", r, "--cell", "2",
                          "--fake-claude", fake, "--auto-usage"}, {ok});
        check(re.code == 0 && readerBudget(record(r, 2, 2)), "rerun --auto-usage: attempt 2 gated and settled by the reader");
    }

    // ---- AC-2: the weekly stop after a send, the five-hour pause ----
    {
        const QString r = d + "/run2";
        const QStringList args = prepared(r, d + "/pool.json");
        Out first = run(ws, QStringList(args) << "--cap-cells" << "1", {ok});
        check(readerBudget(record(r, 1, 1)), "AC-2: one cell sent under the limits");
        Out at99 = run(ws, QStringList(args) << "--cap-cells" << "1", {"FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/weekly99.txt"});
        check(!at99.out.contains("cli.usage.weekly_stop") && readerBudget(record(r, 2, 1)) && !QDir(r + "/cells/003/attempt-1").exists(),
              "MG-3907: weekly 99% still sends the next cell");
        Out stop = run(ws, args, {"FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/weekly100.txt"});
        check(stop.code == 5 && stop.out.contains("cli.usage.weekly_stop") && stop.out.contains("100% stop") &&
                  !QDir(r + "/cells/003/attempt-1").exists() && readerBudget(record(r, 1, 1)) && readerBudget(record(r, 2, 1)),
              "AC-2 (MG-3907): weekly 100% stops the run before the next send; the sent cells are unchanged");

        const QString p = d + "/run2p";
        Out pause = run(ws, prepared(p, d + "/pool1.json"), {"FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/fivehour90.txt"});
        check(pause.code == 4 && pause.out.contains("cli.usage.five_hour_pause") && !QDir(p + "/cells/001/attempt-1").exists(),
              "AC-2: five-hour at the pause limit pauses, nothing sent");
    }

    // ---- MG-4331: a batch from the command line does not follow the network mode stored in the studio; `factory stop` ends it ----
    {
        struct Mode {
            const char* name;
            QByteArray settings;
        };
        const QList<Mode> modes = {{"none", "[General]\n"}, {"offline", "[network]\nmode=offline\n"}, {"local", "[network]\nmode=local\n"}};
        for (const Mode& m : modes) {
            const QString ini = d + "/studio-" + m.name + ".ini", r = d + "/run4331-" + m.name;
            write(ini, m.settings);
            const QStringList stored = {ok, "MIDIGENESIS_STUDIO_SETTINGS=" + ini};
            const QStringList args = prepared(r, d + "/pool.json");
            Out o = run(ws, QStringList(args) << "--cap-cells" << "1", stored);
            check(readerBudget(record(r, 1, 1)) && !QDir(r + "/cells/002/attempt-1").exists() && !o.out.contains("net.") && !o.err.contains("net."),
                  std::string("MG-4331 ") + m.name + ": the stored mode does not stop a batch from the command line");
            Out stop = run(ws, {"factory", "stop", "--run", r}, stored);
            Out after = run(ws, args, stored);
            check(stop.code == 0 && after.code == 5 && after.out.contains("factory.stop_file") && !QDir(r + "/cells/002/attempt-1").exists(),
                  std::string("MG-4331 ") + m.name + ": after factory stop no further song starts");
        }
    }

    // ---- AC-3: a failed reading never guesses ----
    {
        struct Case {
            const char* name;
            QStringList env;
            const char* logCode;
        };
        const QList<Case> cases = {
            {"exit1", {ok, "FAKE_CLAUDE_USAGE_EXIT=1"}, "cli.usage.reader_failed"},
            {"garbled", {"FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/garbled.txt"}, "cli.usage.reader_failed"},
            {"apikey", {ok, "ANTHROPIC_API_KEY=sk-test-not-a-key"}, "cli.usage.api_key_set"},
        };
        for (const Case& c : cases) {
            const QString r = d + "/run3-" + c.name;
            Out o = run(ws, prepared(r, d + "/pool1.json"), c.env);
            const auto lines = logLines(r);
            check(o.code == 4 && o.out.contains("factory.usage_unknown") && !QDir(r + "/cells/001/attempt-1").exists(),
                  std::string("AC-3 ") + c.name + ": paused factory.usage_unknown, nothing sent");
            // MG-3773: a reader failure is tried three more times (four lines, each with its reason); an API-key
            // refusal is not retried (one line).
            const int want = QString(c.name) == "apikey" ? 1 : 4;
            bool linesOk = lines.size() == want;
            for (const auto& l : lines)
                linesOk = linesOk && !l.value("ok").toBool(true) && l.value("code").toString() == c.logCode && !l.contains("five_hour_percent");
            check(linesOk, std::string("AC-3 ") + c.name + ": failure lines (three retries for a reader failure), no figure estimated");
            if (QString(c.name) == "apikey")
                check(!lines.isEmpty() && lines[0].value("api_key_variables").toArray().contains(QStringLiteral("ANTHROPIC_API_KEY")) &&
                          !read(r + "/usage-log.jsonl").contains("sk-test-not-a-key"),
                      "AC-3 apikey: the variable's name is logged, never its value");
        }
    }

    // ---- MG-3908: a model-like reply is started once, never retried, logged as a possible send; nothing is sent ----
    {
        write(d + "/modelreply.txt", "I can help you check your usage. The /usage command shows how much of your plan you have used.\n");
        write(d + "/empty.txt", "");
        auto startLines = [&](const QString& f) {
            return QString::fromUtf8(read(f)).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        };
        const QString r = d + "/run3908";
        const QString count = d + "/starts-3908.txt";
        Out o = run(ws, prepared(r, d + "/pool1.json"), {"FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/modelreply.txt", "FAKE_CLAUDE_COUNT=" + count});
        const auto lines = logLines(r);
        const QStringList starts = startLines(count);
        check(o.code == 4 && o.out.contains("factory.usage_unknown") && o.out.contains("may have been sent to the model as a prompt") &&
                  o.out.contains("not tried again") && !QDir(r + "/cells/001/attempt-1").exists(),
              "MG-3908: a model-like reply pauses with the plain note, nothing sent");
        check(starts.size() == 1 && starts[0] == "-p /usage" && lines.size() == 1 &&
                  lines[0].value("code").toString() == "cli.usage.reader_model_reply_suspected" &&
                  lines[0].value("possible_send").toBool(false) && lines[0].value("auth_mode").toString() == "subscription" &&
                  !read(r + "/usage-log.jsonl").contains("I can help"),
              "MG-3908: exactly one start (`-p /usage`, no retry), one usage-log line marked possible_send");
        // Research (MG-3908): a usage read is never a song cell or a send. A one-cell run reads twice (before and after
        // the send; the counter goes only to the reader's fake, the send's environment allow-list leaves it out) but
        // records one cell and one attempt; each read is its own usage-log line with its UTC time and exit code.
        const QString g = d + "/run3908-good";
        const QString gc = d + "/starts-3908-good.txt";
        Out og = run(ws, prepared(g, d + "/pool1.json"), {ok, "FAKE_CLAUDE_COUNT=" + gc});
        const QStringList gs = startLines(gc);
        int usageStarts = 0;
        for (const QString& st : gs) usageStarts += st == "-p /usage" ? 1 : 0;
        const auto gl = logLines(g);
        bool linesOk = gl.size() == 2;
        for (const auto& l : gl) linesOk = linesOk && l.value("ok").toBool(false) && l.value("exit_code").toInt(-1) == 0 &&
                                           l.value("at_utc").toString().endsWith("Z");
        check(og.code == 0 && gs.size() == 2 && usageStarts == 2 && linesOk && QDir(g + "/cells/001/attempt-1").exists() &&
                  !QDir(g + "/cells/001/attempt-2").exists() && !QDir(g + "/cells/002").exists() &&
                  QDir(g + "/cells").entryList(QDir::Dirs | QDir::NoDotAndDotDot).size() == 1,
              ("MG-3908: usage reads are not cells, attempts or sends; each is its own usage-log line with at_utc and exit_code (code " +
               QString::number(og.code) + ", starts " + gs.join('|') + ", log lines " + QString::number(gl.size()) + ", cells " +
               QDir(g + "/cells").entryList(QDir::Dirs | QDir::NoDotAndDotDot).join(',') + ")").toStdString());

        // Empty output and a non-zero exit keep MG-3773's retries (four starts, four reader_failed lines).
        const QList<QPair<QString, QStringList>> retried = {
            {"empty", {"FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/empty.txt"}},
            {"exit2", {ok, "FAKE_CLAUDE_USAGE_EXIT=2"}},
        };
        for (const auto& [name, env] : retried) {
            const QString rr = d + "/run3908-" + name;
            const QString cc = d + "/starts-3908-" + name + ".txt";
            Out oo = run(ws, prepared(rr, d + "/pool1.json"), QStringList(env) << "FAKE_CLAUDE_COUNT=" + cc);
            const auto ll = logLines(rr);
            bool allFailed = ll.size() == 4;
            for (const auto& l : ll) allFailed = allFailed && l.value("code").toString() == "cli.usage.reader_failed" && !l.contains("possible_send");
            check(oo.code == 4 && startLines(cc).size() == 4 && allFailed && !QDir(rr + "/cells/001/attempt-1").exists(),
                  ("MG-3908: " + name + " stays cli.usage.reader_failed and is retried (four starts)").toStdString());
        }
    }

    // ---- AC-6 (owner decision 322): weekly-only reports ----
    {
        const QString r = d + "/run6";
        // one job (MG-5223). MG-4573 (ruling 356): without a five-hour figure one full report more is asked for before and after a song,
        // so each song has at most three readings.
        Out o = run(ws, prepared(r, d + "/pool.json") << "--jobs" << "1", {"FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/weeklyonly.txt"});
        bool all = o.code == 0 && o.out.contains("run done");
        for (int c = 1; c <= 3; ++c) {
            const QJsonObject rec = record(r, c, 1);
            const QJsonObject b = rec.value("budget").toObject(), before = b.value("usage_before").toObject(),
                              after = b.value("usage_after").toObject();
            all = all && readerBudget(rec) && before.value("five_hour_percent").isNull() && !before.value("five_hour_reported").toBool(true) &&
                  before.value("weekly_percent").toDouble() == 30 && after.value("five_hour_percent").isNull() &&
                  !after.value("five_hour_reported").toBool(true);
        }
        const auto lines = logLines(r);
        bool weeklyOnly = lines.size() >= 6 && lines.size() <= 9;
        for (const auto& l : lines) weeklyOnly = weeklyOnly && l.value("five_hour_percent").isNull() && !l.value("five_hour_reported").toBool(true);
        check(all && weeklyOnly, "AC-6: a weekly-only report is valid; the run continues and records the five-hour figure as not reported (records " +
                                     std::string(all ? "right" : "wrong") + ", " + std::to_string(lines.size()) + " readings, exit " + std::to_string(o.code) + ")");

        const QString s100 = d + "/run6-100";
        Out stop = run(ws, prepared(s100, d + "/pool1.json"), {"FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/weeklyonly100.txt"});
        check(stop.code == 5 && stop.out.contains("cli.usage.weekly_stop") && !QDir(s100 + "/cells/001/attempt-1").exists(),
              "AC-6 (MG-3907): weekly-only at 100% stops the run, nothing sent");
        for (const char* f : {"noweekly", "badsession"}) {
            const QString p = d + "/run6-" + f;
            Out o2 = run(ws, prepared(p, d + "/pool1.json"), {"FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/" + f + ".txt"});
            const auto l2 = logLines(p);
            check(o2.code == 4 && o2.out.contains("factory.usage_unknown") && !QDir(p + "/cells/001/attempt-1").exists() &&
                      l2.size() == 4 && l2[0].value("code").toString() == "cli.usage.reader_failed",
                  std::string("AC-6: ") + f + ": paused factory.usage_unknown, nothing sent");
        }
    }

    // ---- MG-3773: the unreadable report is kept (masked), retried once; concurrent readers take turns ----
    {
        write(d + "/secret.txt", "Usage\nsomething went sideways for jane.doe@example.com\nkey sk-ant-oat01-PLANTEDsecret99 seen\n");
        // AC-1, AC-3: unreadable twice: pause naming the kept file; the file is masked.
        const QString r = d + "/run7";
        Out o = run(ws, prepared(r, d + "/pool1.json"), {"FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/secret.txt"});
        const auto lines = logLines(r);
        const QString named = lines.isEmpty() ? QString() : lines.last().value("raw_file").toString();
        const QByteArray kept = read(r + "/" + named);
        check(o.code == 4 && o.out.contains("factory.usage_unknown") && o.out.contains("usage-raw-") && o.out.contains(named) &&
                  !named.isEmpty() && named.startsWith("usage-raw-") && named.endsWith(".txt") && !QDir(r + "/cells/001/attempt-1").exists(),
              "MG-3773 AC-1: an unreadable report pauses, nothing sent, and the pause names the kept file");
        if (o.code != 4 || named.isEmpty())
            std::printf("run7: code %d named '%s'\nout: %s\nlog: %s\n", o.code, named.toUtf8().constData(), o.out.toUtf8().constData(),
                        read(r + "/usage-log.jsonl").constData());
        QSet<QString> keptFiles;
        bool everyTry = lines.size() == 4;
        for (const auto& l : lines) {
            everyTry = everyTry && l.value("code").toString() == "cli.usage.reader_failed" && !l.value("reason").toString().isEmpty() &&
                       !l.value("raw_file").toString().isEmpty();
            keptFiles.insert(l.value("raw_file").toString());
        }
        check(everyTry && keptFiles.size() == 4,
              "MG-3773 AC-1: four tries (3 s, 30 s, 60 s retries, waits replaced by the test hook), each logged with its reason and kept file");
        check(kept.contains("something went sideways") && kept.contains("[email]") && kept.contains("[token]") &&
                  !kept.contains("jane.doe") && !kept.contains("example.com") && !kept.contains("PLANTEDsecret99"),
              "MG-3773 AC-3: the kept text is masked");
        const QString status = QString::fromUtf8(read(r + "/status.json"));
        check(status.contains(named), "MG-3773 AC-1: the pause record (status.json) names the kept file");

        // AC-2: unreadable once, then a good report: the reading is recorded and the cell is sent.
        write(d + "/garbled2.txt", "Usage\nnot yet\n");
        const QString r3 = d + "/run9";
        QFile::remove(d + "/garbled2.txt.used");
        Out o3 = run(ws, prepared(r3, d + "/pool1.json"), {ok, "FAKE_CLAUDE_USAGE_ONCE=" + d + "/garbled2.txt"});
        const auto l3 = logLines(r3);
        check(o3.code == 0 && o3.out.contains("run done") && readerBudget(record(r3, 1, 1)) && l3.size() == 3 &&
                  !l3[0].value("ok").toBool(true) && l3[1].value("ok").toBool(false) && l3[2].value("ok").toBool(false),
              "MG-3773 AC-2: a report that fails once and reads on the retry gives a reading; no pause");

        // AC-4: two runs reading at once both get readings (the fake garbles a read that overlaps another).
        const QString a = d + "/run10a", b = d + "/run10b";
        const QStringList aArgs = prepared(a, d + "/pool1.json"), bArgs = prepared(b, d + "/pool1.json");
        auto start = [&](const QStringList& args, QProcess& p) {
            QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
            for (const QString& k : env.keys())  // every credential-looking variable, as run() removes them
                if (k.startsWith("ANTHROPIC_", Qt::CaseInsensitive) || k.startsWith("CLAUDE_CODE_", Qt::CaseInsensitive) ||
                    k.startsWith("AWS_", Qt::CaseInsensitive) || k.startsWith("FAKE_CLAUDE_", Qt::CaseInsensitive) ||
                    k.compare("MG_BUILD_TOKEN_DIR", Qt::CaseInsensitive) == 0)
                    env.remove(k);
            env.insert("FAKE_CLAUDE_FIXTURE", QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"));
            env.insert("HOME", gHome);
            env.insert("USERPROFILE", gHome);
            env.insert("APPDATA", gHome + "/AppData/Roaming");
            env.insert("LOCALAPPDATA", gHome + "/AppData/Local");
            env.insert("MG_FACTORY_USAGE_RETRY_MS", "0");
            env.insert("MG_TEST_USAGE_LOCK_DIR", gHome);  // one lock for the two runs, apart from the machine's
            env.insert("FAKE_CLAUDE_USAGE_FIXTURE", d + "/ok.txt");
            env.insert("FAKE_CLAUDE_USAGE_BUSY", d + "/usage-busy.marker");
            p.setProcessEnvironment(env);
            p.start(ws, args);
        };
        QProcess pa, pb;
        start(aArgs, pa);
        start(bArgs, pb);
        const bool fa = pa.waitForFinished(180000), fb = pb.waitForFinished(180000);
        const QString outA = QString::fromUtf8(pa.readAllStandardOutput()), outB = QString::fromUtf8(pb.readAllStandardOutput());
        gAllOutput += outA + outB;
        check(fa && fb && pa.exitCode() == 0 && pb.exitCode() == 0 && readerBudget(record(a, 1, 1)) && readerBudget(record(b, 1, 1)),
              "MG-3773 AC-4: two runs reading usage at once both get readings and send");
        if (!(pa.exitCode() == 0 && pb.exitCode() == 0))
            std::printf("AC-4 detail: a=%d b=%d\n--a--\n%s\n--b--\n%s\n--aerr--\n%s\n--berr--\n%s\n", pa.exitCode(), pb.exitCode(),
                        outA.toUtf8().constData(), outB.toUtf8().constData(), pa.readAllStandardError().constData(),
                        pb.readAllStandardError().constData());
    }

    // ---- AC-4: without the flag nothing is read; the Qt-free program refuses the flag ----
    {
        const QString r = d + "/run4";
        QStringList args = prepared(r, d + "/pool1.json");
        args.removeAll(QStringLiteral("--auto-usage"));
        Out o = run(ws, args, {ok});
        check(o.code == 4 && o.out.contains("factory.usage_unknown") && !QFile::exists(r + "/usage-log.jsonl") &&
                  !QDir(r + "/cells/001/attempt-1").exists(),
              "AC-4: no flag: typed readings only, the planted report is never read");
        Out q = run(cli, {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool1.json", "--run", d + "/qtfree", "--auto-usage"});
        check(q.code == 7 && q.err.contains("factory.route_unavailable") && q.err.contains("midigenesis_ws") && !QDir(d + "/qtfree/cells").exists(),
              "AC-4: midigenesis refuses --auto-usage (exit 7), nothing sent");
        Out qi = run(cli, {"factory", "interleave", "--plan", d + "/none.json", "--out", d + "/qtfree-il", "--auto-usage"});
        check(qi.code == 7 && qi.err.contains("factory.route_unavailable"), "AC-4: midigenesis refuses interleave --auto-usage");
        Out help = run(ws, {"factory", "--help"});
        check(help.code == 0 && help.out.contains("--auto-usage"), "the usage text names --auto-usage");
        Out dry = run(ws, {"factory", "run", "--arm", d + "/arm.json", "--pool", d + "/pool1.json", "--run", r, "--detach", "--dry-run",
                           "--auto-usage", "--fake-claude", fake}, {ok});
        check(dry.code == 0 && dry.out.contains("nothing was sent") && !QFile::exists(r + "/usage-log.jsonl"),
              "FR-011: --detach --auto-usage is accepted; a dry run reads nothing");
    }

    // ---- interleave: every position gated and settled by the reader ----
    {
        write(d + "/il.json", R"({"schema":"mg.factory.interleave/1","order_seed":7,"runs":[)"
                              R"({"name":"a","arm":"arm.json","pool":"pool1.json","run":"ilA"},)"
                              R"({"name":"b","arm":"arm.json","pool":"pool1.json","run":"ilB"}]})");
        const QStringList il = {"factory", "interleave", "--plan", d + "/il.json", "--out", d + "/ilOut", "--fake-claude", fake, "--auto-usage"};
        Out dry = run(ws, QStringList(il) << "--dry-run", {ok});
        check(dry.code == 0, "interleave dry run plans both runs");
        for (const QString& line : dry.out.split('\n'))
            if (line.startsWith("run ")) {
                const QString name = line.section(' ', 1, 1);
                (void)run(ws, {"factory", "consent", "--run", d + "/il" + name.toUpper(), "--plan-sha256", planSha(line)});
            }
        Out o = run(ws, il, {ok});
        check(o.code == 0 && readerBudget(record(d + "/ilA", 1, 1)) && readerBudget(record(d + "/ilB", 1, 1)) &&
                  logLines(d + "/ilOut").size() == 4,
              "interleave --auto-usage: both positions gated and settled; four log lines in --out");
        // MG-3908 FR-009: the four usage reads take no place in the start order: order.json has one position per cell
        // (two) and the two cell records carry two different order positions.
        const QJsonObject orderDoc = QJsonDocument::fromJson(read(d + "/ilOut/order.json")).object();
        const int pa = record(d + "/ilA", 1, 1).value("order").toObject().value("position").toInt(-1);
        const int pb = record(d + "/ilB", 1, 1).value("order").toObject().value("position").toInt(-1);
        check(orderDoc.value("positions").toArray().size() == 2 && pa >= 0 && pb >= 0 && pa != pb,
              ("MG-3908: usage reads are not in the start order (positions " +
               QString::number(orderDoc.value("positions").toArray().size()) + ", stamps " + QString::number(pa) + "/" +
               QString::number(pb) + ")").toStdString());
    }

    // ---- MG-3929 AC-6/AC-7: a reply's rate-limit event is the shared reading; a status other than allowed stops the run before
    // its next send. MG-4573 (ruling 356, 2026-12-25) changes AC-6: the event has no five-hour figure, so one full usage report
    // follows each song (and, when the shared reading is still that event, one before the next), never more than two per song ----
    {
        const QByteArray base = read(QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"));
        const auto streamWith = [&](const char* util, const char* status, const char* extra = "") {
            // 40 s ahead: newer than the run's first usage read (a real event is stamped at the reply), within the 60 s allowance
            const QString at = QDateTime::currentDateTimeUtc().addSecs(40).toString("yyyy-MM-dd'T'HH:mm:ss.zzz'Z'");
            return QByteArray(R"({"type":"rate_limit_event","rate_limit_info":{"status":"allowed","resetsAt":1798146000)") + extra +
                   QByteArray(R"(,"unifiedWindows":{"seven_day":{"utilization":)") +
                   util + R"(,"resetsAt":1798146000,"status":")" + status + R"("}}},"written_at":")" + at.toUtf8() + "\"}\n" + base;
        };
        const QString r = d + "/runShared";
        QDir().mkpath(d + "/share6");
        write(d + "/stream-allowed.jsonl", streamWith("0.47", "allowed"));
        QStringList args = prepared(r, d + "/pool.json");
        args << "--jobs" << "1";
        Out o = run(ws, args, {ok, "FAKE_CLAUDE_FIXTURE=" + d + "/stream-allowed.jsonl", "MG_TEST_USAGE_SHARE_DIR=" + d + "/share6",
                               "FAKE_CLAUDE_COUNT=" + d + "/count6.txt"});
        check(o.code == 0 && o.out.contains("run done"), "MG-3929 AC-6: three cells sent");
        int usageReads = 0;
        for (const QByteArray& l : read(d + "/count6.txt").split('\n')) usageReads += l.contains("/usage") ? 1 : 0;
        check(usageReads >= 4 && usageReads <= 6, "MG-3929 AC-6 under ruling 356: one usage read before the first send and one full report after each "
                                                  "of three, at most one more before each later send (got " + std::to_string(usageReads) + ")");
        for (int c = 1; c <= 3; ++c) {
            const QJsonObject b = record(r, c, 1).value("budget").toObject();
            if (!b.value("settled").toBool(false) || b.value("usage_after").toObject().value("five_hour_percent").isNull())
                std::printf("cell %d budget: %s\nstream has event: %d\nusage log: %s\n", c,
                            QJsonDocument(b).toJson(QJsonDocument::Compact).constData(),
                            int(read(QStringLiteral("%1/cells/00%2/attempt-1/stream.jsonl").arg(r).arg(c)).contains("rate_limit_event")),
                            read(r + "/usage-log.jsonl").constData());
            check(b.value("settled").toBool(false) && b.value("usage_after").toObject().value("weekly_percent").toDouble() > 46.9 &&
                      !b.value("usage_after").toObject().value("five_hour_percent").isNull(),
                  "MG-3929 AC-6 under ruling 356: cell " + std::to_string(c) + " settled with the full report's five-hour figure and the "
                  "reply's weekly figure (the larger)");
        }
        const QJsonObject b2 = record(r, 2, 1).value("budget").toObject();
        const QString src2 = b2.value("usage_source").toString();
        check((src2 == "reader" || (src2.startsWith("shared-") && b2.value("usage_shared").toBool(false))) && !b2.value("source_documented").toBool(true) &&
                  !b2.value("usage_before").toObject().value("five_hour_percent").isNull(),
              "MG-3929 AC-6 under ruling 356: the next send is gated by a reading with a five-hour figure (shared or the runner's own), named in "
              "the record (got " + src2.toStdString() + ")");

        const QString s = d + "/runStop";
        QDir().mkpath(d + "/share7");
        write(d + "/stream-rejected.jsonl", streamWith("0.30", "rejected"));
        QStringList a7 = prepared(s, d + "/pool.json");
        a7 << "--jobs" << "1";
        Out o7 = run(ws, a7, {ok, "FAKE_CLAUDE_FIXTURE=" + d + "/stream-rejected.jsonl", "MG_TEST_USAGE_SHARE_DIR=" + d + "/share7"});
        check(o7.code != 0 && (o7.out + o7.err).contains("cli.usage.weekly_stop") && QFile::exists(s + "/cells/001/attempt-1/record.json") &&
                  !QFile::exists(s + "/cells/002/attempt-1/record.json"),
              "MG-3929 AC-7: a status other than allowed stops the run before its next send");
        if (o7.code == 0 || !QFile::exists(s + "/cells/001/attempt-1/record.json") || QFile::exists(s + "/cells/002/attempt-1/record.json"))
            std::printf("AC-7 run: code %d\n%s\n%s\n", o7.code, o7.out.toUtf8().constData(), o7.err.toUtf8().constData());

        // MG-3929 FR-009 (Agent SDK SDKRateLimitEvent): allowed_warning at 80% still sends; the run goes by the percentage.
        const QString w = d + "/runWarn";
        QDir().mkpath(d + "/share8");
        write(d + "/stream-warning.jsonl", streamWith("0.80", "allowed_warning"));
        // MG-4573: the report before the first send reads 79%, so one song uses about 1 point and the next one fits under 100%
        write(d + "/warn.txt", "Usage\nCurrent session: 10% used\nresets 3pm\nCurrent week (all models): 79% used\n");
        QStringList a8 = prepared(w, d + "/pool.json");
        a8 << "--jobs" << "1";
        Out o8 = run(ws, a8, {"FAKE_CLAUDE_USAGE_FIXTURE=" + d + "/warn.txt", "FAKE_CLAUDE_FIXTURE=" + d + "/stream-warning.jsonl", "MG_TEST_USAGE_SHARE_DIR=" + d + "/share8"});
        check(o8.code == 0 && o8.out.contains("run done") && QFile::exists(w + "/cells/003/attempt-1/record.json") &&
                  !(o8.out + o8.err).contains("cli.usage.weekly_stop"),
              "MG-3929 FR-009: allowed_warning at 80% sends every cell");
        if (o8.code != 0) std::printf("FR-009 run: code %d\n%s\n%s\n", o8.code, o8.out.toUtf8().constData(), o8.err.toUtf8().constData());
        // MG-4462: a song held before its start keeps a refused attempt with no stream; it was never sent.
        const auto notSent = [&](const QString& a) {
            return !QFile::exists(a + "/stream.jsonl") &&
                   (!QFile::exists(a + "/record.json") || read(a + "/record.json").contains("\"state\": \"refused\""));
        };
        // FR-014: isUsingOverage stops the run before its next send with cli.usage.extra_usage.
        const QString x = d + "/runOverage";
        QDir().mkpath(d + "/share9");
        write(d + "/stream-overage.jsonl", streamWith("0.30", "allowed", R"(,"isUsingOverage":true)"));
        QStringList a9 = prepared(x, d + "/pool.json");
        a9 << "--jobs" << "1";
        Out o9 = run(ws, a9, {ok, "FAKE_CLAUDE_FIXTURE=" + d + "/stream-overage.jsonl", "MG_TEST_USAGE_SHARE_DIR=" + d + "/share9"});
        check(o9.code == 5 && (o9.out + o9.err).contains("cli.usage.extra_usage") && (o9.out + o9.err).contains("could cost money") &&
                  QFile::exists(x + "/cells/001/attempt-1/record.json") && notSent(x + "/cells/002/attempt-1"),
              "MG-3929 FR-014: extra usage stops the run before its next send (MG-4462: a held song may keep a refused, unsent attempt)");
        if (o9.code != 5) std::printf("FR-014 run: code %d\n%s\n%s\n", o9.code, o9.out.toUtf8().constData(), o9.err.toUtf8().constData());

        // MG-4108 FR-012: `factory usage --clear-suspected` removes only the folder stop (the count stays), starts and
        // sends nothing, and says so when no stop was set.
        const QString share10 = d + "/share10";
        QDir().mkpath(share10);
        mg::ai::SharedUsage stop;
        stop.failedReads = 3;
        stop.modelReplyStop = mg::ai::SharedUsage::Stop{1'800'000'000, 7};
        write(share10 + "/" + QString::fromStdString(mg::ai::usageStateFileName(mg::ai::usageLoginKey(std::string()))),
              QByteArray::fromStdString(mg::ai::sharedUsageText(stop, mg::ai::usageLoginKey(std::string()))));
        const QString starts10 = d + "/starts10.txt";
        Out c1 = run(ws, {"factory", "usage", "--clear-suspected", "--fake-claude", fake},
                     {"MG_TEST_USAGE_SHARE_DIR=" + share10, "FAKE_CLAUDE_COUNT=" + starts10});
        Out c2 = run(ws, {"factory", "usage", "--clear-suspected", "--fake-claude", fake},
                     {"MG_TEST_USAGE_SHARE_DIR=" + share10, "FAKE_CLAUDE_COUNT=" + starts10});
        const auto after = mg::ai::parseSharedUsage(read(share10 + "/" + QString::fromStdString(mg::ai::usageStateFileName(mg::ai::usageLoginKey(std::string())))).toStdString(),
                                                    mg::ai::usageLoginKey(std::string()), 1'800'000'000, 60);
        check(c1.code == 0 && c1.out.contains("folder stop cleared") && c2.code == 0 && c2.out.contains("no folder stop was set") &&
                  after && !after->modelReplyStop && after->failedReads == 3 && !QFile::exists(starts10),
              "MG-4108 FR-012: the clearing command removes only the folder stop and starts nothing");
        Out c3 = run(ws, {"factory", "usage", "--clear-suspected", "--bogus"}, {"MG_TEST_USAGE_SHARE_DIR=" + share10});
        check(c3.code == 2 && c3.err.contains("cli.usage"), "MG-4108: the clearing command refuses an unknown option");
    }

    // ---- AC-5: the credentials canaries ----
    {
        bool unchanged = true;
        for (int i = 0; i < canaries.size(); ++i)
            unchanged = unchanged && read(canaries[i]) == canaryBytes && QFileInfo(canaries[i]).lastModified() == canaryTimes[i];
        check(unchanged, "AC-5: every credentials canary is byte-identical with its modification time unchanged");
        check(!gAllOutput.contains(QLatin1String(kCanary)), "AC-5: the canary appears in no program output");
        int scanned = 0;
        bool leaked = false;
        QDirIterator it(d, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString f = it.next();
            if (f.startsWith(gHome)) continue;  // the canaries themselves
            ++scanned;
            if (read(f).contains(kCanary)) {
                leaked = true;
                std::printf("canary found in %s\n", f.toUtf8().constData());
            }
        }
        check(scanned > 20 && !leaked, "AC-5: the canary appears in no usage log, record or other run file");
    }

    if (failures == 0) std::printf("factory_auto_usage: OK\n");
    return failures == 0 ? 0 : 1;
}
