// MG-4883: Generate > Compose with an AI looks at the locks of the open song before it asks for a plan, with Claude and with a local
// model alike. The person's way: the studio window offscreen, the Compose wizard with the AI box ticked, a scripted MOCK adapter
// behind the window's real provider chain. Every file lies in the test's own temporary folder; keys are fake; nothing is contacted.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QDir>
#include <QElapsedTimer>
#include <QPlainTextEdit>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>
#include <atomic>
#include <functional>
#include <map>
#include <memory>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/arrange/region_locks.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/shell/notifications.h"
#include "midigenesis/workspace/private_present.h"
#include "notification_area.h"
#include "panels.h"

using namespace mg;
using namespace mg::gui;

namespace {
const char* kFakeKey = "sk-ant-api03-FAKEFAKEFAKE-mg4883-locks-0000000000000-QE01";
const char* kPlan = R"({"title":"Night Drive","genre":"synthwave","tempo":100,"key":{"tonic":4,"scale":"minor"},"meter":[4,4],"sections":[{"label":"intro","bars":4,"energy":0.3},{"label":"chorus","bars":8,"energy":0.8}],"tracks":[{"role":"drums","engine":"drums_rock"},{"role":"bass","engine":"bass_octave"},{"role":"lead","engine":"contour_wave"}]})";
std::string noPlan() { return std::string(kPlan).replace(std::string(kPlan).find("100"), 3, "999"); }  // refused by the plan check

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

MainWindow::Options opts(const QDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("mine.mgworkspace");
    o.credentialStore = std::make_shared<MemoryStore>();
    o.credentialTarget = "MidiGenesis/test-mg4883-memory";
    return o;
}

Composition mine() {
    Composition c;
    c.title = "Mine";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 8; ++i) t.notes.push_back({c.allocateId(), i * 480, 480, 60 + i % 5, 80});
    c.tracks.push_back(t);
    return c;
}

struct Studio {
    QTemporaryDir t;
    QDir d{t.path()};
    std::atomic<int> sends{0};
    std::atomic<int> built{0};
    int consents = 0;
    std::function<void()> beforeTheRequest = [] {};                                  // on the job's thread, when the connection is made
    std::function<std::string(int)> answer = [](int) { return std::string(kPlan); };  // on the job's thread; counts from 1
    std::unique_ptr<MainWindow> w;

    struct Mock : ai::ModelProvider {
        Mock(Studio& at, ai::ProviderCapabilities c) : s(at), caps(c) {}
        std::string name() const override { return "mock-plans"; }
        bool isMock() const override { return true; }
        ai::ProviderCapabilities capabilities() const override { return caps; }
        ai::StructuredResponse send(const ai::StructuredRequest& req) override {
            ai::StructuredResponse r;
            r.ok = true;
            r.isMock = true;
            r.model = req.model;
            r.providerKind = caps.kind;
            r.stopReason = ai::StopReason::EndTurn;
            r.text = s.answer(++s.sends);
            return r;
        }
        Studio& s;
        ai::ProviderCapabilities caps;
    };

    explicit Studio(bool local, bool folder = true) {
        auto o = opts(d);
        if (!folder) o.workspaceDir.clear();
        w = std::make_unique<MainWindow>(o);
        w->providerFactory().setAdapterBuilder([this](const qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
            auto caps = spec.kind == ai::ProviderKind::Claude ? ai::claudeCapabilities() : ai::localCompatibleCapabilities(false);
            caps.maxOutputTokens = spec.claude ? spec.claude->maxTokens : spec.local->maxTokens;
            ++built;
            beforeTheRequest();
            return std::make_unique<Mock>(*this, caps);
        });
        auto* m = w->models();
        m->setNetworkMode(qt::NetworkMode::LocalOnly);
        m->setProvider(local ? qt::ProviderChoice::LocalCompatible : qt::ProviderChoice::Claude);
        (void)m->setProviderModel("test-model");
        m->setProviderEndpoint(local ? "http://127.0.0.1:9/v1" : "http://127.0.0.1:9");  // never contacted: the adapter is a MOCK
        if (local) {
            m->setEndpoint("http://127.0.0.1:9/v1");
            m->setModelName("test-model");
        } else {
            (void)m->saveApiKey(kFakeKey);
        }
        w->setConsentPrompter([this](const qt::ConsentRequest&) {
            ++consents;
            return qt::ConsentScope::Session;
        });
        w->show();
        QTest::qWait(50);
        w->document()->setComposition(mine(), "seed");
    }
    bool lock(bool on) {
        return w->document()->apply("lock", [on](Composition& c) {
            c.tracks[0].locked = on;
            return okStatus();
        });
    }
    void lockFromTheJob() {
        QMetaObject::invokeMethod(w.get(), [this] { (void)lock(true); }, Qt::BlockingQueuedConnection);
    }
    // MG-5098: the stored region locks get damaged, or their one entry in the Region locks panel is removed.
    bool regionLocks(bool broken) {
        return w->document()->apply("region locks", [broken](Composition& c) {
            if (!broken) return arrange::removeRegionLock(c, "malformed");
            c.metadata[kRegionLocksKey] = "{";
            return okStatus();
        });
    }
    void breakRegionLocksFromTheJob() {
        QMetaObject::invokeMethod(w.get(), [this] { (void)regionLocks(true); }, Qt::BlockingQueuedConnection);
    }
    // The person marks the whole song private while the job runs.
    void markPrivateFromTheJob() {
        QMetaObject::invokeMethod(w.get(), [this] {
            ws::PrivateMarksChange change;
            change.add = PrivateMark{};  // no tracks and no bars: the whole song
            QString why;
            if (!w->document()->changePrivateMarks(change, &why)) qWarning("%s", qPrintable(why));
        }, Qt::BlockingQueuedConnection);
    }
    // The wizard as the menu entry opens it, with the AI box ticked, and OK.
    int press() {
        CompositionWizard dialog;
        w->configureWizard(dialog);
        if (!dialog.llmCheck()->isEnabled()) return -2;
        dialog.promptEdit()->setPlainText("synthwave at 100 bpm in E minor");
        dialog.applyPrompt();
        dialog.llmCheck()->setChecked(true);
        return w->composeFromWizard(dialog);
    }
    QString ends(int id) {
        if (id <= 0 || !w->jobs()->waitFor(id, 60000)) return QStringLiteral("no job");
        for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();  // the window's own answer to the end of the job
        if (w->jobs()->state(id) == QLatin1String("failed")) qInfo("job failed: %s", qPrintable(w->jobs()->errorText(id)));
        return w->jobs()->state(id);
    }
    QString title() const { return QString::fromStdString(w->document()->comp().title); }
    QString status() const { return w->statusBar()->currentMessage(); }
    bool said(const QString& part) const {
        auto* hub = w->findChild<NotificationHub*>();
        if (!hub) return false;
        for (const auto& n : hub->center().notices())
            if (QString::fromStdString(n.title + " " + n.happened + " " + n.details).contains(part)) return true;
        return false;
    }
    std::vector<std::string> keptAnswers() const {
        std::vector<std::string> out;
        const QDir folder(d.filePath("compose-plans/replies"));
        for (const QString& name : folder.entryList({"call-*.txt"}, QDir::Files, QDir::Name)) {
            QFile f(folder.filePath(name));
            if (f.open(QIODevice::ReadOnly)) out.push_back(f.readAll().toStdString());
        }
        return out;
    }
};
const QString kLock = QStringLiteral("a new song cannot take the place of this one, because this song holds locked music: ");
const QString kWayOn = QStringLiteral("Unlock it and ask again, or make the new song in a song folder of its own");
}  // namespace

class TestMg4883ComposeAsksLocks : public QObject {
    Q_OBJECT
    void bothWays() {
        QTest::addColumn<bool>("local");
        QTest::newRow("Claude") << false;
        QTest::newRow("local model") << true;
    }
private slots:
    void lockedSongSendsNothing_data() { bothWays(); }
    void lockedSongSendsNothing() {
        QFETCH(bool, local);
        Studio s(local);
        QVERIFY(s.lock(true));
        QCOMPARE(s.press(), -1);
        QCOMPARE(s.built.load(), 0);
        QCOMPARE(s.sends.load(), 0);
        QCOMPARE(s.consents, 0);
        QVERIFY(s.w->jobs()->states().isEmpty());
        QVERIFY2(s.status().startsWith("Not sent: " + kLock) && s.status().contains("Lead") && s.status().contains(kWayOn), qPrintable(s.status()));
        QVERIFY(s.lock(false));
        QCOMPARE(s.ends(s.press()), QString("done"));  // the way on that the text names
        QCOMPARE(s.sends.load(), 1);
        QCOMPARE(s.title(), QString("synthwave at 100 bpm in E minor"));  // the wizard names the song after its prompt
    }

    // The person sets a lock while the job gets ready. Nothing leaves, and no offline song is made in its place.
    void lockBeforeTheRequest_data() { bothWays(); }
    void lockBeforeTheRequest() {
        QFETCH(bool, local);
        Studio s(local);
        s.beforeTheRequest = [&s] { s.lockFromTheJob(); };
        QCOMPARE(s.ends(s.press()), QString("failed"));
        QCOMPARE(s.built.load(), 1);
        QCOMPARE(s.sends.load(), 0);
        QCOMPARE(s.title(), QString("Mine"));
        QVERIFY(!s.w->keptSongJob());
        QVERIFY(!s.said("made offline"));
        QVERIFY2(s.status().startsWith("Compose: nothing was sent: " + kLock) && s.status().contains("Lead") && s.status().contains(kWayOn), qPrintable(s.status()));
        QCOMPARE(s.keptAnswers().size(), std::size_t(0));
    }

    // The version changes while the job gets ready: the person takes back an edit and then locks the Lead. It is still the same song.
    void undoDoesNotSkipTheLock_data() { bothWays(); }
    void undoDoesNotSkipTheLock() {
        QFETCH(bool, local);
        Studio s(local);
        QVERIFY(s.w->document()->apply("rename", [](Composition& c) {
            c.tracks[0].name = "Lead two";
            return okStatus();
        }));
        s.beforeTheRequest = [&s] {
            QMetaObject::invokeMethod(s.w.get(), [&s] { s.w->document()->undo(); }, Qt::BlockingQueuedConnection);
            s.lockFromTheJob();
        };
        QCOMPARE(s.ends(s.press()), QString("failed"));
        QCOMPARE(s.w->document()->comp().tracks[0].name, std::string("Lead"));
        QCOMPARE(s.sends.load(), 0);
        QVERIFY2(s.status().startsWith("Compose: nothing was sent: " + kLock), qPrintable(s.status()));
    }

    // The first answer is no plan and the lock came meanwhile: no second request. What Claude was paid for stays on disk.
    void lockBeforeTheRepair_data() { bothWays(); }
    void lockBeforeTheRepair() {
        QFETCH(bool, local);
        Studio s(local);
        s.answer = [&s](int request) {
            if (request > 1) return std::string(kPlan);
            s.lockFromTheJob();
            return noPlan();
        };
        const int id = s.press();
        QCOMPARE(s.ends(id), QString("failed"));
        QCOMPARE(s.sends.load(), 1);
        QCOMPARE(s.title(), QString("Mine"));
        QVERIFY(!s.said("made offline"));
        const QString why = s.w->jobs()->errorText(id);
        QVERIFY2(why.startsWith("the AI's answer could not be used, and it was not asked again: " + kLock), qPrintable(why));
        QVERIFY2(!why.contains("nothing was sent"), qPrintable(why));
        QVERIFY(s.said("it was not asked again"));
        QCOMPARE(s.keptAnswers(), local ? std::vector<std::string>{} : std::vector<std::string>{noPlan()});
    }

    // A private mark set after the press ends the job for every model, and nothing takes the place of the stopped request.
    void privateMarkBeforeTheRequest_data() { bothWays(); }
    void privateMarkBeforeTheRequest() {
        QFETCH(bool, local);
        Studio s(local);
        s.beforeTheRequest = [&s] { s.markPrivateFromTheJob(); };
        const int id = s.press();
        QCOMPARE(s.ends(id), QString("failed"));
        QVERIFY(s.w->document()->presentPrivateMarks().state == PrivateState::Whole);
        QCOMPARE(s.sends.load(), 0);
        QCOMPARE(s.title(), QString("Mine"));
        QVERIFY(!s.w->keptSongJob());
        QVERIFY(!s.said("made offline"));
        QVERIFY2(s.status().startsWith("Compose: nothing was sent: this song is private as a whole.") && s.status().contains("Remove the mark"), qPrintable(s.status()));

        Studio again(local);
        again.answer = [&again](int request) {
            if (request > 1) return std::string(kPlan);
            again.markPrivateFromTheJob();
            return noPlan();
        };
        QCOMPARE(again.ends(again.press()), QString("failed"));
        QCOMPARE(again.sends.load(), 1);
        QCOMPARE(again.title(), QString("Mine"));
        QVERIFY(!again.said("made offline"));
        QVERIFY2(again.status().startsWith("Compose: the AI's answer could not be used, and it was not asked again: this song is private as a whole."),
                 qPrintable(again.status()));
    }

    // MG-5098: region locks that cannot be read, at the press, before the first request and before the second. The words name what
    // works, and after it the request goes out. Planted faults: 5098-new-song-says-unlock, 5098-one-way-out-lost.
    void unreadableRegionLocks_data() { bothWays(); }
    void unreadableRegionLocks() {
        QFETCH(bool, local);
        const QString words = QStringLiteral("the region locks of this song cannot be read, so nobody can tell what is protected. Remove them in the Region locks "
                                             "panel, or go back to a version whose locks can be read, then ask again.");
        Studio s(local);
        QVERIFY(s.regionLocks(true));
        QCOMPARE(s.press(), -1);
        QCOMPARE(s.built.load(), 0);
        QCOMPARE(s.consents, 0);
        QCOMPARE(s.status(), "Not sent: " + words);
        QVERIFY(s.regionLocks(false));
        s.beforeTheRequest = [&s] { s.breakRegionLocksFromTheJob(); };
        QCOMPARE(s.ends(s.press()), QString("failed"));
        QCOMPARE(s.sends.load(), 0);
        QVERIFY2(s.status().startsWith("Compose: nothing was sent: " + words), qPrintable(s.status()));
        QVERIFY(!s.said("made offline"));

        QVERIFY(s.regionLocks(false));
        s.beforeTheRequest = [] {};
        s.answer = [&s](int request) {
            if (request > 1) return std::string(kPlan);
            s.breakRegionLocksFromTheJob();
            return noPlan();
        };
        const int id = s.press();
        QCOMPARE(s.ends(id), QString("failed"));
        QCOMPARE(s.sends.load(), 1);
        const QString why = s.w->jobs()->errorText(id);
        QVERIFY2(why.startsWith("the AI's answer could not be used, and it was not asked again: " + words), qPrintable(why));

        QVERIFY(s.regionLocks(false));  // the way out that the words name
        QCOMPARE(s.ends(s.press()), QString("done"));
        QCOMPARE(s.sends.load(), 2);
        QCOMPARE(s.title(), QString("synthwave at 100 bpm in E minor"));  // a song was made; the wizard names it after its prompt (ruling 634)
    }

    // Another song with a lock is open by then: the song that was paid for is kept for its own place (MG-4843), so the request goes out.
    void anotherSongsLockDoesNotStopIt_data() { bothWays(); }
    void anotherSongsLockDoesNotStopIt() {
        QFETCH(bool, local);
        Studio s(local, false);  // a window that has a song folder keeps it, so this one works with a project file
        QVERIFY(s.w->saveProjectAs(s.d.filePath("mine.mgproj")).ok());  // else the window asks about the unsaved song
        bool opened = false;
        s.beforeTheRequest = [&] {
            QMetaObject::invokeMethod(s.w.get(), [&] {
                opened = s.w->newSongCommand().ok();
                s.w->document()->setComposition(mine(), "seed");
                opened = s.lock(true) && opened;
            }, Qt::BlockingQueuedConnection);
        };
        const int id = s.press();
        QCOMPARE(s.ends(id), QString("done"));
        QVERIFY(opened);
        QCOMPARE(s.sends.load(), 1);
        QCOMPARE(s.w->keptSongJob(), std::optional<int>(id));
        QCOMPARE(s.title(), QString("Mine"));
    }

    // The window goes away while the job is about to ask it: no request, and nobody waits for the other.
    void closedWindowIsNotAsked_data() { bothWays(); }
    void closedWindowIsNotAsked() {
        QFETCH(bool, local);
        Studio s(local);
        QVERIFY(s.press() > 0);
        QElapsedTimer clock;
        clock.start();
        while (s.built.load() == 0 && clock.elapsed() < 60000) QThread::msleep(5);  // no events: the window can't answer
        QCOMPARE(s.built.load(), 1);
        s.w.reset();
        QCOMPARE(s.sends.load(), 0);
    }
};

MG_QTEST_MAIN(test_mg4883_compose_asks_locks, TestMg4883ComposeAsksLocks)
#include "test_mg4883_compose_asks_locks.moc"
