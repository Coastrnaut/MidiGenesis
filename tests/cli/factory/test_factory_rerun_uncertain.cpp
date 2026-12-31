// MG-4409 cli.factory_rerun_uncertain: `factory rerun` typed in both programs on planted run folders. A song whose last send
// has no known end is refused with factory.rerun_uncertain before any program starts, also with --detach; with
// --pay-again it is sent exactly once more. Songs with a known end start as before, and no other command takes the
// option. The same yes is needed for a song that a usage limit stopped after an answer (MG-5423). `midigenesis_ws` runs the stand-in for Claude Code, which counts usage questions and notes each send; its version and
// help questions leave no note, so the refusal is also asked with a program that does not exist: any start would say so
// first. Every record is a mock, no model and no network.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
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
QByteArray read(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
void write(const QString& path, const QByteArray& bytes) {
    QDir().mkpath(QFileInfo(path).path());
    QFile f(path);
    check(f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size(), "write " + path.toStdString());
}
QJsonObject json(const QString& path) { return QJsonDocument::fromJson(read(path)).object(); }

struct Out {
    int code = -1;
    QString text;  // both outputs
};

struct Rig {
    QString dir;
    Out command(const QString& program, const QStringList& args) const {
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        for (const QString& k : env.keys())  // a developer's shell may carry credentials; none reach the runner
            if (k.startsWith("ANTHROPIC_", Qt::CaseInsensitive) || k.startsWith("CLAUDE_", Qt::CaseInsensitive) ||
                k.startsWith("AWS_", Qt::CaseInsensitive) || k.startsWith("FAKE_CLAUDE_", Qt::CaseInsensitive))
                env.remove(k);
        env.remove("MG_BUILD_TOKEN_DIR");
        env.insert("HOME", dir);
        env.insert("USERPROFILE", dir);
        env.insert("MG_FACTORY_USAGE_RETRY_MS", "50");
        env.insert("MG_TEST_USAGE_LOCK_DIR", dir);
        env.insert("FAKE_CLAUDE_FIXTURE", QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"));
        env.insert("FAKE_CLAUDE_USAGE_FIXTURE", dir + "/report.txt");
        env.insert("FAKE_CLAUDE_COUNT", dir + "/starts.txt");
        env.insert("FAKE_CLAUDE_RECORD", dir + "/received.json");
        QProcess p;
        p.setProcessEnvironment(env);
        p.start(program, QStringList{"factory"} + args);
        p.waitForFinished(120000);
        return {p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -2,
                QString::fromUtf8(p.readAllStandardOutput() + p.readAllStandardError())};
    }
    QStringList files(const QString& arm, const QString& run) const {
        return {"--arm", dir + "/" + arm, "--pool", dir + "/pool.json", "--run", run};
    }
    // Plans a run folder (and approves it for the Claude Code arm), then plants each song's first try with the given state, or "limit:N";
    // "" leaves the song without a try.
    QString planted(const QString& name, const QString& arm, const QStringList& states) const {
        const QString run = dir + "/" + name;
        const Out plan = command(QStringLiteral(MG_WS_EXE), QStringList{"plan"} + files(arm, run));
        check(plan.code == 0, "plan " + name.toStdString() + ": " + plan.text.left(400).toStdString());
        if (arm == QLatin1String("cli.json"))
            check(command(QStringLiteral(MG_WS_EXE), {"consent", "--run", run, "--plan-sha256", plan.text.mid(plan.text.indexOf("plan sha256 ") + 12, 64)}).code == 0,
                  "approval of " + name.toStdString());
        const QJsonArray cells = json(run + "/run.json").value("cells").toArray();
        QByteArray log;  // the runner writes a start line before each send (MG-4833)
        for (int i = 0; i < states.size(); ++i) {
            if (states[i].isEmpty()) continue;
            log += "2027-01-15T08:00:00Z\tstart\t" + QByteArray::number(i + 1) + "\t1\tsending\t\n";
            QJsonObject record{{"schema", "mg.factory.attempt/1"}, {"state", states[i]}, {"cell", i + 1}, {"attempt", 1}, {"started_at", 1800000000},
                               {"request_sha256", cells.at(i).toObject().value("request_sha256")}};
            if (states[i].startsWith("limit:")) {  // MG-5423: stopped by a usage limit after that many answers; "?": not on record
                record["state"] = "refused";
                record["class"] = "spend";
                record["code"] = "cli.weekly_limit";
                record["limit"] = QJsonObject{{"kind", "weekly"}};
                const int answers = states[i] == "limit:?" ? -1 : states[i].mid(6).toInt();
                if (answers >= 0) record["limit_answers"] = answers;
                if (answers > 0) {
                    record["limit_text"] = QJsonObject{{"files", QJsonArray{"reply-1.txt"}}};
                    write(attempt(run, i + 1, 1) + "/reply-1.txt", "SONG \"m\"\n");
                }
            }
            write(record0(run, i + 1), QJsonDocument(record).toJson(QJsonDocument::Compact) + "\n");
        }
        if (!log.isEmpty()) write(run + "/events.log", log);
        return run;
    }
    static QString attempt(const QString& run, int cell, int n) {
        return QStringLiteral("%1/cells/%2/attempt-%3").arg(run, QString::number(cell).rightJustified(3, '0'), QString::number(n));
    }
    static QString record0(const QString& run, int cell) { return attempt(run, cell, 1) + "/record.json"; }
    QByteArray starts() const { return read(dir + "/starts.txt") + "|" + read(dir + "/received.json"); }  // usage questions and sends
};

// The refusal as the person reads it: exit 2, the code, what may have happened, and the option.
bool refused(const Out& o) {
    return o.code == 2 && o.text.contains("factory.rerun_uncertain") && o.text.contains("may already have been paid for") &&
           o.text.contains("Nothing was sent now") && o.text.contains("add --pay-again");
}
// MG-5423: the refusal of a song that a usage limit stopped, with the part of it that this song needs.
bool paidPart(const Out& o, const QString& says) {
    return o.code == 2 && o.text.contains("factory.rerun_paid_part") && o.text.contains("the weekly usage limit") && o.text.contains(says) &&
           o.text.contains("Nothing was sent now") && o.text.contains("To send the song again and pay again, add --pay-again.");
}
}  // namespace

MG_TEST_MAIN_ARGS(factory_rerun_uncertain, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    const Rig r{tmp.path()};
    const QString ws = QStringLiteral(MG_WS_EXE), plain = QStringLiteral(MG_CLI_EXE);
    write(r.dir + "/mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"m\"\nEND OF SONG\n"}})");
    write(r.dir + "/mockarm.json", R"({"schema":"mg.factory.arm/1","route":"mock","model":"m","mock":"mock.json"})");
    write(r.dir + "/cli.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                               R"J("max_tokens":8192,"pause_limit":90,"cli_version":"0.0.0-fake (Claude Code)"})J");
    write(r.dir + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[)"
                                R"({"number":1,"title":"One","brief":"a short funk song","seed":1},)"
                                R"({"number":2,"title":"Two","brief":"a second funk song","seed":2},)"
                                R"({"number":3,"title":"Three","brief":"a third funk song","seed":3}]})");
    write(r.dir + "/report.txt", "Current session: 10%\nCurrent week (all models): 10%\n");

    // FR-001 to FR-004: the command in both programs; the refusal comes before any program starts.
    struct Case {
        const char* what;
        QString program, arm;
        QStringList more;
    };
    const Case cases[] = {{"midigenesis", plain, "mockarm.json", {}},
                          {"midigenesis_ws", ws, "cli.json", {"--fake-claude", QStringLiteral(MG_FAKE_CLAUDE), "--auto-usage"}}};
    for (const Case& c : cases) {
        const std::string who = std::string(c.what) + ": ";
        const QString run = r.planted(QStringLiteral("typed-") + c.what, c.arm, {"sending"});
        const QByteArray first = read(Rig::record0(run, 1)), starts = r.starts();
        const QStringList rerun = QStringList{"rerun"} + r.files(c.arm, run) + QStringList{"--cell", "1"} + c.more;
        const Out no = r.command(c.program, rerun);
        check(refused(no), who + "an uncertain song is refused: " + no.text.left(600).toStdString());
        check(r.starts() == starts && !QDir(Rig::attempt(run, 1, 2)).exists(), who + "no program was started and nothing was sent");

        if (c.program == ws) {
            QStringList absent = rerun;
            absent.replace(absent.indexOf("--fake-claude") + 1, r.dir + "/no-such-program.exe");
            const Out before = r.command(c.program, absent);
            check(refused(before), who + "refused before the version or help question of any program: " + before.text.left(600).toStdString());
        }

        // FR-010: the dry run says what the real start needs and shows the plan as before.
        const Out dry = r.command(c.program, QStringList(rerun) << "--dry-run");
        check(dry.code == 0 && dry.text.contains("cell 1 may already have been paid for: the real start needs --pay-again") &&
                  dry.text.contains("nothing was sent") && r.starts() == starts && !QDir(Rig::attempt(run, 1, 2)).exists(),
              who + "the dry run names the option: " + dry.text.left(600).toStdString());

        const Out yes = r.command(c.program, QStringList(rerun) << "--pay-again");
        const QJsonObject second = json(Rig::attempt(run, 1, 2) + "/record.json");
        check(yes.code != 2 && second.value("state").toString() == "replied" && !QDir(Rig::attempt(run, 1, 3)).exists(),
              who + "with the option it is sent once: " + yes.text.left(600).toStdString());
        check(second.value("request_sha256") == json(run + "/run.json").value("cells").toArray().at(0).toObject().value("request_sha256") &&
                  read(Rig::record0(run, 1)) == first,
              who + "the planned text is sent and the first try stays byte for byte");
        check(!r.command(c.program, QStringList(rerun) << "--dry-run").text.contains("--pay-again"), who + "a song with an answer needs no option");
    }

    // MG-5423: a usage limit stopped song 1 after an answer and song 3 before one; for song 2 nobody can read it.
    for (const Case& c : cases) {
        const std::string who = std::string("limit, ") + c.what + ": ";
        const QString run = r.planted(QStringLiteral("limit-") + c.what, c.arm, {"limit:1", "limit:?", "limit:0"});
        const QByteArray starts = r.starts();
        const auto rerun = [&](int cell) { return QStringList{"rerun"} + r.files(c.arm, run) + QStringList{"--cell", QString::number(cell)} + c.more; };
        const QString says[] = {"after 1 answer had come. That answer is already paid for (or counted against your allowance). Its text is incomplete: "
                                "reply-1.txt in cells/001/attempt-1.",
                                "it can't be read whether an answer had come before. A part of this song may already have been paid for"};
        for (int cell = 1; cell <= 2; ++cell) {
            const std::string song = who + "song " + std::to_string(cell) + ": ";
            const QByteArray first = read(Rig::record0(run, cell));
            const QByteArray quiet = r.starts();
            const Out no = r.command(c.program, rerun(cell));
            check(paidPart(no, says[cell - 1]), song + "refused, and the message names what was paid for: " + no.text.left(700).toStdString());
            const Out dry = r.command(c.program, rerun(cell) << "--dry-run");
            check(dry.code == 0 && dry.text.contains(QStringLiteral("cell %1 may already have been paid for: the real start needs --pay-again").arg(cell)),
                  song + "the dry run names the option: " + dry.text.left(700).toStdString());
            if (c.program == ws) {
                QStringList absent = rerun(cell);
                absent.replace(absent.indexOf("--fake-claude") + 1, r.dir + "/no-such-program.exe");
                const Out before = r.command(c.program, absent);
                check(paidPart(before, says[cell - 1]), song + "refused before any program is asked: " + before.text.left(700).toStdString());
            }
            check(r.starts() == quiet && !QDir(Rig::attempt(run, cell, 2)).exists(), song + "no program was started and nothing was sent");
            const Out yes = r.command(c.program, rerun(cell) << "--pay-again");
            check(yes.code != 2 && json(Rig::attempt(run, cell, 2) + "/record.json").value("state").toString() == "replied" &&
                      !QDir(Rig::attempt(run, cell, 3)).exists() && read(Rig::record0(run, cell)) == first,
                  song + "with the option it is sent once and the first try stays: " + yes.text.left(700).toStdString());
            check(read(run + "/events.log").contains("\tpaid_part_accepted\t" + QByteArray::number(cell) + "\t1\trefused\tattempt 2"),
                  song + "the event log names the accepted second payment");
        }
        const Out free = r.command(c.program, rerun(3));
        check(free.code != 2 && json(Rig::attempt(run, 3, 2) + "/record.json").value("state").toString() == "replied" && !QDir(Rig::attempt(run, 3, 3)).exists() &&
                  !read(run + "/events.log").contains("paid_part_accepted\t3"),
              who + "a song refused before any answer needs no option: " + free.text.left(700).toStdString());
        check(c.program != ws || r.starts() != starts, who + "the stand-in notes the sends");
    }
    {
        const QString run = r.planted("limit-detached", "mockarm.json", {"limit:1"});
        const Out no = r.command(ws, QStringList{"rerun"} + r.files("mockarm.json", run) + QStringList{"--cell", "1", "--detach"});
        check(paidPart(no, "after 1 answer had come") && !no.text.contains("runner pid") && !QFile::exists(run + "/runner.log") &&
                  !QFile::exists(run + "/runner.lock") && !QDir(Rig::attempt(run, 1, 2)).exists(),
              "limit, --detach: refused before the runner starts: " + no.text.left(700).toStdString());
    }

    {  // the same with --detach: refused to the person, before a background runner starts; the option goes with the runner
        const QString run = r.planted("detached", "mockarm.json", {"sending"});
        const QStringList rerun = QStringList{"rerun"} + r.files("mockarm.json", run) + QStringList{"--cell", "1", "--detach"};
        const Out no = r.command(ws, rerun);
        check(refused(no) && !no.text.contains("runner pid") && !QFile::exists(run + "/runner.log") && !QFile::exists(run + "/runner.lock") &&
                  !QDir(Rig::attempt(run, 1, 2)).exists(),
              "--detach: refused before the runner starts: " + no.text.left(600).toStdString());
        const Out yes = r.command(ws, QStringList(rerun) << "--pay-again");
        check(yes.code == 0 && yes.text.contains("runner pid"), "--detach with the option starts the runner: " + yes.text.left(600).toStdString());
        const auto sent = [&] { return json(Rig::attempt(run, 1, 2) + "/record.json").value("state").toString() == "replied"; };
        QElapsedTimer waited;
        waited.start();
        while ((!sent() || QFile::exists(run + "/runner.lock")) && waited.elapsed() < 120000) QThread::msleep(50);
        check(sent() && !QDir(Rig::attempt(run, 1, 3)).exists(), "--detach with the option: one send: " + read(run + "/runner.log").left(600).toStdString());
    }

    {  // FR-005: a held, a failed and a refused song start without the option, as before
        const QStringList states{"held", "failed", "refused"};
        const QString run = r.planted("known-ends", "mockarm.json", states);
        for (int cell = 1; cell <= 3; ++cell) {
            const Out o = r.command(plain, QStringList{"rerun"} + r.files("mockarm.json", run) + QStringList{"--cell", QString::number(cell)});
            check(o.code != 2 && json(Rig::attempt(run, cell, 2) + "/record.json").value("state").toString() == "replied" &&
                      !QDir(Rig::attempt(run, cell, 3)).exists(),
                  "a " + states[cell - 1].toStdString() + " song is sent again without the option: " + o.text.left(600).toStdString());
        }
    }

    {  // FR-006: no other command takes the option, and it reads and writes nothing before it says so
        const QString run = r.planted("other-commands", "mockarm.json", {});
        const QStringList files = r.files("mockarm.json", run);
        const QByteArray pin = read(run + "/run.json");
        for (const QStringList& args : {QStringList{"run"} + files, QStringList{"plan"} + files, QStringList{"status", "--run", run},
                                        QStringList{"interleave", "--plan", r.dir + "/none.json", "--out", r.dir + "/il"}}) {
            const Out o = r.command(plain, QStringList(args) << "--pay-again");
            check(o.code == 2 && o.text.contains("cli.usage") && o.text.contains("--pay-again belongs to factory rerun; nothing was sent"),
                  args.first().toStdString() + " refuses the option: " + o.text.left(600).toStdString());
        }
        check(read(run + "/run.json") == pin && !QDir(Rig::attempt(run, 1, 1)).exists() && !QDir(r.dir + "/il").exists(), "nothing was sent or written");
    }

    if (failures == 0) std::printf("factory_rerun_uncertain: OK\n");
    return failures == 0 ? 0 : 1;
}
