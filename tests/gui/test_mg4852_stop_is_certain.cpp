// MG-4852: Stop, Pause and Resume of both factory windows are certain, whatever the disk does. A stand-in route counts the songs
// that were started and holds each one until the test lets it end. Synthetic songs in a scratch folder; no provider, no network.
#include "mg_test_main.h"

#include <QJsonObject>
#include <QJsonDocument>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>

#include "ai_verb_transport.h"
#include "factory_ask_view.h"
#include "factory_panel.h"
#include "factory_run_page.h"
#include "mainwindow.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
namespace fac = mg::ai::factory;
namespace fs = std::filesystem;

namespace {

// Lets songs end, or holds them. A held song goes on by itself after 20 s, so a broken Stop fails the test and never hangs it.
struct Valve {
    std::mutex m;
    std::condition_variable cv;
    bool open = true;
    std::atomic<int> started{0};
    fs::path log;  // one line for each song that was started, for a studio that is killed
    void count() {
        std::lock_guard<std::mutex> lock(m);
        ++started;
        if (!log.empty()) std::ofstream(log, std::ios::binary | std::ios::app) << "started\n";
    }
    void set(bool on) {
        { std::lock_guard<std::mutex> lock(m); open = on; }
        cv.notify_all();
    }
    void pass() {
        std::unique_lock<std::mutex> lock(m);
        cv.wait_for(lock, std::chrono::seconds(20), [this] { return open; });
    }
};
using ValvePtr = std::shared_ptr<Valve>;

class ValveSender : public fac::RouteSender {
public:
    ValveSender(std::unique_ptr<fac::RouteSender> inner, ValvePtr valve) : inner_(std::move(inner)), valve_(std::move(valve)) {}
    fac::SendOutcome send(const ai::StructuredRequest& req, const fs::path& dir) override {
        valve_->count();
        valve_->pass();
        return inner_->send(req, dir);
    }

private:
    std::unique_ptr<fac::RouteSender> inner_;
    ValvePtr valve_;
};

class ValveRoute : public fac::Route {
public:
    ValveRoute(std::unique_ptr<fac::Route> inner, ValvePtr valve, bool guarded) : inner_(std::move(inner)), valve_(std::move(valve)), guarded_(guarded) {}
    std::string name() const override { return inner_->name(); }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return guarded_; }
    Json identity() const override { return inner_->identity(); }
    std::unique_ptr<fac::RouteSender> makeSender() override { return std::make_unique<ValveSender>(inner_->makeSender(), valve_); }

private:
    std::unique_ptr<fac::Route> inner_;
    ValvePtr valve_;
    bool guarded_;
};

fac::RouteResolver resolver(ValvePtr valve, bool guarded = false) {
    return [valve, guarded](const fac::Arm& arm, const fs::path&) -> Result<std::unique_ptr<fac::Route>> {
        auto inner = fac::makeMockRoute(arm);
        if (!inner.ok()) return inner;
        return Result<std::unique_ptr<fac::Route>>(std::make_unique<ValveRoute>(std::move(inner.value()), valve, guarded));
    };
}

void put(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}

QByteArray bytes(const fs::path& p) {
    QFile f(QString::fromStdString(pathToUtf8(p)));
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

// `planned`: with a planned use per song, so that a route that reads the usage makes songs side by side from the start (MG-5323).
void mockFiles(const fs::path& dir, bool planned = false) {
    put(dir / "mock.json", "{\"schema\":\"mg.factory.mock/1\",\"default\":{\"text\":\"SONG \\\"x\\\"\\nEND OF SONG\\n\"}}");
    put(dir / "arm.json", std::string(R"({"schema":"mg.factory.arm/1","route":"mock","model":"mock","mock":"mock.json")") +
                              (planned ? R"(,"usage_points_per_song":0.1})" : "}"));
}

constexpr const char* kRefused = "planted: the folder refuses the file";

// A run folder that refuses every STOP and PAUSE file; taking one away works.
Status refuses(const fs::path& run, const std::string& name, bool on) {
    if (on) return Status::fail("factory.mark_not_written", kRefused);
    return fac::setFlag(run, name, false);
}

FactoryAskView::Env askEnv(const fs::path& root, ValvePtr valve, FactoryRunHold::FlagFile flagFile = {}, bool guarded = false) {
    mockFiles(root, guarded);
    FactoryAskView::Env env;
    env.runsFolder = QString::fromStdString(pathToUtf8(root / "runs"));
    env.arm = [root] { return fac::readArm(root / "arm.json"); };
    env.resolve = resolver(std::move(valve), guarded);
    env.flagFile = std::move(flagFile);
    env.author = QStringLiteral("tester");
    return env;
}

ai::BatchRequest ask(const char* sentence) {
    auto r = ai::parseBatchRequest(sentence);
    if (!r.ok() || !r.value()) qFatal("not a batch: %s", sentence);
    return *r.value();
}

fs::path folder(const FactoryAskView& v) { return pathFromUtf8(v.runDir().toStdString()); }

// Every song of the folder that was started has one attempt, and none is left mid-send.
void oneAttemptEach(const fs::path& run, int songs) {
    auto cells = fac::cellStates(run);
    QVERIFY(cells.ok());
    int tried = 0;
    for (const auto& c : cells.value()) {
        QVERIFY2(c.attempt <= 1, qPrintable(QStringLiteral("song %1 was sent %2 times").arg(c.number).arg(c.attempt)));
        QVERIFY(c.state != "sending" && c.state != "uncertain");
        tried += c.attempt;
    }
    QCOMPARE(tried, songs);
}

// The pilot of 24 songs is done and eight of the other twenty are going, held by the valve.
void eightGoing(FactoryAskView& v, Valve& valve) {
    QVERIFY(v.plan(ask("make 24 funk songs")));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(60000));
    QVERIFY2(v.runState() == "waiting_for_release", qPrintable(v.statusText()));
    QCOMPARE(valve.started.load(), 4);
    valve.set(false);
    QVERIFY(v.release());
    QTRY_COMPARE_WITH_TIMEOUT(valve.started.load(), 12, 15000);
}

std::optional<ai::UsageReading> freshReading() {
    ai::UsageReading r;
    r.fiveHourPercent = 5;
    r.fiveHourReported = true;
    r.weeklyPercent = 10;
    r.readAt = static_cast<std::int64_t>(std::time(nullptr));
    r.source = "planted";
    return r;
}

struct Page {
    fs::path root, run;
    std::unique_ptr<FactoryPanel> panel;
    FactoryRunPage* page = nullptr;
    QLabel* state = nullptr;
};

// The Run page with twelve songs, two at once.
Page runPage(const fs::path& root, ValvePtr valve) {
    mockFiles(root);
    std::string cells;
    for (int i = 1; i <= 12; ++i)
        cells += std::string(i > 1 ? "," : "") + R"({"number":)" + std::to_string(i) + R"(,"title":"Song )" + std::to_string(i) +
                 R"(","brief":"a made-up song number )" + std::to_string(i) + R"(","seed":)" + std::to_string(i) + "}";
    put(root / "cells.json", R"({"schema":"mg.factory.cells/1","cells":[)" + cells + "]}");
    Page p;
    p.root = root;
    p.run = root / "run";
    p.panel = std::make_unique<FactoryPanel>(nullptr, QString::fromStdString(pathToUtf8(root / "settings.ini")));
    p.page = new FactoryRunPage(resolver(std::move(valve)), p.panel.get());
    p.panel->setRunPage(p.page);
    p.panel->setRunDir(QString::fromStdString(pathToUtf8(p.run)));
    p.page->findChild<QLineEdit*>(QStringLiteral("factoryArmFile"))->setText(QString::fromStdString(pathToUtf8(root / "arm.json")));
    p.page->findChild<QLineEdit*>(QStringLiteral("factoryPoolFile"))->setText(QString::fromStdString(pathToUtf8(root / "cells.json")));
    p.page->findChild<QSpinBox*>(QStringLiteral("factoryJobs"))->setValue(2);
    p.state = p.page->findChild<QLabel*>(QStringLiteral("factoryRunState"));
    return p;
}

}  // namespace

class TestMg4852StopIsCertain : public QObject {
    Q_OBJECT
private slots:
    void stopHoldsWithoutTheMark();
    void pauseHoldsWithoutTheMark();
    void askedIsSaidAtOnce();
    void stopDuringTheUsageReading();
    void stopWhileNothingRuns();
    void stopAfterPause();
    void folderThatIsGoneIsNamed();
    void unexaminableMarkHolds();
    void resumeNamesTheMarkThatStays();
    void continueNamesTheMarkThatStays();
    void resumeCommandNamesTheMark();
    void endOfTheBatchWindowStops();
    void endOfTheRunPageStops();
    void runPageStopsItsOwnRun();
    void stopSurvivesAnotherFolder();
    void rerunAfterStopIsHeld();
    void rerunReadsTheUsage();
    void continueDuringARunIsTrue();
    void waitForTheLockIsSaid_data();
    void waitForTheLockIsSaid();
    void killedAfterStop();
    void childStopsThenWaits();  // only as the process that killedAfterStop starts
};

// MG-5245 FR-019: a batch that waits because its lock file can't be read says so in both windows, the line goes when the wait is over, and
// the reason of an end stays there.
void TestMg4852StopIsCertain::waitForTheLockIsSaid_data() {
    QTest::addColumn<bool>("askWindow");
    QTest::newRow("run page") << false;
    QTest::newRow("make songs window") << true;
}
void TestMg4852StopIsCertain::waitForTheLockIsSaid() {
    QFETCH(bool, askWindow);
    QTemporaryDir d;
    const fs::path root = pathFromUtf8(d.path().toStdString());
    auto valve = std::make_shared<Valve>();
    std::unique_ptr<FactoryAskView> v;
    Page p;
    fs::path run;
    if (askWindow) {
        v = std::make_unique<FactoryAskView>(askEnv(root, valve));
        eightGoing(*v, *valve);
        if (QTest::currentTestFailed()) return;
        run = folder(*v);
    } else {
        valve->set(false);
        p = runPage(root, valve);
        run = p.run;
        QVERIFY(p.page->start());
        QTRY_COMPARE_WITH_TIMEOUT(valve->started.load(), 2, 15000);
    }
    const int going = valve->started;
    const auto shown = [&] { return askWindow ? v->statusText() : p.state->text(); };
    const fs::path lock = run / "runner.lock";
    const std::string mine = bytes(lock).toStdString();
    put(lock, "{");  // a damaged lock file, on every system
    valve->set(true);
    const QString line = QStringLiteral("runner.lock is damaged and can't be read. No song starts until it can.");
    QTRY_VERIFY2_WITH_TIMEOUT(shown().contains(line), qPrintable(shown()), 20000);
    QCOMPARE(valve->started.load(), going);
    valve->set(false);
    put(lock, mine);
    QTRY_VERIFY2_WITH_TIMEOUT(!shown().contains(line) && valve->started > going, qPrintable(shown()), 20000);
    fs::remove(lock);
    valve->set(true);
    QTRY_VERIFY2_WITH_TIMEOUT(shown().contains(QStringLiteral("runner.lock is gone; no further song was started. Start the run again.")), qPrintable(shown()), 20000);
}

// US1: the folder refuses the STOP file. The eight songs going finish, none of the other twelve starts, and the window says why.
void TestMg4852StopIsCertain::stopHoldsWithoutTheMark() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    FactoryAskView v(askEnv(pathFromUtf8(d.path().toStdString()), valve, refuses));
    eightGoing(v, *valve);
    if (QTest::currentTestFailed()) return;
    QVERIFY(v.stopButton()->isEnabled());
    v.stopButton()->click();
    QVERIFY2(v.statusText().contains(QStringLiteral("Stop asked. No further song is sent")), qPrintable(v.statusText()));
    QVERIFY2(v.statusText().contains(QStringLiteral("It waits for 8 songs that have already started; these can still cost.")), qPrintable(v.statusText()));
    QVERIFY2(v.statusText().contains(QStringLiteral("It holds in this studio only: ")) && v.statusText().contains(QLatin1String(kRefused)),
             qPrintable(v.statusText()));
    valve->set(true);
    QVERIFY(v.waitIdle(60000));
    QCOMPARE(valve->started.load(), 12);
    QCOMPARE(v.runState(), QStringLiteral("stopped"));
    QVERIFY2(v.statusText().contains(QLatin1String(kRefused)), qPrintable(v.statusText()));  // the reason stays readable at the end
    QVERIFY(!fs::exists(folder(v) / "STOP"));
    oneAttemptEach(folder(v), 12);
}

// US1 and US2: Pause holds the same way; the resumed batch reads Pause again and can be paused again; the end sends each song once,
// with the plan and the approval as they were.
void TestMg4852StopIsCertain::pauseHoldsWithoutTheMark() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    FactoryAskView v(askEnv(pathFromUtf8(d.path().toStdString()), valve, refuses));
    eightGoing(v, *valve);
    if (QTest::currentTestFailed()) return;
    const QByteArray plan = bytes(folder(v) / "run.json"), consent = bytes(folder(v) / "consent.json");
    QVERIFY(!plan.isEmpty() && !consent.isEmpty());
    v.pauseButton()->click();
    QVERIFY2(v.statusText().contains(QStringLiteral("Pause asked. No further song is sent until you press Resume")) &&
                 v.statusText().contains(QLatin1String(kRefused)),
             qPrintable(v.statusText()));
    valve->set(true);
    QVERIFY(v.waitIdle(60000));
    QCOMPARE(valve->started.load(), 12);
    QCOMPARE(v.runState(), QStringLiteral("paused"));
    QVERIFY(v.pauseButton()->text().remove(QLatin1Char('&')).contains(QStringLiteral("Resume")));
    QVERIFY2(v.statusText().contains(QStringLiteral("Keep the studio open until you want to go on.")) &&  // nothing here reads Pause now
                 !v.statusText().contains(QStringLiteral("Pause again")),
             qPrintable(v.statusText()));

    valve->set(false);
    v.pauseButton()->click();  // Resume
    QTRY_COMPARE_WITH_TIMEOUT(valve->started.load(), 20, 15000);
    QCOMPARE(v.runState(), QStringLiteral("running"));
    QVERIFY2(v.pauseButton()->isEnabled() && v.pauseButton()->text().contains(QStringLiteral("Pause")), qPrintable(v.pauseButton()->text()));
    v.pauseButton()->click();  // Pause again
    valve->set(true);
    QVERIFY(v.waitIdle(60000));
    QCOMPARE(valve->started.load(), 20);
    QCOMPARE(v.runState(), QStringLiteral("paused"));

    QVERIFY(v.resume());
    QVERIFY(v.waitIdle(60000));
    QVERIFY2(v.runState() == "done", qPrintable(v.statusText()));
    QCOMPARE(valve->started.load(), 24);
    oneAttemptEach(folder(v), 24);
    QCOMPARE(bytes(folder(v) / "run.json"), plan);
    QCOMPARE(bytes(folder(v) / "consent.json"), consent);
}

// US1: on a folder that takes the file, the window still says at once that Stop was asked, and the file is there for other programs.
void TestMg4852StopIsCertain::askedIsSaidAtOnce() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    FactoryAskView v(askEnv(pathFromUtf8(d.path().toStdString()), valve));
    eightGoing(v, *valve);
    if (QTest::currentTestFailed()) return;
    v.stopButton()->click();
    QVERIFY2(v.statusText().contains(QStringLiteral("Stop asked. No further song is sent")), qPrintable(v.statusText()));
    QVERIFY(!v.statusText().contains(QStringLiteral("in this studio only")));
    QVERIFY(fs::exists(folder(v) / "STOP"));
    valve->set(true);
    QVERIFY(v.waitIdle(60000));
    QCOMPARE(valve->started.load(), 12);
    QCOMPARE(v.runState(), QStringLiteral("stopped"));
}

// US1: Stop while the usage of the next song is read. The checks looked at Stop before the reading, so only the second look, right
// before the song, holds it.
void TestMg4852StopIsCertain::stopDuringTheUsageReading() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    auto reading = std::make_shared<Valve>();
    reading->open = false;
    auto env = askEnv(pathFromUtf8(d.path().toStdString()), valve, {}, true);
    env.usage = [reading]() -> std::optional<ai::UsageReading> {
        ++reading->started;
        reading->pass();
        return freshReading();
    };
    FactoryAskView v(std::move(env));
    QVERIFY(v.plan(ask("make 3 funk songs")));
    QVERIFY(v.approve());
    QTRY_VERIFY_WITH_TIMEOUT(reading->started.load() > 0, 15000);
    QVERIFY(v.stop());
    QVERIFY2(v.statusText().contains(QStringLiteral("No song is under way.")), qPrintable(v.statusText()));
    reading->set(true);
    QVERIFY(v.waitIdle(60000));
    QCOMPARE(valve->started.load(), 0);
    QCOMPARE(v.runState(), QStringLiteral("stopped"));
    oneAttemptEach(folder(v), 0);
}

// US1: Stop while the pilot waits for Release, twice. Nothing more is sent and Release is off. Resume ends the Stop and sends nothing
// by itself: the pilot waits for Release again.
void TestMg4852StopIsCertain::stopWhileNothingRuns() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    FactoryAskView v(askEnv(pathFromUtf8(d.path().toStdString()), valve, refuses));
    QVERIFY(v.plan(ask("make 12 funk songs")));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(60000));
    QCOMPARE(v.runState(), QStringLiteral("waiting_for_release"));
    QVERIFY(v.stop());
    QCOMPARE(v.runState(), QStringLiteral("stopped"));
    QVERIFY2(v.statusText().contains(QStringLiteral("The batch is stopped. No further song is sent until you press Resume.")) &&
                 v.statusText().contains(QLatin1String(kRefused)),
             qPrintable(v.statusText()));
    QVERIFY(!v.releaseButton()->isEnabled());
    QVERIFY(!v.release());
    const QString once = v.statusText();
    QVERIFY(v.stop());
    QCOMPARE(v.statusText(), once);
    QCOMPARE(v.runState(), QStringLiteral("stopped"));
    QCOMPARE(valve->started.load(), 4);
    QVERIFY2(v.pauseButton()->isEnabled() && v.pauseButton()->text().remove(QLatin1Char('&')).contains(QStringLiteral("Resume")), qPrintable(v.pauseButton()->text()));
    v.pauseButton()->click();
    QVERIFY(v.waitIdle(60000));
    QCOMPARE(v.runState(), QStringLiteral("waiting_for_release"));
    QCOMPARE(valve->started.load(), 4);
    QVERIFY(v.release());
    QVERIFY(v.waitIdle(60000));
    QVERIFY2(v.runState() == "done", qPrintable(v.statusText()));
    oneAttemptEach(folder(v), 12);
}

// Stop wins: Pause had already ended the round when Stop was asked. State and code say Stop, and nothing more is sent.
void TestMg4852StopIsCertain::stopAfterPause() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    FactoryAskView v(askEnv(pathFromUtf8(d.path().toStdString()), valve, refuses));
    eightGoing(v, *valve);
    if (QTest::currentTestFailed()) return;
    QVERIFY(v.pause());
    valve->set(true);
    // The runner ends its round for the Pause; its result waits in the queue until this thread looks at events again.
    QElapsedTimer t;
    t.start();
    const auto left = [&v] {
        int going = 0;
        const auto cells = fac::cellStates(folder(v), true);
        if (cells.ok())
            for (const auto& c : cells.value()) going += c.state == "sending";
        return going;
    };
    while (left() > 0 && t.elapsed() < 15000) QThread::msleep(20);
    QCOMPARE(left(), 0);
    QThread::msleep(300);
    QVERIFY(v.stop());
    QVERIFY(v.waitIdle(60000));
    QCOMPARE(v.runState(), QStringLiteral("stopped"));
    QCOMPARE(v.runCode(), QStringLiteral("factory.stop_asked"));
    QCOMPARE(valve->started.load(), 12);
}

// A real refusal by the disk: the run folder is gone (an unplugged drive). The window names the file with its path; when the folder is
// back, the Stop still holds.
void TestMg4852StopIsCertain::folderThatIsGoneIsNamed() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    FactoryAskView v(askEnv(pathFromUtf8(d.path().toStdString()), valve));
    QVERIFY(v.plan(ask("make 12 funk songs")));
    QVERIFY(v.approve());
    QVERIFY(v.waitIdle(60000));
    const fs::path run = folder(v), away = pathFromUtf8(d.path().toStdString()) / "away";
    std::error_code ec;
    fs::rename(run, away, ec);
    QVERIFY2(!ec, ec.message().c_str());
    QVERIFY(v.stop());
    fs::path shown = run / "STOP";
    QVERIFY2(v.statusText().contains(QString::fromStdString(pathToUtf8(shown.make_preferred()))), qPrintable(v.statusText()));
    QVERIFY2(v.statusText().contains(QStringLiteral("It holds in this studio only")), qPrintable(v.statusText()));
    fs::rename(away, run, ec);
    QVERIFY2(!ec, ec.message().c_str());
    QVERIFY(!v.release());
    QCOMPARE(v.runState(), QStringLiteral("stopped"));
    QCOMPARE(valve->started.load(), 4);
}

// FR-007: a STOP mark whose presence can't be examined counts as present (as before MG-4852).
void TestMg4852StopIsCertain::unexaminableMarkHolds() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    FactoryAskView v(askEnv(pathFromUtf8(d.path().toStdString()), valve));
    QVERIFY(v.plan(ask("make 3 funk songs")));
    std::error_code ec;
    const fs::path mark = folder(v) / "STOP";
    // A link to itself: asking whether it exists is an error. On Windows a junction, which every account may make.
#ifdef Q_OS_WIN
    fs::path shown = mark;
    const QString name = QDir::toNativeSeparators(QString::fromStdString(pathToUtf8(shown.make_preferred())));
    QProcess link;
    link.setProgram(QStringLiteral("cmd.exe"));
    link.setNativeArguments(QStringLiteral("/c mklink /J \"%1\" \"%1\"").arg(name));
    link.start();
    QVERIFY(link.waitForFinished(30000));
    QVERIFY2(link.exitCode() == 0, link.readAllStandardError().constData());
#else
    fs::create_symlink(mark, mark, ec);
    QVERIFY2(!ec, ec.message().c_str());
#endif
    (void)fs::exists(mark, ec);
    QVERIFY2(static_cast<bool>(ec), "this system answers for a link to itself");
    QVERIFY(v.approve());
    const bool idle = v.waitIdle(60000);
    std::error_code gone;
    fs::remove(mark, gone);
    QVERIFY(idle);
    QCOMPARE(v.runState(), QStringLiteral("stopped"));
    QCOMPARE(valve->started.load(), 0);
}

// US2: Resume with a PAUSE mark that can't be taken away (a folder with something in it): it names the mark, sends nothing and stays
// paused; once the mark can go, Resume goes on.
void TestMg4852StopIsCertain::resumeNamesTheMarkThatStays() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    FactoryAskView v(askEnv(pathFromUtf8(d.path().toStdString()), valve));
    eightGoing(v, *valve);
    if (QTest::currentTestFailed()) return;
    QVERIFY(v.pause());
    valve->set(true);
    QVERIFY(v.waitIdle(60000));
    QCOMPARE(v.runState(), QStringLiteral("paused"));
    const fs::path mark = folder(v) / "PAUSE";
    QVERIFY(fs::remove(mark));
    put(mark / "kept.txt", "x");
    QVERIFY(!v.resume());
    fs::path shown = mark;
    const QString named = QString::fromStdString(pathToUtf8(shown.make_preferred()));
    QVERIFY2(v.statusText().contains(QStringLiteral("factory.mark_not_removed")) && v.statusText().contains(named) &&
                 v.statusText().contains(QStringLiteral("The batch stays held; nothing more was sent.")),
             qPrintable(v.statusText()));
    QCOMPARE(v.runState(), QStringLiteral("paused"));
    QVERIFY(!v.running());
    QCOMPARE(valve->started.load(), 12);
    fs::remove_all(mark);
    QVERIFY(v.resume());
    QVERIFY(v.waitIdle(60000));
    QVERIFY2(v.runState() == "done", qPrintable(v.statusText()));
    oneAttemptEach(folder(v), 24);
}

// US2 on the Run page: Continue names a STOP mark that stays.
void TestMg4852StopIsCertain::continueNamesTheMarkThatStays() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    Page p = runPage(pathFromUtf8(d.path().toStdString()), valve);
    QVERIFY(p.page->plan());
    put(p.run / "STOP" / "kept.txt", "x");
    QVERIFY(!p.page->resume());
    QCOMPARE(p.page->lastCode(), QStringLiteral("factory.mark_not_removed"));
    fs::path shown = p.run / "STOP";
    QVERIFY2(p.state->text().contains(QString::fromStdString(pathToUtf8(shown.make_preferred()))), qPrintable(p.state->text()));
    fs::remove_all(p.run / "STOP");
    QVERIFY(p.page->resume());
}

// US2 on the command line: `factory resume` no longer says "done" while a mark stays.
void TestMg4852StopIsCertain::resumeCommandNamesTheMark() {
#ifdef MG_WS_EXE
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    Page p = runPage(pathFromUtf8(d.path().toStdString()), valve);
    QVERIFY(p.page->plan());
    put(p.run / "PAUSE" / "kept.txt", "x");
    auto resume = [&](QByteArray& out, QByteArray& err) {
        QProcess ws;
        ws.start(QStringLiteral(MG_WS_EXE), {QStringLiteral("factory"), QStringLiteral("resume"), QStringLiteral("--run"),
                                              QString::fromStdString(pathToUtf8(p.run))});
        if (!ws.waitForFinished(60000)) return -1;
        out = ws.readAllStandardOutput();
        err = ws.readAllStandardError();
        return ws.exitCode();
    };
    QByteArray out, err;
    QCOMPARE(resume(out, err), 2);
    QVERIFY2(err.contains("factory.mark_not_removed") && err.contains("PAUSE"), err.constData());
    QVERIFY(!out.contains("done"));
    fs::remove_all(p.run / "PAUSE");
    QCOMPARE(resume(out, err), 0);
#else
    QSKIP("midigenesis_ws is not built here");
#endif
}

// US3: the batch window goes away mid-run on a folder that refuses the file. It asks before it waits: the eight songs going finish and
// no other starts. The refused write opens the valve, so the songs can end only after the window has asked.
void TestMg4852StopIsCertain::endOfTheBatchWindowStops() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    auto v = std::make_unique<FactoryAskView>(askEnv(pathFromUtf8(d.path().toStdString()), valve, [valve](const fs::path& run, const std::string& name, bool on) {
        valve->set(true);
        return refuses(run, name, on);
    }));
    eightGoing(*v, *valve);
    if (QTest::currentTestFailed()) return;
    const fs::path run = folder(*v);
    v.reset();
    QCOMPARE(valve->started.load(), 12);
    oneAttemptEach(run, 12);
}

// US3: the same for the Run page (two songs at once).
void TestMg4852StopIsCertain::endOfTheRunPageStops() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    valve->open = false;
    Page p = runPage(pathFromUtf8(d.path().toStdString()), valve);
    p.page->setFlagFile([valve](const fs::path& run, const std::string& name, bool on) {
        valve->set(true);
        return refuses(run, name, on);
    });
    QVERIFY(p.page->plan());
    QVERIFY2(p.page->start(), qPrintable(p.state->text()));
    QTRY_COMPARE_WITH_TIMEOUT(valve->started.load(), 2, 15000);
    p.panel.reset();
    QCOMPARE(valve->started.load(), 2);
    oneAttemptEach(p.run, 2);
}

// US1 on the Run page: another folder is chosen while a batch runs. Stop belongs to the batch that runs, and the page says the reason
// when the file could not be written.
void TestMg4852StopIsCertain::runPageStopsItsOwnRun() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    valve->open = false;
    Page p = runPage(pathFromUtf8(d.path().toStdString()), valve);
    fs::path asked;
    p.page->setFlagFile([&asked](const fs::path& run, const std::string& name, bool on) {
        asked = run;
        return refuses(run, name, on);
    });
    QVERIFY(p.page->plan());
    QVERIFY2(p.page->start(), qPrintable(p.state->text()));
    QTRY_COMPARE_WITH_TIMEOUT(valve->started.load(), 2, 15000);
    p.panel->setRunDir(QString::fromStdString(pathToUtf8(p.root / "other")));
    QVERIFY(p.page->stop());
    QVERIFY(asked == p.run);
    QVERIFY2(p.state->text().contains(QStringLiteral("Stop asked: no further song is sent. It waits for 2 songs that have already started; these can still cost.")) && p.state->text().contains(QLatin1String(kRefused)),
             qPrintable(p.state->text()));
    valve->set(true);
    QTRY_VERIFY_WITH_TIMEOUT(!p.page->running(), 60000);
    QCOMPARE(valve->started.load(), 2);
    QCOMPARE(p.page->lastCode(), QStringLiteral("factory.stop_asked"));
    QVERIFY(!fs::exists(p.root / "other" / "STOP"));
    const auto made = fac::completion(p.run);  // the count is of the run that ended, not of the folder chosen meanwhile
    QVERIFY(made.ok());
    QVERIFY2(p.state->text().contains(QString::fromStdString(fac::completionLine(made.value()))), qPrintable(p.state->text()));
    oneAttemptEach(p.run, 2);
}

// FR-011 on the Run page: the folder refuses the file, another folder is used in between, and the first one is chosen again under another
// spelling. Start and a new page still send nothing for it; Continue ends the Stop.
void TestMg4852StopIsCertain::stopSurvivesAnotherFolder() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    Page p = runPage(pathFromUtf8(d.path().toStdString()), valve);
    p.page->setFlagFile(refuses);
    QVERIFY(p.page->plan());
    QVERIFY(!p.page->stop());  // nothing runs and the file is refused: said as a refusal, and it holds all the same
    QVERIFY2(p.state->text().contains(QStringLiteral("It holds in this studio only")) && p.state->text().contains(QLatin1String(kRefused)),
             qPrintable(p.state->text()));
    const QString run = QString::fromStdString(pathToUtf8(p.run));
    p.panel->setRunDir(QString::fromStdString(pathToUtf8(p.root / "other")));
    QVERIFY(!p.page->pause());  // the other folder has a request of its own
    p.panel->setRunDir(run + QLatin1Char('/'));
    QVERIFY2(p.page->start(), qPrintable(p.state->text()));
    QTRY_VERIFY_WITH_TIMEOUT(!p.page->running(), 60000);
    QCOMPARE(p.page->lastCode(), QStringLiteral("factory.stop_asked"));
    QCOMPARE(valve->started.load(), 0);
#ifdef Q_OS_WIN
    p.panel->setRunDir(run.toUpper());
    QVERIFY2(p.page->start(), qPrintable(p.state->text()));
    QTRY_VERIFY_WITH_TIMEOUT(!p.page->running(), 60000);
    QCOMPARE(valve->started.load(), 0);
#endif
    p.panel->setRunDir(run);
    QVERIFY(p.page->resume());
    QVERIFY2(p.page->start(), qPrintable(p.state->text()));
    QTRY_VERIFY_WITH_TIMEOUT(!p.page->running(), 60000);
    QCOMPARE(valve->started.load(), 12);
    oneAttemptEach(p.run, 12);
}

// FR-011: Rerun of one song after a Stop without its file sends nothing.
void TestMg4852StopIsCertain::rerunAfterStopIsHeld() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    Page p = runPage(pathFromUtf8(d.path().toStdString()), valve);
    p.page->setFlagFile(refuses);
    p.page->setRerunAsk([](int) { return true; });
    QVERIFY(p.page->plan());
    put(p.run / "cells" / "001" / "attempt-1" / "record.json", R"({"schema":"mg.factory.attempt/1","cell":1,"attempt":1,"state":"sending"})");
    put(p.run / "events.log", "2026-12-27T00:00:00Z\tstart\t1\t1\tsending\t\n");  // the runner names every start (MG-4833)
    p.page->refresh();
    QCOMPARE(p.page->cells()->item(0, 3)->text(), QStringLiteral("uncertain"));
    p.page->cells()->selectRow(0);
    QVERIFY(!p.page->stop());  // refused file, held all the same
    QVERIFY2(p.page->rerunSelected(), qPrintable(p.state->text()));
    QTRY_VERIFY_WITH_TIMEOUT(!p.page->running(), 60000);
    QCOMPARE(p.page->lastCode(), QStringLiteral("factory.stop_asked"));
    QCOMPARE(valve->started.load(), 0);
}

// FR-013: a song that Stop held is made on the Run page, on a route that asks for a usage reading before every send, as Claude Code's
// does. The person's own two files are back with the next other folder.
void TestMg4852StopIsCertain::rerunReadsTheUsage() {
    QTemporaryDir d;
    const fs::path root = pathFromUtf8(d.path().toStdString());
    auto valve = std::make_shared<Valve>();
    auto env = askEnv(root, valve, {}, true);
    env.usage = freshReading;
    FactoryAskView v(std::move(env));
    eightGoing(v, *valve);
    if (QTest::currentTestFailed()) return;
    QVERIFY(v.stop());
    valve->set(true);
    QVERIFY(v.waitIdle(60000));
    QCOMPARE(v.runState(), QStringLiteral("stopped"));
    // As a song that Stop held at the last look: an attempt that sent nothing.
    for (const int cell : {13, 14})
        put(folder(v) / "cells" / ("0" + std::to_string(cell)) / "attempt-1" / "record.json",
            R"({"schema":"mg.factory.attempt/1","cell":)" + std::to_string(cell) +
                R"(,"attempt":1,"state":"refused","failure":{"code":"factory.run_stopping"}})");

    FactoryPanel panel(nullptr, d.filePath("settings.ini"));
    auto* page = new FactoryRunPage(resolver(valve, true), &panel);
    panel.setRunPage(page);
    auto readings = std::make_shared<std::atomic<int>>(0);
    auto readable = std::make_shared<std::atomic<bool>>(false);
    page->setBatchUsage([readings, readable]() -> std::optional<ai::UsageReading> {
        ++*readings;
        return *readable ? freshReading() : std::nullopt;
    });
    auto* arm = page->findChild<QLineEdit*>(QStringLiteral("factoryArmFile"));
    arm->setText(QStringLiteral("my-own-arm.json"));
    panel.setRunDir(v.runDir());
    QVERIFY(arm->text() != QStringLiteral("my-own-arm.json"));
    QVERIFY(page->resume());
    int row = -1;
    for (int i = 0; i < page->cells()->rowCount() && row < 0; ++i)
        if (page->cells()->item(i, 0)->text().toInt() == 13) row = i;
    QVERIFY(row >= 0);
    QCOMPARE(page->cells()->item(row, 3)->text(), QStringLiteral("refused"));
    page->cells()->selectRow(row);
    (void)page->rerunSelected();  // the usage can't be read: nothing starts
    QTRY_VERIFY_WITH_TIMEOUT(!page->running(), 60000);
    QCOMPARE(page->lastCode(), QStringLiteral("factory.usage_unknown"));
    QCOMPARE(readings->load(), 1);
    QCOMPARE(valve->started.load(), 12);
    *readable = true;
    page->cells()->selectRow(row);
    QVERIFY(page->rerunSelected());
    QTRY_VERIFY_WITH_TIMEOUT(!page->running(), 60000);
    QVERIFY2(page->cells()->item(row, 3)->text() == "replied", qPrintable(page->runStateText()));
    QCOMPARE(readings->load(), 3);  // the refused try, then one before the song and one after it (MG-3675 FR-004)
    QCOMPARE(valve->started.load(), 13);
    // MG-4573 (ruling 356): the page's reading has only the weekly figure, so the whole report is asked for and is the one that is kept.
    auto whole = std::make_shared<std::atomic<int>>(0);
    page->setBatchUsage(
        []() -> std::optional<ai::UsageReading> {
            auto r = freshReading();
            r->fiveHourPercent = 0;
            r->fiveHourReported = false;
            return r;
        },
        [whole](std::int64_t) -> std::optional<ai::UsageReading> {
            ++*whole;
            auto r = freshReading();
            r->fiveHourPercent = 7;
            return r;
        });
    QCOMPARE(page->cells()->item(row + 1, 0)->text().toInt(), 14);
    page->cells()->selectRow(row + 1);
    QVERIFY(page->rerunSelected());
    QTRY_VERIFY_WITH_TIMEOUT(!page->running(), 60000);
    QVERIFY2(page->cells()->item(row + 1, 3)->text() == "replied", qPrintable(page->runStateText()));
    QVERIFY(whole->load() >= 1);
    QFile kept(v.runDir() + "/usage.json");
    QVERIFY(kept.open(QIODevice::ReadOnly));
    QCOMPARE(QJsonDocument::fromJson(kept.readAll()).object().value("five_hour_percent").toDouble(), 7.0);
    QCOMPARE(valve->started.load(), 14);
    panel.setRunDir(d.filePath("another-folder"));
    QCOMPARE(arm->text(), QStringLiteral("my-own-arm.json"));
}

// Continue while songs are under way: the runner has not looked yet and goes on, so the page doesn't say that Start is needed.
void TestMg4852StopIsCertain::continueDuringARunIsTrue() {
    QTemporaryDir d;
    auto valve = std::make_shared<Valve>();
    valve->open = false;
    Page p = runPage(pathFromUtf8(d.path().toStdString()), valve);
    QVERIFY(p.page->plan());
    QVERIFY2(p.page->start(), qPrintable(p.state->text()));
    QTRY_COMPARE_WITH_TIMEOUT(valve->started.load(), 2, 15000);
    QVERIFY(p.page->stop());
    QVERIFY(p.page->resume());
    QVERIFY2(p.state->text().contains(QStringLiteral("If this run still ends, press Start to go on")), qPrintable(p.state->text()));
    valve->set(true);
    QTRY_VERIFY_WITH_TIMEOUT(!p.page->running(), 60000);
    QCOMPARE(valve->started.load(), 12);
    oneAttemptEach(p.run, 12);
}

namespace {
constexpr const char* kChildDir = "MG4852_CHILD_DIR";

class NoSend : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("stub"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest&) override { return {}; }
    void cancel() override {}
};

// The studio on `root`, with an AI chosen; its batches use the counting route, and their folder refuses the STOP file.
std::unique_ptr<MainWindow> studio(const QString& root, ValvePtr valve) {
    const fs::path dir = pathFromUtf8(root.toStdString());
    FactoryAskView::setEnvSource([dir, valve](QWidget*) -> std::optional<FactoryAskView::Env> { return askEnv(dir, valve, refuses); });
    MainWindow::Options o;
    o.settingsFile = QDir(root).filePath("settings.ini");
    o.journalPath = QDir(root).filePath("recovery.mgj");
    o.libraryPath = QDir(root).filePath("library.sqlite");
    o.extensionDir = QDir(root).filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    auto w = std::make_unique<MainWindow>(o);
    VerbRoute route;  // after the window, which registers its own
    route.chosen = [] { return true; };
    route.transport = [] { return std::static_pointer_cast<VerbTransport>(std::make_shared<NoSend>()); };
    setVerbRoute("api", route);
    w->show();
    return w;
}

void noStudio() {
    clearVerbRoute("api");
    FactoryAskView::setEnvSource({});
}
}  // namespace

void TestMg4852StopIsCertain::childStopsThenWaits() {
    const QString root = qEnvironmentVariable(kChildDir);
    if (root.isEmpty()) QSKIP("only as the child of killedAfterStop");
    auto valve = std::make_shared<Valve>();
    valve->log = pathFromUtf8(root.toStdString()) / "started.txt";
    auto w = studio(root, valve);
    SimpleComposePage* page = w->studioShell()->composePage();
    page->promptEdit()->setPlainText(QStringLiteral("make 15 funk songs"));
    QVERIFY(page->create());
    FactoryAskView* v = w->studioShell()->factoryAskView();
    QVERIFY(v);
    v->approveButton()->click();
    QVERIFY(v->waitIdle(60000));
    valve->set(false);
    v->releaseButton()->click();
    QTRY_COMPARE_WITH_TIMEOUT(valve->started.load(), 12, 15000);
    v->stopButton()->click();
    QVERIFY2(v->statusText().contains(QLatin1String(kRefused)), qPrintable(v->statusText()));
    put(valve->log.parent_path() / "ready.tmp", v->runDir().toStdString());
    fs::rename(valve->log.parent_path() / "ready.tmp", valve->log.parent_path() / "ready.txt");
    QTest::qWait(120000);  // killed here
    noStudio();
}

// The studio is killed after a Stop whose file could not be written, with eight songs under way. The next start of the studio sends
// nothing: the eight are uncertain, the three others were never tried.
void TestMg4852StopIsCertain::killedAfterStop() {
    QTemporaryDir d;
    const fs::path root = pathFromUtf8(d.path().toStdString());
    QProcess child;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QString::fromLatin1(kChildDir), d.path());
    for (const char* name : {"TEMP", "TMP", "TMPDIR"}) env.insert(QString::fromLatin1(name), QDir::toNativeSeparators(d.path()));
    child.setProcessEnvironment(env);
    child.setProcessChannelMode(QProcess::ForwardedChannels);
    child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_mg4852_stop_is_certain"), QStringLiteral("childStopsThenWaits")});
    QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
    QTRY_VERIFY_WITH_TIMEOUT(fs::exists(root / "ready.txt") || child.state() == QProcess::NotRunning, 120000);
    QVERIFY2(fs::exists(root / "ready.txt"), "the child studio ended before its Stop");
    child.kill();  // only the process this test started
    QVERIFY(child.waitForFinished(30000));
    const fs::path run = pathFromUtf8(bytes(root / "ready.txt").toStdString());
    QCOMPARE(bytes(root / "started.txt").count('\n'), 12);
    QVERIFY(!fs::exists(run / "STOP"));

    auto valve = std::make_shared<Valve>();
    valve->log = root / "started.txt";
    {
        auto w = studio(d.path(), valve);
        QTest::qWait(2000);
        QVERIFY(!w->studioShell()->factoryAskView());
    }
    noStudio();
    QCOMPARE(bytes(root / "started.txt").count('\n'), 12);
    auto cells = fac::cellStates(run);
    QVERIFY(cells.ok());
    int uncertain = 0, pending = 0;
    for (const auto& c : cells.value()) {
        QVERIFY(c.attempt <= 1);
        uncertain += c.state == "uncertain";
        pending += c.state == "pending";
    }
    QCOMPARE(uncertain, 8);
    QCOMPARE(pending, 3);
}

MG_QTEST_MAIN(test_mg4852_stop_is_certain, TestMg4852StopIsCertain)
#include "test_mg4852_stop_is_certain.moc"
