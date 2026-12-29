// MG-5323: both factory windows say why only one song is being made while nobody can tell how much of the five-hour usage one song takes.
// A stand-in route holds each song until the test lets it end; the usage figures are made up. No provider, no network, offscreen.
// Red on the code before MG-5323: aloneAndSaid (all three songs start at once, and no reason is shown).
#include "mg_test_main.h"

#include <QLabel>
#include <QLineEdit>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>

#include "factory_ask_view.h"
#include "factory_panel.h"
#include "factory_run_page.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"

using namespace mg;
using namespace mg::gui;
namespace fac = mg::ai::factory;
namespace fs = std::filesystem;

namespace {
// Holds the songs. A held song goes on by itself after 20 s, so a broken window fails the test and never hangs it.
struct Valve {
    std::mutex m;
    std::condition_variable cv;
    bool open = false;
    std::atomic<int> started{0};
    void letGo() {
        {
            std::lock_guard<std::mutex> lock(m);
            open = true;
        }
        cv.notify_all();
    }
    void pass() {
        ++started;
        std::unique_lock<std::mutex> lock(m);
        cv.wait_for(lock, std::chrono::seconds(20), [this] { return open; });
    }
};
using ValvePtr = std::shared_ptr<Valve>;

class ValveSender : public fac::RouteSender {
public:
    ValveSender(std::unique_ptr<fac::RouteSender> inner, ValvePtr valve) : inner_(std::move(inner)), valve_(std::move(valve)) {}
    fac::SendOutcome send(const ai::StructuredRequest& req, const fs::path& dir) override {
        valve_->pass();
        return inner_->send(req, dir);
    }

private:
    std::unique_ptr<fac::RouteSender> inner_;
    ValvePtr valve_;
};
class ValveRoute : public fac::Route {
public:
    ValveRoute(std::unique_ptr<fac::Route> inner, ValvePtr valve) : inner_(std::move(inner)), valve_(std::move(valve)) {}
    std::string name() const override { return inner_->name(); }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return true; }
    Json identity() const override { return inner_->identity(); }
    std::unique_ptr<fac::RouteSender> makeSender() override { return std::make_unique<ValveSender>(inner_->makeSender(), valve_); }

private:
    std::unique_ptr<fac::Route> inner_;
    ValvePtr valve_;
};
fac::RouteResolver resolver(ValvePtr valve) {
    return [valve](const fac::Arm& arm, const fs::path&) -> Result<std::unique_ptr<fac::Route>> {
        auto inner = fac::makeMockRoute(arm);
        if (!inner.ok()) return inner;
        return Result<std::unique_ptr<fac::Route>>(std::make_unique<ValveRoute>(std::move(inner.value()), valve));
    };
}

std::optional<ai::UsageReading> reading(bool fiveHour) {
    ai::UsageReading r;
    r.fiveHourPercent = fiveHour ? 89 : 0;
    r.fiveHourReported = fiveHour;
    r.weeklyPercent = 10;
    r.readAt = static_cast<std::int64_t>(std::time(nullptr));
    r.source = "planted";
    return r;
}

FactoryAskView::Env askEnv(const fs::path& root, ValvePtr valve, bool fiveHour) {
    fs::create_directories(root);
    std::ofstream(root / "mock.json", std::ios::binary) << "{\"schema\":\"mg.factory.mock/1\",\"default\":{\"text\":\"SONG \\\"x\\\"\\nEND OF SONG\\n\"}}";
    std::ofstream(root / "arm.json", std::ios::binary) << R"({"schema":"mg.factory.arm/1","route":"mock","model":"mock","mock":"mock.json","pause_limit":95})";
    FactoryAskView::Env env;
    env.runsFolder = QString::fromStdString(pathToUtf8(root / "runs"));
    env.arm = [root] { return fac::readArm(root / "arm.json"); };
    env.resolve = resolver(std::move(valve));
    env.usage = [fiveHour] { return reading(fiveHour); };
    env.usageFull = [fiveHour](std::int64_t) { return reading(fiveHour); };
    env.author = QStringLiteral("tester");
    return env;
}
ai::BatchRequest threeSongs() {
    auto r = ai::parseBatchRequest("make 3 funk songs");
    if (!r.ok() || !r.value()) qFatal("not a batch");
    return *r.value();
}
const char* const kWhy = "Only one song is being made for now: this run can't tell yet how much of your five-hour usage one song takes. Cell 2 waits until that song has ended.";

// One batch, started in the batch window or on the Run page, with the number of songs at once that the window has by itself.
struct Batch {
    QTemporaryDir dir;
    ValvePtr valve = std::make_shared<Valve>();
    std::unique_ptr<FactoryAskView> view;
    std::unique_ptr<FactoryPanel> panel;
    FactoryRunPage* page = nullptr;

    void start(bool onRunPage, bool fiveHour) {
        const fs::path root = pathFromUtf8(dir.path().toStdString());
        view = std::make_unique<FactoryAskView>(askEnv(root, valve, fiveHour));
        if (!onRunPage) {
            QVERIFY2(view->plan(threeSongs()), qPrintable(view->statusText()));
            QVERIFY2(view->approve(), qPrintable(view->statusText()));
            return;
        }
        panel = std::make_unique<FactoryPanel>(nullptr, dir.filePath(QStringLiteral("settings.ini")));
        page = new FactoryRunPage(resolver(valve), panel.get());
        panel->setRunPage(page);
        page->setBatchUsage([fiveHour] { return reading(fiveHour); }, [fiveHour](std::int64_t) { return reading(fiveHour); });
        panel->setRunDir(dir.filePath(QStringLiteral("run")));
        std::ofstream(root / "cells.json", std::ios::binary)
            << R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"One","brief":"a funk song","seed":1},)"
               R"({"number":2,"title":"Two","brief":"a second funk song","seed":2},{"number":3,"title":"Three","brief":"a third funk song","seed":3}]})";
        page->findChild<QLineEdit*>(QStringLiteral("factoryArmFile"))->setText(dir.filePath(QStringLiteral("arm.json")));
        page->findChild<QLineEdit*>(QStringLiteral("factoryPoolFile"))->setText(dir.filePath(QStringLiteral("cells.json")));
        QVERIFY2(page->plan(), qPrintable(text()));
        QVERIFY2(page->approve(), qPrintable(text()));
        QVERIFY2(page->start(), qPrintable(text()));
    }
    QString text() const { return page ? page->findChild<QLabel*>(QStringLiteral("factoryRunState"))->text() : view->statusText(); }
    bool running() const { return page ? page->running() : view->running(); }
};
}  // namespace

class TestFactoryFirstSongAlone : public QObject {
    Q_OBJECT
private slots:
    void aloneAndSaid_data() { windows(); }
    void aloneAndSaid();
    void noFiveHourFigure_data() { windows(); }
    void noFiveHourFigure();

private:
    static void windows() {
        QTest::addColumn<bool>("onRunPage");
        QTest::newRow("batch window") << false;
        QTest::newRow("Run page") << true;
    }
};

// 89% with the pause limit 95 and no song made yet: one song starts, and the window says why the others wait. Afterwards the words are gone.
void TestFactoryFirstSongAlone::aloneAndSaid() {
    QFETCH(bool, onRunPage);
    Batch b;
    b.start(onRunPage, true);
    if (QTest::currentTestFailed()) return;
    QTRY_VERIFY2_WITH_TIMEOUT(b.text().contains(QString::fromUtf8(kWhy)), qPrintable(b.text()), 15000);
    QTRY_COMPARE_WITH_TIMEOUT(b.valve->started.load(), 1, 15000);
    b.valve->letGo();
    QTRY_VERIFY_WITH_TIMEOUT(!b.running(), 60000);
    QTRY_VERIFY2_WITH_TIMEOUT(!b.text().contains(QStringLiteral("for now: this run can't tell yet")), qPrintable(b.text()), 15000);
    QCOMPARE(b.valve->started.load(), 3);  // 89% before and after: each song alone, each once
}

// A login that shows no five-hour figure (ruling 531): the first song goes alone and the window says why, because the figure may come only with
// the first message. After it there is still none: the others go, and the words are gone.
void TestFactoryFirstSongAlone::noFiveHourFigure() {
    QFETCH(bool, onRunPage);
    Batch b;
    b.start(onRunPage, false);
    if (QTest::currentTestFailed()) return;
    QTRY_VERIFY2_WITH_TIMEOUT(b.text().contains(QString::fromUtf8(kWhy)), qPrintable(b.text()), 15000);
    QTRY_COMPARE_WITH_TIMEOUT(b.valve->started.load(), 1, 15000);
    b.valve->letGo();
    QTRY_VERIFY_WITH_TIMEOUT(!b.running(), 60000);
    QTRY_VERIFY2_WITH_TIMEOUT(!b.text().contains(QStringLiteral("for now: this run can't tell yet")), qPrintable(b.text()), 15000);
    QCOMPARE(b.valve->started.load(), 3);
}

MG_QTEST_MAIN(test_factory_first_song_alone, TestFactoryFirstSongAlone)
#include "test_factory_first_song_alone.moc"
