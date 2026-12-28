// MG-1367 AC-1 (backlog.cap_0081.ac01): an offline studio stays silent in each of eight states: start screen, AI offer
// declined, offline generation, note editing, save, reopen, MIDI export and close. After every state the transport's own
// counters (connection attempts, name lookups, network objects) must be what they were before the window was built.
// The same walk with one planted request in "save" must name that state. The planted request is refused by the offline
// rule before any network object exists, so nothing is sent in either walk. Offscreen, key store in memory.
#include "mg_test_main.h"
#include <QNetworkAccessManager>
#include <QPointer>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <functional>
#include <memory>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/transport_counters.h"
#include "panels.h"
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
class NoKeys : public qt::CredentialStore {  // never the machine's key store
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return true; }
    QString backendName() const override { return "memory (test)"; }
};

std::unique_ptr<MainWindow> openStudio(const QTemporaryDir& dir) {
    MainWindow::Options o;
    o.settingsFile = dir.filePath("settings.ini");  // no provider chosen: offline is the default
    o.journalPath = dir.filePath("recovery.mgj");
    o.libraryPath = dir.filePath("library.sqlite");
    o.extensionDir = dir.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.credentialStore = std::make_shared<NoKeys>();
    auto w = std::make_unique<MainWindow>(o);
    w->show();
    return QTest::qWaitForWindowExposed(w.get()) ? std::move(w) : nullptr;
}

void plantedRequest() {
    qt::GuardedHttpRequest r;  // offline by default: counted, then refused before any network object exists
    r.url = QStringLiteral("https://llm.invalid/v1/messages");
    const std::atomic<bool> cancel{false};
    (void)qt::guardedPostJson(r, cancel);
}

struct Walk {
    QStringList entered;  // every state, in order
    QStringList failed;   // states whose own work did not succeed
    QStringList loud;     // states in which a counter moved
};

Walk walkOfflineStates(const QString& plantIn = {}) {
    Walk out;
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    QPointer<StartScreenDialog> start;
    const QString file = dir.filePath("song.mgproj"), midi = dir.filePath("song.mid");
    qt::TransportCounters last = qt::transportCounters();
    const auto state = [&](const QString& name, const std::function<bool()>& work) {
        out.entered << name;
        if (!work()) out.failed << name;
        if (name == plantIn) plantedRequest();
        QTest::qWait(50);
        const auto now = qt::transportCounters();
        const bool objects = w && !w->findChildren<QNetworkAccessManager*>().isEmpty();
        if (now.attempts != last.attempts || now.hostLookups != last.hostLookups || now.networkObjects != last.networkObjects || objects)
            out.loud << name;
        last = now;
    };
    state("start screen", [&] {
        w = openStudio(dir);
        if (w) start = w->studioShell()->showStartScreenOnLaunch(false);
        return start && start->isVisible();
    });
    if (!start) return out;
    state("AI offer declined", [&] {
        start->composeOfflineButton()->click();
        return !start || !start->isVisible();
    });
    state("offline generation", [&] {
        gen::ComposeRequest q;
        q.preset = "synthwave";
        q.form = "intro:2,verse:4";
        q.seed = 5;
        const int job = w->composeAsync(q);
        return QTest::qWaitFor([&] { return w->jobs()->state(job) == QLatin1String("done") && !w->document()->comp().tracks.empty(); }, 60000);
    });
    state("note editing", [&] {
        bool changed = false;
        return w->document()->apply(QStringLiteral("edit"), [&](Composition& c) {
            for (Track& t : c.tracks)
                if (!changed && !t.notes.empty()) t.notes.front().velocity = t.notes.front().velocity == 90 ? 91 : 90, changed = true;
            return okStatus();
        }) && changed;
    });
    state("save", [&] { return w->saveProjectAs(file).ok() && QFile::exists(file); });
    state("reopen", [&] {
        if (!w->close()) return false;
        w = openStudio(dir);
        return w && w->openProject(file).ok() && !w->document()->comp().tracks.empty();
    });
    if (!w) return out;
    state("MIDI export", [&] { return w->exportPlannedMidiTo(midi, false).ok() && QFile::exists(midi); });
    state("close", [&] {
        const bool closed = w->close();
        w.reset();
        return closed;
    });
    return out;
}
const QStringList kStates{"start screen", "AI offer declined", "offline generation", "note editing", "save", "reopen", "MIDI export", "close"};
}  // namespace

class TestMg1367OfflineStates : public QObject {
    Q_OBJECT
private slots:
    void everyOfflineStateIsSilent() {
        const Walk walk = walkOfflineStates();
        QCOMPARE(walk.entered, kStates);
        QCOMPARE(walk.failed, QStringList());
        QCOMPARE(walk.loud, QStringList());
    }
    void aRequestOutsideGenerationIsNamed() {
        const Walk walk = walkOfflineStates("save");
        QCOMPARE(walk.entered, kStates);
        QCOMPARE(walk.loud, QStringList("save"));
    }
};

MG_QTEST_MAIN(test_mg1367_offline_states, TestMg1367OfflineStates)
#include "test_mg1367_offline_states.moc"
