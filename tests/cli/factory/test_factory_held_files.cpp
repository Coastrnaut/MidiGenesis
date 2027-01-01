// MG-5245 cli.factory_held_files, the user path: `midigenesis_ws factory run --auto-usage` over the fake Claude Code program (absolute
// path; every record a mock; no model, no network), while a second program, as a virus scanner does, holds the run's files in turn.
// A: short holds of a record, the lock, the approval and the log change nothing. B: a record held for too long stops the run with a
// true text, and the next start sends only the other song. C: the runner is ended while it waits for the record; the next start
// finds the paid answer. D: a runner that renews late and another one that takes the folder at the same moment, two programs: never both.
// The second programs are this test program in other roles.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QTemporaryDir>
#include <QThread>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#include "held_file.h"
#include "midigenesis/ai/factory.h"

namespace {
namespace fs = std::filesystem;
namespace fac = mg::ai::factory;
using namespace std::chrono_literals;
constexpr int kRounds = 40;
constexpr std::int64_t kT0 = 1800000000;
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
fs::path pathOf(const QString& s) { return fs::path(s.toStdU16String()); }
void write(const QString& path, const QByteArray& bytes) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) (void)f.write(bytes);
}
QByteArray read(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
bool waitFor(const std::function<bool()>& what, int limitMs = 60000) {
    QElapsedTimer t;
    t.start();
    while (!what() && t.elapsed() < limitMs) QThread::msleep(2);
    return what();
}
QString record(const QString& run, int song) { return run + QStringLiteral("/cells/%1/attempt-1/record.json").arg(song, 3, 10, QLatin1Char('0')); }

// The scanner: "record 1 1500" means: once song 1 has started, hold its record for 1.5 s. One hold after the other. "booked 1 8000":
// while song 1 is being booked, hold the lock; the log, which nobody can write until then, keeps the song from starting before that.
int scan(const QString& run, const QStringList& holds) {
    std::printf("ready\n");
    std::fflush(stdout);
    for (const QString& h : holds) {
        const QStringList part = h.split(' ');
        const int song = part[1].toInt();
        if (part[0] == "booked") {
            if (!waitFor([&] { return read(run + "/events.log").contains("runner_start"); })) return 1;
            mg::test::HeldFile log(pathOf(run + "/events.log"), mg::test::Shares::Read, 60000ms);
            if (!waitFor([&] { return QFileInfo::exists(QFileInfo(record(run, song)).absolutePath()); })) return 1;
            mg::test::HeldFile lock(pathOf(run + "/runner.lock"), mg::test::Shares::Nothing, std::chrono::milliseconds(part[2].toInt()));
            log.release();
            if (!log.held() || !lock.held()) return 1;
            lock.wait();  // the whole planned time: leaving the scope ends a hold at once
            continue;
        }
        if (!waitFor([&] { return QFileInfo::exists(record(run, song)); })) return 1;
        const QString file = part[0] == "record" ? record(run, song) : run + "/" + part[0];
        mg::test::HeldFile held(pathOf(file), part[0] == "record" ? mg::test::Shares::ReadWrite : mg::test::Shares::Nothing,
                                std::chrono::milliseconds(part[2].toInt()));
        if (!held.held()) return 1;
        std::printf("held\n");
        std::fflush(stdout);
        held.wait();  // as above
    }
    return 0;
}

// D: both programs wait for the same moment of every round.
int race(const QString& role, const QString& root) {
    for (int i = 0; i < kRounds; ++i) {
        const QString dir = root + "/" + QString::number(i);
        if (!waitFor([&] { return !read(dir + "/go").isEmpty(); })) return 1;
        const auto at = std::chrono::system_clock::time_point(std::chrono::milliseconds(read(dir + "/go").trimmed().toLongLong()));
        // Each side goes first in turn, by 6 ms down to nothing; so both ways to win and the narrow cases come up.
        const auto mine = at + std::chrono::milliseconds((i % 2 == 0) == (role == "renew") ? 0 : 6 - (i / 2) % 7);
        while (std::chrono::system_clock::now() < mine) std::this_thread::yield();
        bool won = false;
        if (role == "renew") {
            won = fac::heartbeatRunnerLock(pathOf(dir), kT0 + 125, "first").ok();
        } else {
            const fac::Liveness living{[](long long, const std::string&) { return true; }, "other-host"};
            won = fac::takeRunnerLock(pathOf(dir), kT0 + 125, living).ok();
        }
        write(dir + "/" + role + ".tmp", won ? "yes" : "no");
        QFile::rename(dir + "/" + role + ".tmp", dir + "/" + role);
    }
    return 0;
}

struct Out {
    int code = -2;  // -2: ended by the test
    QString text;
};
Out finish(QProcess& p, int limitMs) {
    if (p.state() != QProcess::NotRunning && !p.waitForFinished(limitMs)) {
        p.kill();
        p.waitForFinished(5000);
    }
    Out o;
    o.code = p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -2;
    o.text = QString::fromUtf8(p.readAllStandardOutput()) + QString::fromUtf8(p.readAllStandardError());
    return o;
}

struct Batch {
    std::string name;
    QString dir, run, count;
    QString program;
    QProcess scanner;

    Batch(const QString& root, const char* n, int songs, const QString& by = QStringLiteral(MG_WS_EXE))
        : name(n), dir(root + "/" + n), run(dir + "/run"), count(dir + "/count.txt"), program(by) {
        QDir().mkpath(dir + "/home");
        write(dir + "/arm.json", R"({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high",)"
                                 R"J("max_tokens":8192,"pause_limit":90,"cli_version":"0.0.0-fake (Claude Code)"})J");
        QByteArray cells;
        for (int i = 1; i <= songs; ++i)
            cells += QByteArray(i > 1 ? "," : "") + R"({"number":)" + QByteArray::number(i) + R"(,"title":"Song )" + QByteArray::number(i) +
                     R"(","brief":"a short funk song )" + QByteArray::number(i) + R"(","seed":)" + QByteArray::number(i) + "}";
        write(dir + "/pool.json", R"({"schema":"mg.factory.cells/1","cells":[)" + cells + "]}");
        write(dir + "/ok.txt", "Usage\nCurrent session: 10% used\nresets 3pm\nCurrent week (all models): 20% used\n");
        const Out plan = command({"factory", "plan", "--arm", dir + "/arm.json", "--pool", dir + "/pool.json", "--run", run, "--auto-usage"});
        const qsizetype at = plan.text.indexOf("plan sha256 ");
        ok(plan.code == 0 && at >= 0 && command({"factory", "consent", "--run", run, "--plan-sha256", plan.text.mid(at + 12, 64)}).code == 0,
           "plan and approval\n" + plan.text.toStdString());
    }
    ~Batch() { (void)finish(scanner, 20000); }
    void ok(bool good, const std::string& what) const { check(good, name + ": " + what); }
    QProcessEnvironment environment() const {
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        for (const QString& k : env.keys())
            if (k.startsWith("ANTHROPIC_") || k.startsWith("CLAUDE_") || k.startsWith("FAKE_CLAUDE_") || k == "AWS_BEARER_TOKEN_BEDROCK" ||
                k == "MG_BUILD_TOKEN_DIR" || k == "MG_TEST_USAGE_SHARE_DIR")
                env.remove(k);
        const QString home = dir + "/home";
        env.insert("MG_FACTORY_USAGE_RETRY_MS", "50");
        env.insert("MG_TEST_USAGE_LOCK_DIR", home);
        env.insert("FAKE_CLAUDE_FIXTURE_SEQ", QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/success.jsonl"));
        env.insert("FAKE_CLAUDE_USAGE_FIXTURE", dir + "/ok.txt");
        env.insert("FAKE_CLAUDE_SEQ_COUNTER", count);
        env.insert("HOME", home);
        env.insert("USERPROFILE", home);
        env.insert("APPDATA", home + "/AppData/Roaming");
        env.insert("LOCALAPPDATA", home + "/AppData/Local");
        return env;
    }
    Out command(QStringList args, const char* verb = nullptr) const {
        if (verb) args[1] = verb;
        QProcess p;
        p.setProcessEnvironment(environment());
        p.start(program, args);
        return finish(p, 600000);
    }
    QStringList runArguments() const {
        return {"factory", "run", "--arm", dir + "/arm.json", "--pool", dir + "/pool.json", "--run", run,
                "--fake-claude", QStringLiteral(MG_FAKE_CLAUDE), "--auto-usage", "--jobs", "1"};
    }
    void scanWhile(const QStringList& holds) {
        scanner.start(QCoreApplication::applicationFilePath(), QStringList{"factory_held_files", "scan", run} + holds);
        ok(scanner.waitForReadyRead(30000), "the second program is ready");
    }
    int songsSent() const { return read(count).trimmed().toInt(); }  // written by the stand-in itself at each start
};

// SC-006, by hand: a batch of 50 songs without a hold, with the program from before MG-5245 (its path is given) and this one in turn.
int compare(const QString& before) {
    QTemporaryDir tmp;
    std::vector<double> seconds[2];
    for (int i = 0; i < 10; ++i) {
        Batch b(tmp.path(), ("speed-" + std::to_string(i)).c_str(), 50, i % 2 == 0 ? before : QStringLiteral(MG_WS_EXE));
        QElapsedTimer t;
        t.start();
        const Out o = b.command(b.runArguments());
        seconds[i % 2].push_back(static_cast<double>(t.elapsed()) / 1000);
        b.ok(o.code == 0 && b.songsSent() == 50, "50 songs, exit " + std::to_string(o.code) + "\n" + o.text.toStdString());
        std::printf("%s %.2f s\n", i % 2 == 0 ? "before" : "after ", seconds[i % 2].back());
        std::fflush(stdout);
    }
    for (auto& s : seconds) std::sort(s.begin(), s.end());
    const double old = seconds[0][2], now = seconds[1][2];
    std::printf("middle values: before %.2f s, after %.2f s\n", old, now);
    check(now <= std::max(old * 1.05, old + 1), "SC-006: at most 5% or 1 s more");
    return failures == 0 ? 0 : 1;
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_held_files, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QStringList args;
    for (int i = 0; i < argc; ++i) args << QString::fromLocal8Bit(argv[i]);
    if (args.size() > 3 && args[1] == "scan") return scan(args[2], args.mid(3));
    if (args.size() == 4 && args[1] == "race") return race(args[2], args[3]);
    if (args.size() == 3 && args[1] == "compare") return compare(args[2]);
    QTemporaryDir tmp;

    {
        Batch a(tmp.path(), "A-short", 5);
        const QStringList holds{"record 1 500", "runner.lock 2 1500", "record 3 2000", "consent.json 4 1500", "events.log 5 500"};
        a.scanWhile(holds);
        const Out o = a.command(a.runArguments());
        const Out s = finish(a.scanner, 20000);
        // Where an open file stops nothing (Linux, macOS), the batch doesn't wait and may be done before the second program gets to
        // the lock, which is gone then. So the holds count only where they hold.
        if (mg::test::kHoldsBlock) a.ok(s.code == 0 && s.text.count("held") == holds.size(), "the second program held every file");
        a.ok(o.code == 0 && a.songsSent() == 5, "the batch goes on, " + std::to_string(a.songsSent()) + " songs sent, exit " + std::to_string(o.code) + "\n" + o.text.toStdString());
        a.ok(!read(a.run + "/events.log").contains("superseded") && !QFileInfo::exists(a.run + "/runner.lock"), "nobody speaks of another runner, no lock is left");
    }
    if (mg::test::kHoldsBlock) {
        Batch b(tmp.path(), "B-long", 2);
        b.scanWhile({"record 1 9000"});
        const Out o = b.command(b.runArguments());
        b.ok(o.code == 5 && b.songsSent() == 1, "the batch stops after song 1, exit " + std::to_string(o.code) + "\n" + o.text.toStdString());
        b.ok(o.text.contains("record.json': another program has it open") && o.text.contains("answer is saved") && !o.text.contains("another runner"),
             "the text names the file and the reason\n" + o.text.toStdString());
        (void)finish(b.scanner, 20000);
        const Out again = b.command(b.runArguments());
        b.ok(again.code == 0 && b.songsSent() == 2, "the next start sends only song 2, exit " + std::to_string(again.code) + "\n" + again.text.toStdString());
    }
    if (mg::test::kHoldsBlock) {
        Batch c(tmp.path(), "C-record", 2);
        c.scanWhile({"record 1 6000"});
        QProcess first;
        first.setProcessEnvironment(c.environment());
        first.start(QStringLiteral(MG_WS_EXE), c.runArguments());
        c.ok(waitFor([&] { return QFileInfo::exists(QFileInfo(record(c.run, 1)).absolutePath() + "/" + fac::kReplyReceiptFile); }, 30000),
             "the answer to song 1 has come and the runner waits for its record");
        first.kill();
        first.waitForFinished(5000);
        (void)finish(c.scanner, 20000);
        const Out again = c.command(c.runArguments());
        c.ok(again.code == 0 && c.songsSent() == 2, "after the end of the runner: song 1 is kept, only song 2 is sent, exit " +
                                                        std::to_string(again.code) + "\n" + again.text.toStdString());
    }
    if (mg::test::kHoldsBlock) {  // the runner is ended while song 1 is booked and waits for the lock
        Batch e(tmp.path(), "E-booked", 2);
        e.scanWhile({"booked 1 8000"});
        QProcess first;
        first.setProcessEnvironment(e.environment());
        first.start(QStringLiteral(MG_WS_EXE), e.runArguments());
        e.ok(waitFor([&] { return read(e.run + "/events.log").contains("\tlock_wait\t1\t1\t"); }, 30000), "the booked song waits for the lock");
        first.kill();
        first.waitForFinished(5000);
        e.ok(e.songsSent() == 0, "nothing was sent before the end");
        (void)finish(e.scanner, 20000);
        const Out again = e.command(e.runArguments());
        e.ok(again.code == 3 && e.songsSent() == 1, "the next start sends song 2 alone, exit " + std::to_string(again.code) + "\n" + again.text.toStdString());
        e.ok(e.command({"factory", "status", "--run", e.run}).text.contains("uncertain"), "song 1 is listed, not lost");
        const Out rerun = e.command(e.runArguments() << "--cell" << "1" << "--pay-again", "rerun");  // MG-4409: nobody knows whether it was sent
        e.ok(rerun.code == 0 && e.songsSent() == 2, "the rerun sends song 1 once, exit " + std::to_string(rerun.code) + "\n" + rerun.text.toStdString());
    }
    {
        const QString root = tmp.path() + "/D-race";
        QProcess renews, takes;
        renews.start(QCoreApplication::applicationFilePath(), {"factory_held_files", "race", "renew", root});
        takes.start(QCoreApplication::applicationFilePath(), {"factory_held_files", "race", "take", root});
        check(renews.waitForStarted(30000), "D: the renewing program starts");
        int both = 0, none = 0, taken = 0;
        for (int i = 0; i < kRounds; ++i) {
            const QString dir = root + "/" + QString::number(i);
            write(dir + "/runner.lock", R"({"pid":)" + QByteArray::number(renews.processId()) + R"(,"start_time":"x","host":"first-host","started_at":1800000000,"heartbeat_at":1800000000,"owner":"first","epoch":1})");
            const auto at = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch() + 60ms).count();
            write(dir + "/go.tmp", QByteArray::number(static_cast<qlonglong>(at)));
            QFile::rename(dir + "/go.tmp", dir + "/go");
            check(waitFor([&] { return QFileInfo::exists(dir + "/renew") && QFileInfo::exists(dir + "/take"); }, 30000), "D: round " + std::to_string(i) + " ends");
            const bool renewed = read(dir + "/renew") == "yes", took = read(dir + "/take") == "yes";
            both += renewed && took;
            none += !renewed && !took;
            taken += took;
            if (renewed != took) check(read(dir + "/runner.lock").contains("\"first\"") == renewed, "D: the lock names the winner, round " + std::to_string(i));
        }
        check(both == 0, "D: both programs had the folder in " + std::to_string(both) + " of " + std::to_string(kRounds) + " rounds");
        const int renewedOnly = kRounds - taken - none;
        std::printf("D: taken %d, renewed %d, neither %d\n", taken, renewedOnly, none);
        check(taken > 0 && renewedOnly > 0, "D: each side wins at least once, else the rounds prove nothing");
        (void)finish(renews, 20000);
        (void)finish(takes, 20000);
    }

    if (failures == 0) std::printf("factory_held_files: OK\n");
    return failures == 0 ? 0 : 1;
}
