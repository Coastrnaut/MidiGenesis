// MG-3665 T008: "ask for N songs" in the studio, offscreen. The Claude Code rows start the fake claude only (never the
// real program); the shell rows use the scripted mock route. Synthetic data only; nothing reaches a model.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QThread>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <vector>

#include "ai_new_song_window.h"
#include "ai_verb_transport.h"
#include "factory_ask_view.h"
#include "mainwindow.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/factory_cli_route.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
namespace fac = mg::ai::factory;
namespace fs = std::filesystem;

namespace {
constexpr const char* kFakeVersion = "0.0.0-fake (Claude Code)";

std::int64_t nowS() { return QDateTime::currentSecsSinceEpoch(); }

// The first attempt record of a run (shown when a row fails).
QString firstRecord(const QString& run) {
    QDir cells(run + "/cells");
    for (const QString& c : cells.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
        QFile f(cells.filePath(c) + "/attempt-1/record.json");
        if (f.open(QIODevice::ReadOnly)) return QString::fromUtf8(f.readAll()).left(1500);
    }
    return QStringLiteral("(no record)");
}

// A file's bytes as UTF-8 text ("" when it cannot be read).
std::string readAll(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll().toStdString() : std::string();
}

int attemptCount(const QString& run) {
    int n = 0;
    QDir cells(run + "/cells");
    for (const QString& c : cells.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
        n += static_cast<int>(QDir(cells.filePath(c)).entryList({QStringLiteral("attempt-*")}, QDir::Dirs).size());
    return n;
}

// MG-4462: the songs that were started (a saved stream); a song refused at the stored-hold look gets an attempt with state
// refused and no stream, so it is never counted here.
int startedCount(const QString& run) {
    int n = 0;
    QDir cells(run + "/cells");
    for (const QString& c : cells.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
        for (const QString& a : QDir(cells.filePath(c)).entryList({QStringLiteral("attempt-*")}, QDir::Dirs))
            n += QFile::exists(cells.filePath(c) + "/" + a + "/stream.jsonl") ? 1 : 0;
    return n;
}

// The fake Claude Code route; `weekly` is the planted weekly usage percent of every reading.
// `stream`: a file with the fake program's answer in several replies, for an arm that allows them (MG-3912).
// `offline`: the studio's Offline check (MG-4227); empty: no check.
FactoryAskView::Env fakeEnv(const QString& runs, double weekly = 10.0, bool fiveHourReported = true, const std::string& stream = {},
                            std::function<bool()> offline = {}) {
    FactoryAskView::Env env;
    env.runsFolder = runs;
    env.arm = [several = !stream.empty()]() -> Result<fac::Arm> {
        Json j(JsonObject{{"schema", Json(fac::kArmSchema)}, {"route", Json("cli")}, {"model", Json("claude-opus-5-5")},
                          {"cli_version", Json(kFakeVersion)}});
        if (several) j["allow_continuation"] = Json(true);
        return fac::parseArm(j, std::filesystem::path());
    };
    env.resolve = [stream, offline](const fac::Arm& arm, const std::filesystem::path&) -> Result<std::unique_ptr<fac::Route>> {
        if (auto off = qt::offlineRefusal(offline)) return Result<std::unique_ptr<fac::Route>>::fail(off->code, off->message);  // as the studio's
        qt::FactoryCliRouteFacts f;
        f.offline = offline;
        f.program.program = QStringLiteral(MG_FAKE_CLAUDE);
        f.program.prefixArgs = {QStringLiteral(MG_FAKE_CLAUDE_PROGRAM)};
        f.program.fake = true;
        f.program.cliVersion = kFakeVersion;
        // The send guard refuses to start while an API-key variable is set; the developer's shell may carry one.
        f.program.environmentSource = [] {
            mg::ai::EnvMap env;
            const QProcessEnvironment sys = QProcessEnvironment::systemEnvironment();
            for (const QString& k : sys.keys())
                if (!k.startsWith(QLatin1String("ANTHROPIC_")) && !k.startsWith(QLatin1String("CLAUDE_CODE_")) &&
                    k != QLatin1String("AWS_BEARER_TOKEN_BEDROCK"))
                    env[k.toStdString()] = sys.value(k).toStdString();
            return env;
        };
        f.program.extraEnv["FAKE_CLAUDE_FIXTURE"] = stream.empty() ? std::string(MG_CLAUDE_CLI_FIXTURES) + "/factory_one_reply.jsonl" : stream;
        f.allowContinuation = arm.allowContinuation;
        f.model = arm.model;
        f.maxTokens = arm.maxTokens;
        f.timeoutMs = 60000;
        return Result<std::unique_ptr<fac::Route>>(qt::makeFactoryCliRoute(std::move(f)));
    };
    // A clock that moves one second every fourth look (MG-4672: the runner looks more often, and twelve songs must not make its lock look
    // old while the real heartbeat has had no time to come) and one second at each reading, so each planted reading is newer than the send before it (a reading is
    // never valid at or before the last send start, and the runner counts whole seconds).
    auto tick = std::make_shared<std::atomic<std::int64_t>>(nowS() * 4);
    env.clock = [tick] { return tick->fetch_add(1) / 4; };
    env.usage = [weekly, tick, fiveHourReported]() -> std::optional<mg::ai::UsageReading> {
        mg::ai::UsageReading r;
        r.fiveHourPercent = fiveHourReported ? 5 : 0;  // MG-3770: a weekly-only reading has no five-hour figure
        r.fiveHourReported = fiveHourReported;
        r.weeklyPercent = weekly;
        r.readAt = (tick->fetch_add(4) + 4) / 4;
        r.source = "planted";
        return r;
    };
    env.author = QStringLiteral("tester");
    return env;
}

mg::ai::BatchRequest ask(const char* sentence) {
    auto r = mg::ai::parseBatchRequest(sentence);
    if (!r.ok() || !r.value()) qFatal("not a batch: %s", sentence);
    return *r.value();
}

std::string fixtureText(const std::string& rel) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/" + rel, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}

class CountingStub : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("stub"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest&) override {
        ++sends;
        return {};
    }
    void cancel() override {}
    std::atomic<int> sends{0};
};
}  // namespace

class TestFactoryAsk : public QObject {
    Q_OBJECT
private slots:
    void planPilotRelease();
    void threeSongsNoRelease();
    void weeklyStopSendsNothing();
    void weekly99Sends();
    void extraUsageInReplyStopsTheBatch_data();
    void extraUsageInReplyStopsTheBatch();
    void storedHoldRefusesBeforeTheStart();
    void weeklyOnlyReadingNotReported();
    void fullReadingAnswersTheCheck();
    void closeBeforeApproveSendsNothing();
    void shellRoutesBatchAndOpensSong();
    void liveCellReadsSending();
    void acceptedJoinOpens();
    void offlinePausesResumeGoesOn();
    void approvalNamesThisProgram();
    void anotherOrEmptyProgramSumIsStale();
};

// "make 12 funk songs ..." -> plan 12 / pilot 4 with 0 sends; Approve -> 4 sends, waiting; nothing -> 0 more;
// Release -> the other 8.
void TestFactoryAsk::planPilotRelease() {
    QTemporaryDir d;
    FactoryAskView v(fakeEnv(d.filePath("runs")));
    QVERIFY(v.plan(ask("make 12 funk songs with a long intro")));
    QVERIFY(v.planText().contains("Songs: 12 (funk)"));
    QVERIFY(v.planText().contains("Pilot: 4 songs first; the other 8 wait for Release"));
    QVERIFY(v.planText().contains("Guard: pauses at"));
    // MG-4397: before the approval the person reads what starting again, a rerun and a new plan send and cost.
    const QString again = QStringLiteral(
        "If you start this batch again, only songs that were not tried yet are sent; a finished, held, refused, "
        "failed or uncertain song is not sent again by itself. If you rerun a song, or make the batch again as a "
        "new plan, songs are sent again and cost again; an uncertain song may already have cost once. This "
        "approval covers reruns as long as it holds; a new plan needs its own.");
    QCOMPARE(v.planText().split(QLatin1Char('\n')).count(again), 1);
    QVERIFY2(!v.planText().contains("nothing is resent"), qPrintable(v.planText()));
    QVERIFY(!v.approveButton()->isDefault() && !v.approveButton()->autoDefault());
    QVERIFY(!v.approveButton()->accessibleName().isEmpty() && !v.releaseButton()->accessibleName().isEmpty());
    QCOMPARE(attemptCount(v.runDir()), 0);
    // MG-4574 plan version (lead, decision 449): the Ask view plans its own new pool as a version-2 plan, whose hash covers
    // the command lines
    const std::string pinText = readAll(v.runDir() + "/run.json");
    QVERIFY2(pinText.find("\"plan_version\": 2") != std::string::npos || pinText.find("\"plan_version\":2") != std::string::npos, pinText.c_str());
    QVERIFY(!QFile::exists(v.runDir() + "/consent.json"));
    QFile cells(v.runDir() + "/cells.json");
    QVERIFY(cells.open(QIODevice::ReadOnly));
    QCOMPARE(QString::fromUtf8(cells.readAll()).count("The person also said: with a long intro"), 12);
    QCOMPARE(v.songList()->count(), 12);

    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() == "waiting_for_release", qPrintable(v.statusText()));
    int replied = 0;  // FR-006: the list shows each pilot song's outcome
    for (int i = 0; i < v.songList()->count(); ++i) replied += v.songList()->item(i)->text().contains("replied") ? 1 : 0;
    QCOMPARE(replied, 4);
    QCOMPARE(v.sendsTotal(), 4);
    QCOMPARE(attemptCount(v.runDir()), 4);
    QVERIFY(v.releaseButton()->isEnabled());
    QVERIFY(!v.approve());  // one approval
    QCOMPARE(attemptCount(v.runDir()), 4);
    QVERIFY(QFile::exists(v.runDir() + "/usage.json"));  // the reading before the sends, kept with the run

    QVERIFY(v.release());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() == "done", qPrintable(v.statusText() + "\n" + firstRecord(v.runDir())));
    QCOMPARE(v.sendsTotal(), 12);
    QCOMPARE(attemptCount(v.runDir()), 12);
}

// MG-4369 FR-013: the Ask view's approval names this program's sum (it named none, so a run approved here and resumed by another
// program was not caught). Plant: the old call without the sum.
void TestFactoryAsk::approvalNamesThisProgram() {
    QTemporaryDir d;
    FactoryAskView v(fakeEnv(d.filePath("runs")));
    QVERIFY(v.plan(ask("make 3 funk songs")));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    const Json c = Json::parse(readAll(v.runDir() + "/consent.json")).value();
    const std::string sum = c["binary_sha256"].asString();
    QVERIFY2(sum.size() == 64 && sum.find_first_not_of("0123456789abcdef") == std::string::npos, sum.c_str());
    QVERIFY2(v.runState() == "done", qPrintable(v.statusText() + "\n" + firstRecord(v.runDir())));
}

// MG-4369 FR-013: a consent that names another program, or no sum at all, no longer covers the rest of the batch: Release
// stops with consent.stale "binary" and sends nothing more; an empty sum is never a match.
void TestFactoryAsk::anotherOrEmptyProgramSumIsStale() {
    for (const char* planted : {"0000000000000000000000000000000000000000000000000000000000000000", ""}) {
        QTemporaryDir d;
        FactoryAskView v(fakeEnv(d.filePath("runs")));
        QVERIFY(v.plan(ask("make 12 funk songs")));
        QVERIFY(v.approve());
        QVERIFY(v.waitIdle(120000));
        QVERIFY2(v.runState() == "waiting_for_release", qPrintable(v.statusText()));
        const int sent = v.sendsTotal();
        Json c = Json::parse(readAll(v.runDir() + "/consent.json")).value();
        c["binary_sha256"] = Json(std::string(planted));  // as if another program, or one whose sum could not be read, approved it
        QFile f(v.runDir() + "/consent.json");
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(QByteArray::fromStdString(c.dump()));
        f.close();
        QVERIFY(v.release());
        QVERIFY(v.waitIdle(120000));
        QCOMPARE(v.runCode(), QStringLiteral("consent.stale"));
        QVERIFY2(v.statusText().contains("binary"), qPrintable(v.statusText()));
        QCOMPARE(v.sendsTotal(), sent);
    }
}

// MG-4227: Offline chosen after the plan was approved, or while the batch runs, pauses the batch: no song is marked
// failed, Resume stays pressable, and only the person's Resume goes on once networking is on again.
void TestFactoryAsk::offlinePausesResumeGoesOn() {
    QTemporaryDir d;
    auto off = std::make_shared<std::atomic<bool>>(false);
    FactoryAskView::Env env = fakeEnv(d.filePath("runs"), 10.0, true, {}, [off] { return off->load(); });
    // Offline is chosen between the route's making and the first send (the usage reading is what comes between them).
    auto first = std::make_shared<std::atomic<bool>>(true);
    env.usage = [read = env.usage, off, first]() -> std::optional<mg::ai::UsageReading> {
        if (first->exchange(false)) *off = true;
        if (*off) return std::nullopt;  // as the studio's reader: refused while Offline
        return read();
    };
    FactoryAskView v(env);
    QVERIFY(v.plan(ask("make 3 funk songs")));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() == "paused", qPrintable(v.statusText()));
    QCOMPARE(v.runCode(), QStringLiteral("net.offline"));
    QCOMPARE(attemptCount(v.runDir()), 0);  // no song was touched
    // Resume while still Offline: refused by name, and still paused.
    QVERIFY(v.resume());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() == "paused", qPrintable(v.statusText()));
    QCOMPARE(v.runCode(), QStringLiteral("net.offline"));
    QCOMPARE(attemptCount(v.runDir()), 0);
    *off = false;
    QTest::qWait(1000);
    QCOMPARE(attemptCount(v.runDir()), 0);  // nothing goes on by itself
    QVERIFY(v.resume());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() == "done", qPrintable(v.statusText() + "\n" + firstRecord(v.runDir())));
    QCOMPARE(v.sendsTotal(), 3);
}

void TestFactoryAsk::threeSongsNoRelease() {
    QTemporaryDir d;
    FactoryAskView v(fakeEnv(d.filePath("runs")));
    QVERIFY(v.plan(ask("make 3 funk songs")));
    QVERIFY(v.planText().contains("Pilot: all 3 songs (no Release step)"));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() == "done", qPrintable(v.statusText() + "\n" + firstRecord(v.runDir())));
    QCOMPARE(v.sendsTotal(), 3);
    QVERIFY(!v.releaseButton()->isEnabled());
    // MG-3770 AC-2: a reading with a session figure is written as before (no five_hour_reported field).
    const Json u = Json::parse(readAll(v.runDir() + "/usage.json")).value();
    QCOMPARE(u["five_hour_percent"].asDouble(-1), 5.0);
    QVERIFY(!u.contains("five_hour_reported"));
}

// MG-3770 AC-1: a weekly-only reading is kept as five-hour not reported, never as 0%.
// MG-4462 (lead decision under decision 449): the Ask view sends through Claude Code, so each song asks the login's stored
// usage hold right before its start, after the usage reading. A note of extra usage written just after the reading before
// song 1 refuses song 1 (state refused, no stream, nothing started) and stops the batch with cli.usage.extra_usage.
void TestFactoryAsk::storedHoldRefusesBeforeTheStart() {
    QTemporaryDir d;
    QVERIFY(QDir().mkpath(d.filePath("share")));
    auto route = std::make_shared<qt::CliStudioRoute>(d.filePath("settings/cli-route.json"), d.filePath("data"));
    QVERIFY(route->load().ok());
    QVERIFY(route->choose(true).ok());
    auto s = route->state().settings;
    s.model = "claude-opus-5-5";
    QVERIFY(route->setSettings(s).ok());
    qt::CliProgram p;
    p.program = QStringLiteral(MG_FAKE_CLAUDE);
    p.prefixArgs = {QStringLiteral(MG_FAKE_CLAUDE_PROGRAM)};
    p.fake = true;
    p.cliVersion = kFakeVersion;
    p.environmentSource = [] {
        mg::ai::EnvMap env;
        const QProcessEnvironment sys = QProcessEnvironment::systemEnvironment();
        for (const QString& k : sys.keys())
            if (!k.startsWith(QLatin1String("ANTHROPIC_")) && !k.startsWith(QLatin1String("CLAUDE_CODE_")) && k != QLatin1String("AWS_BEARER_TOKEN_BEDROCK"))
                env[k.toStdString()] = sys.value(k).toStdString();
        return env;
    };
    p.extraEnv = {{"FAKE_CLAUDE_MODE", std::string("replay")},
                  {"FAKE_CLAUDE_FIXTURE", MG_CLAUDE_CLI_FIXTURES "/factory_one_reply.jsonl"},
                  {"FAKE_CLAUDE_USAGE_FIXTURE", MG_CLAUDE_CLI_FIXTURES "/usage_ok.txt"}};
    route->setProgram(p);
    route->setUsageShareFolder(d.filePath("share"));
    FactoryAskView::Env env = FactoryAskView::cliEnv(route);
    env.runsFolder = d.filePath("runs");
    env.author = QStringLiteral("tester");
    std::atomic<int> notes{0};
    env.usage = [usage = env.usage, share = d.filePath("share"), &notes] {
        auto r = usage();  // the reading before the song is clean; the note comes right after it
        const QDir dir(share);
        for (const QString& f : dir.entryList({QStringLiteral("midigenesis-claude-usage-state-v4-*.json")}, QDir::Files)) {
            std::ofstream(dir.filePath(f + QStringLiteral(".extra-usage")).toStdString(), std::ios::binary)
                << std::to_string(nowS()) << " 0";
            ++notes;
        }
        return r;
    };
    FactoryAskView v(env);
    QVERIFY(v.plan(ask("make 3 funk songs")));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(notes > 0, "the reading wrote no state file beside which a note could go");
    QVERIFY2(v.runState() != "done", qPrintable(v.statusText()));
    QCOMPARE(v.runCode(), QStringLiteral("cli.usage.extra_usage"));
    const QString a1 = v.runDir() + "/cells/001/attempt-1";
    QVERIFY2(readAll(a1 + "/record.json").find("\"state\": \"refused\"") != std::string::npos, qPrintable(firstRecord(v.runDir())));
    for (const char* c : {"001", "002", "003"})  // several jobs may each be refused at their own look; none is started
        QVERIFY2(!QFile::exists(v.runDir() + "/cells/" + c + "/attempt-1/stream.jsonl"), c);
    QVERIFY(attemptCount(v.runDir()) >= 1);
}

void TestFactoryAsk::weeklyOnlyReadingNotReported() {
    QTemporaryDir d;
    FactoryAskView v(fakeEnv(d.filePath("runs"), 10.0, false));
    QVERIFY(v.plan(ask("make 3 funk songs")));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() == "done", qPrintable(v.statusText() + "\n" + firstRecord(v.runDir())));
    QCOMPARE(v.sendsTotal(), 3);
    const Json u = Json::parse(readAll(v.runDir() + "/usage.json")).value();
    QVERIFY(u["five_hour_percent"].isNull());
    QVERIFY(u["five_hour_reported"].isBool() && !u["five_hour_reported"].asBool(true));
    QCOMPARE(u["weekly_percent"].asDouble(), 10.0);
}

// MG-4573 (ruling 356): when the reading has only the weekly figure, the batch asks once more for the whole report, which must be from
// after its last song; the figures of that report are the ones that are kept.
void TestFactoryAsk::fullReadingAnswersTheCheck() {
    QTemporaryDir d;
    auto env = fakeEnv(d.filePath("runs"), 10.0, false);
    auto asked = std::make_shared<std::vector<std::int64_t>>();
    env.usageFull = [clock = env.clock, asked](std::int64_t notBefore) -> std::optional<mg::ai::UsageReading> {
        asked->push_back(notBefore);
        mg::ai::UsageReading r;
        r.fiveHourPercent = 7;
        r.fiveHourReported = true;
        r.weeklyPercent = 11;
        r.readAt = clock();
        r.source = "planted-full";
        return r;
    };
    FactoryAskView v(std::move(env));
    QVERIFY(v.plan(ask("make 3 funk songs")));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() == "done", qPrintable(v.statusText() + "\n" + firstRecord(v.runDir())));
    QCOMPARE(v.sendsTotal(), 3);
    QVERIFY(asked->size() >= 3);  // before every song
    QVERIFY(asked->back() > asked->front());  // not from before the last song's end
    const Json u = Json::parse(readAll(v.runDir() + "/usage.json")).value();
    QCOMPARE(u["five_hour_percent"].asDouble(), 7.0);
    QCOMPARE(u["weekly_percent"].asDouble(), 11.0);
}

// A planted weekly reading of 100% stops the run before any send (the MG-3662 guard holds in the batch; MG-3907 moved the
// stop from 79% to 100%).
void TestFactoryAsk::weeklyStopSendsNothing() {
    QTemporaryDir d;
    FactoryAskView v(fakeEnv(d.filePath("runs"), 100.0));
    QVERIFY(v.plan(ask("make 6 funk songs")));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() != "done" && v.runState() != "waiting_for_release", qPrintable(v.statusText()));
    QCOMPARE(v.runCode(), QStringLiteral("cli.usage.weekly_stop"));
    QCOMPARE(v.sendsTotal(), 0);
    QCOMPARE(attemptCount(v.runDir()), 0);
}

// MG-3929 FR-014 (lead, 2026-12-22): in the studio's batch every song's reply goes to the login's shared reading, as
// the command line's --auto-usage does; extra usage reported there holds the batch before its next song. The readings
// come from a real route on the planted stand-in with a named share folder. (Before: the view never passed the reply
// on, and the batch went on sending.)
void TestFactoryAsk::extraUsageInReplyStopsTheBatch_data() {
    QTest::addColumn<int>("startDelayMs");
    QTest::addColumn<int>("replyHoldMs");
    // The stand-in holds every song reply (FAKE_CLAUDE_MODE slow:3000, 3 s before each of its 5 lines, about 15 s a song)
    // so all 4 pilot songs have started before the first reply is in, also on a slow machine: exactly 4, then
    // waiting_for_release, and Release starts nothing. (FAKE_CLAUDE_HOLD_MS holds only the --hold-file seam, not replies.)
    QTest::newRow("quick starts: the pilot goes, Release starts nothing") << 0 << 3000;
    // Usage is looked at before every song, one song at a time: slow starts let the first reply in before the pilot is out.
    QTest::newRow("slow starts: the batch stops within the pilot") << 1500 << 0;
}

void TestFactoryAsk::extraUsageInReplyStopsTheBatch() {
    QFETCH(int, startDelayMs);
    QFETCH(int, replyHoldMs);
    QTemporaryDir d;
    QVERIFY(QDir().mkpath(d.filePath("share")));
    const QString stream = d.filePath("overage.jsonl");
    {
        std::string reply = readAll(QStringLiteral(MG_CLAUDE_CLI_FIXTURES "/factory_one_reply.jsonl"));
        const std::size_t first = reply.find('\n') + 1;
        // 20 s ahead of the clock: newer than the reading before song 1, within the 60 s a reading may be ahead
        const std::string at = QDateTime::currentDateTimeUtc().addSecs(20).toString(Qt::ISODate).toStdString();
        reply.insert(first, "{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"allowed\",\"rateLimitType\":\"seven_day\","
                            "\"isUsingOverage\":true,\"unifiedWindows\":{\"seven_day\":{\"utilization\":0.20,\"status\":\"allowed\"}}},"
                            "\"written_at\":\"" + at + "\"}\n");
        std::ofstream(stream.toStdString(), std::ios::binary) << reply;
    }
    // The studio's own route on the planted stand-in: song replies from the stream, /usage from the planted report.
    auto route = std::make_shared<qt::CliStudioRoute>(d.filePath("settings/cli-route.json"), d.filePath("data"));
    QVERIFY(route->load().ok());
    QVERIFY(route->choose(true).ok());
    auto s = route->state().settings;
    s.model = "claude-opus-5-5";
    QVERIFY(route->setSettings(s).ok());
    qt::CliProgram p;
    p.program = QStringLiteral(MG_FAKE_CLAUDE);
    p.prefixArgs = {QStringLiteral(MG_FAKE_CLAUDE_PROGRAM)};
    p.fake = true;
    p.cliVersion = kFakeVersion;
    p.environmentSource = [] {
        mg::ai::EnvMap env;
        const QProcessEnvironment sys = QProcessEnvironment::systemEnvironment();
        for (const QString& k : sys.keys())
            if (!k.startsWith(QLatin1String("ANTHROPIC_")) && !k.startsWith(QLatin1String("CLAUDE_CODE_")) && k != QLatin1String("AWS_BEARER_TOKEN_BEDROCK"))
                env[k.toStdString()] = sys.value(k).toStdString();
        return env;
    };
    p.extraEnv = {{"FAKE_CLAUDE_MODE", replyHoldMs > 0 ? "slow:" + std::to_string(replyHoldMs) : std::string("replay")},
                  {"FAKE_CLAUDE_FIXTURE", stream.toStdString()},
                  {"FAKE_CLAUDE_USAGE_FIXTURE", MG_CLAUDE_CLI_FIXTURES "/usage_ok.txt"}};
    route->setProgram(p);
    route->setUsageShareFolder(d.filePath("share"));
    // The real wiring of the studio's batch, as envFor builds it for Claude Code.
    FactoryAskView::Env env = FactoryAskView::cliEnv(route);
    env.runsFolder = d.filePath("runs");
    env.author = QStringLiteral("tester");
    if (replyHoldMs > 0)  // MG-5323: this row needs the whole pilot at once, so its songs have a planned use
        env.arm = [arm = env.arm]() -> Result<fac::Arm> {
            auto a = arm();
            if (!a.ok()) return a;
            Json j = a.value().json;
            j["usage_points_per_song"] = Json(0.1);
            return fac::parseArm(j, std::filesystem::path());
        };
    if (startDelayMs > 0)
        env.usage = [usage = env.usage, startDelayMs] {
            QThread::msleep(static_cast<unsigned long>(startDelayMs));
            return usage();
        };
    FactoryAskView v(env);
    // With a planned use the batch sends up to 8 songs at once (RunOptions::jobs), so usually the 4 pilot songs all start before the first
    // reply is in, and Release then starts nothing. On a busy machine the first reply can be in before the last pilot song
    // starts; that song is then held and the batch has stopped by itself. Both orders are right; a song sent after the
    // stop, or more than the pilot's 4, never is.
    QVERIFY(v.plan(ask("make 12 funk songs")));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    const int pilotSends = startedCount(v.runDir());  // MG-4462: a song refused at the hold look is not started
    if (startDelayMs > 0) QVERIFY2(pilotSends < 4, qPrintable(v.statusText()));  // this row must show the early stop
    if (replyHoldMs > 0) {  // this row must show the whole pilot and the hold for Release
        QCOMPARE(pilotSends, 4);
        QVERIFY2(v.runState() == "waiting_for_release", qPrintable(v.statusText()));
    }
    QVERIFY2(pilotSends >= 1 && pilotSends <= 4, qPrintable(QString::number(pilotSends) + "\n" + v.statusText()));
    qInfo("pilot songs sent: %d, then %s", pilotSends, qPrintable(v.runState()));  // the log names which order ran
    if (v.runState() == "waiting_for_release") {
        QCOMPARE(pilotSends, 4);
        QVERIFY(v.release());
        QVERIFY(v.waitIdle(120000));
    } else {
        QVERIFY2(pilotSends < 4, qPrintable(v.statusText()));
        QVERIFY(!v.release());  // a batch stopped by extra usage has nothing to release
    }
    QVERIFY2(v.runState() != "done" && v.runState() != "waiting_for_release", qPrintable(v.statusText()));
    QCOMPARE(v.runCode(), QStringLiteral("cli.usage.extra_usage"));
    QCOMPARE(startedCount(v.runDir()), pilotSends);  // Release starts nothing (a song refused at the hold look is not started)
}

// MG-3907: a planted weekly reading of 99% no longer stops the batch; every song is sent; the plan names the 100% stop.
void TestFactoryAsk::weekly99Sends() {
    QTemporaryDir d;
    FactoryAskView v(fakeEnv(d.filePath("runs"), 99.0));
    QVERIFY(v.plan(ask("make 3 funk songs")));
    QVERIFY2(v.planText().contains("stops at 100% of the week"), qPrintable(v.planText()));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() == "done", qPrintable(v.statusText() + "\n" + firstRecord(v.runDir())));
    QCOMPARE(v.sendsTotal(), 3);
}

void TestFactoryAsk::closeBeforeApproveSendsNothing() {
    QTemporaryDir d;
    QString run;
    {
        FactoryAskView v(fakeEnv(d.filePath("runs")));
        v.show();
        QVERIFY(v.plan(ask("make 12 funk songs")));
        run = v.runDir();
        v.findChild<QPushButton*>(QStringLiteral("factoryAskClose"))->click();
        QVERIFY(!v.isVisible());
    }
    QCOMPARE(attemptCount(run), 0);
    QVERIFY(!QFile::exists(run + "/consent.json"));
    QVERIFY(QFile::exists(run + "/run.json"));  // the plan stays, unsent
}

// The simple page: a batch sentence with an AI chosen opens the view (the verb backend sends nothing); any other
// sentence keeps MG-3660's new-song window. A delivered song opens as a new song.
void TestFactoryAsk::shellRoutesBatchAndOpensSong() {
    QTemporaryDir d, songs;
    QFile mock(d.filePath("mock.json"));
    QVERIFY(mock.open(QIODevice::WriteOnly));
    mock.write(Json(JsonObject{{"schema", Json("mg.factory.mock/1")}, {"default", Json(JsonObject{{"text", Json(fixtureText("replies/create_valid.txt"))}})}})
                   .dump()
                   .c_str());
    mock.close();
    const QString runs = d.filePath("runs"), base = d.path();
    FactoryAskView::setEnvSource([runs, base](QWidget*) -> std::optional<FactoryAskView::Env> {
        FactoryAskView::Env env;
        env.runsFolder = runs;
        env.arm = [base]() -> Result<fac::Arm> {
            Json j(JsonObject{{"schema", Json(fac::kArmSchema)}, {"route", Json("mock")}, {"model", Json("mock")}, {"mock", Json("mock.json")}});
            return fac::parseArm(j, pathFromUtf8(base.toStdString()));
        };
        env.resolve = [](const fac::Arm& arm, const std::filesystem::path&) { return fac::makeMockRoute(arm); };
        return env;
    });
    MainWindow w(opts(d));
    w.studioShell()->setNewSongFolder(songs.path());
    auto stub = std::make_shared<CountingStub>();
    VerbRoute route;
    route.chosen = [] { return true; };
    route.transport = [stub] { return std::static_pointer_cast<VerbTransport>(stub); };
    setVerbRoute("api", route);
    SimpleComposePage* p = w.studioShell()->composePage();
    p->promptEdit()->setPlainText(QStringLiteral("make 5 funk songs"));
    QVERIFY(p->create());
    FactoryAskView* v = w.studioShell()->factoryAskView();
    QVERIFY(v && v->isVisible());
    QVERIFY(v->planText().contains("Songs: 5 (funk)"));
    QVERIFY(!w.studioShell()->newSongWindow());
    QCOMPARE(stub->sends.load(), 0);
    QVERIFY(v->approve());
    QVERIFY(v->waitIdle(60000));
    QVERIFY2(v->runState() == "waiting_for_release", qPrintable(v->statusText()));
    QVERIFY2(v->openDelivered(1), qPrintable(v->statusText()));
    QTRY_VERIFY(w.document()->workspaceService() != nullptr);
    QCOMPARE(QDir(songs.path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(), 1);
    // A sentence that is not a batch keeps MG-3660's routing (here a song is open: the AI verbs panel).
    p->promptEdit()->setPlainText(QStringLiteral("a funk song at 104 BPM"));
    (void)p->create();
    QCOMPARE(w.studioShell()->factoryAskView(), v);
    QCOMPARE(stub->sends.load(), 0);
    clearVerbRoute("api");
    FactoryAskView::setEnvSource({});
}

// MG-3912 T020: a song in two replies whose cut lies inside a number is held and does not open; after a person accepted the join it
// opens whole, with a message that names the person. A song whose join nobody accepted stays shut.
void TestFactoryAsk::acceptedJoinOpens() {
    QTemporaryDir d;
    const std::string song = fixtureText("replies/create_valid.txt");
    const std::size_t cut = song.find("TEMPO 140") + 7;  // between 1 and 40
    QVERIFY(cut > 7 && cut < song.size());
    std::ifstream two(std::string(MG_CLAUDE_CLI_FIXTURES) + "/factory_continued_in_line.jsonl", std::ios::binary);
    std::string stream;
    int replies = 0;
    for (std::string line; std::getline(two, line);) {
        auto j = Json::parse(line);
        if (!j.ok()) continue;
        Json o = j.value();
        if (o["type"].asString() == "assistant") {
            const std::string text = replies++ == 0 ? song.substr(0, cut) : song.substr(cut);
            o["message"]["content"] = Json(JsonArray{Json(JsonObject{{"type", Json("text")}, {"text", Json(text)}})});
        }
        if (o["type"].asString() == "result") o["result"] = Json(song.substr(cut));
        stream += o.dump() + "\n";
    }
    QCOMPARE(replies, 2);
    const QString file = d.filePath("two.jsonl");
    std::ofstream(pathFromUtf8(file.toStdString()), std::ios::binary) << stream;

    auto env = fakeEnv(d.filePath("runs"), 10.0, true, file.toStdString());
    std::vector<std::string> opened;
    env.openSong = [&](const QString&, const std::string& chart, chart::Dialect, const mg::ai::factory::Arm&) {
        opened.push_back(chart);
        return QString();
    };
    FactoryAskView v(std::move(env));
    QVERIFY(v.plan(ask("make 3 funk songs")));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    const auto run = pathFromUtf8(v.runDir().toStdString());
    const auto states = fac::cellStates(run);
    QVERIFY(states.ok());
    QVERIFY2(states.value()[0].state == "held" && states.value()[0].code == "factory.seam_unresolved", qPrintable(firstRecord(v.runDir())));
    QVERIFY(!v.openDelivered(1));
    QVERIFY(opened.empty());

    const auto offer = fac::offerJoin(run, 1);
    QVERIFY2(offer.ok(), offer.ok() ? "" : offer.error().message.c_str());
    QCOMPARE(offer.value().text, song);
    QVERIFY(fac::acceptJoin(run, 1, offer.value().sha256, "Person", nowS()).ok());
    QVERIFY2(v.openDelivered(1), qPrintable(v.statusText()));
    QCOMPARE(static_cast<int>(opened.size()), 1);
    QVERIFY(opened[0].find("TEMPO 140") != std::string::npos && opened[0].find("SECTION \"Bridge\"") != std::string::npos);
    QVERIFY2(v.statusText().contains("Warning: joined at line 4 of joined.txt, accepted by Person"), qPrintable(v.statusText()));
    QVERIFY(!v.openDelivered(2));  // nobody accepted this one
    QCOMPARE(static_cast<int>(opened.size()), 1);
}

MG_QTEST_MAIN(test_factory_ask, TestFactoryAsk)
// MG-3914 US2 scenario 3: while a live runner holds the run's lock, a song whose last attempt is still sending reads
// "sending" in the song list, not "uncertain"; once the lock is released it reads "uncertain". Nothing is sent here.
void TestFactoryAsk::liveCellReadsSending() {
    QTemporaryDir d;
    FactoryAskView v(fakeEnv(d.filePath("runs")));
    QVERIFY(v.plan(ask("make 3 funk songs")));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(120000));
    QVERIFY2(v.runState() == "done", qPrintable(v.statusText() + "\n" + firstRecord(v.runDir())));
    const int sends = v.sendsTotal();
    const fs::path run = pathFromUtf8(v.runDir().toStdString());
    const fs::path next = fac::attemptFolder(run, 1, 2);
    fs::create_directories(next);
    std::ofstream(next / "record.json") << R"({"state":"sending"})";
    auto line = [&] {
        for (int i = 0; i < v.songList()->count(); ++i)
            if (v.songList()->item(i)->data(Qt::UserRole).toInt() == 1) return v.songList()->item(i)->text();
        return QString();
    };
    std::string owner;
    QVERIFY(fac::takeRunnerLock(run, static_cast<std::int64_t>(std::time(nullptr)), {}, &owner).ok());
    v.refreshSongList();
    QVERIFY2(line().contains("sending") && !line().contains("uncertain"), qPrintable(line()));
    fac::releaseRunnerLock(run, owner);
    v.refreshSongList();
    QVERIFY2(line().contains("uncertain"), qPrintable(line()));
    QCOMPARE(v.sendsTotal(), sends);  // nothing sent
}

#include "test_factory_ask.moc"
