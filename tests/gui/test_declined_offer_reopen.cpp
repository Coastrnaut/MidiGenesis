// MG-3797 (R8-301): after a declined AI offer a restart shows no key dialog, no consent dialog and no repeated tour, and
// keeps the song; choosing a level, opening the tour or a panel's help and opening a project file contact nobody and do
// not look up the stored key. Offscreen; the key store is in memory and the planted request is refused by the offline rule.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QToolButton>
#include <QWhatsThis>
#include <QtTest>
#include <atomic>
#include <memory>

#include "ai_connection.h"
#include "connection_status_indicator.h"
#include "document.h"
#include "guided_tour.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/shell/guided_tour.h"
#include "panel_help.h"
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

class CountingStore : public qt::CredentialStore {  // never the machine's key store
public:
    mutable int reads = 0;
    std::optional<QString> read(const QString&) const override {
        ++reads;
        return QStringLiteral("test-key-not-real-0000-reopen");
    }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return true; }
    QString backendName() const override { return "memory (test)"; }
};

struct Counts {
    quint64 attempts = 0, lookups = 0, networkObjects = 0, chains = 0, keyReads = 0;
};

struct Folder {
    QTemporaryDir dir;
    std::shared_ptr<CountingStore> store = std::make_shared<CountingStore>();
    std::atomic<int> chains{0};
    int prompts = 0;

    Folder() {
        QSettings s(dir.filePath("settings.ini"), QSettings::IniFormat);
        qt::ProviderSettings ps;
        ps.provider = qt::ProviderChoice::Claude;
        ps.claudeModel = QStringLiteral("claude-opus-mock-8");
        qt::saveProviderSettings(s, ps);
    }
    std::unique_ptr<MainWindow> open(bool withSong = true) {
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        if (withSong) o.workspaceDir = dir.filePath("song.mgworkspace");
        o.credentialStore = store;
        auto w = std::make_unique<MainWindow>(o);
        w->setConsentPrompter([this](const qt::ConsentRequest&) { return ++prompts, qt::ConsentScope::None; });  // "Do not allow"
        w->providerFactory().setObserver([this](const qt::ChainRecord&) { ++chains; });
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) return nullptr;
        return w;
    }
    Counts counts() const {
        const auto t = qt::transportCounters();
        return {t.attempts, t.hostLookups, t.networkObjects, quint64(chains.load()), quint64(store->reads)};
    }
    // Runs one action and names what grew while it ran; empty = clean.
    QStringList run(const char* action, const std::function<void()>& f) const {
        const Counts a = counts();
        f();
        QTest::qWait(50);
        const Counts b = counts();
        QStringList grew;
        auto say = [&](const char* what, quint64 x, quint64 y) { if (x != y) grew << QStringLiteral("%1: %2 +%3").arg(action, what).arg(y - x); };
        say("connection attempts", a.attempts, b.attempts);
        say("name lookups", a.lookups, b.lookups);
        say("network objects", a.networkObjects, b.networkObjects);
        say("provider requests", a.chains, b.chains);
        say("key lookups", a.keyReads, b.keyReads);
        return grew;
    }
};

Composition song(const std::string& title) {
    Composition c;
    c.title = title;
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 16; ++i) t.notes.push_back({c.allocateId(), Tick(i) * 480, 240, 60 + i % 5, 90});
    c.tracks.push_back(t);
    return c;
}

QStringList openDialogs() {
    QStringList names;
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->isVisible() && qobject_cast<QDialog*>(w)) names << QString::fromLatin1(w->metaObject()->className());
    return names;
}

bool tourOffered(StartScreenDialog* s) { return s->tourButton() && s->tourButton()->isVisible(); }

}  // namespace

class TestDeclinedOfferReopen : public QObject {
    Q_OBJECT
private slots:
    void reopen();
    void tourIsNotRepeated();
    void ordinaryActions();
};

// US1 scenarios 1, 3, 4 and 5.
void TestDeclinedOfferReopen::reopen() {
    Folder f;
    QString token;
    std::string before;
    {
        auto w = f.open();
        QVERIFY(w);
        const QString file = f.dir.filePath("first.mgproj");
        QVERIFY(saveProject(file.toStdString(), song("Kept song")).ok());
        QVERIFY(w->openProject(file).ok());
        QVERIFY(!findStudioAiConnection(w.get())->songConnection().provider);  // consent asked and declined
        QCOMPARE(f.prompts, 1);
        token = w->document()->revisionToken();
        before = projectText(w->document()->comp());
        QVERIFY(w->close());
    }
    const auto t0 = qt::transportCounters();
    auto w = f.open();
    QVERIFY(w);
    QVERIFY(!w->studioShell()->showStartScreenOnLaunch(false));  // a song is open
    QCOMPARE(openDialogs(), QStringList());
    QTest::qWait(2000);  // idle
    QCOMPARE(openDialogs(), QStringList());
    QCOMPARE(f.prompts, 1);
    QCOMPARE(w->document()->revisionToken(), token);
    QCOMPARE(projectText(w->document()->comp()), before);
    QCOMPARE(w->document()->comp().title, std::string("Kept song"));
    const auto t1 = qt::transportCounters();
    QVERIFY(t0.attempts == t1.attempts && t0.hostLookups == t1.hostLookups && t0.networkObjects == t1.networkObjects);
    QCOMPARE(f.chains.load(), 0);
    auto* status = w->findChild<ConnectionStatusIndicator*>();
    QVERIFY(status && status->text().startsWith("AI: offline"));
    QVERIFY(!findStudioAiConnection(w.get())->songConnection().provider);
    QCOMPARE(f.prompts, 2);  // asking for AI again asks again
}

// US1 scenario 2: the tour was offered and refused, or was open when the studio closed.
void TestDeclinedOfferReopen::tourIsNotRepeated() {
    for (const bool closedDuringTour : {false, true}) {
        Folder f;
        {
            auto w = f.open(false);
            QVERIFY(w);
            StartScreenDialog* s = w->studioShell()->showStartScreenOnLaunch(false);
            QVERIFY(s && tourOffered(s));
            if (closedDuringTour) {
                s->takeTour();
                QTRY_VERIFY(w->studioShell()->guidedTour() && w->studioShell()->guidedTour()->isVisible());
            } else {
                s->close();
            }
            QVERIFY(w->close());
        }
        auto w = f.open(false);
        QVERIFY(w);
        StartScreenDialog* s = w->studioShell()->showStartScreenOnLaunch(false);
        QVERIFY(s);
        QVERIFY2(!tourOffered(s), closedDuringTour ? "the studio was closed while the tour was open" : "the tour was refused");
        QVERIFY(!w->studioShell()->guidedTour());
        s->close();
        QVERIFY(w->studioShell()->openGuidedTour());  // still in the Help menu
    }
}

// US2 scenarios 1 to 4.
void TestDeclinedOfferReopen::ordinaryActions() {
    Folder f;
    const QString good = f.dir.filePath("good.mgproj"), named = f.dir.filePath("named.mgproj"), broken = f.dir.filePath("broken.mgproj");
    QVERIFY(saveProject(good.toStdString(), song("Good")).ok());
    QVERIFY(saveProject(named.toStdString(), song("claude https://api.anthropic.com/v1/messages")).ok());
    QFile b(broken);
    QVERIFY(b.open(QIODevice::WriteOnly) && b.write("{\"schema\": ") > 0);
    b.close();
    auto w = f.open();
    QVERIFY(w);
    QTest::qWait(200);  // the start is over
    StudioShell* shell = w->studioShell();

    QCOMPARE(f.run("level", [&] {
        shell->levelToggle()->click();
        QTest::qWait(20);
        shell->levelToggle()->click();
    }), QStringList());
    QCOMPARE(f.run("guided tour", [&] {
        GuidedTourDialog* t = shell->openGuidedTour();
        for (std::size_t i = 0; i < shell::kTourStepCount; ++i) t->findChild<QPushButton*>("guidedTourNext")->click();
        QVERIFY(!t->isVisible());
    }), QStringList());
    QCOMPARE(f.run("panel help", [&] {
        const auto docks = w->findChildren<QDockWidget*>();
        int shown = 0;
        for (QDockWidget* d : docks)
            if (PanelHelpHeader* h = panelHelpHeader(d)) h->helpButton()->click(), ++shown;
        QWhatsThis::hideText();
        QVERIFY(shown > 0);
    }), QStringList());
    QCOMPARE(f.run("project file", [&] { QVERIFY(w->openProject(good).ok()); }), QStringList());
    QCOMPARE(f.run("project file that names a provider", [&] { QVERIFY(w->openProject(named).ok()); }), QStringList());
    QCOMPARE(f.run("damaged project file", [&] { QVERIFY(!w->openProject(broken).ok()); }), QStringList());

    // Planted faults: each is reported for its own action, and the next clean action stays clean.
    QCOMPARE(f.run("planted key lookup", [&] { (void)f.store->read("x"); }), QStringList("planted key lookup: key lookups +1"));
    QCOMPARE(f.run("planted request", [&] {
        qt::GuardedHttpRequest r;  // offline by default: counted, then refused before any network object exists
        r.url = "https://api.anthropic.com/v1/messages";
        const std::atomic<bool> cancel{false};
        QVERIFY(!qt::requestLeft(qt::guardedPostJson(r, cancel)));
    }), QStringList("planted request: connection attempts +1"));
    QCOMPARE(f.run("level", [&] { shell->levelToggle()->click(); }), QStringList());

    // A studio without an open song folder reads a project file the same way.
    QVERIFY(w->close());
    w = f.open(false);
    QVERIFY(w);
    QTest::qWait(200);
    QCOMPARE(f.run("project file without a song folder", [&] { QVERIFY(w->openProject(named).ok()); }), QStringList());
    QCOMPARE(f.prompts, 0);
}

MG_QTEST_MAIN(test_declined_offer_reopen, TestDeclinedOfferReopen)
#include "test_declined_offer_reopen.moc"
