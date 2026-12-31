// MG-4848 cli.factory_stop_key: Ctrl+C, Ctrl+Break and a hang-up during `midigenesis_ws factory run|interleave`, sent to the real
// process in a console (Windows) or process group (Linux, macOS) of its own, as the terminal sends it: to every program there.
// The fake Claude Code program answers when this test lets it. No model, no network.
#include "mg_test_main.h"
#include "midigenesis/core/platform.h"
#include "qt/stop_key_child.h"
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QThread>
#include <atomic>
#include <cstdio>
#include <functional>
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <csignal>
#include <unistd.h>
#endif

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
    QFile f(path);
    check(f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size(), "could not write " + path.toStdString());
}
bool until(const std::function<bool()>& done, int ms) {
    QElapsedTimer t;
    for (t.start(); t.elapsed() < ms; QThread::msleep(20))
        if (done()) return true;
    return done();
}

enum class Key { CtrlC, End };  // End: Ctrl+Break on Windows, the hang-up of the terminal elsewhere
constexpr int kApart = 1200;  // presses closer than a second are one press: a key that is held down
void press(const QProcess& p, Key key, int times = 1) {
#ifdef _WIN32
    FreeConsole();
    check(AttachConsole(static_cast<DWORD>(p.processId())) != 0, "the console of the program is reached");
    SetConsoleCtrlHandler(nullptr, TRUE);  // not this test
    const auto ignore = [](DWORD) -> BOOL { return TRUE; };
    SetConsoleCtrlHandler(ignore, TRUE);  // Ctrl+Break has no other way to be ignored
    for (int i = 0; i < times; ++i, QThread::msleep(50))
        check(GenerateConsoleCtrlEvent(key == Key::CtrlC ? CTRL_C_EVENT : CTRL_BREAK_EVENT, 0) != 0, "the key is sent");
    QThread::msleep(300);  // it is delivered in a thread of its own
    FreeConsole();
    SetConsoleCtrlHandler(ignore, FALSE);
    SetConsoleCtrlHandler(nullptr, FALSE);
    AttachConsole(ATTACH_PARENT_PROCESS);
#else
    for (int i = 0; i < times; ++i, QThread::msleep(50))
        check(::kill(-static_cast<pid_t>(p.processId()), key == Key::CtrlC ? SIGINT : SIGHUP) == 0, "the key is sent");
#endif
}
void ownConsole(QProcess& p) {
#ifdef _WIN32
    p.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* a) {  // a console of its own, not shown
        a->flags = (a->flags & ~static_cast<DWORD>(CREATE_NO_WINDOW)) | CREATE_NEW_CONSOLE;
        a->startupInfo->dwFlags |= STARTF_USESHOWWINDOW;
        a->startupInfo->wShowWindow = SW_HIDE;
    });
#else
    p.setChildProcessModifier([] { ::setpgid(0, 0); });
#endif
}

// `factory_stop_key hold <file>`: a program that holds the key and never finishes, over a fake Claude Code that never answers and
// started a program of its own (its number goes into the file). Only the third press or the time limit ends it.
int hold(const QString& childPid) {
    std::atomic<bool> stop{false};
    mg::platform::StopKey key(stop, "first press\n", "second press\n");
    QProcess p;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("FAKE_CLAUDE_MODE", "hang_tree");
    env.insert("FAKE_CLAUDE_CHILD_PID", childPid);
    p.setProcessEnvironment(env);
    mg::qt::ChildTree tree(p);
    p.start(QStringLiteral(MG_FAKE_CLAUDE), {"fake_claude_cli"});
    tree.started();
    p.closeWriteChannel();
    for (int i = 0; i < 600; ++i) p.waitForFinished(100);
    return 3;
}

struct Batch {
    QString dir, run;
    QString go;        // the fake answers once this file exists
    QString mode;      // the fake's mode; empty: it replays its answer and ends
    QString childPid;  // set: until then the fake also keeps a program of its own, with its number in this file
    QString help;      // what the fake does when it is asked for its help

    Batch(const QString& root, const QString& name, int songs) : dir(root + "/" + name) {
        QDir().mkpath(dir);
        run = dir + "/run";
        go = dir + "/go";
        write(dir + "/arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                                 R"J("max_tokens":8192,"pause_limit":90,"cli_version":"0.0.0-fake (Claude Code)"})J");
        QByteArray cells;
        for (int i = 1; i <= songs; ++i)
            cells += (i > 1 ? "," : "") + QStringLiteral(R"({"number":%1,"title":"Song %1","brief":"funk song %1","seed":%1})").arg(i).toUtf8();
        write(dir + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[)" + cells + "]}");
        write(dir + "/report.txt", "Current session: 1%\nCurrent week (all models): 2%\n");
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
        env.insert("FAKE_CLAUDE_FIXTURE", QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"));
        env.insert("FAKE_CLAUDE_USAGE_FIXTURE", dir + "/report.txt");
        env.insert("FAKE_CLAUDE_WAIT_FOR", go);
        if (!mode.isEmpty()) env.insert("FAKE_CLAUDE_MODE", mode);
        if (!childPid.isEmpty()) env.insert("FAKE_CLAUDE_CHILD_PID", childPid);
        if (!help.isEmpty()) env.insert("FAKE_CLAUDE_HELP", help);
        p.setProcessEnvironment(env);
        ownConsole(p);
        p.start(QStringLiteral(MG_WS_EXE), args);
        check(p.waitForStarted(30000), "the program starts");
    }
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
    QStringList runArgs() const {
        return {"factory", "run", "--arm", dir + "/arm.json", "--pool", dir + "/pool.json", "--run", run, "--jobs", "1",
                "--fake-claude", QStringLiteral(MG_FAKE_CLAUDE), "--auto-usage"};
    }
    int sends() const {  // the starts in the event logs
        int n = 0;
        for (QDirIterator it(dir, {"events.log"}, QDir::Files, QDirIterator::Subdirectories); it.hasNext();)
            n += static_cast<int>(read(it.next()).count("\tstart\t"));
        return n;
    }
    // Claude Code is at work on a song: its prompt was handed over (the record is written before, the stream file at the start).
    bool working() const {
        return until([this] {
            for (QDirIterator it(dir, {"stream.jsonl"}, QDir::Files, QDirIterator::Subdirectories); it.hasNext();) {
                it.next();
                return true;
            }
            return false;
        }, 60000);
    }
    QJsonObject record(int cell, const QString& folder = QString()) const {
        return QJsonDocument::fromJson(read((folder.isEmpty() ? run : folder) + QStringLiteral("/cells/00%1/attempt-1/record.json").arg(cell))).object();
    }
};

int finish(QProcess& p, int ms) {
    if (!p.waitForFinished(ms)) {
        p.kill();
        p.waitForFinished(5000);
        return -1;
    }
    return p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -2;
}
bool alive(long long pid) { return mg::platform::processStartTime(pid).has_value(); }
long long childIn(const QString& file) {
    (void)until([&] { return read(file).trimmed().toLongLong() > 0; }, 60000);
    return read(file).trimmed().toLongLong();
}
}  // namespace

MG_TEST_MAIN_ARGS(factory_stop_key, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc == 3 && std::string(argv[1]) == "hold") return hold(QString::fromLocal8Bit(argv[2]));
    QTemporaryDir tmp;

    {  // one press: the paid answer is stored, no further song starts; the same command goes on
        Batch b(tmp.path(), "one", 3);
        b.plan();
        QProcess p;
        b.start(p, b.runArgs());
        check(b.working(), "one: song 1 is under way");
        press(p, Key::CtrlC);
        QByteArray err;
        check(until([&] { p.waitForReadyRead(20); err += p.readAllStandardError(); return err.contains("Stopping: no further song starts."); }, 1000),
              "one: the command says at once that it stops: " + err.toStdString());
        check(err.contains("To stop: press Ctrl+C once.") && err.contains("factory stop --run"), "one: the start said how to stop");
        check(!p.waitForFinished(1500), "one: it waits for the song under way");
        write(b.go, "x");
        const int code = finish(p, 60000);
        const QByteArray out = p.readAllStandardOutput();
        err += p.readAllStandardError();
        check(code == 5 && out.contains("run stopped factory.stop_asked") && out.contains("(sends 1)"), "one: stopped after one song: " + out.toStdString());
        check(!out.contains("Ctrl+C") && err.contains("Stopped by Ctrl+C. The same command goes on with the songs that have no attempt yet."), "one: the words are on the error channel");
        check(b.record(1).value("state").toString() == "replied" && !read(b.run + "/cells/001/attempt-1/reply.txt").isEmpty(), "one: song 1 is stored");
        check(b.sends() == 1 && !QFile::exists(b.run + "/STOP"), "one: one song sent, no mark is left");
        const QString again = b.command(b.runArgs());
        check(again.startsWith("0\n") && again.contains("(sends 2)") && b.sends() == 3, "one: the same command sends the other two: " + again.toStdString());
    }
    for (const bool twice : {true, false}) {  // two presses; or the console's own end: the run ends with all it started
        const std::string name = twice ? "two: " : "end: ";
        Batch b(tmp.path(), twice ? "two" : "end", 2);
        b.childPid = b.dir + "/child.txt";
        b.plan();
        QProcess p;
        b.start(p, b.runArgs());
        check(b.working(), name + "song 1 is under way");
        const long long child = childIn(b.childPid);
        check(alive(child), name + "the program that Claude Code started is alive");
        if (twice) {
            press(p, Key::CtrlC);
            check(!p.waitForFinished(kApart) && alive(child), name + "one press ends nothing");
            press(p, Key::CtrlC);
        } else {
            press(p, Key::End);
        }
        check(finish(p, 10000) == 5, name + "the command ends within ten seconds");
        check(p.readAllStandardError().contains("Ending now. If a song is under way and its whole answer has not come, it is recorded as uncertain"), name + "it says so");
        check(until([&] { return !alive(child); }, 5000), name + "nothing that the run started is left");
        const QJsonObject rec = b.record(1);
        check(rec.value("state").toString() == "uncertain" && QJsonDocument(rec).toJson().contains("cli.ended_now"),
              name + "the song is uncertain: " + QJsonDocument(rec).toJson(QJsonDocument::Compact).toStdString());
        check(b.command({"factory", "status", "--run", b.run}).contains("may have been charged"), name + "the status names the charge");
        write(b.go, "x");
        const QString again = b.command(b.runArgs());
        check(again.contains("(sends 1)") && b.sends() == 2 && b.record(2).value("state").toString() == "replied" &&
                  !QFile::exists(b.run + "/cells/001/attempt-2"),
              name + "the next start sends song 2 only: " + again.toStdString());
        if (!twice) continue;
        // a rerun that is ended in the same way: its own words, and nothing is sent again by itself
        QFile::remove(b.go);
        QFile::remove(b.childPid);
        QStringList args = b.runArgs();
        args[1] = "rerun";
        QProcess r;
        b.start(r, args << "--cell" << "1" << "--pay-again");  // MG-4409
        const long long second = childIn(b.childPid);
        press(r, Key::CtrlC);
        QThread::msleep(kApart);
        press(r, Key::CtrlC);
        const int code = finish(r, 10000);
        const QByteArray err = r.readAllStandardError();
        check(code == 5 && err.contains("The same command sends it again, which may be charged again."), "rerun: " + err.toStdString());
        check(b.sends() == 3 && until([&] { return !alive(second); }, 5000), "rerun: one song sent, nothing is left");
    }
    {  // the whole answer had come, and Claude Code did not end: it is the result, though the person ended the run
        Batch b(tmp.path(), "whole", 2);
        b.mode = "hang";
        write(b.go, "x");
        b.plan();
        QProcess p;
        b.start(p, b.runArgs());
        const QString stream = b.run + "/cells/001/attempt-1/stream.jsonl";
        check(until([&] { return read(stream).contains("\"type\":\"result\""); }, 60000), "whole: the answer has come");
        press(p, Key::CtrlC);
        QThread::msleep(kApart);
        press(p, Key::CtrlC);
        check(finish(p, 10000) == 5 && b.sends() == 1, "whole: the command ends, one song sent");
        check(b.record(1).value("state").toString() == "replied" && !read(b.run + "/cells/001/attempt-1/reply.txt").isEmpty(), "whole: the answer is kept");
    }
    {  // an interleave: no run of it starts another song
        Batch b(tmp.path(), "interleave", 1);
        write(b.dir + "/il.json", R"({"schema":"mg.factory.interleave/1","order_seed":7,"runs":[)"
                                  R"({"name":"a","arm":"arm.json","pool":"pool.json","run":"ilA"},)"
                                  R"({"name":"b","arm":"arm.json","pool":"pool.json","run":"ilB"}]})");
        const QStringList il = {"factory", "interleave", "--plan", b.dir + "/il.json", "--out", b.dir + "/ilOut", "--fake-claude",
                                QStringLiteral(MG_FAKE_CLAUDE), "--auto-usage"};
        for (const QString& line : b.command(QStringList(il) << "--dry-run").split('\n'))
            if (line.startsWith("run ")) b.approve(line, b.dir + "/il" + line.section(' ', 1, 1).toUpper());
        QProcess p;
        b.start(p, il);
        check(b.working(), "interleave: the first song is under way");
        press(p, Key::CtrlC);
        write(b.go, "x");
        check(finish(p, 60000) == 5 && b.sends() == 1, "interleave: stopped after one song");
        const QByteArray out = p.readAllStandardOutput(), err = p.readAllStandardError();
        check(out.contains("factory.stop_asked") && err.count("To stop: press Ctrl+C once.") == 1, "interleave: " + (out + err).toStdString());
        check(b.command(il).startsWith("0\n") && b.sends() == 2, "interleave: the same command sends the other song once");
    }

    {  // the hard end of the real command: the attempt stays on record, and the next start doesn't send it again
        Batch b(tmp.path(), "hard", 2);
        b.plan();
        QProcess p;
        b.start(p, b.runArgs());
        check(b.working(), "hard: song 1 is under way");
        press(p, Key::CtrlC);
        QThread::msleep(kApart);
#ifdef _WIN32
        press(p, Key::End, 2);
#else
        press(p, Key::End);
        // The program may have ended after the press before: then nobody is left to get this one (EPERM on macOS until it is collected).
        check(::kill(-static_cast<pid_t>(p.processId()), SIGINT) == 0 || errno == ESRCH || errno == EPERM, "the key is sent");
#endif
        check(finish(p, 5000) == 5 && b.sends() == 1, "hard: ended, one song sent");
        const QString status = b.command({"factory", "status", "--run", b.run});
        check(status.contains("may have been charged"), "hard: the status names the charge: " + status.toStdString());
        write(b.go, "x");
        const QString again = b.command(b.runArgs());
        check(again.contains("(sends 1)") && b.sends() == 2 && b.record(2).value("state").toString() == "replied" &&
                  !QFile::exists(b.run + "/cells/001/attempt-2"), "hard: the next start sends song 2 only: " + again.toStdString());
    }
    {  // nobody reads the output any more (`| tee log`: tee got the key, too): the song under way is still finished and stored
        Batch b(tmp.path(), "unread", 2);
        b.plan();
        QProcess p;
        b.start(p, b.runArgs());
        check(b.working(), "unread: song 1 is under way");
        p.closeReadChannel(QProcess::StandardOutput);
        p.closeReadChannel(QProcess::StandardError);
        press(p, Key::CtrlC);
        write(b.go, "x");
        check(finish(p, 60000) == 5 && b.sends() == 1 && b.record(1).value("state").toString() == "replied", "unread: song 1 is stored");
    }
    for (const bool usage : {false, true}) {  // two presses while Claude Code is asked for its help or usage: it ends with all it started
        const std::string name = usage ? "usage: " : "help: ";
        Batch b(tmp.path(), usage ? "usage" : "help", 1);
        b.plan();
        b.childPid = b.dir + "/child.txt";
        (usage ? b.mode : b.help) = usage ? "usage_hang" : "hang_tree";
        QProcess p;
        b.start(p, b.runArgs());
        const long long child = childIn(b.childPid);
        check(child > 0, name + "the question is asked");
        press(p, Key::CtrlC);
        QThread::msleep(kApart);
        press(p, Key::CtrlC);
        const int code = finish(p, 7000);  // before the limit of eight seconds
        const std::string said = (p.readAllStandardOutput() + p.readAllStandardError()).toStdString();
        check(code == 5 && said.find("Stopped by Ctrl+C.") != std::string::npos, name + "the command ends as stopped: " + said);
        check(b.sends() == 0 && until([&] { return !alive(child); }, 5000), name + "nothing is sent, nothing is left");
    }
    {  // two presses during an interleave
        Batch b(tmp.path(), "interleave2", 1);
        write(b.dir + "/il.json", R"({"schema":"mg.factory.interleave/1","order_seed":7,"runs":[)"
                                  R"({"name":"a","arm":"arm.json","pool":"pool.json","run":"ilA"},)"
                                  R"({"name":"b","arm":"arm.json","pool":"pool.json","run":"ilB"}]})");
        const QStringList il = {"factory", "interleave", "--plan", b.dir + "/il.json", "--out", b.dir + "/ilOut", "--fake-claude",
                                QStringLiteral(MG_FAKE_CLAUDE), "--auto-usage"};
        for (const QString& line : b.command(QStringList(il) << "--dry-run").split('\n'))
            if (line.startsWith("run ")) b.approve(line, b.dir + "/il" + line.section(' ', 1, 1).toUpper());
        QProcess p;
        b.start(p, il);
        check(b.working(), "interleave, two presses: the first song is under way");
        press(p, Key::CtrlC);
        QThread::msleep(kApart);
        press(p, Key::CtrlC);
        check(finish(p, 10000) == 5 && b.sends() == 1, "interleave, two presses: ended, one song sent");
        const bool a = QFile::exists(b.dir + "/ilA/cells/001/attempt-1/record.json");
        check(b.record(1, b.dir + (a ? "/ilA" : "/ilB")).value("state").toString() == "uncertain", "interleave, two presses: the song is uncertain");
    }
    // A program that doesn't finish: the third press ends it, or the limit of eight seconds; what it started ends with it.
    enum class How { ThirdPress, Limit, Close };
    for (const How how : {How::ThirdPress, How::Limit, How::Close}) {
        const std::string name = how == How::ThirdPress ? "third press: " : how == How::Limit ? "time limit: " : "closing twice: ";
        const QString file = tmp.path() + QStringLiteral("/hold%1.txt").arg(static_cast<int>(how));
        QProcess p;
        ownConsole(p);
        p.start(QCoreApplication::applicationFilePath(), {"factory_stop_key", "hold", file});
        check(p.waitForStarted(30000), name + "it starts");  // off Windows state() says "starting" until the test looks
        const long long child = childIn(file);
        check(child > 0 && alive(child), name + "the program is at work");
        if (how == How::Close) {
#ifdef _WIN32
            press(p, Key::End);  // the closing itself can't be sent here; T023
#else
            check(::kill(static_cast<pid_t>(p.processId()), SIGTERM) == 0, name + "SIGTERM is sent");
            QThread::msleep(200);
            press(p, Key::End);  // the hang-up right after it is not a further press
#endif
        } else {
            press(p, Key::CtrlC, how == How::Limit ? 5 : 1);  // five at once: a key that is held down
            QThread::msleep(kApart);
            check(p.state() == QProcess::Running && !p.waitForFinished(1) && !p.readAllStandardError().contains("second press"), name + "one press so far");
            press(p, Key::CtrlC);
        }
        QElapsedTimer since;
        since.start();
        if (how == How::ThirdPress) {
            QThread::msleep(kApart);
            press(p, Key::CtrlC);
        } else {
            check(!p.waitForFinished(3000), name + "it still has time to record the song");
        }
        check(finish(p, 12000) == 5 && (how != How::ThirdPress || since.elapsed() < 6000), name + "it ends with exit code 5");
        check(until([&] { return !alive(child); }, 5000), name + "nothing that it started is left");
    }

    if (failures == 0) std::printf("factory_stop_key: OK\n");
    return failures == 0 ? 0 : 1;
}
