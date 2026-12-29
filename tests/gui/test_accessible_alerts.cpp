// MG-537 accessible alerts (offscreen). A save failure on a real workspace (statement hook, as in MG-342), a provider
// refusal and staged changes awaiting approval each raise exactly one announcement event through Qt's accessibility
// update handler, with assertive or polite politeness. The same text appears in the status bar. Keyboard focus never
// changes and no window opens. Identical repeats are not announced again, and the in-memory history keeps the last 20.
// Qt events are counted; no screen reader is involved (MG-540).
#include "mg_test_main.h"
#include <QAccessible>
#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtGui/private/qguiapplication_p.h>
#include <QtTest>
#include <qpa/qplatformaccessibility.h>
#include <qpa/qplatformintegration.h>

#include "accessible_alerts.h"
#include "composer_session.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
struct Event {
    QAccessible::Event type;
    QString text;
    bool assertive = false;
};
std::vector<Event>* g_events = nullptr;
void record(QAccessibleEvent* e) {
    if (!g_events) return;
    Event ev{e->type(), {}, false};
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    if (e->type() == QAccessible::Announcement) {
        auto* a = static_cast<QAccessibleAnnouncementEvent*>(e);
        ev.text = a->message();
        ev.assertive = a->politeness() == QAccessible::AnnouncementPoliteness::Assertive;
    }
#endif
    if (e->type() == QAccessible::Alert && e->object()) ev.text = e->object()->objectName();
    g_events->push_back(ev);
}
// Records events into `v` while alive. Declared after the vector, it stops recording before the vector is destroyed,
// also when a failed check returns early (windows closing afterwards still raise events through the handler).
class Recording {
public:
    explicit Recording(std::vector<Event>& v) { g_events = &v; }
    ~Recording() { stop(); }
    void stop() { g_events = nullptr; }
    Recording(const Recording&) = delete;
    Recording& operator=(const Recording&) = delete;
};
// Turns accessibility on the way an assistive client does: through the platform accessibility object, as Qt's own
// tst_qaccessibility does. QAccessible::setActive is internal; in Qt 6.8 it only notifies activation observers and
// leaves QAccessible::isActive() false on a platform without a client, so nothing would be announced.
bool activateAccessibility() {
    QPlatformIntegration* integration = QGuiApplicationPrivate::platformIntegration();
    QPlatformAccessibility* platform = integration ? integration->accessibility() : nullptr;
    if (!platform) return false;
    platform->setActive(true);
    return QAccessible::isActive();
}
int announcements(const std::vector<Event>& ev) {
    return int(std::count_if(ev.begin(), ev.end(), [](const Event& e) { return e.type == QAccessible::Announcement; }));
}

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<qt::MidiOutputPort>(new qt::MockMidiOutputPort()); };
    return o;
}
Composition seed() {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Keys";
    t.notes.push_back({c.allocateId(), 0, 480, 60, 90});
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestAccessibleAlerts : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QVERIFY2(activateAccessibility(), "the platform accessibility could not be activated");
        QAccessible::installUpdateHandler(record);
    }
    void init() { QVERIFY(QAccessible::isActive()); }
    void cleanupTestCase() {
        QAccessible::installUpdateHandler(nullptr);
        g_events = nullptr;
    }
    void classifierAndHistory();
    void saveFailureIsAnnouncedWithoutFocus();
    void providerRefusalAndApprovals();
    void errorBannerIsAnnouncedWithoutFocus();
};

void TestAccessibleAlerts::classifierAndHistory() {
    static_assert(kAlertHistory == 20, "documented history size");
    QCOMPARE(composerAlertLevel(QStringLiteral("Failed: provider timed out")), std::optional<AlertLevel>(AlertLevel::Assertive));
    QCOMPARE(composerAlertLevel(QStringLiteral("Cannot start: there is no MGL plan.")), std::optional<AlertLevel>(AlertLevel::Assertive));
    QCOMPARE(composerAlertLevel(QStringLiteral("Offline: provider unavailable (no key).")), std::optional<AlertLevel>(AlertLevel::Assertive));
    QCOMPARE(composerAlertLevel(QStringLiteral("Offline: network use was not allowed; nothing is sent.")), std::optional<AlertLevel>(AlertLevel::Assertive));
    QVERIFY(!composerAlertLevel(QStringLiteral("Running (offline)...")).has_value());
    QVERIFY(!composerAlertLevel(QStringLiteral("Offline by default. Start a session from a brief.")).has_value());

    QStatusBar bar;
    QStringList shown;
    AlertCenter c(&bar, [&](const QString& t) { shown << t; });
    std::vector<Event> ev;
    Recording rec(ev);
    c.post(AlertKind::Provider, AlertLevel::Assertive, QStringLiteral("Failed: x"));
    c.post(AlertKind::Provider, AlertLevel::Assertive, QStringLiteral("Failed: x"));  // identical repeat: dropped
    QCOMPARE(announcements(ev), 1);
    QCOMPARE(shown, QStringList{QStringLiteral("Failed: x")});
    for (int i = 0; i < 30; ++i) c.post(AlertKind::Approval, AlertLevel::Polite, QStringLiteral("n %1").arg(i));
    rec.stop();
    QCOMPARE(int(c.history().size()), 20);
    QCOMPARE(c.history().back().text, QStringLiteral("n 29"));
}

void TestAccessibleAlerts::saveFailureIsAnnouncedWithoutFocus() {
    QTemporaryDir dir;
    auto o = opts(dir);
    o.workspaceDir = dir.filePath("alerts.mgworkspace");
    MainWindow w(o);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.alertCenter());
    QVERIFY(w.document()->apply("seed", [](Composition& c) { c = seed(); return okStatus(); }));
    QVERIFY(w.document()->flushAutosave());
    auto* field = new QLineEdit(&w);  // stands for whatever the person is working in
    field->show();
    field->setFocus();
    QApplication::processEvents();
    QWidget* focusBefore = QApplication::focusWidget();
    int focusChanges = 0;
    QObject guard;
    connect(qApp, &QApplication::focusChanged, &guard, [&](QWidget*, QWidget*) { ++focusChanges; });

    QVERIFY(w.document()->apply("edit", [](Composition& c) { c.tracks[0].notes[0].pitch = 62; return okStatus(); }));
    auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&w.document()->workspaceService()->store());
    QVERIFY(sql);
    sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
        if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "simulated I/O error"};
        return std::nullopt;
    });
    std::vector<Event> ev;
    Recording rec(ev);
    QVERIFY(!w.document()->flushAutosave());
    QCOMPARE(w.document()->saveBadge().state, ws::BadgeState::Failed);
    QCOMPARE(announcements(ev), 1);
    const auto it = std::find_if(ev.begin(), ev.end(), [](const Event& e) { return e.type == QAccessible::Announcement; });
    QVERIFY(it != ev.end());
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    QVERIFY(it->assertive);
    QVERIFY(it->text.startsWith(QStringLiteral("Save failed: ")));
    QVERIFY(it->text.endsWith(QStringLiteral("Choose Edit > Retry save to try again.")));
#endif
    QCOMPARE(w.statusBar()->currentMessage(), w.alertCenter()->history().back().text);  // visible status text
    QVERIFY(w.statusBar()->currentMessage().startsWith(QStringLiteral("Save failed: ")));
    // The badge refreshes again with the same failure: no second announcement.
    emit w.document()->saveStateChanged();
    QCOMPARE(announcements(ev), 1);
    // Recovery is announced politely.
    sql->setStatementHookForTest({});
    QVERIFY(w.document()->retrySave());
    QCOMPARE(announcements(ev), 2);
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    QVERIFY(!ev.empty());
    QVERIFY(!ev.back().assertive || ev.back().type != QAccessible::Announcement);
#endif
    QVERIFY(w.alertCenter()->history().back().text.startsWith(QStringLiteral("Saved again (version ")));
    rec.stop();
    QCOMPARE(focusChanges, 0);
    QCOMPARE(QApplication::focusWidget(), focusBefore);
    QCOMPARE(QApplication::activeModalWidget(), nullptr);
}

void TestAccessibleAlerts::providerRefusalAndApprovals() {
    QTemporaryDir dir;
    MainWindow w(opts(dir));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(seed(), QStringLiteral("test"));
    ComposerSessionService* svc = w.composerSession()->service();
    svc->setProviderSupplier([] { return ComposerSessionService::ProviderAccess{nullptr, {}, QStringLiteral("no approved endpoint")}; });
    QWidget* focusBefore = QApplication::focusWidget();
    std::vector<Event> ev;
    Recording rec(ev);
    ComposerSessionService::StartParams p;
    p.useProvider = true;  // asks for a provider that is unavailable: runs offline and says why
    p.durationSeconds = 16;
    p.maxSteps = 6;
    QVERIFY(svc->startFromBrief(p));
    svc->waitForRun();
    QApplication::processEvents();
    const auto& h = w.alertCenter()->history();
    const auto provider = std::find_if(h.begin(), h.end(), [](const Alert& a) { return a.kind == AlertKind::Provider; });
    QVERIFY(provider != h.end());
    QCOMPARE(provider->level, AlertLevel::Assertive);
    QVERIFY(provider->text.startsWith(QStringLiteral("Offline: provider unavailable")));
    // The offline run staged changes that need approval: one polite count alert.
    const auto approval = std::find_if(h.begin(), h.end(), [](const Alert& a) { return a.kind == AlertKind::Approval; });
    QVERIFY(approval != h.end());
    QCOMPARE(approval->level, AlertLevel::Polite);
    QVERIFY(approval->text.contains(QStringLiteral("wait for your approval")));
    QVERIFY(announcements(ev) >= 2);
    // Reject every approvable change: "No changes wait".
    for (int guard = 0; guard < 50; ++guard) {
        const auto rows = svc->proposalRows();
        int idx = -1;
        for (int i = 0; i < int(rows.size()); ++i)
            if (rows[std::size_t(i)].approvable) { idx = i; break; }
        if (idx < 0) break;
        QVERIFY(svc->rejectRow(idx));
        svc->waitForRun();
        QApplication::processEvents();
    }
    rec.stop();
    QCOMPARE(w.alertCenter()->history().back().kind, AlertKind::Approval);
    QCOMPARE(w.alertCenter()->history().back().text, QStringLiteral("No changes wait for your approval."));
    QCOMPARE(QApplication::focusWidget(), focusBefore);
    QCOMPARE(QApplication::activeModalWidget(), nullptr);
}

// MG-400 FR-009: the Studio shell's notification banner tells an assistive client of a new error once, and the keyboard
// focus stays where the person works.
void TestAccessibleAlerts::errorBannerIsAnnouncedWithoutFocus() {
    QTemporaryDir dir;
    auto o = opts(dir);
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = dir.filePath("banner.mgworkspace");
    MainWindow w(o);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.document()->apply("seed", [](Composition& c) { c = seed(); return okStatus(); }));
    QVERIFY(w.document()->flushAutosave());
    auto* field = new QLineEdit(&w);
    field->show();
    field->setFocus();
    QTRY_COMPARE(QApplication::focusWidget(), static_cast<QWidget*>(field));
    QVERIFY(w.document()->apply("edit", [](Composition& c) { c.tracks[0].notes[0].pitch = 62; return okStatus(); }));
    auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&w.document()->workspaceService()->store());
    QVERIFY(sql);
    sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
        if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "simulated I/O error"};
        return std::nullopt;
    });
    std::vector<Event> ev;
    Recording rec(ev);
    const auto bannerAlerts = [&ev] {
        return int(std::count_if(ev.begin(), ev.end(), [](const Event& e) {
            return e.type == QAccessible::Alert && e.text == QStringLiteral("notificationBanner");
        }));
    };
    QVERIFY(!w.document()->flushAutosave());
    auto* banner = w.findChild<QWidget*>(QStringLiteral("notificationBanner"));
    QVERIFY(banner && banner->isVisible());
    QCOMPARE(bannerAlerts(), 1);
    emit w.document()->saveStateChanged();  // the same failure again
    QCOMPARE(bannerAlerts(), 1);
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget*>(field));
    sql->setStatementHookForTest({});
}

MG_QTEST_MAIN(test_accessible_alerts, TestAccessibleAlerts)
#include "test_accessible_alerts.moc"
