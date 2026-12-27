// MG-2430 (specs/2430-mg-2430-extends-mg-308-accessibility-research): an AI role's change that the person approves is
// announced to screen readers through the accessibility tree: one polite "AI change applied" announcement naming the
// role, what changed, the author, the version and that Undo reverts it; focus stays and no window opens. A refused
// approval is announced as not applied; the person's own edit is not announced. Studio 2.0 window, song workspace,
// offline engines only (no provider). Planted: the MG-308 passed wiring (only the count of changes waiting is
// announced) must be caught by the same check. Automated offscreen evidence only, not a screen reader walkthrough.
#include "mg_test_main.h"
#include <QComboBox>
#include <QAccessible>
#include <QApplication>
#include <QDialog>
#include <QDir>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtGui/private/qguiapplication_p.h>
#include <QtTest>
#include <qpa/qplatformaccessibility.h>
#include <qpa/qplatformintegration.h>
#include <algorithm>
#include <vector>

#include "accessible_alerts.h"
#include "composer_session.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/qt/midi_devices.h"

using namespace mg;
using namespace mg::gui;

namespace {

struct Event {
    QString text;
    bool assertive = false;
};
std::vector<Event>* g_events = nullptr;
void record(QAccessibleEvent* e) {
    if (!g_events || e->type() != QAccessible::Announcement) return;
    auto* a = static_cast<QAccessibleAnnouncementEvent*>(e);
    g_events->push_back({a->message(), a->politeness() == QAccessible::AnnouncementPoliteness::Assertive});
}
class Recording {
public:
    explicit Recording(std::vector<Event>& v) { g_events = &v; }
    ~Recording() { g_events = nullptr; }
    void stop() { g_events = nullptr; }
    Recording(const Recording&) = delete;
    Recording& operator=(const Recording&) = delete;
};
// The top-level widgets that appeared since `before`, one line each (class, object name, visible), and how many of them
// are visible windows or dialogs. Hidden top levels (menus and popups made on first use, for example) are listed but
// are not a new window the person sees.
// Qt's own popup holder of a combo box (QComboBoxPrivateContainer) is made hidden on the box's first use and kept: CI
// on Qt 6.8.3 names four after the first announcement and none after any later one (78, 82, 82, ...). Those are listed
// but are not counted in `unexpected`; every other new top level is.
struct NewTopLevels {
    QStringList lines;
    QStringList unexpected;
    int visibleWindows = 0;
};
NewTopLevels newTopLevels(const QWidgetList& before) {
    NewTopLevels n;
    for (QWidget* w : QApplication::topLevelWidgets()) {
        if (before.contains(w)) continue;
        const bool visible = w->isVisible();
        const QWidget* owner = w->parentWidget();
        n.lines << QStringLiteral("%1 '%2' %3 (parent %4 '%5')")
                       .arg(QString::fromLatin1(w->metaObject()->className()), w->objectName(),
                            visible ? QStringLiteral("visible") : QStringLiteral("hidden"),
                            owner ? QString::fromLatin1(owner->metaObject()->className()) : QStringLiteral("none"),
                            owner ? owner->objectName() : QString());
        if (visible && (w->isWindow() || qobject_cast<QDialog*>(w))) ++n.visibleWindows;
        const bool comboPopup = !visible && qobject_cast<const QComboBox*>(owner) &&
                                qstrcmp(w->metaObject()->className(), "QComboBoxPrivateContainer") == 0;
        if (!comboPopup) n.unexpected << n.lines.back();
    }
    return n;
}
bool activateAccessibility() {
    QPlatformIntegration* integration = QGuiApplicationPrivate::platformIntegration();
    QPlatformAccessibility* platform = integration ? integration->accessibility() : nullptr;
    if (!platform) return false;
    platform->setActive(true);
    return QAccessible::isActive();
}

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.shell = QStringLiteral("studio2");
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
    for (int b = 0; b < 8; ++b) t.notes.push_back({c.allocateId(), Tick(b) * 1920, 480, 60 + b, 90});
    c.tracks.push_back(t);
    return c;
}

QList<Event> aiEvents(const std::vector<Event>& ev, const QString& start) {
    QList<Event> out;
    for (const Event& e : ev)
        if (e.text.startsWith(start)) out << e;
    return out;
}
// The AC-1 check over the announcements recorded around one approval: empty when exactly one polite "AI change
// applied" announcement names the role, what changed, the author, the version and "Undo reverts it".
QString appliedFinding(const std::vector<Event>& ev, const QString& role) {
    const QList<Event> ai = aiEvents(ev, QStringLiteral("AI change applied"));
    if (ai.size() != 1) {
        QStringList all;
        for (const Event& e : ev) all << e.text;
        return QStringLiteral("%1 AI change announcements, not 1 (announced: %2)").arg(ai.size()).arg(all.join(" | "));
    }
    const QString t = ai.front().text;
    QStringList missing;
    if (!t.contains(role)) missing << "role";
    if (!t.contains(QStringLiteral(" bar")) && !t.contains(QStringLiteral("song settings"))) missing << "what";
    if (!t.contains(QStringLiteral(", by "))) missing << "author";
    if (!t.contains(QStringLiteral("version "))) missing << "version";
    if (!t.contains(QStringLiteral("Undo reverts it"))) missing << "undo";
    if (ai.front().assertive) missing << "polite level";
    return missing.isEmpty() ? QString() : QStringLiteral("'%1' lacks %2").arg(t, missing.join(", "));
}

class Studio {
public:
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    ComposerSessionService* svc = nullptr;
    bool open() {
        w = std::make_unique<MainWindow>(opts(dir));
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) return false;
        if (!w->document()->attachWorkspace(dir.filePath("song"), QStringLiteral("AI change")).ok()) return false;
        w->document()->setComposition(seed(), QStringLiteral("seed"));
        svc = w->composerSession()->service();
        ComposerSessionService::StartParams p;  // offline engines; no provider
        p.durationSeconds = 16;
        p.maxSteps = 6;
        if (!svc->startFromBrief(p)) return false;
        svc->waitForRun();
        QApplication::processEvents();
        return true;
    }
    int approvable() const {
        const auto rows = svc->proposalRows();
        for (int i = 0; i < int(rows.size()); ++i)
            if (rows[std::size_t(i)].approvable) return i;
        return -1;
    }
    QString roleOf(int row) const { return QString::fromStdString(svc->coordinator()->proposals()[std::size_t(row)].role); }
};

}  // namespace

class TestAiChangeAnnouncement : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QVERIFY2(activateAccessibility(), "the platform accessibility could not be activated");
        QAccessible::installUpdateHandler(record);
    }
    void cleanupTestCase() {
        QAccessible::installUpdateHandler(nullptr);
        g_events = nullptr;
    }
    void announced();
    void announcedPlanted();
    void refusedAndManual();
    void restoredApproval();
    void restoredRefusal();
    void repeatedAnnouncements();
};

void TestAiChangeAnnouncement::announced() {
    Studio s;
    QVERIFY(s.open());
    const int row = s.approvable();
    QVERIFY2(row >= 0, "the offline session staged no change");
    const QString role = s.roleOf(row);
    QWidget* focusBefore = QApplication::focusWidget();
    const QWidgetList windowsBefore = QApplication::topLevelWidgets();
    std::vector<Event> ev;
    Recording rec(ev);
    QVERIFY(s.svc->approveRow(row));
    QApplication::processEvents();
    rec.stop();
    const QString finding = appliedFinding(ev, role);
    QVERIFY2(finding.isEmpty(), qPrintable(finding));
    qInfo("announced: %s", qPrintable(aiEvents(ev, QStringLiteral("AI change applied")).front().text));
    QCOMPARE(QApplication::focusWidget(), focusBefore);
    QCOMPARE(QApplication::activeModalWidget(), nullptr);
    // No new visible window or dialog, and no new top level other than a combo box's own hidden popup holder; every new
    // top level is named first, so a failure shows what appeared.
    const NewTopLevels added = newTopLevels(windowsBefore);
    if (!added.lines.isEmpty()) qInfo("new top-level widgets after the approval: %s", qPrintable(added.lines.join(QStringLiteral("; "))));
    QVERIFY2(added.visibleWindows == 0, qPrintable(added.lines.join(QStringLiteral("; "))));
    QVERIFY2(added.unexpected.isEmpty(), qPrintable(QStringLiteral("%1 new top-level widgets: %2")
                                                        .arg(added.unexpected.size())
                                                        .arg(added.unexpected.join(QStringLiteral("; ")))));
    {  // planted: a visible dialog opened now is caught by the same check
        QDialog planted;
        planted.setObjectName(QStringLiteral("planted_dialog"));
        planted.show();
        QApplication::processEvents();
        const NewTopLevels caught = newTopLevels(windowsBefore);
        QVERIFY2(caught.visibleWindows == 1 && caught.lines.join(QString()).contains(QStringLiteral("planted_dialog")),
                 qPrintable(caught.lines.join(QStringLiteral("; "))));
        planted.close();
    }
    {  // planted: a hidden top level that is not a combo box's popup holder is still counted
        QWidget hiddenHelper;
        hiddenHelper.setObjectName(QStringLiteral("planted_hidden_helper"));
        const NewTopLevels caught = newTopLevels(windowsBefore);
        QVERIFY2(caught.unexpected.join(QString()).contains(QStringLiteral("planted_hidden_helper")),
                 qPrintable(caught.lines.join(QStringLiteral("; "))));
    }
    // A second announcement adds no top level either (a hidden helper made per announcement would be a leak).
    if (const int second = s.approvable(); second >= 0) {
        const QWidgetList afterFirst = QApplication::topLevelWidgets();
        QVERIFY(s.svc->approveRow(second));
        QApplication::processEvents();
        const NewTopLevels again = newTopLevels(afterFirst);
        if (!again.lines.isEmpty()) qInfo("new top-level widgets after the second approval: %s", qPrintable(again.lines.join(QStringLiteral("; "))));
        QVERIFY2(again.lines.isEmpty(), qPrintable(again.lines.join(QStringLiteral("; "))));
    } else {
        qInfo("second announcement: the offline session staged one approvable change, so no second approval was checked");
    }
    // The alert also shows as status text and stays in the alert history (MG-537), as an AI change alert.
    const auto& h = s.w->alertCenter()->history();
    QVERIFY(std::any_of(h.begin(), h.end(), [](const Alert& a) { return a.kind == AlertKind::AiChange; }));
}

void TestAiChangeAnnouncement::announcedPlanted() {
    Studio s;
    QVERIFY(s.open());
    s.w->setAiChangeAnnouncements(false);  // the MG-308 passed wiring: only the count of changes waiting is announced
    const int row = s.approvable();
    QVERIFY(row >= 0);
    std::vector<Event> ev;
    Recording rec(ev);
    QVERIFY(s.svc->approveRow(row));
    QApplication::processEvents();
    rec.stop();
    const QString finding = appliedFinding(ev, s.roleOf(row));
    QVERIFY2(!finding.isEmpty(), "the planted passed state was not caught");
    qInfo("planted passed state caught: %s", qPrintable(finding));
}

void TestAiChangeAnnouncement::refusedAndManual() {
    Studio s;
    QVERIFY(s.open());
    const int row = s.approvable();
    QVERIFY(row >= 0);
    std::vector<Event> ev;
    Recording rec(ev);
    // The person's own edit: no AI change announcement.
    QVERIFY(s.w->document()->apply(QStringLiteral("Manual edit"), [](Composition& c) {
        c.tracks.front().notes.push_back({c.allocateId(), 0, 240, 72, 80});
        return okStatus();
    }));
    QApplication::processEvents();
    QCOMPARE(aiEvents(ev, QStringLiteral("AI change")).size(), 0);
    // The song changed since the session was prepared: the approval is refused and announced as not applied.
    QVERIFY(!s.svc->approveRow(row));
    QApplication::processEvents();
    rec.stop();
    const QList<Event> refused = aiEvents(ev, QStringLiteral("AI change not applied"));
    QCOMPARE(refused.size(), 1);
    QVERIFY2(refused.front().text.contains(QStringLiteral("ws.service.stale")), qPrintable(refused.front().text));
    QVERIFY(refused.front().assertive);  // MG-4866: a refusal interrupts, and its status line isn't said a second time
    for (const Event& e : ev) QVERIFY2(!e.text.startsWith(QStringLiteral("Not applied:")), qPrintable(e.text));
    QCOMPARE(aiEvents(ev, QStringLiteral("AI change applied")).size(), 0);
    qInfo("refused: %s", qPrintable(refused.front().text));
}

// A staged session saved in the song and reopened later: approving its change is announced the same way (all five
// parts), from the session record (offline engines here).
void TestAiChangeAnnouncement::restoredApproval() {
    Studio s;  // owns the temporary folder, which outlives the first studio window
    QVERIFY(s.open());
    QVERIFY(s.approvable() >= 0);
    s.svc = nullptr;
    s.w.reset();  // the studio closes; the project lock is released
    const QString songDir = s.dir.filePath("song");
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(songDir).ok());
    ComposerSessionService svc(&doc);
    QVERIFY(svc.restoreFromWorkspace());
    const auto rows = svc.proposalRows();
    int row = -1;
    for (int i = 0; i < int(rows.size()); ++i)
        if (rows[std::size_t(i)].approvable) { row = i; break; }
    QVERIFY2(row >= 0, "the reopened session has no staged change");
    const QString role = QString::fromStdString(svc.restoredRecord()->proposals[std::size_t(row)].role);
    QSignalSpy spy(&svc, &ComposerSessionService::aiChangeDecided);
    QVERIFY(svc.approveRow(row));
    QCOMPARE(spy.count(), 1);
    QVERIFY(spy.front().at(0).toBool());
    const QString text = spy.front().at(1).toString();
    const std::vector<Event> ev{{text, false}};
    const QString finding = appliedFinding(ev, role);
    QVERIFY2(finding.isEmpty(), qPrintable(finding));
    qInfo("restored: %s", qPrintable(text));
}

// MG-4866: the same, but the song changed meanwhile: the approval is refused, and that is told once, as a refused AI change. It isn't
// counted as a refusal of the session, which would be announced a second time. A decided change refuses a second decision.
void TestAiChangeAnnouncement::restoredRefusal() {
    Studio s;
    QVERIFY(s.open());
    QVERIFY(s.approvable() >= 0);
    s.svc = nullptr;
    s.w.reset();
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(s.dir.filePath("song")).ok());
    ComposerSessionService svc(&doc);
    QVERIFY(svc.restoreFromWorkspace());
    const auto rows = svc.proposalRows();
    int row = -1;
    for (int i = 0; i < int(rows.size()) && row < 0; ++i)
        if (rows[std::size_t(i)].approvable) row = i;
    QVERIFY(row >= 0);
    QVERIFY(doc.apply(QStringLiteral("Manual edit"), [](Composition& c) {
        c.tracks.front().notes.push_back({c.allocateId(), 0, 240, 72, 80});
        return okStatus();
    }));
    QSignalSpy spy(&svc, &ComposerSessionService::aiChangeDecided);
    QVERIFY(!svc.approveRow(row));
    QCOMPARE(spy.count(), 1);
    QVERIFY(!spy.front().at(0).toBool());
    QVERIFY2(svc.statusText().startsWith(QStringLiteral("Not applied:")), qPrintable(svc.statusText()));
    QCOMPARE(svc.refusals(), 0);
    QVERIFY(svc.rejectRow(row));
    QCOMPARE(svc.refusals(), 0);
    QVERIFY(!svc.rejectRow(row));
    QCOMPARE(svc.refusals(), 1);
    QCOMPARE(svc.refusalText(), svc.statusText());
}

MG_QTEST_MAIN(test_ai_change_announcement, TestAiChangeAnnouncement)
#include "test_ai_change_announcement.moc"

// Ten announcements in one window: the top-level count may grow once (helpers made on first use) but never again, so
// 78, 82, 82 passes and 78, 82, 86 (a widget left behind per announcement) fails. Every count and every new top level is
// printed.
void TestAiChangeAnnouncement::repeatedAnnouncements() {
    Studio s;
    QVERIFY(s.open());
    ComposerSessionService::StartParams p;
    p.durationSeconds = 16;
    p.maxSteps = 6;
    QList<int> counts{int(QApplication::topLevelWidgets().size())};
    QWidgetList afterFirst;
    QStringList grownLater;
    int runs = 1, refused = 0;
    auto settle = [&s] {  // the run's end reaches the window through queued signals: wait until it is idle
        for (int i = 0; i < 600 && s.svc->isRunning(); ++i) {
            s.svc->waitForRun();
            QTest::qWait(50);
        }
        QTest::qWait(300);  // the watcher's finished signal (refresh, persist, status) is delivered through the event loop
    };
    while (counts.size() <= 10) {
        settle();
        int row = s.approvable();
        if (row < 0) {
            p.seed = ++runs;  // a new seed per run, so the next change is not the one already applied
            if (runs > 24 || !s.svc->startFromBrief(p)) break;
            settle();
            row = s.approvable();
            if (row < 0) continue;
        }
        const QWidgetList before = QApplication::topLevelWidgets();
        if (!s.svc->approveRow(row)) {  // a refused approval (a stale row, for example) is no announcement of a change
            ++refused;
            QTest::qWait(100);
            const NewTopLevels r = newTopLevels(before);
            qInfo("approval refused (run %d, row %d): %s; new top levels: %s", runs, row, qPrintable(s.svc->statusText()),
                  r.lines.isEmpty() ? "none" : qPrintable(r.lines.join(QStringLiteral("; "))));
            if (refused > 20) break;
            p.seed = ++runs;
            if (!s.svc->startFromBrief(p)) break;
            settle();
            continue;
        }
        QApplication::processEvents();
        const NewTopLevels added = newTopLevels(before);
        counts << int(QApplication::topLevelWidgets().size());
        if (!added.lines.isEmpty())
            qInfo("announcement %d added: %s", int(counts.size()) - 1, qPrintable(added.lines.join(QStringLiteral("; "))));
        QVERIFY2(added.visibleWindows == 0, qPrintable(added.lines.join(QStringLiteral("; "))));
        if (counts.size() == 2) afterFirst = QApplication::topLevelWidgets();
        else if (!added.lines.isEmpty()) grownLater << added.lines;
    }
    QStringList shown;
    for (int c : counts) shown << QString::number(c);
    qInfo("top-level widgets before and after each announcement (%d runs, %d refused approvals): %s", runs, refused,
          qPrintable(shown.join(QStringLiteral(", "))));
    QVERIFY2(counts.size() >= 3, "fewer than two announcements were made");
    QVERIFY2(grownLater.isEmpty(), qPrintable(QStringLiteral("top levels added after the first announcement: ") + grownLater.join(QStringLiteral("; "))));
}
