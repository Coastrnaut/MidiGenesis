// MG-5236 cli.factory_usage_lock_leftover: `midigenesis_ws factory run --auto-usage` over the fake Claude Code program (absolute
// path; every record a mock; no model, no network) finds a lock file of the usage readings that has no owner in it, as a runner
// leaves it that is ended while it takes the lock. Windows: A, an old one that nobody holds, is taken at once; B, one just made, is
// waited for until it is 10 s old; C, one that a living second program holds open, is never taken, however old; D, one with a time
// ahead of the clock does not block for good; F, one that two runs find is taken by one of them. E: a lock that a second program holds with its name in it, as before this change, is
// waited for. Linux and macOS (P): the file is never taken, because a slow living program isn't safe there.
// The second program is this test program in another role; it is ended with its lock file left behind.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QThread>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <string>
#include <thread>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#endif

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

void setAge(const QString& path, int secondsAgo) {
    std::error_code ec;
    std::filesystem::last_write_time(std::filesystem::path(path.toStdU16String()),
                                     std::filesystem::file_time_type::clock::now() - std::chrono::seconds(secondsAgo), ec);
    check(!ec, "the file's time was set");
}

// The second program: makes the lock file and keeps it until it is ended. "slow" stops before the owner's name is written.
int holdLock(const QString& role, const QString& path) {
    QLockFile named(path);
    named.setStaleLockTime(0);
    if (role == "slow") {
#ifdef _WIN32
        // As Qt opens it: others may read it, not write or delete it.
        const HANDLE h = CreateFileW(reinterpret_cast<const wchar_t*>(QDir::toNativeSeparators(path).utf16()), GENERIC_READ | GENERIC_WRITE,
                                     FILE_SHARE_READ, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h == INVALID_HANDLE_VALUE) return 1;
#else
        const int fd = ::open(path.toLocal8Bit().constData(), O_RDWR | O_CREAT | O_EXCL, 0666);
        if (fd < 0 || ::flock(fd, LOCK_EX | LOCK_NB) != 0) return 1;
#endif
    } else if (!named.tryLock(1000)) {
        return 1;
    }
    setAge(path, 60);
    if (failures > 0) return 1;
    std::printf("held\n");
    std::fflush(stdout);
    std::this_thread::sleep_for(std::chrono::seconds(120));  // ended by the test long before
    return 0;
}

QProcessEnvironment environment(const QString& home, const QStringList& addEnv) {
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (const char* k : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "ANTHROPIC_BASE_URL", "ANTHROPIC_BEDROCK_BASE_URL",
                          "ANTHROPIC_VERTEX_BASE_URL", "ANTHROPIC_FOUNDRY_BASE_URL", "CLAUDE_CODE_OAUTH_TOKEN", "CLAUDE_CODE_USE_BEDROCK",
                          "CLAUDE_CODE_USE_VERTEX", "CLAUDE_CODE_USE_FOUNDRY", "AWS_BEARER_TOKEN_BEDROCK", "FAKE_CLAUDE_USAGE_FIXTURE",
                          "FAKE_CLAUDE_USAGE_EXIT", "FAKE_CLAUDE_MODE", "FAKE_CLAUDE_USAGE_DELAY_MS", "FAKE_CLAUDE_COUNT",
                          "FAKE_CLAUDE_USAGE_WAIT_FILE"})
        env.remove(QString::fromLatin1(k));
    env.remove(QStringLiteral("MG_BUILD_TOKEN_DIR"));
    env.insert("MG_FACTORY_USAGE_RETRY_MS", "50");
    env.insert("MG_TEST_USAGE_LOCK_DIR", home);  // the lock only: every reading starts the fake
    env.remove(QStringLiteral("MG_TEST_USAGE_SHARE_DIR"));
    env.insert("FAKE_CLAUDE_FIXTURE", QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"));
    env.insert("HOME", home);
    env.insert("USERPROFILE", home);
    env.insert("APPDATA", home + "/AppData/Roaming");
    env.insert("LOCALAPPDATA", home + "/AppData/Local");
    for (const QString& kv : addEnv) env.insert(kv.section('=', 0, 0), kv.section('=', 1));
    return env;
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

struct Out {
    int code = -2;  // -2: ended by the test
    QString text;
};
Out finish(QProcess& p, int limitMs) {
    if (!p.waitForFinished(limitMs)) {
        p.kill();
        p.waitForFinished(5000);
    }
    Out o;
    o.code = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -2;
    o.text = QString::fromUtf8(p.readAllStandardOutput()) + QString::fromUtf8(p.readAllStandardError());
    return o;
}

// One batch of one song with its own folder for the lock.
struct Part {
    std::string name;
    QString dir, home, lock, count, runDir, usage;
    QProcess run, holder;
    QElapsedTimer clock;  // from just before the lock file is made, or from the start of the run
    QStringList more;     // further settings of the stand-in

    Part(const QString& root, const char* partName) : name(partName), dir(root + "/" + partName) {
        home = dir + "/home";
        lock = home + "/midigenesis-claude-usage.lock";
        count = dir + "/count.txt";
        runDir = dir + "/run";
        QDir().mkpath(home);
        write(dir + "/arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                                 R"J("max_tokens":8192,"pause_limit":90,"cli_version":"0.0.0-fake (Claude Code)"})J");
        write(dir + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[)"
                                  R"({"number":1,"title":"One","brief":"a short funk song","seed":1}]})");
        write(dir + "/ok.txt", "Usage\nCurrent session: 10% used\nresets 3pm\nCurrent week (all models): 20% used\n");
        const Out plan = command({"factory", "plan", "--arm", dir + "/arm.json", "--pool", dir + "/pool.json", "--run", runDir, "--auto-usage"});
        const qsizetype at = plan.text.indexOf("plan sha256 ");
        ok(plan.code == 0 && at >= 0 && command({"factory", "consent", "--run", runDir, "--plan-sha256", plan.text.mid(at + 12, 64)}).code == 0,
           "plan and consent");
    }
    ~Part() { letGo(); }
    void ok(bool good, const std::string& what) const { check(good, name + ": " + what); }
    Out command(const QStringList& args) const {
        QProcess p;
        p.setProcessEnvironment(environment(home, {}));
        p.start(QStringLiteral(MG_WS_EXE), args);
        return finish(p, 60000);
    }
    void leaveEmptyFile(int secondsAgo) {
        clock.start();
        write(lock, "");
        setAge(lock, secondsAgo);
    }
    void hold(const QString& role) {
        holder.start(QCoreApplication::applicationFilePath(), {"factory_usage_lock_leftover", role, lock});
        ok(holder.waitForReadyRead(30000) && holder.readAll().contains("held"), "the second program holds the lock file");
    }
    void letGo() {
        if (holder.state() == QProcess::NotRunning) return;
        holder.kill();
        holder.waitForFinished(5000);
    }
    void start() {
        run.setProcessEnvironment(environment(home, QStringList{"FAKE_CLAUDE_USAGE_FIXTURE=" + dir + "/ok.txt", "FAKE_CLAUDE_COUNT=" + count} + more));
        run.start(QStringLiteral(MG_WS_EXE), {"factory", "run", "--arm", dir + "/arm.json", "--pool", dir + "/pool.json", "--run", runDir,
                                              "--fake-claude", QStringLiteral(MG_FAKE_CLAUDE), "--auto-usage", "--jobs", "1"});
        if (!clock.isValid()) clock.start();
    }
    bool readingStarted() const { return read(count).contains("/usage"); }
    // Seconds on the clock when the first usage reading is seen; -1 when none came in time or the run has ended without one.
    double firstReading(int limitMs) {
        while (!readingStarted())
            if (clock.elapsed() > limitMs || run.waitForFinished(10)) {
                if (!readingStarted()) return -1.0;
                break;
            }
        return static_cast<double>(clock.elapsed()) / 1000.0;
    }
    // The waiting line: once for each wait of 5 s or more, naming the file.
    void saysTheWait(const QString& text, int times) const {
        ok(text.count("note: Waiting for another Claude Code usage reading") == times &&
               text.count("Lock file: " + QDir::toNativeSeparators(lock)) == times,
           "the run says " + std::to_string(times) + " time(s) what it waits for\n" + text.toStdString());
    }
    void endsWell(int limitMs, int waits) {
        const Out o = finish(run, limitMs);
        if (waits >= 0) saysTheWait(o.text, waits);  // -1: the wait can be shorter or longer than 5 s
        ok(o.code == 0 && QFileInfo::exists(runDir + "/cells/001/attempt-1"),
           "the run goes on and ends by itself: exit " + std::to_string(o.code) + "\n" + o.text.toStdString());
        ok(!QFileInfo::exists(lock), "no lock file is left behind");
    }
};

}  // namespace

MG_TEST_MAIN_ARGS(factory_usage_lock_leftover, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc == 3) return holdLock(QString::fromLocal8Bit(argv[1]), QString::fromLocal8Bit(argv[2]));
    QTemporaryDir tmp;

#ifdef _WIN32
    {
        Part a(tmp.path(), "A-old");
        a.leaveEmptyFile(60);
        a.start();
        const double s = a.firstReading(30000);
        a.ok(s >= 0, "an empty lock file that is a minute old and held by nobody stops no usage reading");
        a.endsWell(30000, 0);
    }
    {
        Part b(tmp.path(), "B-young");
        b.leaveEmptyFile(0);
        b.start();
        const double s = b.firstReading(40000);
        b.ok(s >= 9.9, "an empty lock file just made is waited for until it is 10 s old: first reading after " + std::to_string(s) + " s");
        b.endsWell(30000, -1);  // a slow start leaves less than 5 s to wait
    }
    {
        Part d(tmp.path(), "D-ahead");
        d.leaveEmptyFile(-3600);
        d.start();
        const double s = d.firstReading(40000);
        d.ok(s >= 5.0, "a lock file with a time ahead of the clock is watched for 5 s and then taken: first reading after " + std::to_string(s) + " s");
        d.endsWell(30000, -1);
    }
    {
        // F: two runs wait at the same young file and try for it at about the same time. The stand-in's first reading is held until
        // the other run, known by the lock's owner, says that it waits, so a second reading beside the first would be seen.
        Part f(tmp.path(), "F-first"), g(tmp.path(), "F-second");
        g.home = f.home;
        g.lock = f.lock;
        g.count = f.count;
        const QString go = f.dir + "/go";
        f.more = g.more = QStringList{"FAKE_CLAUDE_USAGE_WAIT_FILE=" + go + "@1"};
        f.leaveEmptyFile(0);
        f.start();
        g.start();
        f.ok(f.firstReading(60000) >= 0, "one of the two runs takes the leftover file and reads");
        const qint64 owner = read(f.lock).split('\n').value(0).trimmed().toLongLong();
        f.ok(owner == f.run.processId() || owner == g.run.processId(), "the lock file names the run that reads");
        Part& waiting = owner == f.run.processId() ? g : f;
        QByteArray said;
        QElapsedTimer held;
        held.start();
        while (!said.contains("note: Waiting for another") && held.elapsed() < 30000) {
            waiting.run.waitForReadyRead(50);
            said += waiting.run.readAllStandardError();
        }
        waiting.ok(said.contains("note: Waiting for another"), "the other run waits at the same lock");
        // The line can be there before the first reading starts, so look for a second reading for 3 s more.
        QThread::sleep(3);
        f.ok(read(f.count).count("/usage") == 1, "the other run doesn't read beside it");
        write(go, "go\n");
        for (Part* p : {&f, &g}) {
            const Out o = finish(p->run, 60000);
            p->ok(o.code == 0, "the run ends by itself: exit " + std::to_string(o.code) + "\n" + o.text.toStdString());
        }
        f.ok(!QFileInfo::exists(f.lock), "no lock file is left behind");
    }
#else
    {
        Part p(tmp.path(), "P-kept");
        p.leaveEmptyFile(60);
        p.start();
        p.ok(p.firstReading(12000) < 0 && p.run.state() == QProcess::Running, "the empty lock file is waited for");
        p.ok(QFileInfo::exists(p.lock), "the empty lock file is not taken away");
        p.saysTheWait(finish(p.run, 0).text, 1);
    }
#endif
    for (const char* role : {"slow", "named"}) {
        Part c(tmp.path(), role[0] == 's' ? "C-slow" : "E-named");
        c.hold(role);
        c.start();
        c.ok(c.firstReading(14000) < 0 && c.run.state() == QProcess::Running, "no usage reading starts while the second program holds the lock");
        c.ok(QFileInfo::exists(c.lock) && c.holder.state() == QProcess::Running, "the second program still has its lock file");
        c.letGo();
#ifndef _WIN32
        if (role[0] == 's') {  // nobody takes the empty file away there
            c.saysTheWait(finish(c.run, 0).text, 1);
            continue;
        }
#endif
        c.ok(c.firstReading(40000) >= 0, "the reading starts after the second program has ended");
        c.endsWell(30000, 1);
    }

    if (failures == 0) std::printf("factory_usage_lock_leftover: OK\n");
    return failures == 0 ? 0 : 1;
}
