// MG-4850 (ruling 315): Close, X and Esc of a batch window that is making songs ask first; a batch that goes on stays in plain sight in
// the main window; the studio itself asks too. Through the real window, offscreen. A stand-in route counts the songs that were started
// and holds each one until the test lets it end. No provider, no network.
#include "mg_test_main.h"

#include <QAbstractButton>
#include <QApplication>
#include <QDateTime>
#include <QDockWidget>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QProcessEnvironment>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSessionManager>
#include <QSettings>
#include <QSpinBox>
#include <QStatusBar>
#include <QTableWidget>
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
#include <map>
#include <memory>
#include <mutex>

#include "ai_verb_transport.h"
#include "factory_ask_view.h"
#include "factory_panel.h"
#include "factory_run_page.h"
#include "mainwindow.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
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
    std::atomic<bool> loginEnds{false};  // every song that ends now is refused by the login
    std::atomic<bool> lastLook{false};   // the route looks at Stop once more, as Claude Code's does right before its program starts
    std::atomic<bool> slowProgram{false};  // looking for Claude Code waits for the valve
    std::atomic<bool> cutOff{false};     // the reply ends at the output limit: the song is held
    std::atomic<bool> noProgram{false};  // Claude Code is not connected: a step is refused before its first song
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
        if (valve_->lastLook && lastLook)
            if (const auto stop = lastLook()) {
                fac::SendOutcome o;
                o.response.failure = ai::makeFailure(ai::FailureKind::PolicyRefused, stop->code, stop->message);
                o.reachedModel = false;
                return o;
            }
        if (valve_->loginEnds) {
            fac::SendOutcome o;
            o.response.failure = ai::makeFailure(ai::FailureKind::PolicyRefused, "cli.login", "the login has ended (planted)");
            o.reachedModel = false;
            return o;
        }
        auto o = inner_->send(req, dir);
        if (valve_->cutOff) o.response.stopReason = ai::StopReason::MaxTokens;
        return o;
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

class MemoryStore : public qt::CredentialStore {  // no test key reaches the key store of this computer
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& v) override {
        items[t] = v;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return QStringLiteral("memory (test)"); }
};

// Answers a paid Compose with words that are no plan, so that the answer stays only in the window (MG-4802).
struct ProseMock : ai::ModelProvider {
    std::string name() const override { return "mock-prose"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ai::StructuredResponse r;
        r.ok = r.isMock = true;
        r.model = req.model;
        r.providerKind = ai::claudeCapabilities().kind;
        r.stopReason = ai::StopReason::EndTurn;
        r.text = "Sure! Mock prose, not a plan.";
        return r;
    }
};

class NoSend : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("stub"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest&) override { return {}; }
    void cancel() override {}
};

void put(const fs::path& p, const std::string& text) { std::ofstream(p, std::ios::binary) << text; }

constexpr const char* kRefused = "planted: the folder refuses the file";

// A run folder that refuses every STOP file.
Status refuses(const fs::path&, const std::string&, bool) { return Status::fail("factory.mark_not_written", kRefused); }

// For a wait that ends red: how many songs were started and what the window says, so that a stopped batch isn't taken for a slow one.
#define said(songs, words) qPrintable(QStringLiteral("%1 songs started; the window says: %2").arg(songs).arg(words))
int attempts(const fs::path& run) {
    int n = 0;
    const auto cells = fac::cellStates(run, true);
    if (cells.ok())
        for (const auto& c : cells.value()) n += c.attempt;
    return n;
}

// The studio with a batch of fifteen songs: the pilot of four is done, eight of the other eleven are under way, three are left.
struct Stage {
    QTemporaryDir d;
    ValvePtr valve = std::make_shared<Valve>();
    std::unique_ptr<MainWindow> w;
    QPointer<FactoryAskView> v;
    QToolButton *show = nullptr, *stop = nullptr;
    int songs = 15;

    explicit Stage(FactoryRunHold::FlagFile flagFile = {}, const QString& folder = {}) {
        const QDir at(folder.isEmpty() ? d.path() : folder);
        const fs::path root = pathFromUtf8(at.path().toStdString());
        put(root / "mock.json", "{\"schema\":\"mg.factory.mock/1\",\"default\":{\"text\":\"SONG \\\"x\\\"\\nEND OF SONG\\n\"}}");
        put(root / "arm.json", R"({"schema":"mg.factory.arm/1","route":"mock","model":"mock","mock":"mock.json"})");
        FactoryAskView::setEnvSource([root, flagFile, valve = valve](QWidget*) -> std::optional<FactoryAskView::Env> {
            FactoryAskView::Env env;
            env.runsFolder = QString::fromStdString(pathToUtf8(root / "runs"));
            env.author = QStringLiteral("tester");
            env.flagFile = flagFile;
            env.arm = [root] { return fac::readArm(root / "arm.json"); };
            env.resolve = [valve](const fac::Arm& arm, const fs::path&) -> Result<std::unique_ptr<fac::Route>> {
                if (valve->slowProgram) valve->pass();
                if (valve->noProgram) return Result<std::unique_ptr<fac::Route>>::fail("factory.route_unavailable", "Claude Code is not connected");
                auto inner = fac::makeMockRoute(arm);
                if (!inner.ok()) return inner;
                return Result<std::unique_ptr<fac::Route>>(std::make_unique<ValveRoute>(std::move(inner.value()), valve));
            };
            return env;
        });
        MainWindow::Options o;
        o.settingsFile = at.filePath("settings.ini");
        o.journalPath = at.filePath("recovery.mgj");
        o.libraryPath = at.filePath("library.sqlite");
        o.extensionDir = at.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.credentialStore = std::make_shared<MemoryStore>();
        o.credentialTarget = QStringLiteral("MidiGenesis/test-mg4850-memory");
        w = std::make_unique<MainWindow>(o);
        VerbRoute route;  // after the window, which registers its own
        route.chosen = [] { return true; };
        route.transport = [] { return std::static_pointer_cast<VerbTransport>(std::make_shared<NoSend>()); };
        setVerbRoute("api", route);
        w->show();
    }
    ~Stage() {
        valve->set(true);
        w.reset();
        clearVerbRoute("api");
        FactoryAskView::setEnvSource({});
    }
    void begin() {
        beginPilot();
        if (QTest::currentTestFailed()) return;
        valve->set(false);
        QVERIFY(v->release());
        QTRY_VERIFY2_WITH_TIMEOUT(valve->started.load() == 12, said(valve->started.load(), v->runState() + ": " + v->statusText()), 60000);
        QVERIFY(!show->isVisible() && !stop->isVisible());  // the window itself is there
    }
    // Four songs are made and paid; the other eleven wait for Release.
    void beginPilot() {
        SimpleComposePage* page = w->studioShell()->composePage();
        page->promptEdit()->setPlainText(QStringLiteral("make %1 funk songs").arg(songs));
        QVERIFY(page->create());
        v = w->studioShell()->factoryAskView();
        QVERIFY(v && v->isVisible());
        QVERIFY(v->approve());
        QVERIFY(v->waitIdle(60000));
        QVERIFY2(v->runState() == "waiting_for_release", qPrintable(v->statusText()));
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
    QString title, text, info;
    QStringList buttons;
    int asked = 0;
    Answer(const QString& button, int key = 0) {
        timer.setInterval(20);
        QObject::connect(&timer, &QTimer::timeout, &timer, [this, button, key] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || !box->objectName().startsWith(QLatin1String("factoryBatch")) || !box->isVisible()) return;
            timer.stop();
            ++asked;
            title = box->windowTitle();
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
    void stopThatCannotBeWritten();
    void endOfTheProgramStops();
    void unreadableRecordsAreSaid();
    void sessionEndPausesWithoutAsking();
    void nextStartNamesThePausedBatch();
    void heldLastSongsAreLeft();
    void runPageGoesOnWithThePausedBatch();
    void nextStartNamesTheRunPageBatch();
    void pausedBatchIsNotSaidToGoOn();
    void waitingBatchIsNotLost();
    void batchQuestionComesLast();
    void planIsAskedAboutOnce();
    void killedWhileHidden();
    void childHidesThenWaits();  // only as the process that killedWhileHidden starts
    void newRequestShowsTheHiddenBatch();
    void loginEndIsNotLost();
    void refusedReleaseIsNotLost();
    void startBoxCountsSongsWithoutResult();
    void heldSongsAreNamed();
    void stopDuringARefusedStart();
    void pilotThatEndedNamesResumeFirst();
    void stoppedBatchGivesWayQuietly();
    void batchMadeElsewhereIsSaid();
    void calledOffSessionEndAsksAgain();
    void slowLogOffStaysNamed();
    void laterLogOffIsNotCutShort();
    void continueKeepsTheStudioOpen();
    void stopCanBeTriedAgain();
    void lastMomentStopNamesTheRunPage();
    void folderWithoutArmFileIsAsBefore();
    void sessionEndHoldsAllFirst();
    void runPageStaysInSight();
    void runPageWindowAsks();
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
    QCOMPARE(a.info, QStringLiteral("8 songs have already started; they finish first and can still cost. A stopped batch can go on with Resume, but only until "
                                   "the studio closes. Songs that Claude Code hasn't begun may be held; Resume doesn't send those again. The songs made so far "
                                   "stay in ") + QDir::toNativeSeparators(s.v->runDir()) + QLatin1Char('.'));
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
    QVERIFY2(s.w->statusBar()->currentMessage().startsWith(QStringLiteral("Batch of songs: ")), qPrintable(s.w->statusBar()->currentMessage()));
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

// The folder refuses the STOP file. In all three places the Stop holds all the same, and the person reads why.
void TestMg4850CloseBatch::stopThatCannotBeWritten() {
    {  // the question of the window: it stays open with the reason
        Stage s(refuses);
        s.begin();
        if (QTest::currentTestFailed()) return;
        Answer a(kStop);
        s.v->close();
        QCOMPARE(a.asked, 1);
        QVERIFY(s.v && s.v->isVisible());
        QVERIFY2(s.v->statusText().contains(QLatin1String(kRefused)), qPrintable(s.v->statusText()));
        s.finish();
        QCOMPARE(s.valve->started.load(), 12);
    }
    {  // the button of the status bar
        Stage s(refuses);
        s.begin();
        if (QTest::currentTestFailed()) return;
        Answer a(kKeep);
        s.v->close();
        s.stop->click();
        QVERIFY2(s.w->statusBar()->currentMessage().contains(QLatin1String(kRefused)), qPrintable(s.w->statusBar()->currentMessage()));
        s.finish();
        QCOMPARE(s.valve->started.load(), 12);
    }
    {  // closing the studio
        Stage s(refuses);
        s.begin();
        if (QTest::currentTestFailed()) return;
        Answer a(kStop);
        QVERIFY(!s.w->close());
        QCOMPARE(a.asked, 1);
        s.valve->set(true);
        QTRY_VERIFY_WITH_TIMEOUT(!s.w->isVisible(), 30000);
        QCOMPARE(s.valve->started.load(), 12);
    }
}

// The program ends without the question (its windows are destroyed) and the STOP file is refused: no further song starts. The refused
// write opens the valve, so the songs can end only after the window has asked.
void TestMg4850CloseBatch::endOfTheProgramStops() {
    ValvePtr valve;
    Stage s([&valve](const fs::path& run, const std::string& name, bool on) {
        valve->set(true);
        return refuses(run, name, on);
    });
    valve = s.valve;
    s.begin();
    if (QTest::currentTestFailed()) return;
    s.w.reset();
    QCOMPARE(valve->started.load(), 12);
}

// The run folder can't be read while songs are going: the question doesn't say that none is left.
void TestMg4850CloseBatch::unreadableRecordsAreSaid() {
    Stage s;
    s.begin();
    if (QTest::currentTestFailed()) return;
    const fs::path plan = pathFromUtf8(s.v->runDir().toStdString()) / "run.json";
    QFile f(QString::fromStdString(pathToUtf8(plan)));
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QByteArray kept = f.readAll();
    f.close();
    put(plan, "not a plan");
    Answer a(QString(), Qt::Key_Escape);
    s.v->close();
    put(plan, kept.toStdString());
    QCOMPARE(a.asked, 1);
    QVERIFY2(a.text.contains(QStringLiteral("can't be read")) && a.text.contains(QStringLiteral("They may go on being sent")), qPrintable(a.text));
    QVERIFY2(a.info.contains(QStringLiteral("8 songs have already started")), qPrintable(a.info));
    QVERIFY(s.v->isVisible() && s.v->running());
    s.finish();
    QCOMPARE(s.valve->started.load(), 15);
}

// Ruling 325: Windows ends the session. The batch is paused, never stopped, and closing the studio asks nothing.
void TestMg4850CloseBatch::sessionEndPausesWithoutAsking() {
    Stage s;
    s.begin();
    if (QTest::currentTestFailed()) return;
    int notUsed = 0;
    emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
    QVERIFY(s.v->pauseAsked() && !s.v->stopAsked());
    const fs::path run = pathFromUtf8(s.v->runDir().toStdString());
    Answer a(QString(), Qt::Key_Escape);
    QVERIFY(s.w->close());
    QCOMPARE(a.asked, 0);
    s.valve->set(true);
    s.w.reset();  // the program ends
    QCOMPARE(s.valve->started.load(), 12);
    QVERIFY(fs::exists(run / "PAUSE") && !fs::exists(run / "STOP"));
}

namespace {
QToolButton* noticeButton(const Stage& s) { return s.w->statusBar()->findChild<QToolButton*>(QStringLiteral("heldBatchNoticeButton")); }
}  // namespace

// The end of the session asked nobody, so the next start names the batch, and each start after it, until the person puts the notice away.
// A paid pilot that waited for Release is named too. No start sends anything.
// Windows closes while the last eight of twelve songs wait for Claude Code: all eight are held, so none is "never tried". The batch
// is still not finished: the next start names it, says how one is made, and sends nothing.
void TestMg4850CloseBatch::heldLastSongsAreLeft() {
    int notUsed = 0;
    QTemporaryDir d;
    {
        Stage s({}, d.path());
        s.songs = 12;
        s.begin();
        if (QTest::currentTestFailed()) return;
        s.valve->lastLook = true;
        emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
        s.finish();
        QCOMPARE(s.v->runState(), QStringLiteral("paused"));
        QVERIFY2(s.v->statusText().contains(QStringLiteral("8 songs were held right before Claude Code started.")), qPrintable(s.v->statusText()));
        QVERIFY(s.v->waitsForPerson());
    }
    Stage next({}, d.path());
    QToolButton* notice = noticeButton(next);
    QVERIFY(notice && notice->isVisible());
    Answer a(QStringLiteral("Back"));
    notice->click();
    QCOMPARE(a.asked, 1);
    QVERIFY2(a.info.contains(QStringLiteral("Songs never tried: 0 of 12.")) && a.info.contains(QStringLiteral("8 songs were held right before Claude Code started.")) &&
                 a.info.contains(QStringLiteral("press Rerun this cell")),
             qPrintable(a.info));
    QCOMPARE(next.valve->started.load(), 0);
}

void TestMg4850CloseBatch::nextStartNamesThePausedBatch() {
    int notUsed = 0;
    for (const bool pilotOnly : {false, true}) {
        QTemporaryDir d;
        QString folder;
        {
            Stage s({}, d.path());
            QVERIFY(!noticeButton(s));
            if (pilotOnly) s.beginPilot();
            else s.begin();
            if (QTest::currentTestFailed()) return;
            folder = QDir::toNativeSeparators(s.v->runDir());
            emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
            s.valve->set(true);
            s.w.reset();  // the program ends
        }
        for (const QString& answer : {QStringLiteral("Back"), QStringLiteral("Don't show again")}) {
            Stage next({}, d.path());
            QToolButton* notice = noticeButton(next);
            QVERIFY(notice && notice->isVisible());
            Answer a(answer);
            notice->click();
            QCOMPARE(a.asked, 1);
            QVERIFY2(a.info.contains(pilotOnly ? QStringLiteral("Songs never tried: 11 of 15.") : QStringLiteral("Songs never tried: 3 of 15.")), qPrintable(a.info));
            QVERIFY2(a.info.contains(folder), qPrintable(a.info));
            QCOMPARE(next.valve->started.load(), 0);
        }
        Stage last({}, d.path());
        QVERIFY(!noticeButton(last));
        QCOMPARE(last.valve->started.load(), 0);
    }
}

// What the box of the next start says works: the three songs never tried are made on the Run page, once each, and the others not again.
void TestMg4850CloseBatch::runPageGoesOnWithThePausedBatch() {
    int notUsed = 0;
    QTemporaryDir d;
    QString folder;
    const QString how = QStringLiteral("The Run page can: choose the batch's folder in the Song factory, then press Continue and then Start on the Run page.");
    {
        Stage s({}, d.path());
        s.begin();
        if (QTest::currentTestFailed()) return;
        folder = s.v->runDir();
        QVERIFY(s.v->pause());
        s.finish();
        Answer a(QString(), Qt::Key_Escape);
        QVERIFY(!s.w->close());
        QCOMPARE(a.asked, 1);
        QVERIFY2(a.info.contains(how), qPrintable(a.info));
        emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
        s.w.reset();  // the program ends
    }
    const fs::path run = pathFromUtf8(folder.toStdString());
    QCOMPARE(attempts(run), 12);
    Stage next({}, d.path());
    QToolButton* notice = noticeButton(next);
    QVERIFY(notice);
    Answer a(QStringLiteral("Back"));
    notice->click();
    QCOMPARE(a.asked, 1);
    QVERIFY2(a.info.contains(how), qPrintable(a.info));
    QCOMPARE(attempts(run), 12);
    next.w->findChild<FactoryPanel*>()->setRunDir(folder);
    auto* page = next.w->findChild<FactoryRunPage*>();
    QVERIFY(page && page->resume());
    QVERIFY2(page->start(), qPrintable(page->runStateText()));
    QTRY_VERIFY_WITH_TIMEOUT(!page->running(), 60000);
    const auto cells = fac::cellStates(run, true);
    QVERIFY(cells.ok());
    for (const auto& c : cells.value()) QVERIFY2(c.attempt == 1 && c.state == "replied", qPrintable(page->runStateText()));
}

// A batch of three songs on the Run page, one at a time: the first is under way.
void startRunPage(Stage& s, const fs::path& root, const fs::path& run) {
    put(root / "slow.json", "{\"schema\":\"mg.factory.mock/1\",\"default\":{\"text\":\"SONG \\\"x\\\"\\nEND OF SONG\\n\",\"delay_ms\":3000}}");
    put(root / "slow-arm.json", R"({"schema":"mg.factory.arm/1","route":"mock","model":"mock","mock":"slow.json"})");
    put(root / "cells.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"A","brief":"made-up a","seed":1},)"
                             R"({"number":2,"title":"B","brief":"made-up b","seed":2},{"number":3,"title":"C","brief":"made-up c","seed":3}]})");
    auto* page = s.w->findChild<FactoryRunPage*>();
    QVERIFY(page);
    s.w->findChild<FactoryPanel*>()->setRunDir(QString::fromStdString(pathToUtf8(run)));
    page->findChild<QLineEdit*>(QStringLiteral("factoryArmFile"))->setText(QString::fromStdString(pathToUtf8(root / "slow-arm.json")));
    page->findChild<QLineEdit*>(QStringLiteral("factoryPoolFile"))->setText(QString::fromStdString(pathToUtf8(root / "cells.json")));
    page->findChild<QSpinBox*>(QStringLiteral("factoryJobs"))->setValue(1);
    QVERIFY2(page->plan(), qPrintable(page->runStateText()));
    QVERIFY2(page->start(), qPrintable(page->runStateText()));
    QTRY_VERIFY2_WITH_TIMEOUT(attempts(run) == 1, said(attempts(run), page->runStateText()), 60000);
}

// The same for the Run page, whose batch can go on: the notice says how.
void TestMg4850CloseBatch::nextStartNamesTheRunPageBatch() {
    QTemporaryDir d;
    const fs::path root = pathFromUtf8(d.path().toStdString()), run = root / "page-run";
    {
        Stage s({}, d.path());
        startRunPage(s, root, run);
        if (QTest::currentTestFailed()) return;
        int notUsed = 0;
        emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
        s.w.reset();
    }
    QCOMPARE(attempts(run), 1);
    Stage next({}, d.path());
    QToolButton* notice = noticeButton(next);
    QVERIFY(notice && notice->isVisible());
    Answer a(QStringLiteral("Back"));
    notice->click();
    QCOMPARE(a.asked, 1);
    QVERIFY2(a.info.contains(QStringLiteral("Songs never tried: 2 of 3.")) && a.info.contains(QStringLiteral("press Continue and then Start on the Run page")), qPrintable(a.info));
    QTest::qWait(500);
    QCOMPARE(attempts(run), 1);
}

// After Pause the question doesn't say that songs will go on being sent.
void TestMg4850CloseBatch::pausedBatchIsNotSaidToGoOn() {
    Stage s;
    s.begin();
    if (QTest::currentTestFailed()) return;
    QVERIFY(s.v->pause());
    Answer a(kKeep);
    s.v->close();
    QCOMPARE(a.asked, 1);
    QCOMPARE(a.text, QStringLiteral("3 songs of this batch are not made yet. Pause was asked, so they aren't sent until you press Resume."));
    QVERIFY2(!s.w->statusBar()->currentMessage().contains(QStringLiteral("goes on")), qPrintable(s.w->statusBar()->currentMessage()));
    s.finish();
    QCOMPARE(s.valve->started.load(), 12);
    QVERIFY2(s.show->toolTip().contains(QStringLiteral("paused")) || s.show->text().contains(QStringLiteral("paused")), qPrintable(s.show->text()));
}

// Ruling 326: a paid pilot that waits for Release. Its window can be hidden, the button says what it waits for, and closing the studio says
// what is left; Enter and Esc keep the studio open.
void TestMg4850CloseBatch::waitingBatchIsNotLost() {
    Stage s;
    s.beginPilot();
    if (QTest::currentTestFailed()) return;
    s.v->close();
    QVERIFY(s.v && !s.v->isVisible() && s.show->isVisible() && !s.stop->isVisible());
    QVERIFY2(s.show->toolTip().contains(QStringLiteral("waits for Release")) || s.show->text().contains(QStringLiteral("waits for Release")), qPrintable(s.show->text()));
    for (int key : {int(Qt::Key_Return), int(Qt::Key_Escape)}) {
        Answer a(QString(), key);
        QVERIFY(!s.w->close());
        QCOMPARE(a.asked, 1);
        QCOMPARE(a.text, QStringLiteral("11 more songs wait for your Release."));
        QVERIFY2(a.info.contains(QStringLiteral("can't go on with this batch")), qPrintable(a.info));
        QVERIFY(s.w->isVisible() && s.v && s.v->runState() == "waiting_for_release");
    }
    Answer a(QStringLiteral("Close the studio"));
    QVERIFY(s.w->close());
    QCOMPARE(a.asked, 1);
    QCOMPARE(s.valve->started.load(), 4);
}

// The question about unsaved changes comes first; a person who stays there has not been asked about the batch, and it goes on.
void TestMg4850CloseBatch::batchQuestionComesLast() {
    Stage s;
    s.begin();
    if (QTest::currentTestFailed()) return;
    int unsaved = 0;
    s.w->setCloseDecider([&unsaved] {
        ++unsaved;
        return 2;  // stay
    });
    QVERIFY(s.w->document()->apply("title", [](Composition& c) {
        c.title += " changed";
        return okStatus();
    }));
    QVERIFY(s.w->document()->dirty());
    Answer a(kStop);
    QVERIFY(!s.w->close());
    QCOMPARE(unsaved, 1);
    QCOMPARE(a.asked, 0);
    QVERIFY(s.v->running() && !s.v->stopAsked());
    s.finish();
    QCOMPARE(s.valve->started.load(), 15);
}

// MG-4802: an answer of a paid Compose is only in the window. The person gives it up and stops the batch; when the batch has ended,
// the studio closes by itself and asks nothing a second time.
void TestMg4850CloseBatch::planIsAskedAboutOnce() {
    Stage s;
    s.begin();
    if (QTest::currentTestFailed()) return;
    s.w->providerFactory().setAdapterBuilder([](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<ProseMock>(); });
    auto* m = s.w->models();
    m->setProvider(qt::ProviderChoice::Claude);
    (void)m->setProviderModel("test-model");
    m->setProviderEndpoint("http://127.0.0.1:9");  // never contacted: the adapter is a mock
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    (void)m->saveApiKey("sk-ant-api03-FAKEFAKEFAKE-mg4850-once-00000000000000-QE01");
    s.w->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    const int job = s.w->composeWithProvider("synthwave at 100 bpm in E minor", 3, "Night Drive");
    QVERIFY(job > 0 && s.w->jobs()->waitFor(job, 60000));
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
    s.w->setCloseDecider([] { return 1; });  // the song isn't the matter here

    int plans = 0;
    QTimer person;
    connect(&person, &QTimer::timeout, &person, [&plans] {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (!box || box->objectName() != QLatin1String("aiAnswerDropBox") || !box->isVisible()) return;
        ++plans;
        for (auto* b : box->buttons())
            if (box->buttonRole(b) == QMessageBox::DestructiveRole) return b->click();
        box->reject();
    });
    person.start(5);
    Answer a(kStop);
    QVERIFY(!s.w->close());
    QCOMPARE(a.asked, 1);
    QVERIFY(plans > 0);
    const int before = plans;
    s.valve->set(true);
    QTRY_VERIFY_WITH_TIMEOUT(!s.w->isVisible(), 30000);
    QCOMPARE(plans, before);
}

namespace {
constexpr const char* kChildDir = "MG4850_CHILD_DIR";
}

void TestMg4850CloseBatch::childHidesThenWaits() {
    const QString root = qEnvironmentVariable(kChildDir);
    if (root.isEmpty()) QSKIP("only as the child of killedWhileHidden");
    Stage s({}, root);
    s.begin();
    if (QTest::currentTestFailed()) return;
    Answer a(kKeep);
    s.v->close();
    QVERIFY(s.show->isVisible());
    const fs::path at = pathFromUtf8(root.toStdString());
    put(at / "ready.tmp", s.v->runDir().toStdString());
    fs::rename(at / "ready.tmp", at / "ready.txt");
    QTest::qWait(15000);  // killed here
}

// The studio is killed while a batch goes on without its window. The next start sends nothing by itself; the songs under way are
// uncertain, and the others were never tried.
void TestMg4850CloseBatch::killedWhileHidden() {
    QTemporaryDir d;
    const fs::path root = pathFromUtf8(d.path().toStdString());
    QProcess child;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QString::fromLatin1(kChildDir), d.path());
    for (const char* name : {"TEMP", "TMP", "TMPDIR"}) env.insert(QString::fromLatin1(name), QDir::toNativeSeparators(d.path()));
    child.setProcessEnvironment(env);
    child.setProcessChannelMode(QProcess::ForwardedChannels);
    child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_mg4850_close_batch"), QStringLiteral("childHidesThenWaits")});
    QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
    QTRY_VERIFY_WITH_TIMEOUT(fs::exists(root / "ready.txt") || child.state() == QProcess::NotRunning, 120000);
    child.kill();  // only the process this test started
    QVERIFY(child.waitForFinished(30000));
    QVERIFY2(fs::exists(root / "ready.txt"), "the child studio ended before its window was hidden");
    QFile ready(d.filePath(QStringLiteral("ready.txt")));
    QVERIFY(ready.open(QIODevice::ReadOnly));
    const fs::path run = pathFromUtf8(ready.readAll().toStdString());
    QCOMPARE(attempts(run), 12);
    {
        Stage next({}, d.path());
        QTest::qWait(2000);
        QVERIFY(!next.w->studioShell()->factoryAskView());
        QCOMPARE(next.valve->started.load(), 0);
    }
    QCOMPARE(attempts(run), 12);
    const auto cells = fac::cellStates(run);
    QVERIFY(cells.ok());
    int uncertain = 0, pending = 0;
    for (const auto& c : cells.value()) {
        uncertain += c.state == "uncertain";
        pending += c.state == "pending";
    }
    QCOMPARE(uncertain, 8);
    QCOMPARE(pending, 3);
}

// A new request while a batch is out of sight brings its window back, also when a paid pilot waits for Release. Stop lets it go.
void TestMg4850CloseBatch::newRequestShowsTheHiddenBatch() {
    Stage s;
    s.begin();
    if (QTest::currentTestFailed()) return;
    SimpleComposePage* page = s.w->studioShell()->composePage();
    {
        Answer a(kKeep);
        s.v->close();
        QVERIFY(!s.v->isVisible());
    }
    QVERIFY(!page->create());
    QVERIFY(s.v && s.v->isVisible());
    s.finish();
    QVERIFY2(s.v->runState() == "done", qPrintable(s.v->statusText()));

    QTest::qWait(1100);  // the folder of a batch is named by the second
    QVERIFY(page->create());  // a done batch gives way
    QPointer<FactoryAskView> next = s.w->studioShell()->factoryAskView();
    QVERIFY(next && next != s.v);
    QVERIFY(next->approve());
    QVERIFY(next->waitIdle(60000));
    QCOMPARE(next->runState(), QStringLiteral("waiting_for_release"));
    next->close();  // nothing is going: no question
    QVERIFY(next && !next->isVisible() && s.show->isVisible());
    QVERIFY(!page->create());
    QVERIFY(next && next->isVisible());
    QCOMPARE(s.w->studioShell()->factoryAskView(), next.data());
    QVERIFY(next->stop());
    QVERIFY(page->create());
    QVERIFY(s.w->studioShell()->factoryAskView() != next.data());
}

// Ruling 347: the login ended while eight songs were under way. The person didn't press Stop, so the three other songs are not given up:
// Resume and Stop are there, a new request brings the batch back, and closing the studio asks.
void TestMg4850CloseBatch::loginEndIsNotLost() {
    Stage s;
    s.begin();
    if (QTest::currentTestFailed()) return;
    s.valve->loginEnds = true;
    s.finish();
    s.valve->loginEnds = false;
    QCOMPARE(s.v->runState(), QStringLiteral("stopped"));
    QCOMPARE(s.v->runCode(), QStringLiteral("factory.login"));
    QVERIFY(!s.v->stopAsked());
    QVERIFY(s.v->stopButton()->isEnabled() && s.v->pauseButton()->isEnabled() && s.v->pauseButton()->text().remove(QLatin1Char('&')).contains(QStringLiteral("Resume")));
    s.v->close();
    QVERIFY(s.v && !s.v->isVisible() && s.show->isVisible());
    QVERIFY(!s.w->studioShell()->composePage()->create());
    QVERIFY(s.v && s.v->isVisible());
    QCOMPARE(s.w->studioShell()->factoryAskView(), s.v.data());
    Answer a(QString(), Qt::Key_Escape);
    QVERIFY(!s.w->close());
    QCOMPARE(a.asked, 1);
    QCOMPARE(a.text, QStringLiteral("3 songs of this batch were never tried. They aren't sent until you press Resume. 8 other songs ended without a song; Resume "
                                   "doesn't send them again."));
    QCOMPARE(s.valve->started.load(), 12);
    s.v->pauseButton()->click();
    QVERIFY(s.v->waitIdle(60000));
    QCOMPARE(s.valve->started.load(), 15);  // the three, once each; the eight refused ones not again
    QVERIFY(!s.v->waitsForPerson());
}

// Release is pressed while Claude Code isn't connected. The release is on record, so Release is gone; Resume goes on, and Stop lets it go.
// A done batch isn't kept, and nothing says that it is.
void TestMg4850CloseBatch::refusedReleaseIsNotLost() {
    for (const bool letGo : {false, true}) {
        Stage s;
        s.beginPilot();
        if (QTest::currentTestFailed()) return;
        s.valve->noProgram = true;
        QVERIFY(s.v->release());
        QVERIFY(s.v->waitIdle(60000));
        s.valve->noProgram = false;
        QCOMPARE(s.v->runState(), QStringLiteral("refused"));
        QCOMPARE(s.valve->started.load(), 4);
        QVERIFY(s.v->stopButton()->isEnabled() && s.v->pauseButton()->isEnabled() && s.v->pauseButton()->text().remove(QLatin1Char('&')).contains(QStringLiteral("Resume")));
        {
            Answer a(QString(), Qt::Key_Escape);
            QVERIFY(!s.w->close());
            QCOMPARE(a.asked, 1);
            QCOMPARE(a.text, QStringLiteral("11 songs of this batch were never tried. They aren't sent until you press Resume."));
        }
        if (letGo) {
            s.v->stopButton()->click();
            Answer a(QString(), Qt::Key_Escape);
            QVERIFY(s.w->close());
            QCOMPARE(a.asked, 0);
            QCOMPARE(s.valve->started.load(), 4);
            continue;
        }
        s.v->pauseButton()->click();
        QVERIFY(s.v->waitIdle(60000));
        QVERIFY2(s.v->runState() == "done", qPrintable(s.v->statusText()));
        QCOMPARE(s.valve->started.load(), 15);
        s.w->statusBar()->clearMessage();
        s.v->close();
        QVERIFY2(!s.w->statusBar()->currentMessage().contains(QStringLiteral("kept")), qPrintable(s.w->statusBar()->currentMessage()));
        QTRY_VERIFY_WITH_TIMEOUT(!s.v && !s.show->isVisible(), 5000);
    }
}

// The login ended, then Windows ended the session: the box at the next start names the songs that ended without a song too.
void TestMg4850CloseBatch::startBoxCountsSongsWithoutResult() {
    QTemporaryDir d;
    {
        Stage s({}, d.path());
        s.begin();
        if (QTest::currentTestFailed()) return;
        s.valve->loginEnds = true;
        s.finish();
        int notUsed = 0;
        emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
        s.w.reset();
    }
    Stage next({}, d.path());
    QToolButton* notice = noticeButton(next);
    QVERIFY(notice && notice->isVisible());
    Answer a(QStringLiteral("Back"));
    notice->click();
    QCOMPARE(a.asked, 1);
#ifndef Q_OS_MACOS  // a message box has no title there
    QCOMPARE(a.title, QStringLiteral("A batch of songs isn't finished"));
#endif
    QVERIFY2(a.info.contains(QStringLiteral("Songs never tried: 3 of 15. Songs that ended without a song: 8.")), qPrintable(a.info));
    QCOMPARE(next.valve->started.load(), 0);
}

// Eight replies are cut off at the output limit: paid, held, and sent by no Resume. The question and the next start name them.
void TestMg4850CloseBatch::heldSongsAreNamed() {
    QTemporaryDir d;
    {
        Stage s({}, d.path());
        s.begin();
        if (QTest::currentTestFailed()) return;
        s.valve->cutOff = true;
        QVERIFY(s.v->pause());
        s.finish();
        QCOMPARE(s.v->runState(), QStringLiteral("paused"));
        Answer a(QString(), Qt::Key_Escape);
        QVERIFY(!s.w->close());
        QCOMPARE(a.asked, 1);
        QVERIFY2(a.text.contains(QStringLiteral("8 other songs are held: Claude refused them or their reply isn't complete. Resume doesn't send them again.")),
                 qPrintable(a.text));
        int notUsed = 0;
        emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
        s.w.reset();
    }
    Stage next({}, d.path());
    QToolButton* notice = noticeButton(next);
    QVERIFY(notice && notice->isVisible());
    Answer a(QStringLiteral("Back"));
    notice->click();
    QCOMPARE(a.asked, 1);
    QVERIFY2(a.info.contains(QStringLiteral("Songs that are held (refused by Claude, or the reply isn't complete): 8.")), qPrintable(a.info));
    QCOMPARE(next.valve->started.load(), 0);
}

// Stop is pressed while Claude Code is being looked for, and then the start is refused: Resume is there, as the words say.
void TestMg4850CloseBatch::stopDuringARefusedStart() {
    Stage s;
    s.beginPilot();
    if (QTest::currentTestFailed()) return;
    s.valve->noProgram = true;
    s.valve->slowProgram = true;
    s.valve->set(false);
    QVERIFY(s.v->release());
    QVERIFY(s.v->running());
    QVERIFY(s.v->stop());
    s.finish();
    QCOMPARE(s.v->runState(), QStringLiteral("stopped"));
    QCOMPARE(s.v->runCode(), QStringLiteral("factory.route_unavailable"));
    QVERIFY2(s.v->statusText().contains(QStringLiteral("until you press Resume")), qPrintable(s.v->statusText()));
    QVERIFY(s.v->pauseButton()->isEnabled() && s.v->pauseButton()->text().remove(QLatin1Char('&')).contains(QStringLiteral("Resume")));
    QCOMPARE(s.valve->started.load(), 4);
}

// The login ended during the pilot: Release is off, so the question names Resume first, and that way works without a send.
void TestMg4850CloseBatch::pilotThatEndedNamesResumeFirst() {
    Stage s;
    SimpleComposePage* page = s.w->studioShell()->composePage();
    page->promptEdit()->setPlainText(QStringLiteral("make 15 funk songs"));
    QVERIFY(page->create());
    s.v = s.w->studioShell()->factoryAskView();
    s.valve->set(false);
    s.valve->loginEnds = true;
    QVERIFY(s.v && s.v->approve());
    QTRY_VERIFY2_WITH_TIMEOUT(s.valve->started.load() == 4, said(s.valve->started.load(), s.v->runState() + ": " + s.v->statusText()), 60000);
    s.finish();
    s.valve->loginEnds = false;
    QCOMPARE(s.v->runState(), QStringLiteral("stopped"));
    Answer a(QString(), Qt::Key_Escape);
    QVERIFY(!s.w->close());
    QCOMPARE(a.asked, 1);
    QCOMPARE(a.text, QStringLiteral("11 more songs wait for your Release. Press Resume first, then Release. 4 other songs ended without a song; Resume "
                                   "doesn't send them again."));
    s.v->pauseButton()->click();
    QVERIFY(s.v->waitIdle(60000));
    QVERIFY2(s.v->runState() == "waiting_for_release", qPrintable(s.v->statusText()));
    QCOMPARE(s.valve->started.load(), 4);
}

// After Stop a new request takes the place of the batch. Nothing in the status bar still says that "Show the batch" brings it back.
void TestMg4850CloseBatch::stoppedBatchGivesWayQuietly() {
    for (const bool hidden : {false, true}) {
        Stage s;
        s.beginPilot();
        if (QTest::currentTestFailed()) return;
        QVERIFY(s.v->stop());
        const QString kept = QStringLiteral("Show the batch brings it back");
        if (hidden) {
            s.v->close();
            QVERIFY2(s.w->statusBar()->currentMessage().contains(kept), qPrintable(s.w->statusBar()->currentMessage()));
        }
        const QPointer<FactoryAskView> old = s.v;
        const QString folder = QDir::toNativeSeparators(s.v->runDir());
        QVERIFY(s.w->studioShell()->composePage()->create());
        QCOMPARE(s.w->statusBar()->currentMessage(), QStringLiteral("The songs of the earlier batch stay in %1.").arg(folder));
        QVERIFY(s.w->studioShell()->factoryAskView() != old.data());
        QVERIFY2(!s.w->statusBar()->currentMessage().contains(kept), qPrintable(s.w->statusBar()->currentMessage()));
        QVERIFY(!s.show->isVisible() && !s.stop->isVisible());
    }
}

// The login ended, and another program goes on with the folder: the question doesn't say that nothing is sent.
void TestMg4850CloseBatch::batchMadeElsewhereIsSaid() {
    Stage s;
    s.begin();
    if (QTest::currentTestFailed()) return;
    s.valve->loginEnds = true;
    s.finish();
    const fs::path lock = pathFromUtf8(s.v->runDir().toStdString()) / "runner.lock";
    QVERIFY(!fs::exists(lock));
    put(lock, R"({"pid":1,"start_time":"x","host":"another-computer.test","owner":"other","epoch":9,"heartbeat_at":)" +
                  std::to_string(QDateTime::currentSecsSinceEpoch()) + "}");
    Answer a(QString(), Qt::Key_Escape);
    QVERIFY(!s.w->close());
    QCOMPARE(a.asked, 1);
    QCOMPARE(a.text, QStringLiteral("The Run page or another program is making this batch. It may go on sending songs to Claude Code."));
    fs::remove(lock);
}

// The person calls the log-off off. The window says who paused the batch, and closing the studio asks again at once.
void TestMg4850CloseBatch::calledOffSessionEndAsksAgain() {
    Stage s;
    s.begin();
    if (QTest::currentTestFailed()) return;
    int notUsed = 0;
    emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
    const QString why = QStringLiteral("Windows was closing, so the batch was paused. Press Resume to go on.");
    QVERIFY2(s.v->statusText().startsWith(why), qPrintable(s.v->statusText()));
    const auto named = [&s] { return QSettings(s.d.filePath("settings.ini"), QSettings::IniFormat).value(QStringLiteral("factory/heldBatches")).toStringList(); };
    QCOMPARE(named(), QStringList{s.v->runDir()});
    QTest::keyClick(s.w.get(), Qt::Key_Shift);
    QVERIFY(named().isEmpty());  // Windows didn't end the session, so no later start says that it did
    {
        Answer a(QString(), Qt::Key_Escape);
        QVERIFY(!s.w->close());
        QCOMPARE(a.asked, 1);
    }
    s.finish();
    QCOMPARE(s.v->runState(), QStringLiteral("paused"));
    QVERIFY2(s.v->statusText().startsWith(why), qPrintable(s.v->statusText()));
    QCOMPARE(s.valve->started.load(), 12);
    s.v->pauseButton()->click();
    QVERIFY(s.v->waitIdle(60000));
    QCOMPARE(s.valve->started.load(), 15);
}

// Nobody pressed a key within the minute: closing asks again, but the batch stays named, because the log-off may only be slow.
void TestMg4850CloseBatch::slowLogOffStaysNamed() {
    Stage s;
    s.w->setSessionEndWaitForTest(100);
    s.begin();
    if (QTest::currentTestFailed()) return;
    int notUsed = 0;
    emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
    QTest::qWait(500);
    QCOMPARE(QSettings(s.d.filePath("settings.ini"), QSettings::IniFormat).value(QStringLiteral("factory/heldBatches")).toStringList(), QStringList{s.v->runDir()});
    Answer a(QString(), Qt::Key_Escape);
    QVERIFY(!s.w->close());
    QCOMPARE(a.asked, 1);
}

// A second log-off soon after the first: the end of the first one's minute doesn't make the studio ask during the second.
void TestMg4850CloseBatch::laterLogOffIsNotCutShort() {
    Stage s;
    s.w->setSessionEndWaitForTest(6000);
    s.begin();
    if (QTest::currentTestFailed()) return;
    int notUsed = 0;
    emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
    QTest::qWait(4000);
    emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
    QTest::qWait(3000);  // the first one's time is over, the second one's is not
    Answer a(QString(), Qt::Key_Escape);
    QVERIFY(s.w->close());
    QCOMPARE(a.asked, 0);
}

// The studio waits for the songs under way in order to close, and the person presses Continue on the Run page: it stays open.
void TestMg4850CloseBatch::continueKeepsTheStudioOpen() {
    Stage s;
    const fs::path root = pathFromUtf8(s.d.path().toStdString()), run = root / "page-run";
    startRunPage(s, root, run);
    if (QTest::currentTestFailed()) return;
    auto* page = s.w->findChild<FactoryRunPage*>();
    Answer a(kStop);
    QVERIFY(!s.w->close());
    QCOMPARE(a.asked, 1);
    QVERIFY(page->stopAsked());
    QVERIFY(page->resume());
    QVERIFY2(s.w->statusBar()->currentMessage().startsWith(QStringLiteral("The studio stays open")), qPrintable(s.w->statusBar()->currentMessage()));
    QTRY_VERIFY_WITH_TIMEOUT(!page->running(), 60000);
    QTest::qWait(500);
    QVERIFY(s.w->isVisible());
    QCOMPARE(attempts(run), 3);
}

// The folder refuses the STOP file at first. The words say "Try Stop again", so both Stop buttons can be pressed again; closing the studio
// names the reason too.
void TestMg4850CloseBatch::stopCanBeTriedAgain() {
    {
        bool full = true;
        Stage s([&full](const fs::path& run, const std::string& name, bool on) { return full ? refuses(run, name, on) : fac::setFlag(run, name, on); });
        s.begin();
        if (QTest::currentTestFailed()) return;
        const fs::path mark = pathFromUtf8(s.v->runDir().toStdString()) / "STOP";
        {
            Answer a(kKeep);
            s.v->close();
        }
        s.stop->click();
        QVERIFY2(s.w->statusBar()->currentMessage().contains(QStringLiteral("Try Stop again")), qPrintable(s.w->statusBar()->currentMessage()));
        QVERIFY(s.stop->isVisible() && s.stop->isEnabled());
        s.w->statusBar()->clearMessage();
        QVERIFY(!s.w->close());
        QVERIFY2(s.w->statusBar()->currentMessage().contains(QLatin1String(kRefused)), qPrintable(s.w->statusBar()->currentMessage()));
        full = false;
        s.stop->click();
        QVERIFY(fs::exists(mark) && !s.stop->isEnabled());
        s.finish();
        QCOMPARE(s.valve->started.load(), 12);
    }
    Stage t(refuses);  // the window itself, after the last song has ended
    t.begin();
    if (QTest::currentTestFailed()) return;
    QVERIFY(t.v->stop());
    t.finish();
    QCOMPARE(t.v->runState(), QStringLiteral("stopped"));
    QVERIFY(t.v->statusText().contains(QStringLiteral("Try Stop again")) && t.v->stopButton()->isEnabled());
    QCOMPARE(t.valve->started.load(), 12);
}

// Stop holds eight songs right before Claude Code starts. The window says how many, that Resume doesn't make them, and where one can be made;
// that way works: the Run page fills in the files of the batch by itself and makes the one chosen song.
void TestMg4850CloseBatch::lastMomentStopNamesTheRunPage() {
    Stage s;
    s.begin();
    if (QTest::currentTestFailed()) return;
    s.valve->lastLook = true;
    QVERIFY(s.v->stop());
    s.finish();
    QCOMPARE(s.v->runState(), QStringLiteral("stopped"));
    const QString said = s.v->statusText();
    QVERIFY2(said.contains(QStringLiteral("8 songs were held right before Claude Code started. Nothing was sent for them, and Resume doesn't make them.")) &&
                 said.contains(QStringLiteral("press Continue on the Run page, choose the song and press Rerun this cell")),
             qPrintable(said));

    const fs::path run = pathFromUtf8(s.v->runDir().toStdString());
    const int before = attempts(run);
    s.w->findChild<FactoryPanel*>()->setRunDir(s.v->runDir());
    auto* page = s.w->findChild<FactoryRunPage*>();
    QVERIFY(page && page->resume());
    int row = -1;
    for (int i = 0; i < page->cells()->rowCount() && row < 0; ++i)
        if (page->cells()->item(i, 3)->text() == QLatin1String("refused")) row = i;
    QVERIFY(row >= 0);
    page->cells()->selectRow(row);
    auto* again = page->findChild<QPushButton*>(QStringLiteral("factoryRerun"));
    QVERIFY(again && again->isEnabled());
    again->click();
    QTRY_VERIFY_WITH_TIMEOUT(!page->running(), 60000);
    QCOMPARE(attempts(run), before + 1);
    QVERIFY2(page->cells()->item(row, 3)->text() == "replied", qPrintable(page->runStateText()));

    // Continue ended the Stop of this window too: the batch can be given up here without sending its last three songs.
    const int started = s.valve->started;
    const QPointer<FactoryAskView> old = s.v;
    QVERIFY(!s.w->studioShell()->composePage()->create());
    QVERIFY2(old && old->statusText().startsWith(QStringLiteral("Continue was pressed on the Run page")), qPrintable(old ? old->statusText() : QString()));
    QVERIFY(old->stopButton()->isEnabled() && old->pauseButton()->isEnabled());
    old->stopButton()->click();
    QVERIFY(old->stopAsked());
    QVERIFY(s.w->studioShell()->composePage()->create());
    QVERIFY(s.w->studioShell()->factoryAskView() != old.data());
    QCOMPARE(s.valve->started.load(), started);
}

// A batch folder from before this feature has no arm.json: the Run page opens it and leaves the person's own files in its fields, and the
// window names the command, not a way that isn't there.
void TestMg4850CloseBatch::folderWithoutArmFileIsAsBefore() {
    Stage s;
    s.begin();
    if (QTest::currentTestFailed()) return;
    const fs::path run = pathFromUtf8(s.v->runDir().toStdString());
    QVERIFY(fs::remove(run / "arm.json"));
    s.valve->lastLook = true;
    QVERIFY(s.v->stop());
    s.finish();
    QVERIFY2(s.v->statusText().contains(QStringLiteral("To make such a song, use the command factory rerun.")) &&
                 !s.v->statusText().contains(QStringLiteral("press Continue on the Run page")),
             qPrintable(s.v->statusText()));
    auto* page = s.w->findChild<FactoryRunPage*>();
    auto* arm = page->findChild<QLineEdit*>(QStringLiteral("factoryArmFile"));
    auto* cells = page->findChild<QLineEdit*>(QStringLiteral("factoryPoolFile"));
    const QString mine = QString::fromStdString(pathToUtf8(pathFromUtf8(s.d.path().toStdString()) / "arm.json"));
    arm->setText(mine);
    cells->setText(QString::fromStdString(pathToUtf8(run / "cells.json")));
    s.w->findChild<FactoryPanel*>()->setRunDir(s.v->runDir());
    QCOMPARE(arm->text(), mine);
    QCOMPARE(page->cells()->rowCount(), 15);
    QVERIFY(page->resume());
    QVERIFY2(page->plan(), qPrintable(page->runStateText()));
    QCOMPARE(s.valve->started.load(), 12);
}

// Two batches at the end of the Windows session: both are held before the file of the first is written, which can take long.
void TestMg4850CloseBatch::sessionEndHoldsAllFirst() {
    FactoryRunPage* page = nullptr;
    int written = 0;
    bool otherHeld = false;
    Stage s([&](const fs::path& run, const std::string& name, bool on) {
        if (on && name == "PAUSE" && ++written == 1) otherHeld = page && page->pauseAsked();
        return fac::setFlag(run, name, on);
    });
    s.begin();
    if (QTest::currentTestFailed()) return;
    const fs::path root = pathFromUtf8(s.d.path().toStdString());
    startRunPage(s, root, root / "page-run");
    if (QTest::currentTestFailed()) return;
    page = s.w->findChild<FactoryRunPage*>();
    int notUsed = 0;
    emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
    QCOMPARE(written, 1);
    QVERIFY(otherHeld);
    QVERIFY(s.v->pauseAsked() && page->pauseAsked());
    s.valve->set(true);
    s.w.reset();
    QCOMPARE(s.valve->started.load(), 12);
    QCOMPARE(attempts(root / "page-run"), 1);
}

// Ruling 319: a run of the Run page whose page is not shown is in the status bar, and closing the studio asks about it too, also when
// its panel is in a window of its own.
void TestMg4850CloseBatch::runPageStaysInSight() {
    Stage s;
    const fs::path root = pathFromUtf8(s.d.path().toStdString()), run = root / "page-run";
    put(root / "slow.json", "{\"schema\":\"mg.factory.mock/1\",\"default\":{\"text\":\"SONG \\\"x\\\"\\nEND OF SONG\\n\",\"delay_ms\":8000}}");
    put(root / "slow-arm.json", R"({"schema":"mg.factory.arm/1","route":"mock","model":"mock","mock":"slow.json"})");
    std::string cells;
    for (int i = 1; i <= 12; ++i)
        cells += std::string(i > 1 ? "," : "") + R"({"number":)" + std::to_string(i) + R"(,"title":"Song )" + std::to_string(i) +
                 R"(","brief":"a made-up song number )" + std::to_string(i) + R"(","seed":)" + std::to_string(i) + "}";
    put(root / "cells.json", R"({"schema":"mg.factory.cells/1","cells":[)" + cells + "]}");
    auto* panel = s.w->findChild<FactoryPanel*>();
    auto* page = s.w->findChild<FactoryRunPage*>();
    QVERIFY(panel && page);
    auto* show = s.w->statusBar()->findChild<QToolButton*>(QStringLiteral("showRunPageBatchButton"));
    auto* stop = s.w->statusBar()->findChild<QToolButton*>(QStringLiteral("stopRunPageBatchButton"));
    QVERIFY(show && stop && !show->isVisible());
    panel->setRunDir(QString::fromStdString(pathToUtf8(run)));
    page->findChild<QLineEdit*>(QStringLiteral("factoryArmFile"))->setText(QString::fromStdString(pathToUtf8(root / "slow-arm.json")));
    page->findChild<QLineEdit*>(QStringLiteral("factoryPoolFile"))->setText(QString::fromStdString(pathToUtf8(root / "cells.json")));
    page->findChild<QSpinBox*>(QStringLiteral("factoryJobs"))->setValue(2);
    QVERIFY2(page->plan(), qPrintable(page->runStateText()));
    QVERIFY2(page->start(), qPrintable(page->runStateText()));
    // Two jobs, so two. Not ">= 2": in a run's first moment its log isn't there yet, and then every song counts as started (12).
    QTRY_VERIFY2_WITH_TIMEOUT(attempts(run) == 2, said(attempts(run), page->runStateText()), 60000);
    QTRY_VERIFY_WITH_TIMEOUT(show->isVisible() && stop->isVisible(), 5000);  // the page was never opened

    show->click();
    QTRY_VERIFY_WITH_TIMEOUT(page->inSight(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(!show->isVisible() && !stop->isVisible(), 5000);
    for (QWidget* p = page; p; p = p->parentWidget())
        if (auto* dock = qobject_cast<QDockWidget*>(p)) {
            dock->setFloating(true);  // a window of its own, then closed
            Answer a(kKeep);
            dock->close();
            break;
        }
    QTRY_VERIFY_WITH_TIMEOUT(show->isVisible() && stop->isVisible(), 5000);
    {
        Answer a(QString(), Qt::Key_Escape);
        QVERIFY(!s.w->close());
        QCOMPARE(a.asked, 1);
        QVERIFY2(a.text.contains(QStringLiteral("not made yet")) && !a.buttons.contains(kKeep), qPrintable(a.text));
        QVERIFY(page->running() && !page->stopAsked());
    }
    stop->click();
    const int started = attempts(run);
    QVERIFY(started < 12);
    QVERIFY(!s.w->close());  // Stop was asked already: no question, and the studio waits for the songs under way
    QTRY_VERIFY_WITH_TIMEOUT(!s.w->isVisible(), 60000);
    QVERIFY(!page->running());
    QCOMPARE(attempts(run), started);
}

// Ruling 319: a Run page in a window of its own asks the same question; Enter and Esc change nothing.
void TestMg4850CloseBatch::runPageWindowAsks() {
    QTemporaryDir d;
    const fs::path root = pathFromUtf8(d.path().toStdString()), run = root / "run";
    put(root / "mock.json", "{\"schema\":\"mg.factory.mock/1\",\"default\":{\"text\":\"SONG \\\"x\\\"\\nEND OF SONG\\n\"}}");
    put(root / "arm.json", R"({"schema":"mg.factory.arm/1","route":"mock","model":"mock","mock":"mock.json"})");
    put(root / "cells.json", R"({"schema":"mg.factory.cells/1","cells":[{"number":1,"title":"A","brief":"made-up a","seed":1},)"
                             R"({"number":2,"title":"B","brief":"made-up b","seed":2},{"number":3,"title":"C","brief":"made-up c","seed":3}]})");
    auto valve = std::make_shared<Valve>();
    valve->set(false);
    FactoryPanel panel(nullptr, d.filePath(QStringLiteral("settings.ini")));
    auto* page = new FactoryRunPage(
        [valve](const fac::Arm& arm, const fs::path&) -> Result<std::unique_ptr<fac::Route>> {
            auto inner = fac::makeMockRoute(arm);
            if (!inner.ok()) return inner;
            return Result<std::unique_ptr<fac::Route>>(std::make_unique<ValveRoute>(std::move(inner.value()), valve));
        },
        &panel);
    panel.setRunPage(page);
    panel.setRunDir(QString::fromStdString(pathToUtf8(run)));
    page->findChild<QLineEdit*>(QStringLiteral("factoryArmFile"))->setText(QString::fromStdString(pathToUtf8(root / "arm.json")));
    page->findChild<QLineEdit*>(QStringLiteral("factoryPoolFile"))->setText(QString::fromStdString(pathToUtf8(root / "cells.json")));
    page->findChild<QSpinBox*>(QStringLiteral("factoryJobs"))->setValue(1);
    panel.show();
    page->bringForward();
    QVERIFY(page->plan());
    QVERIFY2(page->start(), qPrintable(page->runStateText()));
    QTRY_VERIFY2_WITH_TIMEOUT(valve->started.load() == 1, said(valve->started.load(), page->runStateText()), 60000);
    for (int key : {int(Qt::Key_Return), int(Qt::Key_Escape)}) {
        Answer a(QString(), key);
        QVERIFY(!panel.close());
        QCOMPARE(a.asked, 1);
        QCOMPARE(a.text, QStringLiteral("2 songs of this batch are not made yet. They will go on being sent to Claude Code."));
        QCOMPARE(a.info, QStringLiteral("1 song has already started; it finishes first and can still cost."));
        QVERIFY(panel.isVisible() && page->running() && !page->stopAsked());
    }
    Answer a(kStop);
    QVERIFY(panel.close());
    QCOMPARE(a.asked, 1);
    valve->set(true);
    QTRY_VERIFY_WITH_TIMEOUT(!page->running(), 60000);
    QCOMPARE(valve->started.load(), 1);
}

MG_QTEST_MAIN(test_mg4850_close_batch, TestMg4850CloseBatch)
#include "test_mg4850_close_batch.moc"
