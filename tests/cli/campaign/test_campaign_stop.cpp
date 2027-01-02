// MG-4674 (specs/4674-mg-4674-cli-json-limits-and-lint): a real Ctrl+C for the real program. The campaign and its folder are made
// here. On Windows the program has a console of its own without a window, so the signal reaches it and this test only.
#include "mg_test_main.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QThread>

#include <cstdio>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <qt_windows.h>
#else
#include <signal.h>
#endif

namespace {
int failures = 0;
void check(bool ok, const QString& what) {
    if (ok) return;
    std::printf("FAIL %s\n", qPrintable(what));
    ++failures;
}

struct Program {
    QProcess p;
    QString out;
    ~Program() {
        if (p.state() != QProcess::NotRunning) { p.kill(); p.waitForFinished(10000); }
    }
    bool start(const QString& exe, const QStringList& args) {
#ifdef Q_OS_WIN
        ::SetConsoleCtrlHandler(nullptr, FALSE);  // a child inherits "Ctrl+C is ignored", also from the shell of this test
        p.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* a) { a->flags |= CREATE_NO_WINDOW; });
#endif
        p.start(exe, args);
        return p.waitForStarted(60000);
    }
    bool waitFor(const QString& line, int ms) {
        QElapsedTimer t;
        t.start();
        while (!out.contains(line) && t.elapsed() < ms && p.state() != QProcess::NotRunning) {
            p.waitForReadyRead(20);
            out += QString::fromUtf8(p.readAllStandardOutput());
        }
        return out.contains(line);
    }
    bool ctrlC() {
#ifdef Q_OS_WIN
        ::FreeConsole();
        if (!::AttachConsole(static_cast<DWORD>(p.processId()))) return false;
        ::SetConsoleCtrlHandler(nullptr, TRUE);  // not this test
        const bool sent = ::GenerateConsoleCtrlEvent(CTRL_C_EVENT, 0) != 0;
        QThread::msleep(50);
        ::FreeConsole();
        return sent;
#else
        return ::kill(static_cast<pid_t>(p.processId()), SIGINT) == 0;
#endif
    }
    int end(int ms) {  // the exit code, or -1 for a program that didn't end by itself
        if (!p.waitForFinished(ms) && p.state() != QProcess::NotRunning) return -1;
        out += QString::fromUtf8(p.readAllStandardOutput());
        return p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -2;
    }
};

QByteArray songs(const QString& folder) {  // one line per job, in order
    QByteArray all;
    for (int i = 1; i <= 6; ++i) {
        QFile f(folder + QStringLiteral("/jobs/job%1/best.mid").arg(i));
        all += f.open(QIODevice::ReadOnly) ? QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex() : QByteArray("none");
        all += '\n';
    }
    return all;
}
}  // namespace

MG_TEST_MAIN_ARGS(campaign_stop, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    if (!tmp.isValid()) return 1;
    const QString exe = QStringLiteral(MG_CLI_EXE);

    QJsonArray jobs;
    for (int i = 1; i <= 6; ++i)
        jobs.append(QJsonObject{{"id", QStringLiteral("job%1").arg(i)}, {"preset", "synthwave"}, {"seed", i}, {"evolutionSeed", 100 + i},
                                {"form", "intro:8,verse:16,chorus:16,outro:8"}});
    QFile file(tmp.filePath("songs.json"));
    check(file.open(QIODevice::WriteOnly), "write the campaign");
    file.write(QJsonDocument(QJsonObject{{"schema", "midigenesis.campaign"}, {"version", 1}, {"name", "stop"}, {"timeBudgetSeconds", 0}, {"jobs", jobs},
                                         {"evolution", QJsonObject{{"population", 40}, {"generations", 0}, {"survivors", 2}, {"elites", 1}}}})
                   .toJson());
    file.close();

    {
        Program whole;
        check(whole.start(exe, {"campaign", file.fileName(), "--dir", tmp.filePath("whole")}) && whole.end(400000) == 0, "the campaign runs through");
    }
    const QString dir = tmp.filePath("stopped");
    int done = 0;
    {
        Program run;
        check(run.start(exe, {"campaign", file.fileName(), "--dir", dir}), "start");
        check(run.waitFor("job job1 done 1/6", 200000), "the first job is done: " + run.out);
        check(run.ctrlC(), "send Ctrl+C");
        const int code = run.end(60000);
        const QString err = QString::fromUtf8(run.p.readAllStandardError());
        check(code == 130, QStringLiteral("exit code %1 after Ctrl+C").arg(code));
        const auto m = QRegularExpression("stopped after (\\d+) of 6 jobs; continue with --resume (.+)").match(err);
        check(m.hasMatch() && m.captured(2).trimmed() == dir, "the text names the folder: " + err);
        done = m.captured(1).toInt();
        check(done >= 1 && done < 6, QStringLiteral("stopped inside the campaign, after %1 jobs").arg(done));
        check(run.out.count(" done ") == done, "only finished jobs are counted: " + run.out);
        check(QFile::exists(dir + "/jobs/job1/best.mid") && !QFile::exists(dir + "/jobs/job6/best.mid"), "the finished job is kept, the last isn't there");
        QFile cp(dir + "/checkpoint.json");
        check(cp.open(QIODevice::ReadOnly) && QJsonDocument::fromJson(cp.readAll()).object().value("completed").toArray().size() == done,
              "the checkpoint holds the finished jobs only");
    }
    {
        Program rest;
        check(rest.start(exe, {"campaign", "--resume", dir}) && rest.end(400000) == 0, "resumed to the end");
        check(rest.out.contains(QStringLiteral(" ran=%1 ").arg(6 - done)), "the unfinished job is made again: " + rest.out);
    }
    check(!songs(dir).contains("none") && songs(dir) == songs(tmp.filePath("whole")), "the same songs as without a stop");

    {  // US1-5
        Program child;
        check(child.start(QStringLiteral(MG_CORE_TESTS), {"campaign_stop_check", "--child"}) && child.waitFor("ready", 60000), "the second program starts");
        check(child.ctrlC() && child.waitFor("asked", 30000) && child.p.state() == QProcess::Running, "the first Ctrl+C only asks: " + child.out);
        check(child.ctrlC(), "send the second Ctrl+C");
        const int code = child.end(20000);
        check(code != -1 && code != 0, QStringLiteral("the second Ctrl+C ends the program (%1)").arg(code));
    }
    if (failures) return 1;
    std::printf("campaign_stop: OK\n");
    return 0;
}
