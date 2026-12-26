// MG-4850 (ruling 315): Close, X and Esc of a batch window that is making songs ask first; a batch that goes on stays in plain sight in
// the main window; the studio itself asks too. Through the real window, offscreen. A stand-in route counts the songs that were started
// and holds each one until the test lets it end. No provider, no network.
#include "mg_test_main.h"

#include <QAbstractButton>
#include <QApplication>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <mutex>

#include "ai_verb_transport.h"
#include "factory_ask_view.h"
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
        ++valve_->started;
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
    bool usesSubscriptionGuard() const override { return false; }
    Json identity() const override { return inner_->identity(); }
    std::unique_ptr<fac::RouteSender> makeSender() override { return std::make_unique<ValveSender>(inner_->makeSender(), valve_); }

private:
    std::unique_ptr<fac::Route> inner_;
    ValvePtr valve_;
};

class NoSend : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("stub"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest&) override { return {}; }
    void cancel() override {}
};

void put(const fs::path& p, const std::string& text) { std::ofstream(p, std::ios::binary) << text; }

// The studio with a batch of fifteen songs: the pilot of four is done, eight of the other eleven are under way, three are left.
struct Stage {
    QTemporaryDir d;
    ValvePtr valve = std::make_shared<Valve>();
    std::unique_ptr<MainWindow> w;
    QPointer<FactoryAskView> v;
    QToolButton *show = nullptr, *stop = nullptr;

    Stage() {
        const fs::path root = pathFromUtf8(d.path().toStdString());
        put(root / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})");
        put(root / "arm.json", R"({"schema":"mg.factory.arm/1","route":"mock","model":"mock","mock":"mock.json"})");
        FactoryAskView::setEnvSource([root, valve = valve](QWidget*) -> std::optional<FactoryAskView::Env> {
            FactoryAskView::Env env;
            env.runsFolder = QString::fromStdString(pathToUtf8(root / "runs"));
            env.author = QStringLiteral("tester");
            env.arm = [root] { return fac::readArm(root / "arm.json"); };
            env.resolve = [valve](const fac::Arm& arm, const fs::path&) -> Result<std::unique_ptr<fac::Route>> {
                auto inner = fac::makeMockRoute(arm);
                if (!inner.ok()) return inner;
                return Result<std::unique_ptr<fac::Route>>(std::make_unique<ValveRoute>(std::move(inner.value()), valve));
            };
            return env;
        });
        VerbRoute route;
        route.chosen = [] { return true; };
        route.transport = [] { return std::static_pointer_cast<VerbTransport>(std::make_shared<NoSend>()); };
        setVerbRoute("api", route);
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        w = std::make_unique<MainWindow>(o);
        w->show();
    }
    ~Stage() {
        valve->set(true);
        w.reset();
        clearVerbRoute("api");
        FactoryAskView::setEnvSource({});
    }
    void begin() {
        SimpleComposePage* page = w->studioShell()->composePage();
        page->promptEdit()->setPlainText(QStringLiteral("make 15 funk songs"));
        QVERIFY(page->create());
        v = w->studioShell()->factoryAskView();
        QVERIFY(v && v->isVisible());
        QVERIFY(v->approve());
        QVERIFY(v->waitIdle(60000));
        QVERIFY2(v->runState() == "waiting_for_release", qPrintable(v->statusText()));
        valve->set(false);
        QVERIFY(v->release());
        QTRY_COMPARE_WITH_TIMEOUT(valve->started.load(), 12, 15000);
        show = w->statusBar()->findChild<QToolButton*>(QStringLiteral("showBatchButton"));
        stop = w->statusBar()->findChild<QToolButton*>(QStringLiteral("stopBatchButton"));
        QVERIFY(show && stop && !show->isVisible() && !stop->isVisible());  // the window itself is there
    }
    // Lets every song under way end and waits for the run.
    void finish() {
        valve->set(true);
        QVERIFY(v && v->waitIdle(60000));
    }
};

// Answers the next close question: a button whose text holds `button`, or a key. What the question said is kept.
struct Answer {
    QTimer timer;
    QString text, info;
    QStringList buttons;
    int asked = 0;
    Answer(const QString& button, int key = 0) {
        timer.setInterval(20);
        QObject::connect(&timer, &QTimer::timeout, &timer, [this, button, key] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || box->objectName() != QLatin1String("factoryBatchCloseBox") || !box->isVisible()) return;
            timer.stop();
            ++asked;
            text = box->text();
            info = box->informativeText();
            for (auto* b : box->buttons()) buttons << b->text().remove(QLatin1Char('&'));
            if (key) {
                QTest::keyClick(box, static_cast<Qt::Key>(key));
                return;
            }
            for (auto* b : box->buttons())
                if (b->text().remove(QLatin1Char('&')) == button) {
                    b->click();
                    return;
                }
            box->reject();
        });
        timer.start();
    }
};

const QString kStop = QStringLiteral("Stop after the current song");
const QString kKeep = QStringLiteral("Keep going");

}  // namespace

class TestMg4850CloseBatch : public QObject {
    Q_OBJECT
private slots:
    void closeAsksAndStops();
    void escAndEnterChangeNothing();
    void keepGoingStaysInSight();
    void studioCloseAsks();
};

// Three songs left, eight under way: the question names both, and "Stop after the current song" starts none of the three.
void TestMg4850CloseBatch::closeAsksAndStops() {
    Stage s;
    s.begin();
    if (QTest::currentTestFailed()) return;
    Answer a(kStop);
    s.v->findChild<QPushButton*>(QStringLiteral("factoryAskClose"))->click();
    QCOMPARE(a.asked, 1);
    QCOMPARE(a.text, QStringLiteral("3 songs of this batch are not made yet. They will go on being sent to Claude Code."));
    QCOMPARE(a.info, QStringLiteral("8 songs have already started; they finish first and can still cost."));
    QVERIFY2(a.buttons.contains(kStop) && a.buttons.contains(kKeep) && a.buttons.contains(QStringLiteral("Back")), qPrintable(a.buttons.join('|')));
    QVERIFY(s.v && !s.v->isVisible());
    QVERIFY(s.show->isVisible());
    QVERIFY(!s.stop->isEnabled());  // asked already
    s.finish();
    QCOMPARE(s.valve->started.load(), 12);
    QCOMPARE(s.v->runState(), QStringLiteral("stopped"));
    QVERIFY(s.show->isVisible() && !s.stop->isVisible());
}

// Ruling 299: Esc on the window and Esc or Enter in the question change nothing, however often.
void TestMg4850CloseBatch::escAndEnterChangeNothing() {
    Stage s;
    s.begin();
    if (QTest::currentTestFailed()) return;
    for (int key : {int(Qt::Key_Escape), int(Qt::Key_Escape), int(Qt::Key_Return)}) {
        Answer a(QString(), key);
        QTest::keyClick(s.v, Qt::Key_Escape);
        QCOMPARE(a.asked, 1);
        QVERIFY(s.v && s.v->isVisible() && s.v->running());
        QVERIFY(!s.v->stopAsked());
        QVERIFY(!s.show->isVisible() && !s.stop->isVisible());
    }
    s.finish();
    QVERIFY2(s.v->runState() == "done", qPrintable(s.v->statusText()));
    QCOMPARE(s.valve->started.load(), 15);  // the batch went on, each song once
}

// "Keep going" by the X of the window: the main window shows the batch and its Stop; the window comes back; that Stop holds.
void TestMg4850CloseBatch::keepGoingStaysInSight() {
    Stage s;
    s.begin();
    if (QTest::currentTestFailed()) return;
    Answer a(kKeep);
    s.v->close();
    QCOMPARE(a.asked, 1);
    QVERIFY(s.v && !s.v->isVisible() && s.v->running());
    QVERIFY(s.show->isVisible() && s.show->isEnabled());
    QVERIFY(s.stop->isVisible() && s.stop->isEnabled());
    QVERIFY2(s.w->statusBar()->currentMessage().contains(QStringLiteral("goes on without its window")), qPrintable(s.w->statusBar()->currentMessage()));
    s.show->click();
    QVERIFY(s.v->isVisible());
    QVERIFY(!s.show->isVisible() && !s.stop->isVisible());
    Answer again(kKeep);
    s.v->close();
    QCOMPARE(again.asked, 1);
    s.stop->click();
    QVERIFY(s.v->stopAsked());
    QVERIFY2(s.w->statusBar()->currentMessage().contains(QStringLiteral("8 songs have already started")), qPrintable(s.w->statusBar()->currentMessage()));
    s.finish();
    QCOMPARE(s.valve->started.load(), 12);
    QCOMPARE(s.v->runState(), QStringLiteral("stopped"));
}

// Closing the studio asks without "Keep going". Esc keeps everything; after Stop the studio closes once the songs under way have ended.
void TestMg4850CloseBatch::studioCloseAsks() {
    Stage s;
    s.begin();
    if (QTest::currentTestFailed()) return;
    {
        Answer a(QString(), Qt::Key_Escape);
        QVERIFY(!s.w->close());
        QCOMPARE(a.asked, 1);
        QVERIFY2(!a.buttons.contains(kKeep) && a.buttons.contains(kStop), qPrintable(a.buttons.join('|')));
        QVERIFY(s.w->isVisible() && s.v->isVisible() && s.v->running() && !s.v->stopAsked());
    }
    Answer a(kStop);
    QVERIFY(!s.w->close());
    QCOMPARE(a.asked, 1);
    QVERIFY2(a.info.contains(QStringLiteral("8 songs have already started")), qPrintable(a.info));
    QVERIFY(s.w->isVisible() && s.v->running());
    QVERIFY(!s.w->close());  // pressed again while it waits: no second question
    QCOMPARE(a.asked, 1);
    s.valve->set(true);
    QTRY_VERIFY_WITH_TIMEOUT(!s.w->isVisible(), 30000);
    QCOMPARE(s.valve->started.load(), 12);
}

MG_QTEST_MAIN(test_mg4850_close_batch, TestMg4850CloseBatch)
#include "test_mg4850_close_batch.moc"
