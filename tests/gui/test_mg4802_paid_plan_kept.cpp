// MG-4802: every answer of the paid Compose is on this computer before it is used, and the person makes the song from it later
// without a second request. The person's way: the studio window offscreen, a scripted MOCK adapter behind the window's real
// provider chain. Every file lies in the test's own temporary folder; keys are fake; nothing is contacted.
#include "mg_test_main.h"
#include <QAction>
#include <QDir>
#include <QDirIterator>
#include <QListWidget>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QtTest>
#include <atomic>
#include <map>

#include "ai_answer_box.h"
#include "kept_plans.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/shell/notifications.h"
#include "notification_area.h"

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace mg;
using namespace mg::gui;

namespace {
const char* kFakeKey = "sk-ant-api03-FAKEFAKEFAKE-mg4802-kept-00000000000000-QE01";
const char* kPlan = R"({"title":"Night Drive","genre":"synthwave","tempo":100,"key":{"tonic":4,"scale":"minor"},"meter":[4,4],"sections":[{"label":"intro","bars":4,"energy":0.3},{"label":"chorus","bars":8,"energy":0.8}],"tracks":[{"role":"drums","engine":"drums_rock"},{"role":"bass","engine":"bass_octave"},{"role":"lead","engine":"contour_wave"}]})";
std::string tooFast() { return std::string(kPlan).replace(std::string(kPlan).find("100"), 3, "999"); }  // refused by the plan check
const char* kChildDir = "MG_4802_CHILD_DIR";

class MemoryStore : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory"; }
};

MainWindow::Options opts(const QDir& d, const QString& shell = QStringLiteral("studio2"), bool inFolder = true) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shell;
    if (inFolder) o.workspaceDir = d.filePath("compose.mgworkspace");
    o.credentialStore = std::make_shared<MemoryStore>();
    o.credentialTarget = "MidiGenesis/test-mg4802-memory";
    return o;
}

using Answers = std::function<std::string(int request)>;  // request counts from 1; runs on the job's thread
struct ScriptedMock : ai::ModelProvider {
    ScriptedMock(ai::ProviderCapabilities c, Answers a, std::atomic<int>& n) : caps(c), answers(std::move(a)), sends(n) {}
    std::string name() const override { return "mock-plans"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return caps; }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.model = served.empty() ? req.model : served;
        r.providerKind = caps.kind;
        r.stopReason = ai::StopReason::EndTurn;
        r.text = answers(++sends);
        return r;
    }
    ai::ProviderCapabilities caps;
    std::string served;  // MG-4969: the model that the answer names; empty = the one that was asked
    Answers answers;
    std::atomic<int>& sends;
};

struct Studio {
    std::atomic<int> sends{0};
    int consents = 0;
    std::string served;
    MainWindow w;
    Studio(const QDir& d, Answers answers, const QString& shell = QStringLiteral("studio2"), bool inFolder = true) : w(opts(d, shell, inFolder)) {
        w.providerFactory().setAdapterBuilder([this, answers](const qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
            auto caps = ai::claudeCapabilities();
            if (spec.claude) caps.maxOutputTokens = spec.claude->maxTokens;  // a chain of another AI is built too (MG-4844), never sent by this MOCK
            auto mock = std::make_unique<ScriptedMock>(caps, answers, sends);
            mock->served = served;
            return mock;
        });
        auto* m = w.models();
        m->setProvider(qt::ProviderChoice::Claude);
        (void)m->setProviderModel("test-model");
        m->setProviderEndpoint("http://127.0.0.1:9");  // never contacted: the adapter is a MOCK
        m->setNetworkMode(qt::NetworkMode::LocalOnly);
        (void)m->saveApiKey(kFakeKey);
        w.setConsentPrompter([this](const qt::ConsentRequest&) {
            ++consents;
            return qt::ConsentScope::Session;
        });
        w.show();
        QTest::qWait(50);
    }
    int compose() { return w.composeWithProvider("synthwave at 100 bpm in E minor", 3, "Night Drive"); }
    bool ends(int id, const char* state) {
        if (id <= 0 || !w.jobs()->waitFor(id, 60000)) return false;
        for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();  // the window's own answer to the end of the job
        return w.jobs()->state(id) == QLatin1String(state);
    }
    const shell::Notice* notice() {
        auto* hub = w.findChild<NotificationHub*>();
        if (!hub) return nullptr;
        for (const auto& n : hub->center().notices())
            if (n.key == shell::kPlanKeptKey && !n.resolved) return &n;
        return nullptr;
    }
    KeptPlansWindow* open() {
        w.findChild<QAction*>("actionKeptPlans")->trigger();
        return w.findChild<KeptPlansWindow*>();
    }
};

std::vector<std::string> texts(const QDir& d, const QString& pattern) {
    std::vector<std::string> out;
    const QDir folder(d.filePath("compose-plans/replies"));
    for (const QString& name : folder.entryList({pattern}, QDir::Files, QDir::Name)) {
        QFile f(folder.filePath(name));
        if (f.open(QIODevice::ReadOnly)) out.push_back(f.readAll().toStdString());
    }
    return out;
}
std::vector<std::string> unused(const QDir& d) { return texts(d, "call-*.txt"); }
std::vector<std::string> used(const QDir& d) { return texts(d, "used-call-*.txt"); }
std::string title(MainWindow& w) { return w.document()->comp().title; }
// The first file below a folder that holds the plan or its title; "" when none does.
QString fileWithTheAnswer(const QString& folder) {
    QDirIterator it(folder, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QFile f(it.next());
        if (!f.open(QIODevice::ReadOnly)) return "not readable: " + f.fileName();
        if (f.readAll().contains("Night Drive")) return f.fileName();
    }
    return {};
}
}  // namespace

class TestMg4802PaidPlanKept : public QObject {
    Q_OBJECT
private slots:
    // The first answer is refused by the plan check. When the second request leaves, the first one is on disk already.
    void keptBeforeTheCheck() {
        QTemporaryDir t;
        const QDir d(t.path());
        std::vector<std::string> atSecond;
        Studio s(d, [&](int request) {
            if (request == 1) return tooFast();
            atSecond = unused(d);
            return std::string(kPlan);
        });
        QVERIFY(s.ends(s.compose(), "done"));
        QCOMPARE(s.sends.load(), 2);
        QCOMPARE(atSecond, std::vector<std::string>{tooFast()});
        QCOMPARE(used(d).size(), std::size_t(2));
        QCOMPARE(title(s.w), std::string("Night Drive"));
    }

    // MG-4707: Compose asks no folder question. The song has no folder, and while the paid answer is on its way the person opens the
    // folder of another song, another project or a new song. The answer lands in none of them: it is kept, and so is its song.
    void answerNeverLandsInAnotherSong_data() {
        QTest::addColumn<QString>("meanwhile");
        for (const char* what : {"the folder of another song", "another project", "a new song"}) QTest::newRow(what) << QString(what);
    }
    void answerNeverLandsInAnotherSong() {
        QFETCH(QString, meanwhile);
        QTemporaryDir t, elsewhere;
        const QDir d(t.path());
        const QString folder = QDir(elsewhere.path()).filePath("other.mgworkspace"), project = QDir(elsewhere.path()).filePath("other.mgproj");
        const auto named = [](const char* title) {
            Composition c;
            c.title = title;
            return c;
        };
        {
            StudioDocument other;
            QVERIFY(other.attachWorkspace(folder, "Other").ok());
            QVERIFY(other.setComposition(named("Other"), "seed") && other.flushAutosave());
        }
        QVERIFY(saveProject(project.toStdString(), named("Other")).ok());
        Studio* at = nullptr;
        bool opened = false;
        Studio s(d, [&](int) {
            QMetaObject::invokeMethod(&at->w, [&] {
                opened = meanwhile == "another project" ? at->w.openProject(project).ok()
                         : meanwhile == "a new song"    ? at->w.newSongCommand().ok()
                                                        : at->w.openSongWorkspace(folder, "Other").ok();
            }, Qt::BlockingQueuedConnection);
            return std::string(kPlan);
        }, QStringLiteral("studio2"), false);
        at = &s;
        QVERIFY(s.w.document()->setComposition(named("Mine"), "seed"));
        QVERIFY(s.w.saveProjectAs(d.filePath("mine.mgproj")).ok());  // else the window asks about the unsaved project
        QVERIFY(!s.w.document()->workspaceService());
        const int job = s.compose();
        QVERIFY(s.ends(job, "done"));
        QVERIFY(opened);
        QCOMPARE(s.sends.load(), 1);
        const std::string shown = title(s.w);
        QVERIFY2(shown != "Night Drive" && (meanwhile == "a new song" || shown == "Other"), shown.c_str());
        QCOMPARE(s.w.keptSongJob(), std::optional<int>(job));
        QCOMPARE(unused(d).size() + used(d).size(), std::size_t(1));  // the paid answer has its place
        QVERIFY(s.w.document()->flushAutosave() || !s.w.document()->workspaceService());
        QCOMPARE(fileWithTheAnswer(elsewhere.path()), QString());
        QCOMPARE(loadProject(project.toStdString())->title, std::string("Other"));
        QCOMPARE(loadProject(d.filePath("mine.mgproj").toStdString())->title, std::string("Mine"));
    }

    // Cancel is pressed when the answer is on its way back. The person then reads the plan and makes its song: no request.
    void lateCancelKeepsThePlan() {
        QTemporaryDir t;
        const QDir d(t.path());
        int job = 0;
        Studio* at = nullptr;
        Studio s(d, [&](int) {
            QMetaObject::invokeMethod(&at->w, [&] { at->w.jobs()->cancel(job); }, Qt::BlockingQueuedConnection);
            return std::string(kPlan);
        });
        at = &s;
        const std::string before = title(s.w);
        job = s.compose();
        QVERIFY(s.ends(job, "cancelled"));
        QCOMPARE(title(s.w), before);
        QCOMPARE(unused(d), std::vector<std::string>{kPlan});
        const auto* n = s.notice();
        QVERIFY(n);
        QCOMPARE(QString::fromStdString(n->title), QString("A paid AI plan is kept"));
        QVERIFY2(QString::fromStdString(n->safe).contains("without asking the AI again"), n->safe.c_str());

        s.w.findChild<NotificationHub*>()->runAction("showKeptPlans", n->id);
        auto* window = s.w.findChild<KeptPlansWindow*>();
        QVERIFY(window && window->isVisible());
        QCOMPARE(window->list()->count(), 1);
        QCOMPARE(window->answer()->bytes(), std::string(kPlan));
        QVERIFY(window->makeButton()->isEnabled());
        window->makeButton()->click();
        QTRY_COMPARE_WITH_TIMEOUT(title(s.w), std::string("Night Drive"), 60000);
        QCOMPARE(s.sends.load(), 1);  // the one that was paid for
        QCOMPARE(s.w.document()->comp().metadata.at("planNote"), std::string("made from a kept plan; nothing was sent"));
        QTRY_VERIFY(!s.notice());
        QCOMPARE(unused(d).size(), std::size_t(0));
        QCOMPARE(used(d), std::vector<std::string>{kPlan});
    }

    // The program is killed after the answer of a real Compose came and before its song is in place: the child's window stands still
    // from the moment the answer leaves the stand-in. The next start names the plan, sends nothing, and its song can be made.
    void killedStudioNamesThePlan() {
        QTemporaryDir t;
        const QDir d(t.path());
        QProcess child;
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QString::fromLatin1(kChildDir), d.path());
        for (const char* name : {"TEMP", "TMP", "TMPDIR"}) env.insert(QString::fromLatin1(name), QDir::toNativeSeparators(d.path()));
        child.setProcessEnvironment(env);
        child.setProcessChannelMode(QProcess::ForwardedChannels);
        child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_mg4802_paid_plan_kept"), QStringLiteral("childGetsAPlanThenWaits")});
        QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
        QTRY_VERIFY_WITH_TIMEOUT(d.exists("arrived.txt") || child.state() == QProcess::NotRunning, 120000);
        QVERIFY2(d.exists("arrived.txt"), "the child ended before the plan came");
        child.kill();
        QVERIFY(child.waitForFinished(30000));
        QCOMPARE(unused(d), std::vector<std::string>{kPlan});

        Studio s(d, [](int) { return std::string(kPlan); });
        QTRY_VERIFY(s.notice());
        QCOMPARE(QString::fromStdString(s.notice()->happened), QString("No song was made from it yet."));
        auto* window = s.open();
        QCOMPARE(window->answer()->bytes(), std::string(kPlan));
        window->makeButton()->click();
        QTRY_COMPARE_WITH_TIMEOUT(title(s.w), std::string("Night Drive"), 60000);
        QCOMPARE(s.sends.load(), 0);
    }
    void childGetsAPlanThenWaits() {
        const QString dir = qEnvironmentVariable(kChildDir);
        if (dir.isEmpty()) QSKIP("started only by killedStudioNamesThePlan");
        const QDir d(dir);
        std::atomic<bool> still{false};  // the window handles no events any more; an earlier answer could become a song before that
        Studio s(d, [&](int) {
            while (!still) QThread::msleep(5);
            return std::string(kPlan);
        });
        QVERIFY(s.compose() > 0);
        QTRY_VERIFY_WITH_TIMEOUT(s.sends.load() == 1, 60000);
        still = true;
        for (int i = 0; i < 1000 && unused(d).empty(); ++i) QThread::msleep(10);  // no events: the song can't be put in place
        QFile f(d.filePath("arrived.txt"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.close();
        QThread::sleep(120);  // killed meanwhile
    }

    // The person deletes a kept plan: No keeps it; Yes takes away its file and its line, and the next start doesn't speak of it.
    void deletedPlanIsGone() {
        QTemporaryDir t;
        const QDir d(t.path());
        {
            int job = 0;
            Studio* at = nullptr;
            Studio s(d, [&](int) {
                QMetaObject::invokeMethod(&at->w, [&] { at->w.jobs()->cancel(job); }, Qt::BlockingQueuedConnection);
                return std::string(kPlan);
            });
            at = &s;
            job = s.compose();
            QVERIFY(s.ends(job, "cancelled"));
            QCOMPARE(unused(d).size(), std::size_t(1));
            const std::string before = title(s.w);
            auto* window = s.open();
            auto* press = window->answer()->findChild<QPushButton*>("aiVerbReplyDelete");
            QVERIFY(press && press->isEnabled());
            QStringList asked;
            bool yes = false;
            window->answer()->setQuestionRunner([&](const QString& question) {
                asked << question;
                return yes;
            });
            press->click();
            QCOMPARE(unused(d).size(), std::size_t(1));
            QCOMPARE(window->list()->count(), 1);
            yes = true;
            press->click();
            QCOMPARE(asked, QStringList(2, "Delete the text of this reply and its file? The song and the record of the call stay."));
            QCOMPARE(texts(d, "*").size(), std::size_t(0));
            QCOMPARE(window->list()->count(), 0);
            QVERIFY(!window->makeButton()->isEnabled());
            QCOMPARE(title(s.w), before);
            QTRY_VERIFY(!s.notice());
        }
        Studio next(d, [](int) { return std::string(kPlan); });
        QTest::qWait(500);
        QVERIFY(!next.notice());
        QCOMPARE(next.open()->list()->count(), 0);
        QCOMPARE(next.sends.load(), 0);
    }

    // No plan that passes the check is known to fail afterwards, so the job here is the test's own; the window's side is the real one.
    void failedComposeKeepsThePlan() {
        QTemporaryDir t;
        const QDir d(t.path());
        Studio s(d, [](int) { return std::string(kPlan); });
        const int id = s.w.startComposeJob("Compose", [](JobContext ctx) -> Result<Composition> {
            ai::StructuredResponse r;
            r.ok = true;
            r.text = kPlan;
            if (!ctx.received(r)) return Error{"test.store", "not stored"};
            return Error{"song.invalid", "planned failure"};
        });
        QVERIFY(s.ends(id, "failed"));
        QCOMPARE(unused(d), std::vector<std::string>{kPlan});
        QVERIFY(s.notice());
        QVERIFY(s.open()->makeButton()->isEnabled());
    }

    // The classic window has no notices: its status line names the kept song (MG-4843), and the plan stays in the list. The lock comes
    // while the request is on its way; a song that is locked before it is not asked for (MG-4883).
    void lockInTheClassicWindow() {
        QTemporaryDir t;
        const QDir d(t.path());
        std::function<void()> whileAsked;
        Studio s(d, [&](int) {
            whileAsked();
            return std::string(kPlan);
        }, "classic");
        auto* doc = s.w.document();
        const auto lock = [doc](bool on) {
            return doc->apply("lock", [on](Composition& c) {
                c.tracks[0].locked = on;
                return okStatus();
            });
        };
        QVERIFY(doc->apply("seed", [](Composition& c) {
            gen::ComposeRequest r;
            r.seed = 5;
            c = gen::composeSong(r).value();
            c.title = "Mine";
            return okStatus();
        }));
        whileAsked = [&] { QMetaObject::invokeMethod(&s.w, [&] { (void)lock(true); }, Qt::BlockingQueuedConnection); };
        QVERIFY(s.ends(s.compose(), "done"));
        QCOMPARE(title(s.w), std::string("Mine"));
        QVERIFY2(s.w.statusText().contains("was changed while it was made"), qPrintable(s.w.statusText()));  // MG-4843: the lock is a change
        QVERIFY2(s.w.statusText().contains("Generate > \"Use the composed song\""), qPrintable(s.w.statusText()));
        s.w.findChild<QAction*>("actionUseComposedSong")->trigger();  // still locked
        QCOMPARE(title(s.w), std::string("Mine"));
        QVERIFY2(s.w.statusText().contains("the song was not replaced"), qPrintable(s.w.statusText()));
        QCOMPARE(unused(d), std::vector<std::string>{kPlan});
        QVERIFY(lock(false));
        s.open()->makeButton()->click();
        QTRY_COMPARE_WITH_TIMEOUT(title(s.w), std::string("Night Drive"), 60000);
        QCOMPARE(s.sends.load(), 1);
    }

    void unwritableFolderSendsNothing() {
        QTemporaryDir t;
        const QDir d(t.path());
        QFile inTheWay(d.filePath("compose-plans"));
        QVERIFY(inTheWay.open(QIODevice::WriteOnly));
        inTheWay.close();
        Studio s(d, [](int) { return std::string(kPlan); });
        QCOMPARE(s.compose(), -1);
        QCOMPARE(s.consents, 0);
        QCOMPARE(s.sends.load(), 0);
        QVERIFY2(s.w.statusText().startsWith("Not sent: the AI's plan could not be kept on this computer"), qPrintable(s.w.statusText()));
    }

    // MG-4612: the text of a denied answer stays off the disk. The window shows it until the studio closes.
    void deniedAnswerNotOnDisk() {
        QTemporaryDir t;
        const QDir d(t.path());
        const std::string prose = "Sure! A synthwave piece sounds lovely (mock prose, not a plan).";
        Studio s(d, [&](int) { return prose; });
        QVERIFY(s.ends(s.compose(), "done"));
        QCOMPARE(texts(d, "*").size(), std::size_t(0));
        QVERIFY(s.notice());
        QCOMPARE(QString::fromStdString(s.notice()->title), QString("A paid AI answer is kept"));
        QVERIFY2(QString::fromStdString(s.notice()->safe).contains("only until you close the studio"), s.notice()->safe.c_str());
        auto* window = s.open();
        QCOMPARE(window->list()->count(), s.sends.load());
        QCOMPARE(window->answer()->bytes(), prose);
        QVERIFY(!window->makeButton()->isEnabled());
    }

    // MG-4969: the plan of another model than the pinned one isn't used by itself, but it was paid for: it is kept like every other one.
    void otherModelPlanKept() {
        QTemporaryDir t;
        const QDir d(t.path());
        {
            QSettings stored(d.filePath("settings.ini"), QSettings::IniFormat);
            auto p = qt::loadProviderSettings(stored);
            p.claudePinnedModel = "test-model";
            qt::saveProviderSettings(stored, p);
        }
        Studio s(d, [](int) { return std::string(kPlan); });
        s.served = "model-b";
        QVERIFY(s.ends(s.compose(), "done"));  // made offline
        const auto made = s.w.document()->comp().metadata;
        const std::string note = made.contains("planNote") ? made.at("planNote") : "no note";
        QVERIFY2(s.sends.load() == 1, note.c_str());
        QVERIFY2(note.find("this run is pinned to test-model; the answer came from model-b and was not used") != std::string::npos, note.c_str());
        QCOMPARE(unused(d), std::vector<std::string>{kPlan});
        QVERIFY(s.notice());
        auto* window = s.open();
        QCOMPARE(window->answer()->bytes(), std::string(kPlan));
        QVERIFY(window->makeButton()->isEnabled());
    }

    // The folder can be written when Compose starts and not any more when the answer comes: no second request, and the window says that
    // the text is only there. Closing asks first (MG-4260).
    void writeFailsLater_data() {
        QTest::addColumn<QString>("shell");
        QTest::newRow("studio2") << "studio2";
        QTest::newRow("classic") << "classic";
    }
    void writeFailsLater() {
        QFETCH(QString, shell);
        QTemporaryDir t;
        const QDir d(t.path());
        Studio s(d, [&](int) {
            QDir(d.filePath("compose-plans/replies")).removeRecursively();
            QFile inTheWay(d.filePath("compose-plans/replies"));
            (void)inTheWay.open(QIODevice::WriteOnly);
            return tooFast();
        }, shell);
        QVERIFY(s.ends(s.compose(), "done"));  // made offline
        QCOMPARE(s.sends.load(), 1);
        const QString only = "The answer could not be saved as a file. It is kept only until you close the studio.";
        if (shell == "classic") {
            QVERIFY2(s.w.statusText().contains(only) && s.w.statusText().contains("Generate > Kept AI plans..."), qPrintable(s.w.statusText()));
        } else {
            QVERIFY(s.notice());
            QVERIFY2(QString::fromStdString(s.notice()->safe).startsWith(only), s.notice()->safe.c_str());
        }
        QCOMPARE(s.open()->answer()->bytes(), tooFast());
    }

    // An answer that only the window holds: closing asks, "Go back" keeps the window and the answer, and a saved one isn't asked about.
    void closingAsksAboutTheAnswer() {
        QTemporaryDir t;
        const QDir d(t.path());
        const std::string prose = "Sure! A synthwave piece sounds lovely (mock prose, not a plan).";
        Studio s(d, [&](int) { return prose; });
        QVERIFY(s.ends(s.compose(), "done"));
        int asked = 0;
        QTimer person;
        connect(&person, &QTimer::timeout, &person, [&] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box) return;
            if (box->objectName() == "aiAnswerDropBox") ++asked;
            box->escapeButton()->click();  // Go back
        });
        person.start(5);
        QVERIFY(!s.w.close());
        QCOMPARE(asked, 1);
        QVERIFY(s.w.isVisible());
        QCOMPARE(s.w.statusText(), QString("Not closed: an answer of the AI is only in this window."));
        auto* window = s.w.findChild<KeptPlansWindow*>();
        QVERIFY(window && window->isVisible());
        QCOMPARE(window->answer()->bytes(), prose);

        int n = 0;
        window->answer()->setSavePathRunner([&](const QString&) { return d.filePath(QString("mine-%1.txt").arg(++n)); });
        for (int row = 0; row < window->list()->count(); ++row) {
            window->list()->setCurrentRow(row);
            QVERIFY(window->answer()->save());
        }
        QVERIFY(s.w.close());
        QCOMPARE(asked, 1);
    }

    // A later answer that is on disk doesn't hide an earlier one that isn't.
    void earlierAnswerStaysNamed() {
        QTemporaryDir t;
        const QDir d(t.path());
        int job = 0;
        bool late = false;
        Studio* at = nullptr;
        Studio s(d, [&](int) {
            if (!late) return std::string("Sure! Mock prose, not a plan.");
            QMetaObject::invokeMethod(&at->w, [&] { at->w.jobs()->cancel(job); }, Qt::BlockingQueuedConnection);
            return std::string(kPlan);
        });
        at = &s;
        QVERIFY(s.ends(s.compose(), "done"));
        QVERIFY(s.notice());
        QVERIFY2(QString::fromStdString(s.notice()->safe).startsWith("This answer isn't stored as a file, because a safety check refused it."), s.notice()->safe.c_str());
        late = true;
        job = s.compose();
        QVERIFY(s.ends(job, "cancelled"));
        QVERIFY(s.notice());
        QVERIFY2(QString::fromStdString(s.notice()->safe).startsWith("It is saved on this computer. An earlier answer is not: it is kept only until you close the studio."),
                 s.notice()->safe.c_str());
    }

    // Compose with a compatible model takes only a model on this computer. An address elsewhere, a paid one, is refused before a request;
    // a change that lets it through must also store its answers.
    void compatibleElsewhereSendsNothing() {
        QTemporaryDir t;
        const QDir d(t.path());
        Studio s(d, [](int) { return std::string(kPlan); });
        auto* m = s.w.models();
        m->setNetworkMode(qt::NetworkMode::ApprovedRemote);
        QVERIFY(m->addCustomHost("models.example.test", 443));
        m->setProvider(qt::ProviderChoice::LocalCompatible);
        QVERIFY(m->setProviderModel("test-model"));
        m->setProviderEndpoint("https://models.example.test/v1");
        m->setEndpoint("https://models.example.test/v1");
        m->setModelName("test-model");
        QVERIFY(!m->approvedLlm().has_value());
        QCOMPARE(s.compose(), -1);
        QCOMPARE(s.w.composeWithLocalLlm("ambient at 70 bpm", 3), -1);
        QCOMPARE(s.sends.load(), 0);
    }

    // A file that another program holds or broke is named, not left out.
    void unreadableFileIsListed() {
#ifndef Q_OS_WIN
        QSKIP("a file is closed to others only on Windows");
#else
        QTemporaryDir t;
        const QDir d(t.path());
        QVERIFY(QDir(d).mkpath("compose-plans/replies"));
        const QString path = d.filePath("compose-plans/replies/call-1000.txt");
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write(kPlan) > 0);
        f.close();
        const HANDLE held = CreateFileW(reinterpret_cast<const wchar_t*>(QDir::toNativeSeparators(path).utf16()), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        QVERIFY(held != INVALID_HANDLE_VALUE);
        Studio s(d, [](int) { return std::string(kPlan); });
        auto* window = s.open();
        QCOMPARE(window->list()->count(), 1);
        QVERIFY(window->list()->item(0)->text().contains("cannot be read"));
        QVERIFY2(window->reasonLabel()->text().contains("call-1000.txt"), qPrintable(window->reasonLabel()->text()));
        QVERIFY(!window->makeButton()->isEnabled());
        CloseHandle(held);
        window->refresh();
        QCOMPARE(window->answer()->bytes(), std::string(kPlan));
#endif
    }

    void successIsQuiet() {
        QTemporaryDir t;
        const QDir d(t.path());
        Studio s(d, [](int) { return std::string(kPlan); });
        QVERIFY(s.ends(s.compose(), "done"));
        QCOMPARE(title(s.w), std::string("Night Drive"));
        QCOMPARE(s.sends.load(), 1);
        QVERIFY(!s.notice());
        QVERIFY(!s.w.statusText().contains("kept"));
        QCOMPARE(unused(d).size(), std::size_t(0));
        QCOMPARE(used(d), std::vector<std::string>{kPlan});
    }
};

MG_QTEST_MAIN(test_mg4802_paid_plan_kept, TestMg4802PaidPlanKept)
#include "test_mg4802_paid_plan_kept.moc"
