// MG-3662: the automatic usage reader on the studio's Claude Code route, with the fake claude printing planted usage
// reports. Nothing real runs; no credential is read.
#include "mg_test_main.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QElapsedTimer>
#include <QLockFile>
#include <QCryptographicHash>
#include <QScopeGuard>
#include <QSet>
#include <QStandardPaths>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <memory>
#include <optional>
#include <set>
#include <atomic>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <thread>
#include <vector>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <share.h>
#include <sys/stat.h>
#endif

#include "claude_cli_test_util.h"
#include "midigenesis/ai/cli_send_guard.h"
#include "midigenesis/ai/cli_usage_reader.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/qt/cli_studio_route.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using namespace mg::test::cli;

namespace {
// MG-4198: the stand-in's login (no settings folder) keeps its usage state in a file of its own.
const QString kOwnState = QString::fromStdString(usageStateFileName(usageLoginKey(std::string())));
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
        auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        return p.ok() ? p.value() : CliSendPreview{};
    }
};
}  // namespace

class TestClaudeCliUsageReader : public QObject {
    Q_OBJECT
    const ConsentGiven consentGiven_;  // MG-4672: for the readings on the test's own thread
    struct Lane {
        Result<UsageReading> got = Error{"x", "x"};
        int tries = 0;
    };
    static int countLines(const QString& path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? static_cast<int>(QString::fromUtf8(f.readAll()).split('\n', Qt::SkipEmptyParts).size()) : 0;
    }
    // n lanes on the real clock, one share folder and one start count; the read limit 1.5 s, the hold 1 s.
    // MG-3929: the share folder's start log (lane, time, reason of every read started), shown when a count is off.
    static QByteArray startLog(QTemporaryDir& share) {
        QFile f(share.filePath("midigenesis-claude-usage-starts.jsonl"));
        return "starts: " + (f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("(no start log)"));
    }
    static std::vector<Lane> runLanes(QTemporaryDir& share, const char* exitCode, int hangFirst, int n,
                                      const char* fixtureName = "usage_ok.txt") {
        std::vector<std::unique_ptr<Rig>> rigs;
        for (int i = 0; i < n; ++i) {
            rigs.push_back(std::make_unique<Rig>());
            rigs.back()->open("usage_ok.txt");
            auto p = rigs.back()->program(fixtureName, exitCode);
            p.extraEnv["FAKE_CLAUDE_COUNT"] = share.filePath("starts.txt").toStdString();
            p.extraEnv["FAKE_CLAUDE_USAGE_HANG_FIRST"] = std::to_string(hangFirst);
            rigs.back()->route->setProgram(p);
            rigs.back()->route->setUsageShareFolder(share.path());
            rigs.back()->route->setClock([] { return static_cast<std::int64_t>(QDateTime::currentSecsSinceEpoch()); });
            // 6 s: the read after the hang includes starting the fake, which can take seconds under load (a 1.5 s
            // limit made that read time out, so a third read started; agent-guard 12-22).
            rigs.back()->route->setUsageReadTimeoutMs(6000);
            rigs.back()->route->setUsageFailureHoldSeconds(1);
        }
        for (auto& r : rigs) r->route->beginUsageRun();  // every lane's start: before any read can fail
        std::vector<Lane> lanes(n);
        std::vector<std::thread> threads;
        for (int i = 0; i < n; ++i)
            threads.emplace_back([&, i] {
                const ConsentGiven yes;
                for (int t = 0; t < 4; ++t) {  // factory_host: the first try and three retries of cli.usage.reader_failed
                    if (t > 0) std::this_thread::sleep_for(std::chrono::milliseconds(50));
                    lanes[i].got = rigs[i]->route->readUsage();
                    ++lanes[i].tries;
                    if (lanes[i].got.ok() || lanes[i].got.error().code != "cli.usage.reader_failed") break;
                }
            });
        for (auto& t : threads) t.join();
        return lanes;
    }
    // MG-4108: one lane (a new run) of a share folder on the made-up clock `clock`, its starts counted in the folder.
    static std::unique_ptr<Rig> lane(QTemporaryDir& share, const std::int64_t& clock, const char* exitCode,
                                     const char* fixtureName = "usage_ok.txt") {
        auto r = std::make_unique<Rig>();
        r->open(fixtureName, exitCode);
        auto p = r->program(fixtureName, exitCode);
        p.extraEnv["FAKE_CLAUDE_COUNT"] = share.filePath("starts.txt").toStdString();
        r->route->setProgram(p);
        r->route->setUsageShareFolder(share.path());
        r->route->setClock([&clock] { return clock; });
        r->route->setUsageFailureHoldSeconds(-1);  // no 60 s hold, so lanes arriving at once all reach the limit's rule
        r->route->beginUsageRun();
        return r;
    }
    static std::optional<SharedUsage> sharedNow(QTemporaryDir& share, std::int64_t at) {
        QFile f(share.filePath(kOwnState));
        if (!f.open(QIODevice::ReadOnly)) return std::nullopt;
        return parseSharedUsage(f.readAll().toStdString(), usageLoginKey(std::string()), at, 60);
    }
    static void plant(const QString& path, const SharedUsage& s) {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        const std::string t = sharedUsageText(s, usageLoginKey(std::string()));
        f.write(t.data(), static_cast<qint64>(t.size()));
    }

    // MG-4108 (research check of 9cf024f13f): another lane's note, written straight into the shared file while this
    // lane's read runs (no QVERIFY: it runs on a second thread). extra: extra usage; otherwise a five-hour rejection.
    static bool noteMeanwhile(const QString& path, std::int64_t at, bool extra) {
        QFile in(path);
        if (!in.open(QIODevice::ReadOnly)) return false;
        auto s = parseSharedUsage(in.readAll().toStdString(), usageLoginKey(std::string()), at, 60).value_or(SharedUsage{});
        in.close();
        if (extra) {
            s.extraUsageAt = at;
        } else {
            UsageReading u;
            u.readAt = at;
            u.source = kUsageStreamSource;
            u.fiveHourReported = false;
            u.fiveHourRejected = true;
            s.reading = u;
        }
        const std::string t = sharedUsageText(s, usageLoginKey(std::string()));
        QFile out(path);
        return out.open(QIODevice::WriteOnly | QIODevice::Truncate) && out.write(t.data(), static_cast<qint64>(t.size())) ==
                                                                          static_cast<qint64>(t.size());
    }
    // A read that takes 66 s on the route's clock; 63 s in, another lane writes its note.
    static void longReadWithNote(bool extra, const char* expectedCode) {
        std::atomic<std::int64_t> clock{1'800'000'000};  // declared first: it outlives the route that reads it
        Rig a;
        a.open("usage_ok.txt");
        a.route->setUsageShareFolder(a.tmp.path());
        auto p = a.program("usage_ok.txt");
        p.extraEnv["FAKE_CLAUDE_USAGE_DELAY_MS"] = "2500";
        a.route->setProgram(p);
        const std::int64_t start = clock.load();
        a.route->setClock([&clock] { return clock.load(); });
        const QString path = a.tmp.filePath(kOwnState);
        std::atomic<bool> wrote{false};
        std::thread other([&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(800));
            clock = start + 63;
            // On a slow machine the reading lane's own start record may not be there yet, or be written at this moment: tried again
            // while the read goes on (it takes 2.5 s).
            for (int i = 0; i < 28 && !(wrote = noteMeanwhile(path, start + 63, extra)); ++i)
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            clock = start + 66;
        });
        auto mine = a.route->readUsage();
        other.join();
        QVERIFY(wrote.load());
        QCOMPARE(a.starts().size(), 1);
        QVERIFY(mine.ok());
        // This lane sends only on what the file now says.
        QCOMPARE(QString::fromStdString(a.route->check(a.prepare(), mine.value()).code), QString(expectedCode));
        // A later lane reads the note from the file and starts nothing.
        Rig c;
        c.open("usage_ok.txt");
        c.route->setUsageShareFolder(a.tmp.path());
        c.t = start + 70;
        auto later = c.route->readUsage();
        QVERIFY(later.ok() && later.value().shared);
        QCOMPARE(QString::fromStdString(c.route->check(c.prepare(), later.value()).code), QString(expectedCode));
        QCOMPARE(c.starts().size(), 0);
    }

    // MG-4198: a lane of the login with settings folder `configDir` (empty: the stand-in's own login, no folder), its starts
    // counted in `count`.
    static std::unique_ptr<Rig> loginLane(QTemporaryDir& share, const std::int64_t& clock, const QString& configDir,
                                          const QString& count, const char* fixtureName = "usage_ok.txt",
                                          const char* exitCode = "0") {
        auto r = lane(share, clock, exitCode, fixtureName);
        auto p = r->program(fixtureName, exitCode);
        p.extraEnv["FAKE_CLAUDE_COUNT"] = count.toStdString();
        if (!configDir.isEmpty()) p.extraEnv["CLAUDE_CONFIG_DIR"] = QDir::toNativeSeparators(configDir).toStdString();
        r->route->setProgram(p);
        r->route->beginUsageRun();
        return r;
    }
    static QString stateFileOf(const QString& configDir) {
        return QString::fromStdString(usageStateFileName(usageLoginKey(claudeLoginFolder(configDir).toStdString())));
    }
    static std::optional<SharedUsage> stateOf(QTemporaryDir& share, const QString& configDir, std::int64_t at) {
        QFile f(share.filePath(stateFileOf(configDir)));
        if (!f.open(QIODevice::ReadOnly)) return std::nullopt;
        return parseSharedUsage(f.readAll().toStdString(), usageLoginKey(claudeLoginFolder(configDir).toStdString()), at, 60);
    }
    static QByteArray bytesOf(const QString& path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("(missing)");
    }

#ifdef _WIN32
    // Lane `r`'s reply reports extra usage while another program holds the state file: true when the note then stands beside it
    // and the state file is free again (no QVERIFY: it may run on a second thread).
    static bool replyWithExtraUsageWhileLocked(Rig& r, const QString& path) {
        int fd = -1;
        if (_wsopen_s(&fd, reinterpret_cast<const wchar_t*>(path.utf16()), _O_RDONLY | _O_BINARY, _SH_DENYRW, _S_IREAD) != 0) return false;
        const auto x = r.route->shareReplyReading(
            "{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"allowed\",\"rateLimitType\":\"seven_day\",\"isUsingOverage\":true,"
            "\"unifiedWindows\":{\"seven_day\":{\"utilization\":0.30,\"status\":\"allowed\"}}},\"written_at\":\"2026-12-22T16:51:09Z\"}\n");
        _close(fd);
        return x && x->usingOverage && QFileInfo::exists(path + ".extra-usage");
    }
#endif

private slots:
    // MG-4108 (research check of 9cf024f13f, MUST): a usage read that takes longer than 60 s must not lose an
    // extra-usage note or a five-hour rejection that another lane wrote meanwhile; no lane may send after it.
    void extraUsageDuringALongReadStopsEveryLane() { longReadWithNote(true, "cli.usage.extra_usage"); }
    void fiveHourRejectionDuringALongReadStopsEveryLane() { longReadWithNote(false, "cli.usage.five_hour_pause"); }

    // MG-4108: a note that says stop, dated far ahead of this clock, is kept from now (and written back once); only an
    // allowed reading there, a permission, is dropped.
    void futureStopNotesAreKept() {
        {
            Rig r;
            r.open("usage_ok.txt");
            r.route->setUsageShareFolder(r.tmp.path());
            SharedUsage s;
            s.extraUsageAt = r.t + 3600;
            plant(r.tmp.filePath(kOwnState), s);
            auto u = r.route->readUsage();
            QVERIFY(u.ok() && u.value().usingOverage);
            QCOMPARE(QString::fromStdString(r.route->check(r.prepare(), u.value()).code), QString("cli.usage.extra_usage"));
            QCOMPARE(r.starts().size(), 0);
            QFile f(r.tmp.filePath(kOwnState));
            QVERIFY(f.open(QIODevice::ReadOnly));
            const auto back = parseSharedUsage(f.readAll().toStdString(), usageLoginKey(std::string()), r.t, 60);
            QVERIFY(back && back->extraUsageAt == r.t && back->clamped.empty());  // written back once, at this clock
            QFile log(r.tmp.filePath("midigenesis-claude-usage-starts.jsonl"));
            QVERIFY(log.open(QIODevice::ReadOnly));
            QVERIFY(log.readAll().contains("times ahead of this clock set to now and written back: extra_usage_at"));
        }
        {
            Rig r;
            r.open("usage_ok.txt");
            r.route->setUsageShareFolder(r.tmp.path());
            SharedUsage s;
            UsageReading u;
            u.readAt = r.t + 3600;
            u.source = kUsageStreamSource;
            u.fiveHourReported = false;
            u.fiveHourRejected = true;
            s.reading = u;
            plant(r.tmp.filePath(kOwnState), s);
            auto got = r.route->readUsage();
            QVERIFY(got.ok() && got.value().fiveHourRejected);
            QCOMPARE(QString::fromStdString(r.route->check(r.prepare(), got.value()).code), QString("cli.usage.five_hour_pause"));
            QCOMPARE(r.starts().size(), 0);
        }
        {
            Rig r;
            r.open("usage_ok.txt");
            r.route->setUsageShareFolder(r.tmp.path());
            SharedUsage s;
            UsageReading u;
            u.readAt = r.t + 3600;
            u.source = kUsageReaderSource;
            u.weeklyPercent = 20;
            u.fiveHourReported = false;
            s.reading = u;
            plant(r.tmp.filePath(kOwnState), s);
            auto got = r.route->readUsage();  // the allowed 20% from the future is dropped: a fresh read
            QVERIFY(got.ok() && !got.value().shared && got.value().weeklyPercent == 50.0);
            QCOMPARE(r.starts().size(), 1);
        }
    }

    // MG-4108 (research check, small): a next_read_due far ahead (a wrong clock) is shortened to one wait and written
    // back once, so it runs out after 30 minutes instead of moving with every look.
    void farDueTimeRunsOut() {
        Rig r;
        r.open("usage_ok.txt");
        r.route->setUsageShareFolder(r.tmp.path());
        SharedUsage s;
        s.failedReads = 8;
        s.failedAt = r.t - 100;
        s.failureReason = "planted";
        s.nextReadDue = r.t + 10 * 86400;
        plant(r.tmp.filePath(kOwnState), s);
        const std::int64_t t0 = r.t;
        auto first = r.route->readUsage();
        QVERIFY(!first.ok());
        QCOMPARE(QString::fromStdString(first.error().code), QString(kUsageFolderLimitCode));
        r.t = t0 + 900;
        auto mid = r.route->readUsage();
        QVERIFY(!mid.ok() && mid.error().code == kUsageFolderLimitCode);
        QCOMPARE(r.starts().size(), 0);
        r.t = t0 + kUsageFolderLimitWaitSeconds + 1;
        auto after = r.route->readUsage();  // the one single read after the 30 minutes
        QVERIFY2(after.ok(), after.ok() ? "" : after.error().message.c_str());
        QCOMPARE(r.starts().size(), 1);
    }

    // MG-4672: who reads the usage for a batch sets the question; without the approval Claude Code isn't started, and a reading that
    // never started is no failed one. The question is asked again for each reading, also the next try after a failed one.
    void noConsentStartsNothing() {
        Rig r;
        r.open("usage_ok.txt", "3");
        int asked = 0;
        {
            const UsageConsent consent([&]() -> std::optional<Error> {
                if (++asked == 1) return std::nullopt;
                return Error{"consent.stale", "planted"};
            });
            const auto first = r.route->readUsage();
            QVERIFY(!first.ok() && first.error().code == "cli.usage.reader_failed");
            QCOMPARE(r.starts().size(), 1);
            r.t += 3600;
            const auto second = r.route->readUsage();
            QVERIFY(!second.ok());
            QCOMPARE(QString::fromStdString(second.error().code), QString("consent.stale"));
            QCOMPARE(r.starts().size(), 1);
        }
        r.route->setProgram(r.program("usage_ok.txt"));
        QVERIFY2(r.route->readUsage().ok(), "with the consent again, and after a refused reading, the next one starts at once");
        QCOMPARE(r.starts().size(), 2);
        QCOMPARE(asked, 2);
    }

    // MG-4672 (ruling 666): a reader whose caller forgot the question, or set an empty one, starts nothing. A question belongs to
    // its thread, so a thread of its own has none.
    void noQuestionStartsNothing() {
        Rig r;
        r.open("usage_ok.txt");
        std::vector<Result<UsageReading>> got;
        std::thread([&] {
            got.push_back(r.route->readUsage());
            got.push_back(r.route->readUsageFull(r.t));
            const UsageConsent empty{UsageConsent::Ask()};
            got.push_back(r.route->readUsage());
        }).join();
        QCOMPARE(r.starts().size(), 0);
        for (const auto& g : got) {
            QVERIFY(!g.ok());
            QCOMPARE(QString::fromStdString(g.error().code), QString("consent.required"));
        }
    }

    // MG-4108 US1/SC-001: lanes arrive all the time and every read fails: 8 starts, then none for 30 minutes, then one;
    // its failure begins the next 30 minutes at once; a good read sets the count to zero.
    void folderLimitEightThenThirtyMinutes() {
        QTemporaryDir share;
        std::int64_t clock = 1'800'000'000;
        const std::int64_t t0 = clock;
        Result<UsageReading> last = Error{"x", "x"};
        for (int i = 0; i < 8; ++i, clock += 60) last = lane(share, clock, "3")->route->readUsage();
        QVERIFY2(countLines(share.filePath("starts.txt")) == 8, startLog(share).constData());
        QCOMPARE(QString::fromStdString(last.error().code), QString("cli.usage.reader_failed"));
        QVERIFY(QString::fromStdString(last.error().message).contains("8 failed usage reads in a row"));
        const std::int64_t eighth = t0 + 7 * 60;
        for (clock = eighth + 1; clock < eighth + kUsageFolderLimitWaitSeconds; clock += 90) {
            auto r = lane(share, clock, "3")->route->readUsage();
            QVERIFY(!r.ok());
            QCOMPARE(QString::fromStdString(r.error().code), QString(kUsageFolderLimitCode));
            const QString m = QString::fromStdString(r.error().message);
            QVERIFY2(m.contains("8 failed usage reads in a row") && m.contains(" UTC (") && m.contains(" EST)") &&
                         m.contains("factory usage --run DIR"), qPrintable(m));
        }
        QVERIFY2(countLines(share.filePath("starts.txt")) == 8, "no read during the 30 minutes");
        clock = eighth + kUsageFolderLimitWaitSeconds;
        auto one = lane(share, clock, "3")->route->readUsage();  // the one single read: it fails
        QVERIFY(!one.ok() && one.error().code == "cli.usage.reader_failed");
        QCOMPARE(countLines(share.filePath("starts.txt")), 9);
        const std::int64_t ninth = clock;
        for (clock = ninth + 1; clock < ninth + kUsageFolderLimitWaitSeconds; clock += 300) {
            auto r = lane(share, clock, "3")->route->readUsage();
            QVERIFY(!r.ok() && r.error().code == kUsageFolderLimitCode);
            QVERIFY(QString::fromStdString(r.error().message).contains("9 failed usage reads in a row"));
        }
        QCOMPARE(countLines(share.filePath("starts.txt")), 9);
        clock = ninth + kUsageFolderLimitWaitSeconds;
        auto good = lane(share, clock, "0")->route->readUsage();
        QVERIFY2(good.ok() && good.value().weeklyPercent == 50.0, good.ok() ? "" : good.error().message.c_str());
        QCOMPARE(countLines(share.filePath("starts.txt")), 10);
        auto after = sharedNow(share, clock);
        QVERIFY(after && usageFailuresInRow(*after) == 0 && after->nextReadDue == 0 && !after->openStart && after->startSeq == 10);
    }

    // MG-4198 (reader's check of 2026-12-22), the person's way: another program holds the login's usage state file open
    // while a usage read runs. The read's end must not take the file for "no state": nothing is used or counted, the file
    // keeps its failure count and folder stop, and the message says the file could not be read.
    void lockedStateFileDuringReadIsNeverReplaced() {
#ifndef _WIN32
        QSKIP("a file that exists but cannot be opened is planted with a Windows share lock");
#else
        struct Case {
            const char *name, *exitCode, *report, *code;
        };
        for (const Case& c : {Case{"good read", "0", "usage_ok.txt", kUsageStateUnreadableCode},
                              Case{"failed read", "1", "usage_ok.txt", kUsageStateUnreadableCode},
                              Case{"looks like a model reply", "0", "usage_model_reply.txt", kUsageModelReplySuspectedCode}}) {
            QTemporaryDir share;
            std::int64_t clock = 1'800'000'000;
            const QString path = share.filePath(kOwnState);
            SharedUsage s;
            s.failedReads = 5;
            s.failedReadsAtSuccess = 2;
            plant(path, s);
            auto l = lane(share, clock, c.exitCode, c.report);
            auto p = l->program(c.report, c.exitCode);
            p.extraEnv["FAKE_CLAUDE_COUNT"] = share.filePath("starts.txt").toStdString();
            p.extraEnv["FAKE_CLAUDE_USAGE_DELAY_MS"] = "1500";
            l->route->setProgram(p);
            QFile in(path);
            QVERIFY(in.open(QIODevice::ReadOnly));
            const QByteArray before = in.readAll();
            in.close();
            std::atomic<bool> done{false}, locked{false};
            std::thread holder([&] {
                for (int i = 0; i < 400 && countLines(share.filePath("starts.txt")) == 0; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
                int fd = -1;
                if (_wsopen_s(&fd, reinterpret_cast<const wchar_t*>(path.utf16()), _O_RDONLY | _O_BINARY, _SH_DENYRW, _S_IREAD) == 0) {
                    locked = true;
                    while (!done) std::this_thread::sleep_for(std::chrono::milliseconds(20));
                    _close(fd);
                }
            });
            auto r = l->route->readUsage();
            done = true;
            holder.join();
            QVERIFY2(locked, c.name);
            QVERIFY2(!r.ok(), c.name);
            QCOMPARE(QString::fromStdString(r.error().code), QString(c.code));
            const QString m = QString::fromStdString(r.error().message);
            QVERIFY2(m.contains(kOwnState) && m.contains("cannot be opened") && m.contains("not used or counted"), qPrintable(m));
            // MG-4108 AC-5: the stop written beside the file names the failures known before this read.
            if (QString(c.code) == kUsageModelReplySuspectedCode)
                QVERIFY2(m.contains("3 failed usage reads in a row for this login") && m.contains("before this read"), qPrintable(m));
            QCOMPARE(countLines(share.filePath("starts.txt")), 1);
            QFile after(path);
            QVERIFY(after.open(QIODevice::ReadOnly));
            const auto back = parseSharedUsage(after.readAll().toStdString(), usageLoginKey(std::string()), clock, 60);
            // the read's own start record is the only change the run made before the file was locked
            QVERIFY2(back && back->failedReads == 5 && back->failedReadsAtSuccess == 2 && !back->reading, before.constData());
        }
#endif
    }

    // MG-4108 (reader's check of 2026-12-22), the person's way: a read answers like a model reply and the folder stop
    // cannot be written into the state file. The stop goes into the file beside it, which every lane reads, so no lane
    // of the login reads again until a person clears it; when even that cannot be written, this run stops alone and says
    // that other runs may go on until a person acts.
    void unwritableFolderStopStillStopsEveryLane() {
        for (const bool markBlocked : {false, true}) {
            QTemporaryDir share;
            std::int64_t clock = 1'800'000'000;
            const QString path = share.filePath(kOwnState);
            plant(path, SharedUsage{});
            if (markBlocked) QVERIFY(QDir(share.path()).mkdir(kOwnState + ".stop"));  // stands in for a mark that cannot be written
            auto l = lane(share, clock, "0", "usage_model_reply.txt");
            auto p = l->program("usage_model_reply.txt", "0");
            p.extraEnv["FAKE_CLAUDE_COUNT"] = share.filePath("starts.txt").toStdString();
            p.extraEnv["FAKE_CLAUDE_USAGE_DELAY_MS"] = "1500";
            l->route->setProgram(p);
            std::atomic<bool> ro{false};
            std::thread holder([&] {
                for (int i = 0; i < 400 && countLines(share.filePath("starts.txt")) == 0; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
                ro = QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::ReadUser) && !QFileInfo(path).isWritable();
            });
            auto r = l->route->readUsage();
            holder.join();
            const bool planted = ro;
            QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
            if (!planted) QSKIP("this account can write a read-only file (an administrator account), so the case cannot be planted");
            QVERIFY(!r.ok());
            QCOMPARE(QString::fromStdString(r.error().code), QString(kUsageModelReplySuspectedCode));
            const QString m = QString::fromStdString(r.error().message);
            QVERIFY2(m.contains("1 failed usage read in a row for this login"), qPrintable(m));  // AC-5: the number of failures
            const auto s = sharedNow(share, clock);
            QVERIFY(s && !s->modelReplyStop);  // the stop really is not in the state file
            clock += 3600;
            auto other = lane(share, clock, "0");  // another run of the login, after the read limit
            auto o = other->route->readUsage();
            if (!markBlocked) {
                QVERIFY2(m.contains(kOwnState + ".stop") && m.contains("every usage read of this login is stopped"), qPrintable(m));
                QVERIFY2(!o.ok() && o.error().code == kUsageModelReplySuspectedCode, o.ok() ? "read" : o.error().message.c_str());
                QCOMPARE(countLines(share.filePath("starts.txt")), 1);
                auto cleared = other->route->clearSuspectedStop();
                QVERIFY(cleared.ok() && cleared.value() && !QFileInfo::exists(share.filePath(kOwnState + ".stop")));
                // The stop is gone; the failed read stays counted (FR-012), so the next lane is held by the count only.
                auto read = lane(share, clock, "0")->route->readUsage();
                QVERIFY(read.ok() || read.error().code != kUsageModelReplySuspectedCode);
            } else {
                QVERIFY2(m.contains("this run has stopped") && m.contains("other runs") && m.contains("until a person acts") &&
                             !m.contains("every usage read of this login is stopped"),
                         qPrintable(m));
                const int before = countLines(share.filePath("starts.txt"));
                auto again = l->route->readUsage();  // this run starts nothing more
                QVERIFY(!again.ok() && again.error().code == kUsageModelReplySuspectedCode);
                QVERIFY2(QString::fromStdString(again.error().message).contains("this run has stopped"), again.error().message.c_str());
                QCOMPARE(countLines(share.filePath("starts.txt")), before);
            }
        }
    }

    // MG-4198 (reader's check of 2026-12-22), the person's way: a reply reports extra usage while another program holds
    // the state file open. This lane is held, and so is every other lane of the login after the file is free again.
    void extraUsageWhileTheStateIsLockedHoldsEveryLane() {
#ifndef _WIN32
        QSKIP("a file that exists but cannot be opened is planted with a Windows share lock");
#else
        Rig r;
        r.open("usage_ok.txt");
        r.route->setUsageShareFolder(r.tmp.path());
        r.t = 1797958266 + 10;
        const QString path = r.tmp.filePath(kOwnState);
        plant(path, SharedUsage{});
        int fd = -1;
        QCOMPARE(_wsopen_s(&fd, reinterpret_cast<const wchar_t*>(path.utf16()), _O_RDONLY | _O_BINARY, _SH_DENYRW, _S_IREAD), 0);
        const std::string ev = "{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"allowed\",\"rateLimitType\":"
                               "\"seven_day\",\"isUsingOverage\":true,\"unifiedWindows\":{\"seven_day\":{\"utilization\":0.30,"
                               "\"status\":\"allowed\"}}},\"written_at\":\"2026-12-22T16:51:09Z\"}\n";
        auto x = r.route->shareReplyReading(ev);
        _close(fd);
        QVERIFY(x && x->usingOverage);
        QVERIFY(QFileInfo::exists(path + ".extra-usage"));
        Rig second;
        second.open("usage_ok.txt");
        second.route->setUsageShareFolder(r.tmp.path());
        second.t = r.t + 5;
        auto s2 = second.route->readUsage();
        QVERIFY2(s2.ok() && s2.value().usingOverage, s2.ok() ? "no extra usage" : s2.error().message.c_str());
        QCOMPARE(QString::fromStdString(second.route->check(second.prepare(), s2.value()).code), QString("cli.usage.extra_usage"));
        QCOMPARE(second.starts().size(), 0);
        // Figures typed in do not end the hold (MG-3929 amendment 001), also when the state file itself is gone.
        const UsageReading typed{10, 20, second.t, "entered"};
        QCOMPARE(QString::fromStdString(second.route->check(second.prepare(), typed).code), QString("cli.usage.extra_usage"));
        QVERIFY(QFile::remove(path));
        QCOMPARE(QString::fromStdString(second.route->check(second.prepare(), typed).code), QString("cli.usage.extra_usage"));
#endif
    }

    // MG-4108 FR-017 (reader's check of 2026-12-23), the person's way: this lane's usage read runs while another lane's reply
    // reports extra usage and a third program holds the state file, so the note goes into the file beside it. The state
    // file is free again when the read ends: the note binds this lane too, and it sends nothing.
    void extraUsageBesideTheStateBindsALaneThatIsReading() {
#ifndef _WIN32
        QSKIP("a file that exists but cannot be opened is planted with a Windows share lock");
#else
        Rig a, b;
        a.open("usage_ok.txt");
        b.open("usage_ok.txt");
        const QString path = a.tmp.filePath(kOwnState), count = a.tmp.filePath("starts.txt");
        a.t = b.t = 1797958266 + 10;
        plant(path, SharedUsage{});
        auto p = a.program("usage_ok.txt");
        p.extraEnv["FAKE_CLAUDE_COUNT"] = count.toStdString();
        p.extraEnv["FAKE_CLAUDE_USAGE_DELAY_MS"] = "8000";  // the other lane needs 2 s of tries before it writes beside the file
        a.route->setProgram(p);
        a.route->setUsageShareFolder(a.tmp.path());
        b.route->setUsageShareFolder(a.tmp.path());
        std::atomic<bool> beside{false};
        std::thread other([&] {
            for (int i = 0; i < 600 && countLines(count) == 0; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
            beside = replyWithExtraUsageWhileLocked(b, path);
        });
        const auto mine = a.route->readUsage();
        other.join();
        QVERIFY(beside.load());
        QCOMPARE(countLines(count), 1);
        QVERIFY2(mine.ok() && mine.value().usingOverage, mine.ok() ? "the note was not seen" : mine.error().message.c_str());
        QCOMPARE(QString::fromStdString(a.route->check(a.prepare(), mine.value()).code), QString("cli.usage.extra_usage"));
        const auto s = sharedNow(a.tmp, a.t);
        QVERIFY(s && s->extraUsageAt == 1797958269);  // and the note is in the state file now
#endif
    }
    // The same note, met by the reading of this lane's own reply: an ordinary 30% does not overrule it.
    void extraUsageBesideTheStateBindsALanesOwnReply() {
#ifndef _WIN32
        QSKIP("a file that exists but cannot be opened is planted with a Windows share lock");
#else
        Rig a, b;
        a.open("usage_ok.txt");
        b.open("usage_ok.txt");
        const QString path = a.tmp.filePath(kOwnState);
        a.t = b.t = 1797958266 + 10;
        plant(path, SharedUsage{});
        a.route->setUsageShareFolder(a.tmp.path());
        b.route->setUsageShareFolder(a.tmp.path());
        QVERIFY(replyWithExtraUsageWhileLocked(b, path));
        const auto mine = a.route->shareReplyReading(
            "{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"allowed\",\"rateLimitType\":\"seven_day\",\"unifiedWindows\":"
            "{\"seven_day\":{\"utilization\":0.30,\"status\":\"allowed\"}}},\"written_at\":\"2026-12-22T16:51:12Z\"}\n");
        QVERIFY(mine && mine->usingOverage);
        QCOMPARE(QString::fromStdString(a.route->check(a.prepare(), *mine).code), QString("cli.usage.extra_usage"));
        const auto s = sharedNow(a.tmp, a.t);
        QVERIFY(s && s->extraUsageAt == 1797958269);
        QCOMPARE(a.starts().size(), 0);
#endif
    }

    // MG-4198 (reader's check of 2026-12-23, small point 3): a note about extra usage that cannot be read counts for as long
    // as it stands. The pause names the file, nothing of it goes into the state file, and once a person has removed it the
    // login goes on.
    void extraUsageNoteThatCannotBeReadIsNamed() {
        for (const bool byReply : {false, true}) {  // met by the usage read, or by the reading of this lane's own reply
            Rig r;
            r.open("usage_ok.txt");
            r.route->setUsageShareFolder(r.tmp.path());
            r.t = 1797958266 + 10;
            const QString path = r.tmp.filePath(kOwnState), mark = path + ".extra-usage";
            plant(path, SharedUsage{});
            {
                QFile m(mark);
                QVERIFY(m.open(QIODevice::WriteOnly));
                m.write("not a time\n");
            }
            std::optional<UsageReading> got;
            if (byReply) {
                got = r.route->shareReplyReading(
                    "{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"allowed\",\"rateLimitType\":\"seven_day\",\"unifiedWindows\":"
                    "{\"seven_day\":{\"utilization\":0.30,\"status\":\"allowed\"}}},\"written_at\":\"2026-12-22T16:51:12Z\"}\n");
            } else if (auto u = r.route->readUsage(); u.ok()) {
                got = u.value();
            }
            QVERIFY(got && got->usingOverage);
            QCOMPARE(r.starts().size(), 0);
            const auto d = r.route->check(r.prepare(), *got);
            QCOMPARE(QString::fromStdString(d.code), QString("cli.usage.extra_usage"));
            const QString m = QString::fromStdString(d.message);
            QVERIFY2(m.contains(kOwnState + ".extra-usage") && m.contains("cannot be read") && m.contains("remove"), qPrintable(m));
            // Figures typed in do not get past the note either (MG-3929 amendment 001), and the refusal names the file too.
            const auto typed = r.route->check(r.prepare(), UsageReading{10, 20, r.t, "entered"});
            QCOMPARE(QString::fromStdString(typed.code), QString("cli.usage.extra_usage"));
            QVERIFY2(QString::fromStdString(typed.message).contains(kOwnState + ".extra-usage"), typed.message.c_str());
            const auto s = sharedNow(r.tmp, r.t);
            QVERIFY(s && s->extraUsageAt == 0);
            // A person removes the file: the next run of the login is not held.
            QVERIFY(QFile::remove(mark));
            Rig next;
            next.open("usage_ok.txt");
            next.route->setUsageShareFolder(r.tmp.path());
            next.t = r.t + 5;
            const auto u = next.route->readUsage();
            QVERIFY2(u.ok() && !u.value().usingOverage, u.ok() ? "still held" : u.error().message.c_str());
        }
    }

    // MG-4198 FR-007 (reader's check of 2026-12-23, small point 4): the state file becomes unreadable after the clearing
    // command's first look (it then waits for the write lock, held here). A stop may still be in it, so the command says
    // that nothing was cleared, and it leaves the stop beside the file where it is.
    void clearingWhenTheStateTurnsUnreadableClearsNothing() {
        QTemporaryDir share;
        const std::int64_t clock = 1'800'000'000;
        const QString path = share.filePath(kOwnState), beside = path + ".stop";
        SharedUsage s;
        s.failedReads = 1;
        s.modelReplyStop = SharedUsage::Stop{clock - 60, 3};
        plant(path, s);
        const QByteArray whole = bytesOf(path);
        const auto put = [](const QString& file, const QByteArray& bytes) {
            QFile f(file);
            return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(bytes) == bytes.size();
        };
        QVERIFY(put(beside, "1799999940 3\n"));
        auto l = lane(share, clock, "0");
        QLockFile held(share.filePath("midigenesis-claude-usage-shared.lock"));
        held.setStaleLockTime(0);
        QVERIFY(held.tryLock(5000));
        std::atomic<bool> damaged{false};
        std::thread other([&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
            damaged = put(path, whole.left(whole.size() / 2));
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            held.unlock();
        });
        const auto cleared = l->route->clearSuspectedStop();
        other.join();
        QVERIFY(damaged.load());
        QVERIFY2(!cleared.ok(), "it said that the stop was cleared");
        QCOMPARE(QString::fromStdString(cleared.error().code), QString(kUsageStateUnreadableCode));
        QVERIFY2(QString::fromStdString(cleared.error().message).contains(kOwnState), cleared.error().message.c_str());
        QVERIFY(QFileInfo::exists(beside));
        QCOMPARE(bytesOf(path), whole.left(whole.size() / 2));
        // The file repaired: now both stops are cleared.
        QVERIFY(put(path, whole));
        const auto again = l->route->clearSuspectedStop();
        QVERIFY2(again.ok() && again.value(), again.ok() ? "no stop" : again.error().message.c_str());
        const auto now = sharedNow(share, clock);
        QVERIFY(now && !now->modelReplyStop && now->failedReads == 1 && !QFileInfo::exists(beside));
    }

    // MG-5236: a write lock file without an owner, as a program leaves it that is ended while it takes the lock. Windows: an old one
    // that nobody holds is taken, one that is held open stays. Linux and macOS: both stay. The write itself comes in every case.
    void anOwnerlessWriteLockIsTakenOnlyWhenNobodyHoldsIt() {
        for (const bool held : {false, true}) {
            QTemporaryDir share;
            const std::int64_t clock = 1'800'000'000;
            SharedUsage s;
            s.failedReads = 1;
            s.modelReplyStop = SharedUsage::Stop{clock - 60, 3};
            plant(share.filePath(kOwnState), s);
            auto l = lane(share, clock, "0");
            const QString path = share.filePath("midigenesis-claude-usage-shared.lock");
            QFile lock(path);
            QVERIFY(lock.open(QIODevice::ReadWrite));
            if (!held) lock.close();
            std::error_code ec;
            std::filesystem::last_write_time(std::filesystem::path(path.toStdU16String()),
                                             std::filesystem::file_time_type::clock::now() - std::chrono::seconds(60), ec);
            QVERIFY(!ec);
            const auto cleared = l->route->clearSuspectedStop();
            QVERIFY2(cleared.ok() && cleared.value(), cleared.ok() ? "no stop" : cleared.error().message.c_str());
#ifdef _WIN32
            QCOMPARE(QFileInfo::exists(path), held);
#else
            QVERIFY(QFileInfo::exists(path));
#endif
        }
    }

    // MG-4198 (reader's check of 2026-12-22, a30): an extra-usage mark 25 hours old is replaced by the new one, so the
    // other lanes are held again; a replacement that cannot be written is logged. (Before: the old mark stayed, counted
    // for nothing, and the write was reported as done.)
    void expiredExtraUsageMarkIsRenewed() {
#ifndef _WIN32
        QSKIP("a file that exists but cannot be opened is planted with a Windows share lock");
#else
        for (const bool readOnly : {false, true}) {
            Rig r;
            r.open("usage_ok.txt");
            r.route->setUsageShareFolder(r.tmp.path());
            r.t = 1797958266 + 10;
            const QString path = r.tmp.filePath(kOwnState);
            plant(path, SharedUsage{});
            const QString mark = path + ".extra-usage";
            const std::int64_t old = 1797958269 - 25 * 3600;
            {
                QFile m(mark);
                QVERIFY(m.open(QIODevice::WriteOnly));
                m.write(QByteArray::number(static_cast<qlonglong>(old)) + " 7\n");
            }
            if (readOnly) {
                QVERIFY(QFile::setPermissions(mark, QFileDevice::ReadOwner | QFileDevice::ReadUser));
                if (QFileInfo(mark).isWritable()) QSKIP("this account can write a read-only file, so the case cannot be planted");
            }
            int fd = -1;
            QCOMPARE(_wsopen_s(&fd, reinterpret_cast<const wchar_t*>(path.utf16()), _O_RDONLY | _O_BINARY, _SH_DENYRW, _S_IREAD), 0);
            const std::string ev = "{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"allowed\",\"rateLimitType\":"
                                   "\"seven_day\",\"isUsingOverage\":true,\"unifiedWindows\":{\"seven_day\":{\"utilization\":0.30,"
                                   "\"status\":\"allowed\"}}},\"written_at\":\"2026-12-22T16:51:09Z\"}\n";
            auto x = r.route->shareReplyReading(ev);
            _close(fd);
            QVERIFY(x && x->usingOverage);
            QFile m(mark);
            QVERIFY(m.open(QIODevice::ReadOnly));
            const QByteArray kept = m.readAll();
            m.close();
            if (readOnly) {
                QVERIFY(kept.startsWith(QByteArray::number(static_cast<qlonglong>(old))));
                QVERIFY2(r.logLines().join('\n').contains("extra usage could not be written beside the usage state file"),
                         qPrintable(r.logLines().join('\n')));
                QVERIFY(QFile::setPermissions(mark, QFileDevice::ReadOwner | QFileDevice::WriteOwner));
                continue;
            }
            QVERIFY2(kept.startsWith("1797958269 "), kept.constData());  // the reply's own time
            Rig second;
            second.open("usage_ok.txt");
            second.route->setUsageShareFolder(r.tmp.path());
            second.t = r.t + 5;
            auto s2 = second.route->readUsage();
            QVERIFY2(s2.ok() && s2.value().usingOverage, s2.ok() ? "no extra usage" : s2.error().message.c_str());
            QCOMPARE(second.starts().size(), 0);
        }
#endif
    }

    // MG-4108 US3/SC-003: a shared file that cannot be written: no start record, so no read starts, for any lane.
    void readOnlySharedFileStartsNothing() {
        QTemporaryDir share;
        std::int64_t clock = 1'800'000'000;
        const QString path = share.filePath(kOwnState);
        SharedUsage s;
        s.failedReads = 2;
        s.failedReadsAtSuccess = 2;
        plant(path, s);
        QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::ReadUser));
        if (QFileInfo(path).isWritable()) {
            QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
            QSKIP("this account can write a read-only file (an administrator account), so the case cannot be planted");
        }
        for (int i = 0; i < 3; ++i, clock += 120) {
            auto r = lane(share, clock, "0")->route->readUsage();
            QVERIFY(!r.ok());
            QCOMPARE(QString::fromStdString(r.error().code), QString(kUsageStartUnwritableCode));
            const QString m = QString::fromStdString(r.error().message);
            QVERIFY2(m.contains(kOwnState) && m.contains("no usage read was started") && m.contains("writable"), qPrintable(m));
        }
        QCOMPARE(countLines(share.filePath("starts.txt")), 0);
        QVERIFY(!QFileInfo::exists(path + ".invalid"));
        QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner));
    }

    // MG-4108 US2/SC-004: one suspected model reply with 60 lanes gives exactly one start, also 24 hours later; after a
    // person clears the stop, one read may start.
    void suspectedReplyStopsTheFolder() {
        QTemporaryDir share;
        const auto lanes = runLanes(share, "0", 0, 60, "usage_model_reply.txt");
        QVERIFY2(countLines(share.filePath("starts.txt")) == 1, startLog(share).constData());
        int stopped = 0;
        for (const auto& l : lanes) {
            QVERIFY(!l.got.ok());
            QCOMPARE(QString::fromStdString(l.got.error().code), QString(kUsageModelReplySuspectedCode));
            QCOMPARE(l.tries, 1);  // never retried
            if (QString::fromStdString(l.got.error().message).contains("--clear-suspected")) ++stopped;
        }
        QCOMPARE(stopped, 60);  // every lane names the folder stop and how to clear it
        std::int64_t clock = static_cast<std::int64_t>(QDateTime::currentSecsSinceEpoch()) + 86400;
        auto late = lane(share, clock, "0");
        auto r = late->route->readUsage();
        QVERIFY(!r.ok() && r.error().code == kUsageModelReplySuspectedCode);
        QCOMPARE(countLines(share.filePath("starts.txt")), 1);
        const QJsonObject line = QJsonDocument::fromJson(late->logLines().last().toUtf8()).object();
        QVERIFY(line.value("folder_stop").toBool() && !line.value("possible_send").toBool(true));  // not a second possible send
        auto cleared = late->route->clearSuspectedStop();
        QVERIFY(cleared.ok() && cleared.value());
        auto again = late->route->clearSuspectedStop();
        QVERIFY(again.ok() && !again.value());  // nothing left to clear
        auto s = sharedNow(share, clock);
        QVERIFY(s && !s->modelReplyStop && s->failedReads == 1);  // the count stays
        QVERIFY(startLog(share).contains("folder stop cleared by a person"));
        auto read = lane(share, clock, "0")->route->readUsage();
        QVERIFY2(read.ok() && read.value().weeklyPercent == 50.0, read.ok() ? "" : read.error().message.c_str());
        QCOMPARE(countLines(share.filePath("starts.txt")), 2);
    }

    // MG-4108 (lead): lanes of the /2 drop and of this program in one share folder. The older program reads only the old
    // file name, so it never sees the /3 file (it would take it for none and overwrite it, erasing the folder stop); this
    // program never reads or writes the old name, so neither the older program's reading nor its file is touched.
    void olderProgramFileIsNeverTouched() {
        QTemporaryDir share;
        std::int64_t clock = 1'800'000'000;
        QVERIFY(kOwnState != QString(kUsageSharedFileNameV2));
        const QString oldPath = share.filePath(kUsageSharedFileNameV2);
        SharedUsage old;
        UsageReading u;
        u.weeklyPercent = 10;
        u.fiveHourReported = false;
        u.readAt = clock - 5;
        u.source = kUsageReaderSource;
        old.reading = u;
        std::string oldText = sharedUsageText(old, usageLoginKey(std::string()));
        oldText.replace(oldText.find(kUsageSharedSchema), std::string(kUsageSharedSchema).size(), kUsageSharedSchemaV2);
        {
            QFile f(oldPath);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(oldText.data(), static_cast<qint64>(oldText.size()));
        }
        SharedUsage stop;
        stop.failedReads = 1;
        stop.modelReplyStop = SharedUsage::Stop{clock - 60, 1};
        plant(share.filePath(kOwnState), stop);
        auto l = lane(share, clock, "0");
        auto r = l->route->readUsage();
        QVERIFY(!r.ok() && r.error().code == kUsageModelReplySuspectedCode);  // the old file's 10% never overrules the stop
        QVERIFY(l->route->clearSuspectedStop().ok());
        auto good = lane(share, clock, "0")->route->readUsage();
        QVERIFY(good.ok() && !good.value().shared && good.value().weeklyPercent == 50.0);  // the old file's 10% is never used
        QFile f(oldPath);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll().toStdString(), oldText);  // byte-identical: never read into, never written
        QFile v3(share.filePath(kOwnState));
        QVERIFY(v3.open(QIODevice::ReadOnly));
        QVERIFY(!v3.readAll().contains(kUsageSharedSchemaV2));  // an older program would never take it for its own
    }

    // MG-4108 FR-014/SC-009: a good, a failed and a suspected read, each with a report that names an account, a key and a
    // folder. The start record (looked at while the read runs) holds four numbers and nothing else; in the start log only the
    // schema, the login's 16 hex digits and the reason are text, and no reason holds anything of the report or a folder.
    void startRecordAndLogHoldNothingOfTheReport() {
        QTemporaryDir share;
        std::int64_t clock = 1'800'000'000;
        const QString account = QStringLiteral("anna.planted@example.invalid");
        const QString key = QStringLiteral("sk-planted-value-never-logged");
        const QString config = share.filePath(account);  // the login's settings folder carries the account name too
        QVERIFY(QDir().mkpath(config));
        const QString count = share.filePath("starts.txt");
        const QByteArray named = (account + "\n" + key + "\n" + QDir::toNativeSeparators(config) + "\n").toUtf8();
        struct Case {
            const char* fixtureName;
            const char* exitCode;
            const char* code;  // "" = a reading
        };
        const Case cases[] = {{"usage_ok.txt", "0", ""},
                              {"usage_ok.txt", "3", "cli.usage.reader_failed"},
                              {"usage_model_reply.txt", "0", kUsageModelReplySuspectedCode}};
        int reads = 0;
        for (const Case& c : cases) {
            clock += 400;  // the reading before is too old to share
            const QString report = share.filePath(QStringLiteral("report%1.txt").arg(reads));
            {
                QFile f(report);
                QVERIFY(f.open(QIODevice::WriteOnly));
                f.write(named + bytesOf(fixture(c.fixtureName)));
            }
            auto l = loginLane(share, clock, config, count, c.fixtureName, c.exitCode);
            auto p = l->program(c.fixtureName, c.exitCode);
            p.extraEnv["FAKE_CLAUDE_COUNT"] = count.toStdString();
            p.extraEnv["CLAUDE_CONFIG_DIR"] = QDir::toNativeSeparators(config).toStdString();
            p.extraEnv["FAKE_CLAUDE_FIXTURE"] = report.toStdString();
            p.extraEnv["FAKE_CLAUDE_USAGE_DELAY_MS"] = "1500";
            l->route->setProgram(p);
            const QString state = share.filePath(stateFileOf(config));
            std::atomic<bool> done{false};
            QByteArray during;
            std::thread watch([&] {
                while (!done && during.isEmpty()) {
                    const QByteArray b = bytesOf(state);
                    if (b.contains("\"open_start\"")) during = b;
                    else std::this_thread::sleep_for(std::chrono::milliseconds(20));
                }
            });
            const auto r = l->route->readUsage();
            done = true;
            watch.join();
            QCOMPARE(r.ok() ? QString() : QString::fromStdString(r.error().code), QString(c.code));
            QCOMPARE(countLines(count), ++reads);
            const QJsonObject start = QJsonDocument::fromJson(during).object().value("open_start").toObject();
            QCOMPARE(start.keys(), QStringList({"at", "lane", "n", "pid"}));
            for (const auto& v : start) QVERIFY2(v.isDouble(), during.constData());
            if (*c.code && QString(c.code) == kUsageModelReplySuspectedCode) QVERIFY(l->route->clearSuspectedStop().ok());  // logged too
        }
        const QStringList never = {account, key, "Current session", "Current week", "Resets 3pm", "I can help",
                                   share.path(), QDir::toNativeSeparators(share.path())};
        QFile log(share.filePath("midigenesis-claude-usage-starts.jsonl"));
        QVERIFY(log.open(QIODevice::ReadOnly));
        const auto lines = log.readAll().split('\n');
        int seen = 0;
        for (const auto& line : lines) {
            if (line.trimmed().isEmpty()) continue;
            ++seen;
            const QJsonObject o = QJsonDocument::fromJson(line).object();
            QVERIFY2(!o.isEmpty(), line.constData());
            for (auto it = o.begin(); it != o.end(); ++it) {
                if (it.key() == "schema" || it.key() == "login" || it.key() == "reason") {
                    for (const auto& n : never) QVERIFY2(!it.value().toString().contains(n, Qt::CaseInsensitive), line.constData());
                } else {
                    QVERIFY2(it.value().isDouble(), line.constData());
                }
            }
            QCOMPARE(o.value("login").toString().size(), 16);
        }
        QVERIFY2(seen >= reads + 1, startLog(share).constData());  // every read and the clearing
    }

    // MG-4108 US3/SC-005: a lane that died in a read left its start record; once the read limit (+30 s) has passed, the
    // next lane counts it as one failure (once), and the usual rules decide: it costs that run one try, then it reads.
    void deadLaneCountsAsAFailure() {
        QTemporaryDir share;
        std::int64_t clock = 1'800'000'000;
        SharedUsage s;
        s.startSeq = 4;
        s.openStart = SharedUsage::Start{4, clock - kUsageReadTimeoutSeconds - kUsageStartGraceSeconds - 1, 99, 1};
        plant(share.filePath(kOwnState), s);
        auto l = lane(share, clock, "0");
        l->route->setUsageFailureHoldSeconds(60);  // the counted failure's reason is shown while its hold lasts
        auto first = l->route->readUsage();
        QVERIFY(!first.ok() && first.error().code == "cli.usage.reader_failed");
        QVERIFY(QString::fromStdString(first.error().message).contains("had no end after the read limit"));
        QCOMPARE(countLines(share.filePath("starts.txt")), 0);
        auto counted = sharedNow(share, clock);
        QVERIFY(counted && counted->failedReads == 1 && !counted->openStart && counted->startSeq == 4);
        QVERIFY(startLog(share).contains("start record 4 counted as a failure"));
        clock += 31;  // the counted failure's hold (from the record's time + the read limit) is over
        auto second = l->route->readUsage();  // its next try: no record, no hold, one failure in a row
        QVERIFY2(second.ok(), second.ok() ? "" : second.error().message.c_str());
        QCOMPARE(countLines(share.filePath("starts.txt")), 1);
        auto after = sharedNow(share, clock);
        QVERIFY(after && after->failedReads == 1 && usageFailuresInRow(*after) == 0 && after->startSeq == 5);
    }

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

    // MG-4774: after a cut-off line the next reading is whole and on a line of its own; when the log is in use elsewhere, the
    // reading counts as not recorded, so sends pause.
    void usageLogAfterACutOffLine() {
        Rig r;
        r.open("usage_ok.txt");
        const QString path = r.route->usageLogFile();
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        {
            QFile f(path);
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write("{\"schema\":\"mg.cli_us") > 0);
        }
        QVERIFY(r.route->readUsage(3).ok());
        QStringList log = r.logLines();
        QCOMPARE(log.size(), 2);
        QCOMPARE(log[0], QString("{\"schema\":\"mg.cli_us"));
        QVERIFY2(QJsonDocument::fromJson(log[1].toUtf8()).isObject(), qPrintable(log[1]));

        std::atomic<int> state{0};
        std::thread other([&] {
            platform::NamedProcessLock lock(recordLockName(std::filesystem::path(path.toStdU16String())));
            state = lock.acquire(false) ? 1 : 2;
            while (state == 1) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        });
        while (state == 0) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        const bool heldByOther = state == 1;
        const auto got = r.route->readUsage(3);
        state = 3;
        other.join();
        QVERIFY(heldByOther && !got.ok());
        QCOMPARE(QString::fromStdString(got.error().code), QString("cli.usage.log_unwritable"));
        QCOMPARE(r.logLines().size(), 2);
    }

    // MG-3911: the usage reading asks the login whose config folder this process names, and no other CLAUDE_ variable passes.
    void configDirReachesTheReading() {
        struct Env {  // the variables of this test program, put back at the end
            ~Env() {
                qunsetenv("CLAUDE_CONFIG_DIR");
                qunsetenv("CLAUDE_CODE_PLANTED");
            }
        } env;
        Rig r;
        const QString folder = r.tmp.filePath("second login");
        auto received = [&](const char* name) {
            QFile rec(r.tmp.filePath("rec.json"));
            return rec.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(rec.readAll()).object().value("env").toObject().value(name)
                                                 : QJsonValue(QStringLiteral("no record"));
        };
        qunsetenv("CLAUDE_CONFIG_DIR");
        r.open("usage_ok.txt");
        r.route->setUsageShareFolder(r.tmp.path());
        QVERIFY(r.route->readUsage(1).ok());
        QVERIFY(received("CLAUDE_CONFIG_DIR").isUndefined());
        qputenv("CLAUDE_CONFIG_DIR", folder.toUtf8());
        qputenv("CLAUDE_CODE_PLANTED", "1");
        QVERIFY(r.route->readUsage(1).ok());
        QCOMPARE(r.starts().size(), 2);  // the shared reading of the first login does not serve the second one (MG-3929)
        QCOMPARE(received("CLAUDE_CONFIG_DIR").toString(), folder);
        QVERIFY(received("CLAUDE_CODE_PLANTED").isUndefined());
        QVERIFY(!QFileInfo::exists(folder));  // never created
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
        {  // MG-3908 FR-009: a read stopped at its limit logs exit_code null (it did not end normally)
            const QJsonObject line = QJsonDocument::fromJson(r.logLines().last().toUtf8()).object();
            QVERIFY(line.contains("exit_code") && line.value("exit_code").isNull());
        }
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

    // ---- MG-3929 (planted stand-in only; the share folder is the test's own) ----
    // AC-1: an answer slower than the old 90 s limit and under the limit is read; over the limit it is stopped. The
    // test hook scales the limit down (300 s itself is checked in core.cli_usage_reader).
    void slowAnswerBelowAndAboveTheLimit() {
        Rig r;
        r.open("usage_ok.txt");
        auto p = r.program("usage_ok.txt");
        p.extraEnv["FAKE_CLAUDE_USAGE_DELAY_MS"] = "1500";
        r.route->setProgram(p);
        r.route->setUsageReadTimeoutMs(6000);
        auto ok = r.route->readUsage();
        QVERIFY2(ok.ok(), ok.ok() ? "" : ok.error().message.c_str());
        p.extraEnv["FAKE_CLAUDE_USAGE_DELAY_MS"] = "4000";
        r.route->setProgram(p);
        r.route->setUsageReadTimeoutMs(1000);
        auto late = r.route->readUsage();
        QVERIFY(!late.ok());
        QCOMPARE(QString::fromStdString(late.error().code), QString("cli.usage.reader_failed"));
        QVERIFY(QString::fromStdString(late.error().message).contains("no answer within"));
    }

    // AC-2: four runs of one login starting together make exactly one read; the others use the shared reading,
    // each logged as shared with the source read time.
    void fourRunsReadOnce() {
        QTemporaryDir share;
        std::vector<std::unique_ptr<Rig>> rigs;
        for (int i = 0; i < 4; ++i) {
            rigs.push_back(std::make_unique<Rig>());
            rigs.back()->open("usage_ok.txt");
            auto p = rigs.back()->program("usage_ok.txt");
            p.extraEnv["FAKE_CLAUDE_COUNT"] = share.filePath("starts.txt").toStdString();  // one count for all four
            p.extraEnv["FAKE_CLAUDE_USAGE_DELAY_MS"] = "800";
            rigs.back()->route->setProgram(p);
            rigs.back()->route->setUsageShareFolder(share.path());
        }
        std::vector<Result<UsageReading>> got(4, Result<UsageReading>(Error{"x", "x"}));
        std::vector<std::thread> threads;
        for (int i = 0; i < 4; ++i) threads.emplace_back([&, i] { const ConsentGiven yes; got[i] = rigs[i]->route->readUsage(); });
        for (auto& t : threads) t.join();
        QFile f(share.filePath("starts.txt"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(f.readAll()).split('\n', Qt::SkipEmptyParts).size(), 1);
        int sharedUses = 0;
        for (int i = 0; i < 4; ++i) {
            QVERIFY(got[i].ok());
            QCOMPARE(got[i].value().weeklyPercent, 50.0);
            const QStringList log = rigs[i]->logLines();
            QCOMPARE(log.size(), 1);
            const QJsonObject line = QJsonDocument::fromJson(log[0].toUtf8()).object();
            if (line.value("shared").toBool()) {
                ++sharedUses;
                QCOMPARE(static_cast<std::int64_t>(line.value("source_read_at").toDouble()), rigs[i]->t);
            }
        }
        QCOMPARE(sharedUses, 3);
    }

    // AC-3: a stale (over 300 s) or future-dated shared reading is ignored and a fresh read is made; MG-4198: a damaged or
    // other-login file in the login's own place stops the read instead.
    void rejectedSharedFilesForceARead() {
        const auto planted = [](std::int64_t readAt, const std::string& key, bool cut) {
            SharedUsage s;
            UsageReading u;
            u.weeklyPercent = 10;
            u.fiveHourReported = false;
            u.readAt = readAt;
            u.source = kUsageReaderSource;
            s.reading = u;
            std::string t = sharedUsageText(s, key);
            return cut ? t.substr(0, t.size() / 2) : t;
        };
        const std::string own = usageLoginKey(std::string());  // the stand-in is given no settings folder
        struct Case { const char* name; std::int64_t age; std::string key; bool cut; };
        const std::vector<Case> cases = {{"stale", 301, own, false}, {"damaged", 10, own, true},
                                         {"future", -120, own, false}, {"other login", 10, usageLoginKey("D:/other"), false}};
        for (const auto& c : cases) {
            Rig r;
            r.open("usage_ok.txt");
            r.route->setUsageShareFolder(r.tmp.path());
            QFile f(r.tmp.filePath(kOwnState));
            QVERIFY(f.open(QIODevice::WriteOnly));
            const std::string t = planted(r.t - c.age, c.key, c.cut);
            f.write(t.data(), static_cast<qint64>(t.size()));
            f.close();
            auto u = r.route->readUsage();
            if (c.cut || c.key != own) {
                // MG-4198 FR-005: the login's own file that cannot be read as its record is never taken for "none": no
                // read starts, and the file is left as it is.
                QVERIFY2(!u.ok() && u.error().code == kUsageStateUnreadableCode, c.name);
                QVERIFY2(r.starts().isEmpty(), c.name);
                QFile back(r.tmp.filePath(kOwnState));
                QVERIFY(back.open(QIODevice::ReadOnly));
                QCOMPARE(back.readAll().toStdString(), t);
                continue;
            }
            QVERIFY2(u.ok() && u.value().weeklyPercent == 50.0 && !u.value().shared, c.name);
            QVERIFY2(r.starts().size() == 1, c.name);
        }
        // The valid case for contrast: used as it is, nothing started.
        Rig v;
        v.open("usage_ok.txt");
        v.route->setUsageShareFolder(v.tmp.path());
        QFile f(v.tmp.filePath(kOwnState));
        QVERIFY(f.open(QIODevice::WriteOnly));
        const std::string t = planted(v.t - 300, own, false);
        f.write(t.data(), static_cast<qint64>(t.size()));
        f.close();
        auto u = v.route->readUsage();
        QVERIFY(u.ok() && u.value().shared && u.value().weeklyPercent == 10.0 && u.value().readAt == v.t - 300);
        QCOMPARE(v.starts().size(), 0);
    }

    // AC-4 and the 60 s hold: the recorded shape (heading lines, no figures) is cli.usage.reader_failed ("figures
    // missing"); for 60 s no run of the login starts another read; a recorded failure is never a figure.
    void headingsWithoutFiguresAreRetriedAndHeld() {
        QTemporaryDir share;
        Rig a;
        a.open("usage_headings_no_figures.txt");
        a.route->setUsageShareFolder(share.path());
        Rig b;
        b.open("usage_ok.txt");
        b.route->setUsageShareFolder(share.path());
        b.route->beginUsageRun();  // b's run started before a's failure, so that failure costs b one try
        auto f1 = a.route->readUsage();
        QVERIFY(!f1.ok());
        QCOMPARE(QString::fromStdString(f1.error().code), QString("cli.usage.reader_failed"));
        QVERIFY(QString::fromStdString(f1.error().message).startsWith("figures missing"));
        QCOMPARE(a.starts().size(), 1);
        QVERIFY(!a.logLines().last().contains("possible_send"));
        b.t = a.t + 60;
        auto held = b.route->readUsage();
        QVERIFY(!held.ok() && held.error().code == "cli.usage.reader_failed");
        QCOMPARE(b.starts().size(), 0);  // held: no new read
        QVERIFY(!b.logLines().last().contains("weekly_percent\":0"));
        b.t = a.t + 61;
        auto after = b.route->readUsage();
        QVERIFY(after.ok() && after.value().weeklyPercent == 50.0);
        QCOMPARE(b.starts().size(), 1);
    }

    // Many lanes at once (lead review of MG-3929): 60 runs of one login on one lock, each with the factory's four tries
    // (the try loop of factory_host, its waits shortened). The first read hangs until its limit, the second answers:
    // every lane gets the reading, none pauses, two reads start in total, and the shared failure costs each lane one try.
    void manyLanesOneHangThenAnswer() {
        QTemporaryDir share;
        const auto lanes = runLanes(share, "0", 1, 60);
        QVERIFY2(countLines(share.filePath("starts.txt")) == 2, startLog(share).constData());
        for (const auto& l : lanes) {
            QVERIFY2(l.got.ok(), l.got.ok() ? "" : l.got.error().message.c_str());
            QCOMPARE(l.got.value().weeklyPercent, 50.0);
            QVERIFY(l.tries <= 2);
        }
        // Research: after the one hung read, all 60 lanes share ONE new reading (one source time, one read after the hang).
        std::set<std::int64_t> readTimes;
        for (const auto& l : lanes) readTimes.insert(l.got.value().readAt);
        QVERIFY2(readTimes.size() == 1 && countLines(share.filePath("starts.txt")) == 2,
                 "after one hung read all 60 lanes share ONE new reading (one read time; one read after the hang, two starts in all)");
    }
    // MG-4198 US1 (research cases 5a-5c of c1605ffea8): login A's folder stop and failure count survive the reads of login
    // B in the same share folder; each login has its own state file, named by a hash only.
    void twoLoginsKeepTheirOwnState() {
        QTemporaryDir share;
        std::int64_t clock = 1'800'000'000;
        const QString a = share.filePath("settings A");
        const QString b = share.filePath("settings B");
        QVERIFY(QDir().mkpath(a) && QDir().mkpath(b));
        const QString countA = share.filePath("startsA.txt");
        const QString countB = share.filePath("startsB.txt");
        // 5a: login A's read answers like a model reply: 1 read, the folder stop is set for A.
        auto a1 = loginLane(share, clock, a, countA, "usage_model_reply.txt")->route->readUsage();
        QVERIFY(!a1.ok() && a1.error().code == kUsageModelReplySuspectedCode);
        QCOMPARE(countLines(countA), 1);
        const auto before = stateOf(share, a, clock);
        QVERIFY(before && before->modelReplyStop && before->failedReads == 1);
        // 5b: login B reads well, then once badly: its own file only.
        auto b1 = loginLane(share, clock, b, countB)->route->readUsage();
        QVERIFY2(b1.ok() && b1.value().weeklyPercent == 50.0, b1.ok() ? "" : b1.error().message.c_str());
        clock += 400;
        auto b2 = loginLane(share, clock, b, countB, "usage_ok.txt", "3")->route->readUsage();
        QVERIFY(!b2.ok());
        QCOMPARE(countLines(countB), 2);
        const auto ofB = stateOf(share, b, clock);
        QVERIFY(ofB && !ofB->modelReplyStop && ofB->failedReads == 1);
        // 5c: login A again: refused with its folder stop, 0 reads; its count and stop are as they were (AC-2).
        clock += 400;
        auto a2 = loginLane(share, clock, a, countA)->route->readUsage();
        QVERIFY(!a2.ok() && a2.error().code == kUsageModelReplySuspectedCode);
        QCOMPARE(countLines(countA), 1);
        const auto after = stateOf(share, a, clock);
        QVERIFY(after && after->modelReplyStop && after->failedReads == before->failedReads &&
                after->failedReadsAtSuccess == before->failedReadsAtSuccess);
        // Two files, one per login; no name holds the settings folder or the account (AC-5); the v3 name is never written.
        const QStringList states = QDir(share.path()).entryList({"midigenesis-claude-usage-state-v4-*.json"}, QDir::Files);
        QCOMPARE(states.size(), 2);
        QVERIFY(states.contains(stateFileOf(a)) && states.contains(stateFileOf(b)));
        for (const auto& n : states) QVERIFY(!n.contains("settings") && n.size() == int(std::strlen("midigenesis-claude-usage-state-v4-.json")) + 16);
        QVERIFY(!QFileInfo::exists(share.filePath(kUsageSharedFileNameV3)));
        // Every start-log line names its login by the 16 hex digits only.
        QFile log(share.filePath("midigenesis-claude-usage-starts.jsonl"));
        QVERIFY(log.open(QIODevice::ReadOnly));
        QSet<QString> logins;
        for (const auto& line : QString::fromUtf8(log.readAll()).split('\n', Qt::SkipEmptyParts))
            logins.insert(QJsonDocument::fromJson(line.toUtf8()).object().value("login").toString());
        const auto k16 = [](const QString& dir) {
            return QString::fromStdString(usageLoginKey(claudeLoginFolder(dir).toStdString()).substr(0, 16));
        };
        QVERIFY2(logins.contains(k16(a)) && logins.contains(k16(b)) && !logins.contains(QString()), startLog(share).constData());
    }

    // MG-4198 US2: the MG-4108 file is taken over by the login it names (its stop and count hold at once), ignored by
    // another login, and never changed.
    void previousFileTakenOver() {
        std::int64_t clock = 1'800'000'000;
        {
            QTemporaryDir share;
            SharedUsage stop;
            stop.failedReads = 2;
            stop.modelReplyStop = SharedUsage::Stop{clock - 600, 3};
            const QString old = share.filePath(kUsageSharedFileNameV3);
            plant(old, stop);
            const QByteArray oldBytes = bytesOf(old);
            auto l = lane(share, clock, "0");
            auto r = l->route->readUsage();
            QVERIFY(!r.ok() && r.error().code == kUsageModelReplySuspectedCode);
            QCOMPARE(countLines(share.filePath("starts.txt")), 0);
            const auto own = sharedNow(share, clock);
            QVERIFY(own && own->modelReplyStop && own->failedReads == 2);
            QCOMPARE(bytesOf(old), oldBytes);
            QVERIFY(startLog(share).contains("state taken over from midigenesis-claude-usage-shared-v3.json"));
            // The clearing command clears only the login's own file.
            QVERIFY(l->route->clearSuspectedStop().ok());
            QVERIFY(!sharedNow(share, clock)->modelReplyStop);
            QCOMPARE(bytesOf(old), oldBytes);
            auto again = lane(share, clock, "0")->route->readUsage();
            QVERIFY(again.ok() && again.value().weeklyPercent == 50.0);
            QCOMPARE(countLines(share.filePath("starts.txt")), 1);
        }
        {
            QTemporaryDir share;
            SharedUsage stop;
            stop.failedReads = 5;
            stop.modelReplyStop = SharedUsage::Stop{clock - 600, 3};
            const QString old = share.filePath(kUsageSharedFileNameV3);
            QFile f(old);
            QVERIFY(f.open(QIODevice::WriteOnly));
            const std::string t = sharedUsageText(stop, usageLoginKey("D:/another login"));
            f.write(t.data(), static_cast<qint64>(t.size()));
            f.close();
            auto r = lane(share, clock, "0")->route->readUsage();
            QVERIFY2(r.ok() && r.value().weeklyPercent == 50.0, r.ok() ? "" : r.error().message.c_str());
            QCOMPARE(countLines(share.filePath("starts.txt")), 1);
            QCOMPARE(bytesOf(old).toStdString(), t);
            const auto own = sharedNow(share, clock);
            QVERIFY(own && !own->modelReplyStop && own->failedReads == 0);
        }
    }

    // MG-4198 US2 (AC-3): a previous file that cannot be read or names no login, and an own file that cannot be read, stop
    // every read and are left as they are; the clearing command and a reply's reading change nothing.
    void unreadableStateStopsReads() {
        std::int64_t clock = 1'800'000'000;
        SharedUsage s;
        s.failedReads = 1;
        const std::string whole = sharedUsageText(s, usageLoginKey(std::string()));
        const std::string noLogin = sharedUsageText(s, std::string());
        struct Case { const char* name; bool own; std::string text; };
        const std::vector<Case> cases = {{"previous damaged", false, whole.substr(0, whole.size() / 2)},
                                         {"previous names no login", false, noLogin},
                                         {"own damaged", true, whole.substr(0, whole.size() / 2)},
                                         {"own names no login", true, noLogin}};
        for (const auto& c : cases) {
            QTemporaryDir share;
            const QString path = share.filePath(c.own ? kOwnState : QString(kUsageSharedFileNameV3));
            {
                QFile f(path);
                QVERIFY(f.open(QIODevice::WriteOnly));
                f.write(c.text.data(), static_cast<qint64>(c.text.size()));
            }
            auto l = lane(share, clock, "0");
            auto r = l->route->readUsage();
            QVERIFY2(!r.ok() && r.error().code == kUsageStateUnreadableCode, c.name);
            const QString m = QString::fromStdString(r.error().message);
            QVERIFY2(m.contains(QFileInfo(path).fileName()) && m.contains("It may hold a stop") && m.contains("extra usage") && m.contains("remove the file") && m.contains("Nothing is sent"), qPrintable(m));
            QCOMPARE(countLines(share.filePath("starts.txt")), 0);
            auto cleared = l->route->clearSuspectedStop();
            QVERIFY2(!cleared.ok() && cleared.error().code == kUsageStateUnreadableCode, c.name);
            const std::string ev = "{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"allowed\",\"resetsAt\":1798146000,"
                                   "\"rateLimitType\":\"seven_day\",\"utilization\":0.2,\"isUsingOverage\":false}}\n";
            QVERIFY2(!l->route->shareReplyReading(ev), c.name);
            QCOMPARE(bytesOf(path).toStdString(), c.text);
            if (!c.own) QVERIFY2(!QFileInfo::exists(share.filePath(kOwnState)), c.name);
        }
    }

    // MG-4198 US3 (AC-4): 60 lanes of one login share one read while a lane of another login reads in the same folder.
    void sixtyLanesWhileAnotherLoginReads() {
        QTemporaryDir share;
        const QString b = share.filePath("settings B");
        QVERIFY(QDir().mkpath(b));
        Rig other;
        other.open("usage_ok.txt");
        auto p = other.program("usage_ok.txt");
        p.extraEnv["FAKE_CLAUDE_COUNT"] = share.filePath("startsB.txt").toStdString();
        p.extraEnv["FAKE_CLAUDE_USAGE_DELAY_MS"] = "1500";
        p.extraEnv["CLAUDE_CONFIG_DIR"] = QDir::toNativeSeparators(b).toStdString();
        other.route->setProgram(p);
        other.route->setUsageShareFolder(share.path());
        other.route->setClock([] { return static_cast<std::int64_t>(QDateTime::currentSecsSinceEpoch()); });
        other.route->setUsageReadTimeoutMs(6000);
        other.route->beginUsageRun();
        Result<UsageReading> ofB = Error{"x", "x"};
        std::thread reader([&] { const ConsentGiven yes; ofB = other.route->readUsage(); });
        const auto lanes = runLanes(share, "0", 0, 60);
        reader.join();
        QVERIFY2(countLines(share.filePath("starts.txt")) == 1, startLog(share).constData());
        QCOMPARE(countLines(share.filePath("startsB.txt")), 1);
        QVERIFY2(ofB.ok() && ofB.value().weeklyPercent == 50.0, ofB.ok() ? "" : ofB.error().message.c_str());
        for (const auto& l : lanes) QVERIFY2(l.got.ok() && l.got.value().weeklyPercent == 50.0, l.got.ok() ? "" : l.got.error().message.c_str());
    }
    // Four failures in a row: every lane uses its four tries and pauses (no reading, so nothing is sent); four reads start.
    void manyLanesFourFailuresAllPause() {
        QTemporaryDir share;
        const auto lanes = runLanes(share, "3", 0, 60);
        QVERIFY2(countLines(share.filePath("starts.txt")) == 4, startLog(share).constData());
        for (const auto& l : lanes) {
            QVERIFY(!l.got.ok());
            QCOMPARE(QString::fromStdString(l.got.error().code), QString("cli.usage.reader_failed"));
            QCOMPARE(l.tries, 4);
        }
    }
    // MG-3908 FR-003: with no program found and an API-key variable set, the line says api_key_set, not subscription.
    void missingProgramWithKeyLogsApiKeySet() {
        Rig r;
        r.open("usage_ok.txt");
        r.route->setProgram(std::nullopt);
        // The planted name goes into the route's environment seam, never into this process's environment.
        r.route->setNoProgramEnvironmentSource([] { return EnvMap{{"ANTHROPIC_API_KEY", "planted-not-a-key"}}; });
        auto u = r.route->readUsage();
        QVERIFY(!u.ok());
        const QJsonObject line = QJsonDocument::fromJson(r.logLines().last().toUtf8()).object();
        QCOMPARE(line.value("auth_mode").toString(), QString("api_key_set"));
        QVERIFY(!r.logLines().last().contains("planted-not-a-key"));
        QCOMPARE(r.starts().size(), 0);
    }
    // The test folders never move the real program off the machine-wide lock: it refuses to read while one is set.
    void realRouteRefusesTestFolders() {
        for (const char* name : {"MG_TEST_USAGE_LOCK_DIR", "MG_TEST_USAGE_SHARE_DIR"}) {
            Rig r;
            r.open("usage_ok.txt");
            CliProgram p = r.program("usage_ok.txt");
            p.fake = false;  // as the real program; the refusal comes before any start
            r.route->setProgram(p);
            qputenv(name, r.tmp.path().toUtf8());
            auto u = r.route->readUsage();
            qunsetenv(name);
            QVERIFY(!u.ok());
            QCOMPARE(QString::fromStdString(u.error().code), QString("cli.usage.test_folder_set"));
            QVERIFY(QString::fromStdString(u.error().message).contains(QString::fromLatin1(name)));
            QCOMPARE(r.starts().size(), 0);
        }
    }

    // AC-6/AC-7: a reply's rate-limit event becomes the shared reading with no usage read; the newest by source time
    // counts, also when lower (a manual reset keeps the reset time); an older one never replaces it; a missing or
    // malformed event or one without a weekly window changes nothing; a status other than allowed is the stop.
    void replyEventIsTheSharedReading() {
        Rig r;
        r.open("usage_ok.txt");
        r.route->setUsageShareFolder(r.tmp.path());
        const auto event = [](const char* util, const char* at, const char* status = "allowed") {
            // Plain escaped strings: moc does not read raw string literals.
            return std::string("{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"allowed\",\"resetsAt\":1798146000,"
                               "\"unifiedWindows\":{\"seven_day\":{\"utilization\":") +
                   util + ",\"resetsAt\":1798146000,\"status\":\"" + status + "\"}}},\"written_at\":\"" + at + "\"}\n";
        };
        // 2026-12-22T16:51:06Z = 1797958266; the rig's clock is set near it.
        r.t = 1797958266 + 10;
        QVERIFY(!r.route->shareReplyReading("{\"type\":\"result\"}\n"));
        QVERIFY(!r.route->shareReplyReading("{\"type\":\"rate_limit_event\"\n"));
        auto high = r.route->shareReplyReading(event("0.69", "2026-12-22T16:51:06Z"));
        QVERIFY(high && high->weeklyPercent > 68.9 && !high->fiveHourReported);
        auto lower = r.route->shareReplyReading(event("0.01", "2026-12-22T16:51:08Z"));  // newer and lower: counts
        QVERIFY(lower && lower->weeklyPercent < 1.1);
        auto older = r.route->shareReplyReading(event("0.50", "2026-12-22T16:51:07Z"));  // older: never replaces
        QVERIFY(older && older->weeklyPercent < 1.1 && older->shared);
        auto u = r.route->readUsage();
        QVERIFY(u.ok() && u.value().shared && u.value().weeklyPercent < 1.1 &&
                u.value().source == std::string(kUsageStreamSource));
        QCOMPARE(r.starts().size(), 0);  // no usage read
        // MG-3929 FR-009: allowed_warning goes by the percentage; the weekly window rejected is the weekly stop.
        auto warn = r.route->shareReplyReading(event("0.80", "2026-12-22T16:51:09Z", "allowed_warning"));
        QVERIFY(warn && !warn->weeklyRejected && warn->weeklyPercent > 79.9);
        QCOMPARE(QString::fromStdString(r.route->check(r.prepare(), *warn).code), QString("allow"));  // warning at 80% sends
        auto stop = r.route->shareReplyReading(event("0.80", "2026-12-22T16:51:10Z", "rejected"));
        QVERIFY(stop && stop->weeklyRejected);
        QCOMPARE(QString::fromStdString(r.route->check(r.prepare(), *stop).code), QString("cli.usage.weekly_stop"));
        // Older than 300 s from its source time: a fresh read.
        r.t = 1797958270 + 301;
        auto fresh = r.route->readUsage();
        QVERIFY(fresh.ok() && !fresh.value().shared && fresh.value().weeklyPercent == 50.0);
        QCOMPARE(r.starts().size(), 1);
    }

    // MG-4573 (ruling 356): a reply of another song brings its event, which has only a weekly figure, while a full report is read. The
    // report's five-hour figure is not lost: the reading has it, with the larger weekly figure.
    void aReplysEventNeverHidesTheReportsFiveHourFigure() {
        Rig r;
        r.open("usage_ok.txt");  // 40% and 50%
        r.route->setUsageShareFolder(r.tmp.path());
        r.t = 1797958266;  // 16:51:06Z; the event is dated 20 s later, as one that came during the report
        QVERIFY(r.route->shareReplyReading("{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"allowed\",\"unifiedWindows\":{\"seven_day\":"
                                           "{\"utilization\":0.75,\"status\":\"allowed\"}}},\"written_at\":\"2026-12-22T16:51:26Z\"}\n"));
        const auto u = r.route->readUsageFull(r.t);
        QVERIFY2(u.ok(), u.ok() ? "" : u.error().message.c_str());
        QCOMPARE(r.starts().size(), 1);
        QVERIFY2(u.value().fiveHourReported && u.value().fiveHourPercent == 40.0, "the five-hour figure of the report is lost");
        QVERIFY(u.value().weeklyPercent == 75.0 && !u.value().shared && u.value().readAt == r.t);
        const QJsonObject line = QJsonDocument::fromJson(r.logLines().last().toUtf8()).object();
        QCOMPARE(line.value("five_hour_percent").toDouble(-1), 40.0);
    }

    // MG-3929 amendment 001: studio sends through the planted stand-in with a named share folder. The rig's clock is
    // set by hand: the first read at kStudioT0, the first send at +10 s, the next look at +30 s. `event` goes into the
    // reply's stream after its first line ("" = no rate-limit event).
private:  // helpers, not test slots (moc)
    static constexpr std::int64_t kStudioT0 = 1797958266;  // 2026-12-22T16:51:06Z
    static void studioSendRig(Rig& r, const std::string& event) {
        r.open("usage_ok.txt");
        r.route->setUsageShareFolder(r.tmp.path());
        r.t = kStudioT0;
        QFile in(fixture("success.jsonl"));
        QVERIFY(in.open(QIODevice::ReadOnly));
        const QByteArray reply = in.readAll();
        const qsizetype first = reply.indexOf('\n') + 1;
        QFile out(r.tmp.filePath("reply.jsonl"));
        QVERIFY(out.open(QIODevice::WriteOnly));
        out.write(reply.left(first) + QByteArray::fromStdString(event) + reply.mid(first));
        out.close();
        CliProgram p = r.program("usage_ok.txt", "0", "replay");
        p.extraEnv["FAKE_CLAUDE_FIXTURE"] = r.tmp.filePath("reply.jsonl").toStdString();
        p.extraEnv["FAKE_CLAUDE_USAGE_FIXTURE"] = fixture("usage_ok.txt").toStdString();
        r.route->setProgram(p);
    }
    static int startsWith(const Rig& r, bool usage) {
        int n = 0;
        for (const QString& s : r.starts()) n += s.contains(QStringLiteral("/usage")) == usage ? 1 : 0;
        return n;
    }
    // Dated 16:51:20Z: 4 s after the first send starts (16:51:16Z) and within 60 s of the clock, so it is kept as it is.
    static std::string studioEvent(const char* extra) {
        return std::string("{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"allowed\",\"rateLimitType\":\"seven_day\"") +
               extra + ",\"unifiedWindows\":{\"seven_day\":{\"utilization\":0.20,\"status\":\"allowed\"}}},\"written_at\":\"2026-12-22T16:51:20Z\"}\n";
    }

private slots:

    // FR-002 in the studio: the reply's rate-limit event is the reading for a second send within five minutes, with no
    // usage read, and that send goes through. (Before: the shared reading from before the send came back and the guard
    // refused it as older than the send, cli.usage.unknown.)
    void studioSecondSendUsesTheReplyReading() {
        Rig r;
        studioSendRig(r, studioEvent(""));
        auto u1 = r.route->readUsage();
        QVERIFY2(u1.ok(), u1.ok() ? "" : u1.error().message.c_str());
        r.t = kStudioT0 + 10;
        const auto first = r.route->send(r.prepare(), u1.value());
        QVERIFY2(first.started, first.decision.code.c_str());
        QCOMPARE(*r.route->lastSendStartedAt(), kStudioT0 + 10);
        r.t = kStudioT0 + 30;
        auto u2 = r.route->readUsage();
        QVERIFY2(u2.ok(), u2.ok() ? "" : u2.error().message.c_str());
        QVERIFY(r.route->lastSendStartedAt() && u2.value().readAt > *r.route->lastSendStartedAt());
        QVERIFY(u2.value().shared && u2.value().weeklyPercent < 20.1);
        const auto second = r.route->send(r.prepare(), u2.value());
        QVERIFY2(second.started, second.decision.code.c_str());
        QCOMPARE(startsWith(r, true), 1);  // one usage read in all
        QCOMPARE(startsWith(r, false), 2);
    }

    // A reply without a rate-limit event: the shared reading from before the send counts as none, so a normal read
    // follows and the second send goes through. (Before: no read, and the send was refused.)
    void studioReplyWithoutEventReadsAfresh() {
        Rig r;
        studioSendRig(r, "");
        auto u1 = r.route->readUsage();
        QVERIFY2(u1.ok(), u1.ok() ? "" : u1.error().message.c_str());
        r.t = kStudioT0 + 10;
        const auto first = r.route->send(r.prepare(), u1.value());
        QVERIFY2(first.started, first.decision.code.c_str());
        QCOMPARE(*r.route->lastSendStartedAt(), kStudioT0 + 10);
        r.t = kStudioT0 + 30;
        auto u2 = r.route->readUsage();
        QVERIFY2(u2.ok(), u2.ok() ? "" : u2.error().message.c_str());
        QVERIFY(!u2.value().shared && u2.value().readAt > *r.route->lastSendStartedAt());
        QCOMPARE(startsWith(r, true), 2);
        const auto second = r.route->send(r.prepare(), u2.value());
        QVERIFY2(second.started, second.decision.code.c_str());
        QCOMPARE(startsWith(r, false), 2);
    }

    // FR-014 in the studio: extra usage reported in a studio reply stops the next single send; nothing starts.
    void studioExtraUsageInReplyStopsTheNextSend() {
        Rig r;
        studioSendRig(r, studioEvent(",\"isUsingOverage\":true"));
        auto u1 = r.route->readUsage();
        QVERIFY2(u1.ok(), u1.ok() ? "" : u1.error().message.c_str());
        r.t = kStudioT0 + 10;
        const auto first = r.route->send(r.prepare(), u1.value());
        QVERIFY2(first.started, first.decision.code.c_str());
        QCOMPARE(*r.route->lastSendStartedAt(), kStudioT0 + 10);
        r.t = kStudioT0 + 30;
        auto u2 = r.route->readUsage();
        QVERIFY2(u2.ok() && u2.value().usingOverage, u2.ok() ? "no extra usage in the reading" : u2.error().message.c_str());
        const auto second = r.route->send(r.prepare(), u2.value());
        QVERIFY(!second.started);
        QCOMPARE(QString::fromStdString(second.decision.code), QString("cli.usage.extra_usage"));
        QCOMPARE(startsWith(r, false), 1);
    }

    // Amendment 001: figures typed in by hand never get past the login's stored extra-usage hold; the guard and the
    // send both refuse it with cli.usage.extra_usage, name the end of the hold, and nothing starts.
    void studioTypedFiguresDoNotEndTheExtraUsageHold() {
        Rig r;
        studioSendRig(r, studioEvent(",\"isUsingOverage\":true"));
        auto u1 = r.route->readUsage();
        QVERIFY2(u1.ok(), u1.ok() ? "" : u1.error().message.c_str());
        r.t = kStudioT0 + 10;
        const auto first = r.route->send(r.prepare(), u1.value());
        QVERIFY2(first.started, first.decision.code.c_str());
        r.t = kStudioT0 + 30;
        const UsageReading typed{10, 20, r.t, "entered"};
        const auto d = r.route->check(r.prepare(), typed);
        QCOMPARE(QString::fromStdString(d.code), QString("cli.usage.extra_usage"));
        QVERIFY2(QString::fromStdString(d.message).contains("held until") && QString::fromStdString(d.message).contains("typed in"),
                 d.message.c_str());
        const auto second = r.route->send(r.prepare(), typed);
        QVERIFY(!second.started);
        QCOMPARE(QString::fromStdString(second.decision.code), QString("cli.usage.extra_usage"));
        QCOMPARE(startsWith(r, false), 1);
        QCOMPARE(startsWith(r, true), 1);  // only the state file was looked at, no usage read
        // 24 hours after the report the hold has ended: the typed figures send.
        r.t = kStudioT0 + 14 + kUsageExtraUsageHoldSeconds + 60;
        const auto later = r.route->send(r.prepare(), UsageReading{10, 20, r.t, "entered"});
        QVERIFY2(later.started, later.decision.code.c_str());
    }

    // MG-4198 FR-003: the previous program noted extra usage and this login has no state file of its own yet. Figures typed in
    // do not get past that note, nothing starts, and the previous file is left as it is.
    void typedFiguresMeetThePreviousProgramsExtraUsage() {
        enum class Old { Noted, NotedLongAgo, OtherLogin, Damaged };
        for (const Old old : {Old::Noted, Old::NotedLongAgo, Old::OtherLogin, Old::Damaged}) {
            Rig r;
            r.open("usage_ok.txt");
            r.route->setUsageShareFolder(r.tmp.path());
            SharedUsage noted;
            noted.extraUsageAt = r.t - (old == Old::NotedLongAgo ? kUsageExtraUsageHoldSeconds + 60 : 3600);
            const QString path = r.tmp.filePath(kUsageSharedFileNameV3);
            std::string text = sharedUsageText(noted, usageLoginKey(old == Old::OtherLogin ? std::string("D:/another login") : std::string()));
            if (old == Old::Damaged) text.resize(text.size() / 2);
            QFile f(path);
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write(text.data(), static_cast<qint64>(text.size())) == static_cast<qint64>(text.size()));
            f.close();
            const UsageReading typed{10, 20, r.t, "entered"};
            const auto d = r.route->check(r.prepare(), typed);
            if (old == Old::NotedLongAgo || old == Old::OtherLogin) {
                QVERIFY2(d.allow, d.code.c_str());
                continue;
            }
            const QString code = old == Old::Noted ? QStringLiteral("cli.usage.extra_usage") : QString::fromLatin1(kUsageStateUnreadableCode);
            QCOMPARE(QString::fromStdString(d.code), code);
            if (old == Old::Damaged) QVERIFY2(QString::fromStdString(d.message).contains(kUsageSharedFileNameV3), d.message.c_str());
            const auto hold = r.route->storedUsageHold();  // what the Run page asks before every song
            QVERIFY(hold && QString::fromStdString(hold->code) == code);
            const auto out = r.route->send(r.prepare(), typed);
            QVERIFY(!out.started);
            QCOMPARE(QString::fromStdString(out.decision.code), code);
            QCOMPARE(r.starts().size(), 0);
            QCOMPARE(bytesOf(path).toStdString(), text);
        }
    }
    // MG-4198 FR-004, FR-005: a state file that another program holds open is unknown, never "no hold": the previous program's
    // file, this login's own, and its own while it is locked and freed all the time (locked between two looks, too).
    void typedFiguresMeetALockedStateFile() {
#ifndef _WIN32
        QSKIP("a file that exists but cannot be opened is planted with a Windows share lock");
#else
        for (const bool own : {false, true}) {
            Rig r;
            r.open("usage_ok.txt");
            r.route->setUsageShareFolder(r.tmp.path());
            SharedUsage noted;
            noted.extraUsageAt = r.t - 3600;
            const QString path = r.tmp.filePath(own ? kOwnState : QString(kUsageSharedFileNameV3));
            plant(path, noted);
            const auto lock = [&path] {
                int fd = -1;
                return _wsopen_s(&fd, reinterpret_cast<const wchar_t*>(path.utf16()), _O_RDONLY | _O_BINARY, _SH_DENYRW, _S_IREAD) == 0 ? fd : -1;
            };
            const UsageReading typed{10, 20, r.t, "entered"};
            const auto preview = r.prepare();
            const int fd = lock();
            QVERIFY(fd >= 0);
            const auto d = r.route->check(preview, typed);
            _close(fd);
            QCOMPARE(QString::fromStdString(d.code), QString::fromLatin1(kUsageStateUnreadableCode));
            QVERIFY2(QString::fromStdString(d.message).contains(QFileInfo(path).fileName()), d.message.c_str());
            std::atomic<bool> stop{false};
            std::thread other([&] {
                while (!stop) {
                    if (const int held = lock(); held >= 0) _close(held);
                    std::this_thread::yield();
                }
            });
            int allowed = 0;
            QElapsedTimer t;
            t.start();
            while (t.elapsed() < 3000) allowed += r.route->check(preview, typed).allow ? 1 : 0;
            stop = true;
            other.join();
            QCOMPARE(allowed, 0);
            QCOMPARE(r.starts().size(), 0);
        }
#endif
    }

    // MG-3929 FR-009/FR-014: an unknown status drops the shared reading (a normal read follows, the run does not end);
    // extra usage (isUsingOverage) stops this lane and, through the shared file, a second lane of the login, and no
    // later percentage clears it.
    void replyStatusesAndExtraUsage() {
        Rig r;
        r.open("usage_ok.txt");
        r.route->setUsageShareFolder(r.tmp.path());
        r.t = 1797958266 + 10;
        const auto event = [](const char* util, const char* at, const char* status, const char* extra = "") {
            return std::string("{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"") + status +
                   "\",\"rateLimitType\":\"seven_day\"" + extra + ",\"unifiedWindows\":{\"seven_day\":{\"utilization\":" +
                   util + ",\"status\":\"" + status + "\"}}},\"written_at\":\"" + at + "\"}\n";
        };
        QVERIFY(r.route->shareReplyReading(event("0.20", "2026-12-22T16:51:06Z", "allowed")));
        QVERIFY(!r.route->shareReplyReading(event("0.20", "2026-12-22T16:51:07Z", "unknown_status")));  // no reading
        auto u = r.route->readUsage();  // the shared reading was dropped: a normal read is taken
        QVERIFY(u.ok() && !u.value().shared && u.value().weeklyPercent == 50.0);
        QCOMPARE(r.starts().size(), 1);
        // Five-hour rejected after that read (one from before it holds nothing, MG-4858): the pause, never the weekly stop.
        r.t += 10;
        const std::string five = "{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"rejected\","
                                 "\"rateLimitType\":\"five_hour\",\"resetsAt\":1797970000},\"written_at\":\"2026-12-22T16:51:18Z\"}\n";
        auto f = r.route->shareReplyReading(five);
        QVERIFY(f && f->fiveHourRejected && !f->weeklyRejected);
        QCOMPARE(QString::fromStdString(r.route->check(r.prepare(), *f).code), QString("cli.usage.five_hour_pause"));
        // MG-3910 FR-015: with no earlier reading the weekly figure is unknown, here and for the next lane of the login; nothing is sent.
        Rig bare, next;
        bare.open("usage_ok.txt");
        bare.route->setUsageShareFolder(bare.tmp.path());
        bare.t = r.t;
        auto alone = bare.route->shareReplyReading(five);
        QVERIFY(alone && alone->fiveHourRejected && !alone->weeklyReported && !alone->fiveHourReported);
        next.open("usage_ok.txt");
        next.route->setUsageShareFolder(bare.tmp.path());
        next.t = r.t;
        auto held = next.route->readUsage();
        QVERIFY(held.ok() && held.value().fiveHourRejected && !held.value().weeklyReported);
        QCOMPARE(QString::fromStdString(next.route->check(next.prepare(), held.value()).code), QString("cli.usage.five_hour_pause"));
        QCOMPARE(next.starts().size(), 0);
        // Extra usage in one event of the reply stops this lane.
        auto x = r.route->shareReplyReading(event("0.30", "2026-12-22T16:51:19Z", "allowed", ",\"isUsingOverage\":true"));
        QVERIFY(x && x->usingOverage);
        QCOMPARE(QString::fromStdString(r.route->check(r.prepare(), *x).code), QString("cli.usage.extra_usage"));
        // A second lane of the login reads it from the shared file, also after a newer, lower percentage.
        QVERIFY(r.route->shareReplyReading(event("0.01", "2026-12-22T16:51:21Z", "allowed")));
        Rig second;
        second.open("usage_ok.txt");
        second.route->setUsageShareFolder(r.tmp.path());
        second.t = r.t + 5;
        auto s2 = second.route->readUsage();
        QVERIFY(s2.ok() && s2.value().usingOverage);
        QCOMPARE(QString::fromStdString(second.route->check(second.prepare(), s2.value()).code), QString("cli.usage.extra_usage"));
        QCOMPARE(second.starts().size(), 0);
    }

    // MG-3929 (lead, agent-guard's finding in diagB/run-1797970559535-3): a lane is charged one try for every failed
    // read of the login since its start, also for failures it never looked at during their hold. Planted with the rig's
    // own clock: three failures happened while this lane was not looking and their hold is over; the lane still has
    // only one try left, so it starts exactly one read (4 in all), never a fifth.
    void unseenFailuresStillCostTries() {
        Rig r;
        r.open("usage_ok.txt", "3");
        r.route->setUsageShareFolder(r.tmp.path());
        r.route->beginUsageRun();  // no file yet: the run starts at 0 failures
        SharedUsage s;
        s.failedReads = 3;
        s.failedAt = r.t - 100;  // past the 60 s hold: no lane looked during it
        s.failureReason = "planted";
        {
            QFile f(r.tmp.filePath(kOwnState));
            QVERIFY(f.open(QIODevice::WriteOnly));
            const std::string t = sharedUsageText(s, usageLoginKey(std::string()));
            f.write(t.data(), static_cast<qint64>(t.size()));
        }
        int tries = 0;
        Result<UsageReading> got = Error{"x", "x"};
        for (int t = 0; t < 4; ++t) {  // factory_host: the first try and three retries
            got = r.route->readUsage();
            ++tries;
            if (got.ok() || got.error().code != "cli.usage.reader_failed") break;
            if (t < 2) QCOMPARE(r.starts().size(), 0);  // the three unseen failures cost tries 1-3, no read
        }
        QVERIFY(!got.ok());
        QCOMPARE(tries, 4);
        QCOMPARE(r.starts().size(), 1);  // its one own read: the login's fourth, never a fifth
        // The file now counts four failed reads of the login (the three planted and this lane's own).
        QFile f(r.tmp.filePath(kOwnState));
        QVERIFY(f.open(QIODevice::ReadOnly));
        auto after = parseSharedUsage(f.readAll().toStdString(), usageLoginKey(std::string()), r.t, 60);
        QVERIFY(after && after->failedReads == 4 && after->failedReadsAtSuccess == 0);
    }

    // MG-3929 (lead, research point 2): after a good read the earlier failures no longer count for any lane.
    void goodReadResetsTheFailureCount() {
        Rig r;
        r.open("usage_ok.txt");
        r.route->setUsageShareFolder(r.tmp.path());
        r.route->beginUsageRun();
        SharedUsage s;
        s.failedReads = 3;
        s.failedReadsAtSuccess = 3;  // a good read came after the three failures (its reading has since expired)
        {
            QFile f(r.tmp.filePath(kOwnState));
            QVERIFY(f.open(QIODevice::WriteOnly));
            const std::string t = sharedUsageText(s, usageLoginKey(std::string()));
            f.write(t.data(), static_cast<qint64>(t.size()));
        }
        auto u = r.route->readUsage();  // no try is charged: it reads at once
        QVERIFY(u.ok() && !u.value().shared && u.value().weeklyPercent == 50.0);
        QCOMPARE(r.starts().size(), 1);
    }
    // MG-3929 (lead, research point 3): two failed reads within the same second get different numbers.
    void twoFailuresInOneSecondAreCountedApart() {
        Rig a;
        a.open("usage_ok.txt", "3");
        Rig b;
        b.open("usage_ok.txt", "3");
        b.t = a.t;  // the same second
        for (Rig* r : {&a, &b}) {
            r->route->setUsageShareFolder(a.tmp.path());
            r->route->setUsageFailureHoldSeconds(-1);  // no hold, so the second lane may read in the same second
        }
        a.route->beginUsageRun();
        QVERIFY(!a.route->readUsage().ok());
        b.route->beginUsageRun();  // starts after the first failure
        QVERIFY(!b.route->readUsage().ok());
        QCOMPARE(a.starts().size() + b.starts().size(), 2);
        QFile f(a.tmp.filePath(kOwnState));
        QVERIFY(f.open(QIODevice::ReadOnly));
        auto s = parseSharedUsage(f.readAll().toStdString(), usageLoginKey(std::string()), a.t, 60);
        QVERIFY(s && s->failedReads == 2 && s->failedAt == a.t);
    }

    // MG-3929 (lead, research): a second process holds the shared file open while a newer, higher reading is written.
    // Today's code lost that write silently and the next lane used the older 10% for up to 300 s; now the write
    // retries for 2 s and, when it still fails, the file is not trusted, so the next lane reads afresh (never the 10%).
    void heldSharedFileNeverLeavesTheOlderReading() {
        Rig r;
        r.open("usage_ok.txt");
        r.route->setUsageShareFolder(r.tmp.path());
        r.t = 1797958266 + 10;
        const QString path = r.tmp.filePath(kOwnState);
        {
            SharedUsage s;
            UsageReading u;
            u.weeklyPercent = 10;
            u.fiveHourReported = false;
            u.readAt = r.t - 20;
            u.source = kUsageReaderSource;
            s.reading = u;
            QFile f(path);
            QVERIFY(f.open(QIODevice::WriteOnly));
            const std::string t = sharedUsageText(s, usageLoginKey(std::string()));
            f.write(t.data(), static_cast<qint64>(t.size()));
        }
        QProcess holder;
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert("FAKE_CLAUDE_HOLD_MS", "4000");  // longer than the writer's 2 s of retries
        holder.setProcessEnvironment(env);
        holder.start(fakeProgram(), {fakeName(), "--hold-file", path});
        QVERIFY(holder.waitForReadyRead(30000));
        QVERIFY(holder.readAll().contains("held"));
        const std::string ev = "{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"allowed\","
                               "\"rateLimitType\":\"seven_day\",\"unifiedWindows\":{\"seven_day\":{\"utilization\":0.80,"
                               "\"status\":\"allowed\"}}},\"written_at\":\"2026-12-22T16:51:06Z\"}\n";
        auto mine = r.route->shareReplyReading(ev);
        QVERIFY(mine && mine->weeklyPercent > 79.9);  // this lane settles on its own reply
        holder.waitForFinished(10000);
        Rig second;
        second.open("usage_ok.txt");
        second.route->setUsageShareFolder(r.tmp.path());
        second.t = r.t + 5;
        auto u = second.route->readUsage();  // the marker: the file's 10% is not used; its start record clears the marker
        QVERIFY2(u.ok() && u.value().weeklyPercent != 10.0, "a lost write must never leave the older 10% in use");
#ifdef Q_OS_WIN
        QCOMPARE(second.starts().size(), 1);
#else
        // Only Windows refuses to replace a file another program holds open. Elsewhere the write arrives, so the next
        // lane uses the newer 80% from the file and needs no read of its own.
        QVERIFY(u.value().shared && u.value().weeklyPercent > 79.9);
        QCOMPARE(second.starts().size(), 0);
#endif
        QVERIFY(!QFileInfo::exists(path + ".invalid"));
        // MG-4108: a marker left behind (a crash) has no age limit; it never blocks the login, because the next read's
        // start record replaces the file and removes it, and until then only the file's reading is set aside.
        const QString marker = path + ".invalid";
        {
            QFile m(marker);
            QVERIFY(m.open(QIODevice::WriteOnly));
            m.write("x");
        }
        {
            SharedUsage s;
            UsageReading u2;
            u2.weeklyPercent = 33;
            u2.fiveHourReported = false;
            u2.readAt = second.t;
            u2.source = kUsageReaderSource;
            s.reading = u2;
            plant(path, s);
        }
        Rig third;
        third.open("usage_ok.txt");
        third.route->setUsageShareFolder(r.tmp.path());
        third.t = second.t + 1;
        auto v = third.route->readUsage();
        QVERIFY(v.ok() && !v.value().shared && v.value().weeklyPercent == 50.0);  // the 33 is set aside, a fresh read
        QCOMPARE(third.starts().size(), 1);
        QVERIFY(!QFileInfo::exists(marker));
        Rig fourth;
        fourth.open("usage_ok.txt");
        fourth.route->setUsageShareFolder(r.tmp.path());
        fourth.t = third.t + 1;
        auto w = fourth.route->readUsage();
        QVERIFY(w.ok() && w.value().shared && w.value().weeklyPercent == 50.0);
        QCOMPARE(fourth.starts().size(), 0);
    }

    // MG-4227: Offline stops a usage reading that runs. It is no failed reading of the login (no hold for the other runs), its
    // start record is closed, and its log line says that it may be charged (possible_send).
    void offlineStopsRunningReading() {
        Rig r;
        r.open("usage_ok.txt", "0", "usage_hang");
        r.route->setUsageShareFolder(r.tmp.path());
        r.route->setUsageReadTimeoutMs(60000);
        std::atomic<bool> off{false};
        r.route->setOfflineCheck([&off] { return off.load(); });
        std::thread choose([&] {
            for (int i = 0; i < 800 && r.starts().isEmpty(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(25));
            off = true;
        });
        QElapsedTimer t;
        t.start();
        auto u = r.route->readUsage();
        choose.join();
        QVERIFY2(t.elapsed() < 45000, "the reading ran to its limit");
        QVERIFY(!u.ok());
        QCOMPARE(QString::fromStdString(u.error().code), QString("net.offline"));
        QVERIFY(QString::fromStdString(u.error().message).contains("may be charged"));
        QCOMPARE(r.starts().size(), 1);
        const QJsonObject line = QJsonDocument::fromJson(r.logLines().last().toUtf8()).object();
        QCOMPARE(line.value("code").toString(), QString("net.offline"));
        QVERIFY(line.value("possible_send").toBool(false) && line.value("exit_code").isNull());
        {  // closed before the next read: an open file cannot be replaced on Windows ("Access is denied")
            QFile f(r.tmp.filePath(kOwnState));
            QVERIFY(f.open(QIODevice::ReadOnly));
            const auto s = parseSharedUsage(f.readAll().toStdString(), usageLoginKey(std::string()), r.t, 60);
            QVERIFY(s && s->failedReads == 0 && !s->openStart);
        }
        // Online again, the next reading starts at once.
        off = false;
        r.route->setProgram(r.program("usage_ok.txt"));
        auto next = r.route->readUsage();
        QVERIFY2(next.ok(), next.ok() ? "" : next.error().message.c_str());
        QCOMPARE(r.starts().size(), 2);
    }

    // ---- MG-4858: the holds outlive the temporary folder ----
private:  // helpers, not test slots (moc)
    static UsageReading typedAt(const Rig& r) { return UsageReading{10, 20, r.t, "entered"}; }
    static QString codeOf(const Rig& r) {
        const auto h = r.route->storedUsageHold();
        return h ? QString::fromStdString(h->code) : QString();
    }
    // A route with a share folder and an old place of its own inside `root`; the stand-in counts its starts.
    static void openWithOld(Rig& r, const QTemporaryDir& root, const char* fixtureName = "usage_ok.txt") {
        QVERIFY(QDir().mkpath(root.filePath("data/claude-usage")) && QDir().mkpath(root.filePath("temp")));
        r.open(fixtureName);
        r.route->setUsageShareFolder(root.filePath("data/claude-usage"));
        r.route->setOldUsageFolder(root.filePath("temp"));
    }
    static void nameLogin(Rig& r, const QString& configDir) {  // MG-4944: CLAUDE_CONFIG_DIR, written as given
        auto p = r.program("usage_ok.txt");
        p.extraEnv["CLAUDE_CONFIG_DIR"] = configDir.toStdString();
        r.route->setProgram(p);
    }
    static QString ownIn(const QTemporaryDir& root) { return root.filePath("data/claude-usage/") + kOwnState; }
    static QString oldIn(const QTemporaryDir& root) { return root.filePath("temp/") + kOwnState; }
    static std::optional<SharedUsage> recordIn(const QString& path, std::int64_t at) {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) return std::nullopt;
        return parseSharedUsage(f.readAll().toStdString(), usageLoginKey(std::string()), at, 60);
    }
    static bool cleanTemp(const QTemporaryDir& root) {
        return QDir(root.filePath("temp")).removeRecursively() && QDir().mkpath(root.filePath("temp"));
    }

private slots:
    // SC-001, SC-002: the real program's folder. Nothing is started: only the stored holds are looked at. The user's data folder is
    // Qt's test folder here, and the login is this test's own.
    void holdsLiveInTheUsersOwnFolder() {
        QVERIFY(QStandardPaths::isTestModeEnabled());
        const QStringList names = {"MG_NO_LIVE_CALLS", "TEMP", "TMP", "TMPDIR"};
        std::vector<std::optional<QByteArray>> before;
        for (const QString& n : names)
            before.push_back(qEnvironmentVariableIsSet(n.toLatin1()) ? std::optional<QByteArray>(qgetenv(n.toLatin1())) : std::nullopt);
        const auto restore = qScopeGuard([&] {
            for (qsizetype i = 0; i < names.size(); ++i) {
                if (before[static_cast<std::size_t>(i)]) qputenv(names[i].toLatin1(), *before[static_cast<std::size_t>(i)]);
                else qunsetenv(names[i].toLatin1());
            }
        });
        QTemporaryDir root;
        const std::string login = root.filePath("login").toStdString();
        const std::string key = usageLoginKey(claudeLoginFolder(QString::fromStdString(login)).toStdString());
        const QString file = QString::fromStdString(usageStateFileName(key));
        const auto useTemp = [&](const char* name) {
            const QString dir = root.filePath(name);
            QDir().mkpath(dir);
            for (const char* n : {"TEMP", "TMP", "TMPDIR"}) qputenv(n, QDir::toNativeSeparators(dir).toLocal8Bit());
            return dir;
        };
        std::int64_t t = 1'800'000'000;
        const auto route = [&] {
            auto r = std::make_unique<CliStudioRoute>(root.filePath("cli-route.json"), QString());
            CliProgram p;
            p.program = root.filePath("no-such-program");
            p.environmentSource = [login] {
                auto m = cleanEnvironment();
                m["CLAUDE_CONFIG_DIR"] = login;
                return m;
            };
            r->setProgram(p);
            r->setClock([t] { return t; });
            return r;
        };
        qunsetenv("MG_NO_LIVE_CALLS");
        const QString first = useTemp("temp-one");
        QVERIFY(QDir(QDir::tempPath()) == QDir(first));
        auto one = route();
        const QString folder = one->usageShareFolder();
        const auto tidy = qScopeGuard([&] {
            for (const QString& f : QDir(folder).entryList({file + "*"}, QDir::Files)) QFile::remove(QDir(folder).filePath(f));
            QFile::remove(folder + "-used-" + QString::fromStdString(key.substr(0, 16)));
        });
        QVERIFY2(!QDir::cleanPath(folder).startsWith(QDir::cleanPath(first)), qPrintable(folder));
        QVERIFY2(folder.startsWith(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)), qPrintable(folder));
        QVERIFY(!one->storedUsageHold());  // a first start: nothing holds
        // Every kind of hold, as an earlier version left it.
        SharedUsage held;
        held.extraUsageAt = t - 3600;
        held.modelReplyStop = SharedUsage::Stop{t - 7200, 3};
        held.failedReads = 5;
        {
            QFile f(QDir(first).filePath(file));
            const std::string text = sharedUsageText(held, key);
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write(text.data(), static_cast<qint64>(text.size())) == static_cast<qint64>(text.size()));
        }
        const auto told = one->storedUsageHold();
        QVERIFY(told && told->code == "cli.usage.extra_usage");
        // The temporary folder is emptied, and the next program has another one.
        QVERIFY(QDir(first).removeRecursively());
        useTemp("temp-two");
        auto two = route();
        const auto again = two->storedUsageHold();
        QVERIFY(again);
        QCOMPARE(QString::fromStdString(again->code + again->message), QString::fromStdString(told->code + told->message));
        QCOMPARE(QDir::cleanPath(two->usageShareFolder()), QDir::cleanPath(folder));
        QFile f(QDir(folder).filePath(file));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const auto s = parseSharedUsage(f.readAll().toStdString(), key, t, 60);
        f.close();
        QVERIFY(s && s->modelReplyStop && s->modelReplyStop->at == t - 7200 && usageFailuresInRow(*s) == 5);
        // While no live call is allowed the person's record is not touched.
        qputenv("MG_NO_LIVE_CALLS", "1");
        QVERIFY(QDir::cleanPath(two->usageShareFolder()) != QDir::cleanPath(folder));
    }

    // FR-001: the folder's one rule, with a planted data root.
    void theHoldsFolderIsTheUsersData() {
        QTemporaryDir root;
        const QString folder = CliStudioRoute::usageHoldsFolder(true, root.path());
        QCOMPARE(QDir::cleanPath(folder), QDir::cleanPath(root.filePath("MidiGenesis/MidiGenesis Studio/claude-usage")));
        QCOMPARE(CliStudioRoute::usageHoldsFolder(true, QString()), QString());  // no data folder: no place is guessed
        QCOMPARE(QDir::cleanPath(CliStudioRoute::usageHoldsFolder(false, root.path())), QDir::cleanPath(QDir::tempPath()));
    }

    // FR-011 (MG-4693): a help text that another program planted in the temporary folder confirms nothing.
    void aPlantedHelpInTheTemporaryFolderIsNotUsed() {
        Rig r;
        CliProgram p = r.program("usage_ok.txt");
        // A version of this run only: another test stores the stand-in's help in the shared test data folder under the usual one.
        p.cliVersion = "0.0.0-fake (" + QDir(r.tmp.path()).dirName().toStdString() + ")";
        const std::string help = runFake({"--help"}, QProcessEnvironment::systemEnvironment(), {}).out.toStdString();
        QVERIFY(checkCliHelp(help, false).missingRequired.empty());  // a full listing
        p.fake = false;  // the real program's store
        p.extraEnv["FAKE_CLAUDE_HELP"] = "fail";
        const QString dir = QDir(QDir::tempPath()).filePath("midigenesis-claude-help");
        QVERIFY(QDir().mkpath(dir));
        const QByteArray version = QCryptographicHash::hash(QByteArray::fromStdString(p.cliVersion), QCryptographicHash::Sha256).toHex();
        QFile f(QDir(dir).filePath(QString::fromStdString(cliBinarySha256(p.program)) + "-" + QString::fromLatin1(version) + ".txt"));
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write(help.data(), static_cast<qint64>(help.size())) == static_cast<qint64>(help.size()));
        f.close();
        const auto tidy = qScopeGuard([&f] { f.remove(); });
        QVERIFY(!CliStudioRoute::probeHelp(p));
        QVERIFY(!p.support.helpRead);
    }

    // US2: a hold in the earlier version's place counts at the first look, and still when that place is emptied. Its files are left
    // as they are.
    void oldHoldsAreTakenOver() {
        enum class Kind { Record, NoteOfExtraUsage, UnreadableNote, PreviousFile };
        for (const Kind kind : {Kind::Record, Kind::NoteOfExtraUsage, Kind::UnreadableNote, Kind::PreviousFile}) {
            QTemporaryDir root;
            Rig r;
            openWithOld(r, root);
            QCOMPARE(codeOf(r), QString());
            QString file = oldIn(root);
            SharedUsage held;
            held.extraUsageAt = r.t - 3600;
            if (kind == Kind::Record) {
                plant(file, held);
            } else if (kind == Kind::PreviousFile) {
                file = root.filePath("temp/") + kUsageSharedFileNameV3;
                plant(file, held);
            } else {
                file += ".extra-usage";
                QFile f(file);
                QVERIFY(f.open(QIODevice::WriteOnly) && f.write(kind == Kind::UnreadableNote ? QByteArray("?") : QByteArray::number(r.t - 3600) + " 7") > 0);
            }
            const QByteArray left = readAll(file);
            QCOMPARE(codeOf(r), QString("cli.usage.extra_usage"));
            QCOMPARE(readAll(file), left);
            QVERIFY(cleanTemp(root));
            Rig next;  // the next start
            openWithOld(next, root);
            QCOMPARE(codeOf(next), QString("cli.usage.extra_usage"));
            const auto sent = next.route->send(next.prepare(), typedAt(next));
            QVERIFY(!sent.started);
            QCOMPARE(QString::fromStdString(sent.decision.code), QString("cli.usage.extra_usage"));
            QCOMPARE(next.starts().size(), 0);
        }
    }

    // FR-003: both places have a record; the stricter counts, whichever place it is in. A later hold of an earlier version that
    // still runs counts too.
    void theStricterHoldCounts() {
        for (const bool strictIsOld : {true, false}) {
            QTemporaryDir root;
            Rig r;
            openWithOld(r, root);
            SharedUsage strict, loose;
            strict.extraUsageAt = r.t - 60;
            strict.modelReplyStop = SharedUsage::Stop{r.t - 60, 1};
            strict.failedReads = 4;
            loose.extraUsageAt = r.t - 80000;
            plant(oldIn(root), strictIsOld ? strict : loose);
            plant(ownIn(root), strictIsOld ? loose : strict);
            QCOMPARE(codeOf(r), QString("cli.usage.extra_usage"));
            const auto s = recordIn(ownIn(root), r.t);
            QVERIFY(s && s->extraUsageAt == r.t - 60 && s->modelReplyStop && usageFailuresInRow(*s) == 4);
        }
        QTemporaryDir root;
        Rig r;
        openWithOld(r, root);
        plant(oldIn(root), SharedUsage{});
        QCOMPARE(codeOf(r), QString());
        SharedUsage later;
        later.extraUsageAt = r.t - 5;
        plant(oldIn(root), later);
        QCOMPARE(codeOf(r), QString("cli.usage.extra_usage"));
    }

    // FR-003 (ruling 332): a limit that refused a send counts until its reset, whichever place it is in, against figures typed in and
    // against figures from before; a reading that the program makes after it ends it earlier.
    void aRefusedLimitHoldsUntilItsReset() {
        for (const bool limitIsOld : {true, false}) {
            QTemporaryDir root;
            Rig r;
            openWithOld(r, root);
            SharedUsage limit, newer;
            UsageReading u;
            u.source = kUsageReaderSource;
            u.weeklyPercent = 10;
            u.readAt = r.t - 5;
            newer.reading = u;
            u.readAt = r.t - 3600;
            u.weeklyRejected = true;
            u.resetsAt = r.t + 7200;
            limit.reading = u;
            plant(oldIn(root), limitIsOld ? limit : newer);
            plant(ownIn(root), limitIsOld ? newer : limit);
            const auto sent = r.route->send(r.prepare(), typedAt(r));
            QVERIFY(!sent.started);
            QCOMPARE(QString::fromStdString(sent.decision.code), QString("cli.usage.weekly_stop"));
            QVERIFY2(QString::fromStdString(sent.decision.message).contains("It is reset at"), sent.decision.message.c_str());
            QCOMPARE(r.starts().size(), 0);
            const auto stored = recordIn(ownIn(root), r.t);
            QVERIFY(stored.has_value());
            QCOMPARE(stored->refused.weekly.from, limitIsOld ? r.t : r.t - 3599);  // a reading from before the takeover ends nothing
            QCOMPARE(stored->refused.weekly.until, r.t + 7200);
            QVERIFY(cleanTemp(root));
            QCOMPARE(codeOf(r), QString("cli.usage.weekly_stop"));
            Rig next;
            openWithOld(next, root);
            next.t = r.t + 7200;
            QCOMPARE(codeOf(next), QString());
            r.t += 10;
            const auto read = r.route->readUsage();
            QVERIFY2(read.ok(), read.ok() ? "" : read.error().message.c_str());
            QCOMPARE(startsWith(r, true), 1);  // the program read the usage itself, and nothing was sent
            QCOMPARE(startsWith(r, false), 0);
            QCOMPARE(codeOf(r), QString());
        }
    }

    // MG-4944 FR-001, FR-002: which spellings are one login.
    void oneLoginForEverySpelling() {
        QTemporaryDir root;
        const QString name = QStringLiteral("Log in \u00e9"), home = root.filePath("home"), a = root.filePath(name);
        QVERIFY(QDir().mkpath(home + "/.claude") && QDir().mkpath(a) && QDir().mkpath(root.filePath("other")));
        const QString login = claudeLoginFolder(a, home);
        QVERIFY(!login.isEmpty());
        QStringList same = {a + "/", root.filePath("./" + name), root.filePath("other/../" + name), QDir::toNativeSeparators(a), QDir::toNativeSeparators(a + "/")};
#ifdef _WIN32
        same << a.toUpper() << a.toLower();
#else
        QVERIFY(QFile::link(a, root.filePath("link")));
        same << root.filePath("link");
#endif
#if !defined(_WIN32) && !defined(__APPLE__)
        QVERIFY(claudeLoginFolder(root.filePath("OTHER"), home) != claudeLoginFolder(root.filePath("other"), home));
#endif
        for (const QString& s : same) QCOMPARE(claudeLoginFolder(s, home), login);
        QVERIFY(claudeLoginFolder(root.filePath("other"), home) != login);
        QCOMPARE(claudeLoginFolder(root.filePath("not there/"), home), claudeLoginFolder(root.filePath("not there"), home));
        QCOMPARE(claudeLoginFolder(QString(), home), QString());
#ifdef __APPLE__
        QVERIFY(!claudeLoginFolder(home + "/.claude", home).isEmpty());
#else
        QCOMPARE(claudeLoginFolder(home + "/.claude/", home), QString());
#endif
        // The keys of earlier versions: the text as it was given, and never the key of today or of another folder.
        for (const QString& s : {a, a + "/", QDir::toNativeSeparators(a), QDir::toNativeSeparators(a + "/")}) {
            const auto keys = usageEarlierLoginKeys(s, home);
            QVERIFY(std::find(keys.begin(), keys.end(), usageLoginKey(a.toStdString())) != keys.end() || usageLoginKey(a.toStdString()) == usageLoginKey(login.toStdString()));
            QVERIFY(std::find(keys.begin(), keys.end(), usageLoginKey(login.toStdString())) == keys.end());
            QVERIFY(std::find(keys.begin(), keys.end(), usageLoginKey(root.filePath("other").toStdString())) == keys.end());
        }
    }

    // MG-4944 US1: a hold noted under one spelling holds under the others, and a stop cleared under one is cleared under all.
    void aHoldCountsUnderEverySpelling() {
        QTemporaryDir root;
        const QString a = root.filePath("login");
        QVERIFY(QDir().mkpath(a) && QDir().mkpath(root.filePath("other")));
        Rig first;
        openWithOld(first, root);
        first.t = 1797958269 + 10;  // 2026-12-22T16:51:09Z and 10 s
        nameLogin(first, QDir::toNativeSeparators(a));
        QVERIFY(first.route->shareReplyReading(
            "{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"allowed\",\"rateLimitType\":\"seven_day\",\"isUsingOverage\":true,"
            "\"unifiedWindows\":{\"seven_day\":{\"utilization\":0.30,\"status\":\"allowed\"}}},\"written_at\":\"2026-12-22T16:51:09Z\"}\n"));
        QCOMPARE(codeOf(first), QString("cli.usage.extra_usage"));
        for (const QString& spelling : {a, a + "/", root.filePath("other/../login"), QDir::toNativeSeparators(a + "/")}) {
            Rig next;
            openWithOld(next, root);
            next.t = first.t + 60;
            nameLogin(next, spelling);
            const auto sent = next.route->send(next.prepare(), typedAt(next));
            QVERIFY(!sent.started);
            QCOMPARE(QString::fromStdString(sent.decision.code), QString("cli.usage.extra_usage"));
            QCOMPARE(next.starts().size(), 0);
        }
        Rig other;
        openWithOld(other, root);
        nameLogin(other, root.filePath("other"));
        QCOMPARE(codeOf(other), QString());
        // One record for the login, none for the other folder.
        QCOMPARE(QDir(root.filePath("data/claude-usage")).entryList({"midigenesis-claude-usage-state-v4-*.json"}, QDir::Files).size(), 1);
    }

    // MG-4944 US2: records that an earlier version stored under a spelling, in either place; the strictest counts, a cleared stop
    // stays cleared, an unreadable one is named.
    void holdsUnderAnEarlierSpellingAreTakenOver() {
        for (const bool ownFolder : {true, false}) {
            QTemporaryDir root;
            const QString a = root.filePath("login"), place = root.filePath(ownFolder ? "data/claude-usage/" : "temp/");
            QVERIFY(QDir().mkpath(a) && QDir().mkpath(place));
            const auto plantAs = [&](const QString& spelling, const SharedUsage& s) {
                const std::string key = usageLoginKey(spelling.toStdString()), text = sharedUsageText(s, key);
                const QString path = place + QString::fromStdString(usageStateFileName(key));
                QFile f(path);
                return f.open(QIODevice::WriteOnly) && f.write(text.data(), static_cast<qint64>(text.size())) == static_cast<qint64>(text.size()) ? path : QString();
            };
            Rig r;
            openWithOld(r, root);
            nameLogin(r, a + "/");
            SharedUsage stop, limit;
            stop.modelReplyStop = SharedUsage::Stop{r.t - 600, 3};
            noteRefusedLimit(limit, true, r.t - 60, r.t + 7200);
            const QString one = plantAs(a + "/", stop), two = plantAs(a, limit);
            QVERIFY(!one.isEmpty() && !two.isEmpty());
            // Where `a` is already the login's own text (Linux), its file in the own folder is today's record and changes.
            const bool today = ownFolder && usageLoginKey(a.toStdString()) == usageLoginKey(claudeLoginFolder(a).toStdString());
            const auto old = [&] { return readAll(one) + (today ? QByteArray() : readAll(two)); };
            const QByteArray left = old();
            QCOMPARE(codeOf(r), QString("cli.usage.weekly_stop"));
            const auto read = r.route->readUsage();
            QVERIFY(!read.ok());
            QCOMPARE(QString::fromStdString(read.error().code), QString::fromLatin1(kUsageModelReplySuspectedCode));
            QCOMPARE(r.starts().size(), 0);
            const auto cleared = r.route->clearSuspectedStop();
            QVERIFY(cleared.ok() && cleared.value());
            QCOMPARE(old(), left);
            r.t += 60;
            Rig next;
            openWithOld(next, root);
            next.t = r.t;
            nameLogin(next, a);
            QCOMPARE(codeOf(next), QString("cli.usage.weekly_stop"));
            QVERIFY(next.route->readUsage().ok());  // the stop does not come back
            QCOMPARE(codeOf(next), QString());
            // One that cannot be read.
            QFile bad(two);
            QVERIFY(bad.open(QIODevice::WriteOnly) && bad.write("{") == 1);
            bad.close();
            const auto h = next.route->storedUsageHold();
            QVERIFY(h && h->code == kUsageStateUnreadableCode);
            QVERIFY2(QString::fromStdString(h->message).contains(QFileInfo(two).fileName()), h->message.c_str());
        }
    }

    // MG-4944 FR-004: only the used mark of an earlier spelling is left: the usage is read before the next send.
    void aUsedMarkOfAnEarlierSpellingCounts() {
        QTemporaryDir root;
        const QString a = root.filePath("login");
        QVERIFY(QDir().mkpath(a));
        Rig r;
        openWithOld(r, root);
        nameLogin(r, a);
        QCOMPARE(codeOf(r), QString());
        QFile mark(root.filePath("data/claude-usage-used-") + QString::fromStdString(usageLoginKey((a + "/").toStdString()).substr(0, 16)));
        QVERIFY(mark.open(QIODevice::WriteOnly) && mark.write("x") == 1);
        mark.close();
        QCOMPARE(codeOf(r), QString::fromLatin1(kUsageStateMissingCode));
    }

    // FR-003: a reply refused for both limits. Each keeps its own reset time; the usage report ends them, typed figures do not.
    void bothLimitsKeepTheirOwnReset() {
        QTemporaryDir root;
        Rig r;
        openWithOld(r, root);
        r.t = 1797958266 + 10;  // 2026-12-22T16:51:06Z and 10 s
        const auto event = [](const char* type, const char* reset) {
            return std::string("{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"rejected\",\"rateLimitType\":\"") + type + "\",\"resetsAt\":" +
                   reset + ",\"unifiedWindows\":{\"seven_day\":{\"utilization\":1.0,\"resetsAt\":1798146000,\"status\":\"rejected\"}}},"
                           "\"written_at\":\"2026-12-22T16:51:06Z\"}\n";
        };
        const auto shared = r.route->shareReplyReading(event("seven_day", "1798146000") + event("five_hour", "1797960000"));
        QVERIFY(shared && shared->weeklyRejected && shared->fiveHourRejected);
        QCOMPARE(shared->resetsAt, std::int64_t(1798146000));
        const auto s = recordIn(ownIn(root), r.t);
        QVERIFY(s.has_value());
        QCOMPARE(s->refused.weekly.until, std::int64_t(1798146000));
        QCOMPARE(s->refused.fiveHour.until, std::int64_t(1797960000));
        r.t = 1797960001;  // the five-hour limit is over
        const auto sent = r.route->send(r.prepare(), typedAt(r));
        QVERIFY(!sent.started);
        QCOMPARE(QString::fromStdString(sent.decision.code), QString("cli.usage.weekly_stop"));
        QVERIFY(r.route->readUsage().ok());
        QCOMPARE(codeOf(r), QString());
    }

    // Ruling 332: a send that Claude Code refuses for a limit, without a figure, holds the next one, also with typed figures.
    void aRefusalWithoutAFigureHolds() {
        const std::string when = ",\"written_at\":\"2026-12-22T16:51:20Z\"";
        const std::string odd = ",\"unifiedWindows\":{\"seven_day\":{\"utilization\":0.2,\"status\":\"odd\"}}";
        struct Case {
            const char* type;
            std::string windows, written;
        };
        for (const Case& c : {Case{"seven_day", "", when}, Case{"seven_day", odd, when}, Case{"seven_day", "", ""}, Case{"five_hour", "", when}}) {
            Rig r;
            studioSendRig(r, std::string("{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"rejected\",\"rateLimitType\":\"") + c.type +
                                 "\",\"resetsAt\":1797970000" + c.windows + "}" + c.written + "}\n");
            const auto u = r.route->readUsage();
            QVERIFY2(u.ok(), u.ok() ? "" : u.error().message.c_str());
            r.t = kStudioT0 + 10;
            QVERIFY(r.route->send(r.prepare(), u.value()).started);
            r.t = kStudioT0 + 30;
            const QString code = QLatin1String(c.type) == QLatin1String("seven_day") ? QStringLiteral("cli.usage.weekly_stop") : QStringLiteral("cli.usage.five_hour_pause");
            const auto next = r.route->send(r.prepare(), typedAt(r));
            QVERIFY(!next.started);
            QCOMPARE(QString::fromStdString(next.decision.code), code);
            QCOMPARE(startsWith(r, false), 1);
            const auto s = recordIn(r.tmp.filePath(kOwnState), r.t);
            QVERIFY(s.has_value());
            QCOMPARE((s->refused.weekly.from > 0 ? s->refused.weekly : s->refused.fiveHour).until, std::int64_t(1797970000));
            r.t = 1797970000;
            QCOMPARE(codeOf(r), QString());
        }
    }
    // The same when only Claude Code's words name the limit.
    void aRefusalInWordsHolds() {
        for (const bool weekly : {true, false}) {
            Rig r;
            r.open("usage_ok.txt");
            r.route->setUsageShareFolder(r.tmp.path());
            QVERIFY(!r.route->shareReplyReading(bytesOf(fixture(weekly ? "limit_weekly.jsonl" : "limit_session.jsonl")).toStdString()));
            const QString code = weekly ? QStringLiteral("cli.usage.weekly_stop") : QStringLiteral("cli.usage.five_hour_pause");
            QCOMPARE(QString::fromStdString(r.route->send(r.prepare(), typedAt(r)).decision.code), code);
            QVERIFY(recordIn(r.tmp.filePath(kOwnState), r.t).has_value());
            QCOMPARE(r.starts().size(), 0);
            r.t += 10;
            QVERIFY(r.route->readUsage().ok());
            QCOMPARE(codeOf(r), QString());
        }
    }
    // A refusal that cannot be written holds this program's next send, whichever route it takes, and is stored with the next write.
    void anUnstoredRefusalHoldsInThisProgram() {
        Rig r, other;
        r.open("usage_ok.txt");
        r.route->setUsageShareFolder(r.tmp.path());
        QVERIFY(r.route->readUsage().ok());
        const QString path = r.tmp.filePath(kOwnState);
        QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::ReadUser));
        const auto writable = qScopeGuard([&path] { QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadUser | QFileDevice::WriteUser); });
        if (QFileInfo(path).isWritable()) QSKIP("this account can write a read-only file, so the case cannot be planted");
        r.t += 10;
        const std::string refusal = "{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"rejected\",\"rateLimitType\":\"seven_day\",\"resetsAt\":" +
                                    std::to_string(r.t + 7200) + "}}\n";
        (void)r.route->shareReplyReading(refusal);
        QCOMPARE(recordIn(path, r.t)->refused.weekly.from, std::int64_t(0));  // not in the record
        other.open("usage_ok.txt");
        other.route->setUsageShareFolder(r.tmp.path());
        other.t = r.t;
        for (Rig* one : {&r, &other}) {
            const auto sent = one->route->send(one->prepare(), typedAt(*one));
            QVERIFY(!sent.started);
            QCOMPARE(QString::fromStdString(sent.decision.code), QString("cli.usage.weekly_stop"));
        }
        QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadUser | QFileDevice::WriteUser));
        other.route->keepRefusedLimits(refusal);
        QCOMPARE(recordIn(path, r.t)->refused.weekly.until, r.t + 7200);
        r.t += 10;
        QVERIFY(r.route->readUsage().ok());  // the program's own reading ends it, in the record and in the program
        QCOMPARE(codeOf(r), QString());
        QCOMPARE(codeOf(other), QString());
    }
    // Ruling 356: a later reply ends a limit only for the window whose figure it carries, measured after the refusal, below 100%.
    void aLaterReplyEndsOnlyItsOwnWindow() {
        const auto refused = [](const char* type) {
            return std::string("{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"rejected\",\"rateLimitType\":\"") + type +
                   "\",\"resetsAt\":1797970000},\"written_at\":\"2026-12-22T16:51:08Z\"}\n";
        };
        const auto weekly = [](const char* figure, const char* second) {
            return std::string("{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"allowed\",\"rateLimitType\":\"seven_day\",\"unifiedWindows\":{\"seven_day\":{") +
                   figure + "\"status\":\"allowed\"}}},\"written_at\":\"2026-12-22T16:51:" + second + "Z\"}\n";
        };
        for (const bool week : {true, false}) {
            QTemporaryDir root;
            Rig r;
            openWithOld(r, root);
            r.t = kStudioT0 + 30;
            const QString code = week ? QStringLiteral("cli.usage.weekly_stop") : QStringLiteral("cli.usage.five_hour_pause");
            (void)r.route->shareReplyReading(refused(week ? "seven_day" : "five_hour"));
            QCOMPARE(codeOf(r), code);
            for (const std::string& reply : {weekly("\"utilization\":0.20,", "07"), weekly("", "20"), weekly("\"utilization\":1.0,", "20")}) {
                (void)r.route->shareReplyReading(reply);  // measured before; no figure; 100%
                QCOMPARE(codeOf(r), code);
            }
            (void)r.route->shareReplyReading(weekly("\"utilization\":0.20,", "21"));
            QCOMPARE(codeOf(r), week ? QString() : code);
        }
    }
    // Time alone ends nothing when the reset time is unknown, and neither does a failed reading; one that worked does.
    void afterTheWindowOnlyAReadingThatWorkedEndsTheLimit() {
        QTemporaryDir root;
        Rig r;
        openWithOld(r, root);
        (void)r.route->shareReplyReading("{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"rejected\",\"rateLimitType\":\"five_hour\"}}\n");
        const QString held = QStringLiteral("cli.usage.five_hour_pause");
        QCOMPARE(codeOf(r), held);
        r.t += 3600;
        r.route->setProgram(r.program("usage_week_only.txt"));
        QVERIFY(r.route->readUsage().ok());  // names no five-hour figure, and the window has not passed
        QCOMPARE(codeOf(r), held);
        r.t += 5 * 3600;
        QCOMPARE(codeOf(r), held);
        r.route->setProgram(r.program("usage_empty.txt"));
        QVERIFY(!r.route->readUsage().ok());
        QVERIFY(recordIn(ownIn(root), r.t)->refused.fiveHour.from > 0);
        QCOMPARE(codeOf(r), held);
        r.t += 7200;  // past the wait after a failed reading
        r.route->setProgram(r.program("usage_week_only.txt"));
        const auto worked = r.route->readUsage();
        QVERIFY2(worked.ok(), worked.ok() ? "" : worked.error().message.c_str());
        QCOMPARE(codeOf(r), QString());
    }
    // A refusal that comes in after a newer reading showed the window below 100% holds nothing.
    void aLateRefusalHoldsNothing() {
        for (const char* type : {"seven_day", "five_hour"}) {
            Rig r;
            r.open("usage_ok.txt");
            r.route->setUsageShareFolder(r.tmp.path());
            r.t = kStudioT0 + 100;
            QVERIFY(r.route->readUsage().ok());
            const auto shared = r.route->shareReplyReading(std::string("{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"rejected\",\"rateLimitType\":\"") +
                                                           type + "\",\"resetsAt\":1797970000},\"written_at\":\"2026-12-22T16:51:20Z\"}\n");
            QVERIFY(!shared || (!shared->weeklyRejected && !shared->fiveHourRejected));
            QCOMPARE(codeOf(r), QString());
            const auto s = recordIn(r.tmp.filePath(kOwnState), r.t);
            QVERIFY(s && s->reading && !s->reading->weeklyRejected && !s->reading->fiveHourRejected);
            const auto d = r.route->check(r.prepare(), typedAt(r));
            QVERIFY2(d.allow, d.code.c_str());
        }
    }

    // FR-003: a refused limit of an earlier version that names no reset time does not run out unseen.
    void aRefusedLimitWithoutAResetNeedsAReading() {
        QTemporaryDir root;
        Rig r;
        openWithOld(r, root);
        SharedUsage limit;
        UsageReading u;
        u.source = kUsageStreamSource;
        u.weeklyPercent = 100;
        u.fiveHourReported = false;
        u.weeklyRejected = true;
        u.readAt = r.t - 3600;
        limit.reading = u;
        plant(oldIn(root), limit);
        const auto sent = r.route->send(r.prepare(), typedAt(r));
        QVERIFY(!sent.started);
        QCOMPARE(QString::fromStdString(sent.decision.code), QString("cli.usage.weekly_stop"));
        r.t += 30 * 86400;
        QCOMPARE(codeOf(r), QString("cli.usage.weekly_stop"));
        QVERIFY(r.route->readUsage().ok());
        QCOMPARE(codeOf(r), QString());
    }

    // FR-002: the note of what was copied cannot be written (a folder stands at its name). Each look would copy the old record again, so
    // a limit without a reset time would never end: the program says it, and once the note can be written one reading ends the limit.
    void aTakeoverThatCannotBeNotedIsSaid() {
        QTemporaryDir root;
        Rig r;
        openWithOld(r, root);
        SharedUsage limit;
        UsageReading u;
        u.source = kUsageStreamSource;
        u.weeklyPercent = 100;
        u.fiveHourReported = false;
        u.weeklyRejected = true;
        u.readAt = r.t - 3600;
        limit.reading = u;
        plant(oldIn(root), limit);
        QCOMPARE(codeOf(r), QString("cli.usage.weekly_stop"));
        const QDir share(root.filePath("data/claude-usage"));
        const QStringList notes = share.entryList({"*.taken-*"}, QDir::Files);
        QCOMPARE(notes.size(), 1);
        const auto first = recordIn(ownIn(root), r.t);
        QVERIFY(first && first->refused.weekly.from > 0);
        QVERIFY(QFile::remove(share.filePath(notes[0])) && share.mkdir(notes[0]));
        for (int look = 0; look < 2; ++look) {
            r.t += 600;
            const auto hold = r.route->storedUsageHold();
            QVERIFY(hold.has_value());
            QCOMPARE(QString::fromStdString(hold->code), QString::fromLatin1(kUsageStateUnreadableCode));
            QVERIFY2(QString::fromStdString(hold->message).contains(notes[0]), hold->message.c_str());
        }
        QVERIFY(!r.route->send(r.prepare(), typedAt(r)).started);
        QCOMPARE(r.starts().size(), 0);
        QVERIFY(share.rmdir(notes[0]));
        QCOMPARE(codeOf(r), QString("cli.usage.weekly_stop"));
        // Copied once more, the limit counts from the first copy, not from each new look.
        const auto again = recordIn(ownIn(root), r.t);
        QVERIFY(again.has_value());
        QCOMPARE(again->refused.weekly.from, first->refused.weekly.from);
        QCOMPARE(share.entryList({"*.taken-*"}, QDir::Files), notes);
        r.t += 60;
        QVERIFY(r.route->readUsage().ok());
        QCOMPARE(codeOf(r), QString());
        r.t += 60;
        QCOMPARE(codeOf(r), QString());
    }

    // US2 scenario 3: a stop that a person cleared does not come back from the old record, nor from one that changed otherwise.
    void aClearedStopStaysCleared() {
        QTemporaryDir root;
        Rig r;
        openWithOld(r, root);
        SharedUsage old;
        old.modelReplyStop = SharedUsage::Stop{r.t - 100, 2};
        plant(oldIn(root), old);
        auto u = r.route->readUsage();
        QVERIFY(!u.ok() && u.error().code == kUsageModelReplySuspectedCode);
        QCOMPARE(r.starts().size(), 0);
        const auto cleared = r.route->clearSuspectedStop();
        QVERIFY(cleared.ok() && cleared.value());
        QCOMPARE(codeOf(r), QString());
        QVERIFY(!recordIn(ownIn(root), r.t)->modelReplyStop);
        old.failedReads = 2;  // the earlier version wrote again; its stop is the same one
        plant(oldIn(root), old);
        QCOMPARE(codeOf(r), QString());
        const auto s = recordIn(ownIn(root), r.t);
        QVERIFY(s && !s->modelReplyStop && usageFailuresInRow(*s) == 2);
        old.modelReplyStop = SharedUsage::Stop{r.t - 10, 2};  // a new stop counts
        plant(oldIn(root), old);
        QCOMPARE(codeOf(r), QString());  // it holds readings, not sends with typed figures
        QVERIFY(recordIn(ownIn(root), r.t)->modelReplyStop.has_value());
    }

    // FR-005: an old record that cannot be read is not "no hold"; the file is named and left as it is.
    void anUnreadableOldRecordHolds() {
        QTemporaryDir root;
        Rig r;
        openWithOld(r, root);
        QFile f(oldIn(root));
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write("{ half a rec") > 0);
        f.close();
        const auto sent = r.route->send(r.prepare(), typedAt(r));
        QVERIFY(!sent.started);
        QCOMPARE(QString::fromStdString(sent.decision.code), QString::fromLatin1(kUsageStateUnreadableCode));
        QVERIFY2(QString::fromStdString(sent.decision.message).contains(oldIn(root)), sent.decision.message.c_str());
        auto u = r.route->readUsage();
        QVERIFY(!u.ok() && u.error().code == kUsageStateUnreadableCode);
        QCOMPARE(r.starts().size(), 0);
        QCOMPARE(readAll(oldIn(root)), QByteArray("{ half a rec"));
        // What was in it is unknown for good once the temporary folder is emptied: a second program with typed figures is held.
        QVERIFY(cleanTemp(root));
        Rig batch;
        openWithOld(batch, root);
        QCOMPARE(codeOf(batch), QString::fromLatin1(kUsageStateMissingCode));
    }

    // FR-012: what changes between the look at Send and the start still counts: a hold that another program writes, and a record that goes.
    void aHoldAtTheLastMomentCounts() {
        enum class Change { Hold, OldHold, RecordGone };
        for (const Change change : {Change::Hold, Change::OldHold, Change::RecordGone}) {
            QTemporaryDir root;
            Rig r;
            studioSendRig(r, "");
            QVERIFY(QDir().mkpath(root.filePath("data/claude-usage")) && QDir().mkpath(root.filePath("temp")));
            r.route->setUsageShareFolder(root.filePath("data/claude-usage"));
            r.route->setOldUsageFolder(root.filePath("temp"));
            QVERIFY(r.route->send(r.prepare(), typedAt(r)).started);
            QVERIFY(QFileInfo::exists(ownIn(root)));
            const auto startsBefore = r.starts().size();
            r.t += 60;
            const auto preview = r.prepare();
            int looks = 0;
            r.route->setOfflineCheck([&] {  // asked at Send, before the first look at the hold, and again right before the start
                if (++looks == 2) {
                    SharedUsage held;
                    held.extraUsageAt = r.t - 5;
                    if (change == Change::RecordGone) QFile::remove(ownIn(root));
                    else plant(change == Change::Hold ? ownIn(root) : oldIn(root), held);
                }
                return NetworkHold{};
            });
            const auto sent = r.route->send(preview, typedAt(r));
            QVERIFY2(looks >= 2, "the last look asks nothing");
            QVERIFY(!sent.started);
            QCOMPARE(QString::fromStdString(sent.decision.code), change != Change::RecordGone ? QString("cli.usage.extra_usage") : QString::fromLatin1(kUsageStateMissingCode));
            QCOMPARE(r.starts().size(), startsBefore);
        }
    }

    // FR-012: the record of a start comes after every other last look. A send that one of them held back leaves neither the used mark
    // nor a record, so the login still counts as unused.
    void aSendStoppedByTheLastLookLeavesNoTrace() {
        QTemporaryDir root;
        Rig r;
        studioSendRig(r, "");
        QVERIFY(QDir().mkpath(root.filePath("data/claude-usage")));
        r.route->setUsageShareFolder(root.filePath("data/claude-usage"));
        const auto unused = [&] {
            return r.starts().isEmpty() && !QFileInfo::exists(ownIn(root)) &&
                   QDir(root.filePath("data")).entryList({"claude-usage-used-*"}, QDir::Files).isEmpty();
        };
        const auto preview = r.prepare();
        int looks = 0;
        r.route->setOfflineCheck([&] { return NetworkHold(++looks >= 2); });  // Offline chosen after Send was pressed
        QVERIFY(!r.route->send(preview, typedAt(r)).started);
        QVERIFY(looks >= 2 && unused());
        r.route->setOfflineCheck({});
        // MG-4805's own last look (the song, Cancel). Its member is not on every branch this test is built on.
        const auto withLastCheck = [&](auto p) {
            if constexpr (requires { p.lastCheck; }) {
                p.lastCheck = [] { return Status(Error{"test.held_back", "held back by the last look"}); };
                const auto sent = r.route->send(p, typedAt(r));
                return !sent.started && sent.decision.code == "test.held_back" && unused();
            } else {
                qWarning("MG-4805 is not in this build: its last look was not tested");
                return true;
            }
        };
        QVERIFY(withLastCheck(r.prepare()));
        QVERIFY(r.route->send(r.prepare(), typedAt(r)).started && !unused());
    }

    // FR-012: while another program holds the record's lock nothing starts.
    void withoutTheLockNothingStarts() {
        QTemporaryDir root;
        Rig r;
        studioSendRig(r, "");
        QVERIFY(QDir().mkpath(root.filePath("data/claude-usage")));
        r.route->setUsageShareFolder(root.filePath("data/claude-usage"));
        QLockFile other(root.filePath("data/claude-usage/midigenesis-claude-usage-shared.lock"));
        QVERIFY(other.tryLock(1000));
        const auto sent = r.route->send(r.prepare(), typedAt(r));
        QVERIFY(!sent.started);
        QCOMPARE(QString::fromStdString(sent.decision.code), QString::fromLatin1(kUsageStartUnwritableCode));
        QCOMPARE(r.starts().size(), 0);
        QVERIFY(!QFileInfo::exists(ownIn(root)));
        other.unlock();
        QVERIFY(r.route->send(r.prepare(), typedAt(r)).started);  // still a first start
    }

    // FR-012: the used mark can't be written (a folder has its name): nothing starts, and no record is left that would look complete.
    void withoutTheUsedMarkNothingStarts() {
        QTemporaryDir root;
        Rig r;
        studioSendRig(r, "");
        const QString folder = root.filePath("data/claude-usage");
        const QString mark = folder + "-used-" + QString::fromStdString(usageLoginKey(std::string()).substr(0, 16));
        QVERIFY(QDir().mkpath(folder) && QDir().mkpath(mark));
        r.route->setUsageShareFolder(folder);
        const auto sent = r.route->send(r.prepare(), typedAt(r));
        QVERIFY(!sent.started);
        QCOMPARE(QString::fromStdString(sent.decision.code), QString::fromLatin1(kUsageStartUnwritableCode));
        QVERIFY2(QString::fromStdString(sent.decision.message).contains(QFileInfo(mark).fileName()), sent.decision.message.c_str());
        QCOMPARE(r.starts().size(), 0);
        QVERIFY(!QFileInfo::exists(ownIn(root)));
    }

    // FR-002: versions before MG-4198 kept one record for the folder. Each kind of hold that stands only there is taken over; the
    // record of another login is not.
    void holdsOnlyInTheOldestRecordCount() {
        enum class Hold { ExtraUsage, Stop, Failures };
        for (const Hold hold : {Hold::ExtraUsage, Hold::Stop, Hold::Failures}) {
            QTemporaryDir root;
            Rig r;
            openWithOld(r, root);
            const QString v3 = root.filePath("temp/") + kUsageSharedFileNameV3;
            SharedUsage s;
            if (hold == Hold::ExtraUsage) s.extraUsageAt = r.t - 3600;
            if (hold == Hold::Stop) s.modelReplyStop = SharedUsage::Stop{r.t - 7200, 3};
            if (hold == Hold::Failures) s.failedReads = 5;
            {
                QFile f(v3);
                const std::string text = sharedUsageText(s, usageLoginKey("another login"));
                QVERIFY(f.open(QIODevice::WriteOnly) && f.write(text.data(), static_cast<qint64>(text.size())) == static_cast<qint64>(text.size()));
            }
            QCOMPARE(codeOf(r), QString());
            QVERIFY(!QFileInfo::exists(ownIn(root)));
            plant(v3, s);
            QCOMPARE(codeOf(r), hold == Hold::ExtraUsage ? QString("cli.usage.extra_usage") : QString());
            QVERIFY(cleanTemp(root));
            const auto own = recordIn(ownIn(root), r.t);
            QVERIFY(own.has_value());
            QCOMPARE(own->extraUsageAt, s.extraUsageAt);
            QCOMPARE(own->modelReplyStop.has_value(), hold == Hold::Stop);
            QCOMPARE(usageFailuresInRow(*own), hold == Hold::Failures ? 5 : 0);
            if (hold == Hold::Stop) {
                auto u = r.route->readUsage();
                QVERIFY(!u.ok() && u.error().code == kUsageModelReplySuspectedCode);
            }
            QCOMPARE(r.starts().size(), 0);
        }
    }

    // US3 scenario 4: a login that never sent anything sends with typed figures; from then on it has a record.
    void aFirstStartWorks() {
        QTemporaryDir root;
        Rig r;
        studioSendRig(r, "");
        QVERIFY(QDir().mkpath(root.filePath("data/claude-usage")));
        r.route->setUsageShareFolder(root.filePath("data/claude-usage"));
        for (int n = 1; n <= 2; ++n) {
            const auto sent = r.route->send(r.prepare(), typedAt(r));
            QVERIFY2(sent.started, sent.decision.message.c_str());
            QVERIFY(recordIn(ownIn(root), r.t).has_value());
            r.t += 60;
        }
        QCOMPARE(startsWith(r, true), 0);
    }

    // FR-008: a record that cannot be made (the folder's name is a file) lets nothing start, and the message names it.
    void aFirstRecordThatCannotBeMadeStartsNothing() {
        QTemporaryDir root;
        Rig r;
        studioSendRig(r, "");
        const QString folder = root.filePath("claude-usage");
        QFile f(folder);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write("x") == 1);
        f.close();
        r.route->setUsageShareFolder(folder);
        const auto sent = r.route->send(r.prepare(), typedAt(r));
        QVERIFY(!sent.started);
        QCOMPARE(QString::fromStdString(sent.decision.code), QString::fromLatin1(kUsageStartUnwritableCode));
        QVERIFY2(QString::fromStdString(sent.decision.message).contains(folder), sent.decision.message.c_str());
        QCOMPARE(r.starts().size(), 0);
    }

    // US3 (ruling 294): the record is lost after a send. Typed figures send nothing until a reading succeeded; a failed reading and a
    // new start change nothing. `folderToo`: the whole folder is gone.
    void aLostRecordNeedsAReading() {
        for (const bool folderToo : {false, true}) {
            QTemporaryDir root;
            const QString folder = root.filePath("data/claude-usage");
            QVERIFY(QDir().mkpath(folder));
            Rig r;
            studioSendRig(r, "");
            r.route->setUsageShareFolder(folder);
            r.route->setUsageFailureHoldSeconds(-1);
            QVERIFY(r.route->send(r.prepare(), typedAt(r)).started);
            QVERIFY(folderToo ? QDir(folder).removeRecursively() && QDir().mkpath(folder) : QFile::remove(ownIn(root)));
            r.t += 60;
            const auto refused = [&](Rig& x) {
                const auto sent = x.route->send(x.prepare(), typedAt(x));
                return !sent.started && sent.decision.code == kUsageStateMissingCode;
            };
            QVERIFY(refused(r));
            const auto d = r.route->check(r.prepare(), typedAt(r));
            QCOMPARE(QString::fromStdString(d.code), QString::fromLatin1(kUsageStateMissingCode));
            QVERIFY2(QString::fromStdString(d.message).contains(ownIn(root)), d.message.c_str());
            // A second program that never sent anything itself (the command line) sees the same.
            Rig other;
            other.open("usage_ok.txt");
            other.t = r.t;
            other.route->setUsageShareFolder(folder);
            QCOMPARE(codeOf(other), QString::fromLatin1(kUsageStateMissingCode));
            // A reading that fails makes a new record, and that ends nothing.
            CliProgram p = *r.route->program();
            const std::string good = p.extraEnv["FAKE_CLAUDE_USAGE_FIXTURE"];
            p.extraEnv["FAKE_CLAUDE_USAGE_FIXTURE"] = fixture("usage_malformed.txt").toStdString();
            r.route->setProgram(p);
            QVERIFY(!r.route->readUsage().ok());
            QVERIFY(QFileInfo::exists(ownIn(root)));
            QVERIFY(refused(r));
            QCOMPARE(codeOf(other), QString::fromLatin1(kUsageStateMissingCode));
            QCOMPARE(startsWith(r, false), 1);
            // A reading that succeeds ends it, for both.
            p.extraEnv["FAKE_CLAUDE_USAGE_FIXTURE"] = good;
            r.route->setProgram(p);
            r.t += 60;
            const auto u = r.route->readUsage();
            QVERIFY2(u.ok(), u.ok() ? "" : u.error().message.c_str());
            QCOMPARE(codeOf(other), QString());
            const auto sent = r.route->send(r.prepare(), u.value());
            QVERIFY2(sent.started, sent.decision.message.c_str());
        }
    }

    // MG-4227: Offline comes while the reading waits for another run's reading: it starts nothing.
    void offlineEndsTheWaitForATurn() {
        Rig r;
        r.open();
        r.route->setUsageShareFolder(r.tmp.path());
        r.route->setUsageReadTimeoutMs(60000);
        QLockFile other(r.tmp.filePath("midigenesis-claude-usage.lock"));  // another run is reading
        QVERIFY(other.tryLock(1000));
        std::atomic<int> looks{0};
        r.route->setOfflineCheck([&looks] { return ++looks > 3; });
        QElapsedTimer t;
        t.start();
        auto u = r.route->readUsage();
        QVERIFY2(t.elapsed() < 45000, "the reading waited on although Offline was chosen");
        QVERIFY(!u.ok());
        QCOMPARE(QString::fromStdString(u.error().code), QString("net.offline"));
        QVERIFY(!QString::fromStdString(u.error().message).contains("may be charged"));
        QCOMPARE(r.starts().size(), 0);
        QVERIFY(!QJsonDocument::fromJson(r.logLines().last().toUtf8()).object().contains("possible_send"));
    }

    // MG-4439: the person closes the send window (or enters figures) while the usage is read. The program ends; it is no failed
    // reading of the login, so the next reading starts at once.
    void aPersonStopsARunningReading() {
        Rig r;
        r.open("usage_ok.txt", "0", "usage_hang");
        r.route->setUsageShareFolder(r.tmp.path());
        r.route->setUsageReadTimeoutMs(60000);
        std::atomic<bool> stop{false};
        QElapsedTimer t;
        std::thread person([&] {
            for (int i = 0; i < 800 && r.starts().isEmpty(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(25));
            t.start();
            stop = true;
        });
        auto u = r.route->readUsage(std::nullopt, &stop);
        person.join();
        QVERIFY2(t.elapsed() < 5000, qPrintable(QString::number(t.elapsed())));
        QVERIFY(!u.ok());
        QCOMPARE(QString::fromStdString(u.error().code), QString("cli.usage.read_stopped"));
        QCOMPARE(r.starts().size(), 1);
        QCOMPARE(r.logLines().size(), 1);
        const QJsonObject line = QJsonDocument::fromJson(r.logLines().last().toUtf8()).object();
        QCOMPARE(line.value("code").toString(), QString("cli.usage.read_stopped"));
        QVERIFY(line.value("possible_send").toBool(false));
        {  // closed before the next read
            QFile f(r.tmp.filePath(kOwnState));
            QVERIFY(f.open(QIODevice::ReadOnly));
            const auto s = parseSharedUsage(f.readAll().toStdString(), usageLoginKey(std::string()), r.t, 60);
            QVERIFY(s && s->failedReads == 0 && !s->openStart);
        }
        r.route->setProgram(r.program("usage_ok.txt"));
        auto next = r.route->readUsage();
        QVERIFY2(next.ok(), next.ok() ? "" : next.error().message.c_str());
        QCOMPARE(r.starts().size(), 2);
    }

    // MG-4439: the same while another run of the login reads: this one starts nothing.
    void aPersonStopsTheWaitForATurn() {
        Rig r;
        r.open();
        r.route->setUsageShareFolder(r.tmp.path());
        r.route->setUsageReadTimeoutMs(60000);
        QLockFile other(r.tmp.filePath("midigenesis-claude-usage.lock"));
        QVERIFY(other.tryLock(1000));
        std::atomic<bool> stop{false};
        QElapsedTimer t;
        std::thread person([&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(600));
            t.start();
            stop = true;
        });
        auto u = r.route->readUsage(std::nullopt, &stop);
        person.join();
        QVERIFY2(t.elapsed() < 5000, qPrintable(QString::number(t.elapsed())));
        QVERIFY(!u.ok());
        QCOMPARE(QString::fromStdString(u.error().code), QString("cli.usage.read_stopped"));
        QCOMPARE(r.starts().size(), 0);
        QVERIFY(!QJsonDocument::fromJson(r.logLines().last().toUtf8()).object().contains("possible_send"));
    }

    // AC-5: an unknown reading is never 0%: a failure's log line carries no figure, and the result holds none.
    void unknownIsNeverZero() {
        Rig r;
        r.open("usage_malformed.txt");
        r.route->setUsageShareFolder(r.tmp.path());
        auto m = r.route->readUsage();
        QVERIFY(!m.ok());
        const QJsonObject line = QJsonDocument::fromJson(r.logLines().last().toUtf8()).object();
        QVERIFY(!line.contains("weekly_percent") && !line.value("ok").toBool(true));
        QFile f(r.tmp.filePath(kOwnState));
        if (f.open(QIODevice::ReadOnly)) QVERIFY(!f.readAll().contains("weekly_percent"));
    }
};

MG_QTEST_GUILESS_MAIN(test_claude_cli_usage_reader, TestClaudeCliUsageReader)
#include "test_claude_cli_usage_reader.moc"
