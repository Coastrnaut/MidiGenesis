// MG-465 composer accessibility (Studio 2.0 window, real song workspace). Against the Qt-free catalogue
// (midigenesis/shell/composer_access.h): the AI composer tabs exist in catalogue order after Session and Workbench; every
// catalogued prompt, approval, progress and error control is present once its tab is raised (hosted panels are created
// with the workspace open), has a spoken name and takes Tab focus (status texts are named labels); the MG-529 naming scan
// reports no defect on any composer tab; Tab leaves every focusable control (no trap); no composer access key equals an
// access key of the live menu bar and none repeats within a tab; an offline-fallback refusal and choice are announced
// through the MG-537 alert center (assertive, then polite) without moving focus; decision rows state their state in words.
// Automated offscreen evidence about the software only: not a Narrator walkthrough (owner-pending, MG-540).
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QDockWidget>
#include <QGroupBox>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMenuBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <map>
#include <set>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_alerts.h"
#include "accessible_naming.h"
#include "document.h"
#include "mainwindow.h"
#include "review_hub.h"
#include "studio_shell.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/shell/composer_access.h"
#include "offline_fallback_panel.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("composer.mgworkspace");
    return o;
}
QString qs(std::string_view s) { return QString::fromUtf8(s.data(), int(s.size())); }
QChar mnemonicOf(const QString& text) {
    for (int i = 0; i + 1 < text.size(); ++i) {
        if (text[i] != QLatin1Char('&')) continue;
        if (text[i + 1] == QLatin1Char('&')) {
            ++i;
            continue;
        }
        return text[i + 1].toUpper();
    }
    return {};
}
QString captionOf(QWidget* w) {
    if (auto* b = qobject_cast<QAbstractButton*>(w)) return b->text();
    if (auto* l = qobject_cast<QLabel*>(w)) return l->buddy() ? l->text() : QString();
    if (auto* g = qobject_cast<QGroupBox*>(w)) return g->title();
    return {};
}
void settle() {
    for (int i = 0; i < 3; ++i) QCoreApplication::processEvents();
}
}  // namespace

class TestComposerAccessibility : public QObject {
    Q_OBJECT
private slots:
    void composerTabsAreKeyboardAccessible();
};

void TestComposerAccessibility::composerTabsAreKeyboardAccessible() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    MainWindow w(opts(d));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    auto* svc = w.document()->workspaceService();
    QVERIFY2(svc, "the song workspace must be attached");

    // A song session with one remote task that failed (decision rows and an offline offer to act on).
    ws::IdGenerator ids;
    {
        auto person = ws::DocumentBridge::attach(*svc);
        QVERIFY(person.ok());
        QVERIFY(person.value().edit(mgtest::modeSong(), "seed").ok());
        QVERIFY(svc->createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    }
    orch::SessionService sessions(svc->store(), ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "draft-1").take();
    orch::AssignmentService assignments(svc->store(), ids, mgtest::StepClock{});
    const auto harmony = mgtest::taskId(sessions, sid, "harmony@song");
    {
        auto cur = assignments.current(harmony).take();
        auto next = cur.assignment;
        next.providerProfile = "pp_00112233aabbccdd";
        QVERIFY(assignments.reassign(harmony, cur.version, next, orch::TaskActor::user(), "fixture").ok());
        const auto sys = orch::TaskActor::systemActor();
        for (auto to : {orch::TaskState::Ready, orch::TaskState::Running, orch::TaskState::Succeeded})
            QVERIFY(mgtest::moveTask(sessions, sid, "form@song", to, sys).ok());
        for (auto to : {orch::TaskState::Ready, orch::TaskState::Running, orch::TaskState::Failed})
            QVERIFY(mgtest::moveTask(sessions, sid, "harmony@song", to, sys).ok());
    }

    // MG-596 x MG-600/602: every composer tab shown (Professional); the Approvals, Proposal and Variants tabs live in the
    // Review page's hub and are checked there.
    QVERIFY(w.studioShell()->setLevel(shell::Level::Professional));
    ReviewHub* hub = w.studioShell()->reviewHub();
    QVERIFY(hub);
    auto* dock = w.findChild<QDockWidget*>("dockComposer");
    QVERIFY(dock);
    dock->show();
    dock->raise();
    auto* tabs = dock->findChild<QTabWidget*>("composerTabs");
    QVERIFY(tabs);

    // Tab order: Session, Workbench, then the catalogue.
    const auto& cat = shell::composerTabs();
    std::map<std::string, int> indexOf;
    for (int i = 0; i < tabs->count(); ++i) indexOf[tabs->widget(i)->property("mgTab").toString().toStdString()] = i;
    auto inHub = [&](std::string_view id) { return !indexOf.count(std::string(id)) && hub->view(QString::fromUtf8(id.data(), int(id.size()))); };
    int previous = 0;
    for (const auto& t : cat) {
        if (inHub(t.id)) continue;
        QVERIFY2(indexOf.count(std::string(t.id)), t.id.data());
        const int i = indexOf[std::string(t.id)];
        QVERIFY2(i > previous, t.id.data());
        QCOMPARE(tabs->tabText(i), qs(t.label));
        previous = i;
    }

    // Live menu-bar access keys.
    std::set<QChar> menuKeys;
    for (QAction* a : w.menuBar()->actions())
        if (QChar m = mnemonicOf(a->text()); !m.isNull()) menuKeys.insert(m);
    QVERIFY(menuKeys.size() >= 5);

    int controlsChecked = 0, tabsScanned = 0;
    for (const auto& t : cat) {
        QWidget* page = nullptr;
        if (inHub(t.id)) {
            const QString id = qs(t.id);
            QVERIFY(w.studioShell()->switchTo(shell::Workspace::Analyze));
            QVERIFY(hub->showView(id));
            settle();
            page = hub->view(id);
        } else {
            if (w.studioShell()->workspace() != shell::Workspace::Compose) {  // back from the Review page
                QVERIFY(w.studioShell()->switchTo(shell::Workspace::Compose));
                dock->show();
            }
            tabs->setCurrentIndex(indexOf[std::string(t.id)]);
            settle();
            page = tabs->currentWidget();
        }
        QVERIFY2(page->isVisible(), t.id.data());
        ++tabsScanned;
        // Names: the MG-529 scan on the raised tab.
        const auto defects = namingDefects(page);
        QString list;
        for (const auto& df : defects) list += df.rule + " " + df.path + "; ";
        QVERIFY2(defects.isEmpty(), qPrintable(QStringLiteral("%1: %2").arg(qs(t.id), list)));
        // Access keys: never a menu-bar key; unique within the tab.
        std::map<QChar, QString> used;
        for (QWidget* c : page->findChildren<QWidget*>()) {
            if (!c->isVisibleTo(page)) continue;
            const QChar m = mnemonicOf(captionOf(c));
            if (m.isNull()) continue;
            QVERIFY2(!menuKeys.count(m), qPrintable(QStringLiteral("%1: Alt+%2 (%3) is a menu-bar access key").arg(qs(t.id), QString(m), captionOf(c))));
            QVERIFY2(!used.count(m), qPrintable(QStringLiteral("%1: Alt+%2 used by '%3' and '%4'").arg(qs(t.id), QString(m), used[m], captionOf(c))));
            used[m] = captionOf(c);
        }
        // Catalogued controls of this tab.
        for (const auto& c : shell::composerControls()) {
            if (c.tab != t.id) continue;
            auto* x = page->findChild<QWidget*>(qs(c.object));
            QVERIFY2(x, qPrintable(QStringLiteral("%1/%2 missing").arg(qs(t.id), qs(c.object))));
            // A status text may be empty when there is nothing to report; whatever it shows is what is spoken.
            const auto* statusLabel = qobject_cast<QLabel*>(x);
            const bool silentStatus = c.status && statusLabel && statusLabel->text().trimmed().isEmpty();
            QVERIFY2(silentStatus || !spokenName(x).trimmed().isEmpty(), qPrintable(QStringLiteral("%1/%2 has no spoken name").arg(qs(t.id), qs(c.object))));
            if (statusLabel && !silentStatus) QVERIFY2(spokenName(x).contains(statusLabel->text().left(12).trimmed()) || !statusLabel->accessibleName().isEmpty(),
                                                         qPrintable(QStringLiteral("%1/%2 hides its text").arg(qs(t.id), qs(c.object))));
            if (!c.status) {
                QVERIFY2(x->focusPolicy() & Qt::TabFocus, qPrintable(QStringLiteral("%1/%2 not Tab-focusable").arg(qs(t.id), qs(c.object))));
                if (x->isEnabled() && x->isVisible()) {
                    x->setFocus(Qt::TabFocusReason);
                    settle();
                    if (QApplication::focusWidget() == x || x->isAncestorOf(QApplication::focusWidget())) {
                        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
                        settle();
                        QVERIFY2(QApplication::focusWidget() != x, qPrintable(QStringLiteral("%1/%2 traps Tab").arg(qs(t.id), qs(c.object))));
                    }
                }
            }
            ++controlsChecked;
        }
    }
    QCOMPARE(controlsChecked, int(shell::composerControls().size()));

    // Announcements: a refused choice (nothing selected) is assertive, the choice is polite; focus stays.
    tabs->setCurrentIndex(indexOf["offline_fallback"]);
    settle();
    auto* fallback = tabs->currentWidget()->findChild<OfflineFallbackPanel*>();
    if (!fallback) fallback = qobject_cast<OfflineFallbackPanel*>(tabs->currentWidget());
    QVERIFY(fallback);
    QCOMPARE(fallback->refresh(), 1);
    QVERIFY(fallback->offerList()->item(0)->text().contains("failed"));  // the state is in words
    fallback->offerList()->setFocus();
    settle();
    QWidget* focusBefore = QApplication::focusWidget();
    const auto alerts0 = w.alertCenter()->history().size();
    fallback->notNow();
    QVERIFY(!fallback->continueOffline());  // nothing selected: refused
    QCOMPARE(w.alertCenter()->history().size(), alerts0 + 1);
    QCOMPARE(w.alertCenter()->history().back().level, AlertLevel::Assertive);
    fallback->offerList()->setCurrentRow(0);
    QVERIFY(fallback->continueOffline());
    QCOMPARE(w.alertCenter()->history().size(), alerts0 + 2);
    QCOMPARE(w.alertCenter()->history().back().level, AlertLevel::Polite);
    QVERIFY(w.alertCenter()->history().back().text.contains("offline provider"));
    QCOMPARE(QApplication::focusWidget(), focusBefore);
    qInfo("composer tabs %d, catalogued controls %d, 0 naming defects, 0 access-key clashes with %d menu keys", tabsScanned,
          controlsChecked, int(menuKeys.size()));
}

MG_QTEST_MAIN(test_composer_accessibility, TestComposerAccessibility)
#include "test_composer_accessibility.moc"
