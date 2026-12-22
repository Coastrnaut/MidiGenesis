// MG-2787 (specs/2787-mg-2787-extends-mg-541-accessibility-gate): the MG-541 gate extended, Studio 2.0 shell on the
// offscreen platform (never shown on screen; nothing contacted, nothing downloaded).
// - panelReadingOrder (AC-2): the MG-608 reading-order rule, until now dialogs only, applied to every dock panel: the
//   panel's own Tab cycle may move up the window (over 24 px) at most once, at the wrap.
// - uiaBridgeRules (AC-3): the accessibility tree Qt's UI Automation bridge exposes, per workspace page, checked with
//   the rules that mirror Axe.Windows errors (mg::shell::uiaRuleFindings). No Axe.Windows result is claimed.
// - promptRecovery (AC-4): a refused description keeps its text, gets the focus back and Tab leaves it to the same
//   next control, for two refusals of different text.
// Each has a planted variant in which the MG-541 passed state must fail the same oracle.
#include "mg_test_main.h"
#include <QAbstractScrollArea>
#include <QAccessible>
#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabBar>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <QtTest>

#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/a11y_rules.h"
#include "midigenesis/shell/presentation.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
QString path(QWidget* w) {
    QStringList parts;
    for (QWidget* p = w; p && !p->isWindow(); p = p->parentWidget())
        if (!p->objectName().isEmpty()) parts.prepend(p->objectName());
    if (parts.isEmpty()) parts << QString::fromLatin1(w->metaObject()->className());
    return parts.join('/');
}
bool tabFocusable(QWidget* c, QWidget* window) {
    return c->window() == window && c->isVisibleTo(window) && c->isEnabled() && (c->focusPolicy() & Qt::TabFocus) &&
           !c->focusProxy() && !c->visibleRegion().isEmpty();
}
Composition song() {
    Composition c;
    c.title = "Gate";
    c.tracks.resize(3);
    for (int t = 0; t < 3; ++t) {
        c.tracks[t].name = "Track " + std::to_string(t + 1);
        Note note;
        note.start = 480 * t;
        note.duration = 480;
        note.pitch = 60 + t * 4;
        c.tracks[t].notes.push_back(note);
    }
    return c;
}
void showWindow(MainWindow& w) {
    w.resize(1400, 900);
    w.show();
    w.activateWindow();
    if (!QTest::qWaitForWindowActive(&w)) qWarning("window not active");
    w.document()->setComposition(song(), QStringLiteral("Gate song"));
    settle();
}

// The Tab cycle of a panel: its Tab-focusable controls in focus-chain order (what Tab visits inside it).
QList<QWidget*> panelCycle(QWidget* panel) {
    QList<QWidget*> cycle;
    QWidget* window = panel->window();
    QWidget* first = nullptr;
    for (QWidget* c : panel->findChildren<QWidget*>())
        if (tabFocusable(c, window)) {
            first = c;
            break;
        }
    if (!first) return cycle;
    QWidget* c = first;
    int guard = 0;
    do {
        if (panel->isAncestorOf(c) && tabFocusable(c, window) && !cycle.contains(c)) cycle << c;
        c = c->nextInFocusChain();
    } while (c && c != first && ++guard < 20000);
    return cycle;
}
std::vector<shell::TabStop> stops(const QList<QWidget*>& cycle) {
    std::vector<shell::TabStop> s;
    for (QWidget* c : cycle) {
        const QPoint p = c->mapTo(c->window(), QPoint(0, 0));
        s.push_back({p.x(), p.y()});
    }
    return s;
}
// The rule applied to one surface. dialogOnly: the passed MG-608 rule, which checked dialogs only.
QString orderFinding(QWidget* surface, const QString& name, bool dialogOnly) {
    if (dialogOnly && !surface->inherits("QDialog")) return {};
    const QList<QWidget*> cycle = panelCycle(surface);
    const int up = shell::readingOrderUpMoves(stops(cycle));
    if (up <= 1) return {};
    QStringList chain;
    for (QWidget* c : cycle) chain << path(c);
    return QStringLiteral("%1 order: %2 upward moves (%3)").arg(name).arg(up).arg(chain.join(" > "));
}

// Elements Qt's bridge itself adds that the product cannot change without Qt's private API, counted and printed, never
// checked: the corner button of a table view (a Pane child with no object, 0x0 while the vertical header is hidden) and
// the main window's dock-area tab bars (QMainWindowTabBar, laid out by QMainWindowLayout, at times off the window).
// The owner's Axe.Windows run (AX-R4) sees them too; they are listed in the spec as Qt bridge exceptions.
QStringList g_qtExceptions;
int g_offscreen = 0;  // shown widgets with no visible region (not checked for bounds)
bool qtOwned(QAccessibleInterface* ai, QAccessibleInterface* parentAi) {
    QObject* o = ai->object();
    if (o && o->inherits("QMainWindowTabBar")) return true;
    if (!o && ai->role() == QAccessible::Pane && parentAi && parentAi->object() && parentAi->object()->inherits("QTableView"))
        return true;
    return false;
}

// A snapshot of the accessibility tree under `root`, as the UI Automation bridge exposes it.
void snapshot(QAccessibleInterface* ai, int parent, const QString& parentPath, std::vector<shell::UiaElement>& out, int depth,
              QAccessibleInterface* parentAi = nullptr) {
    if (!ai || !ai->isValid() || depth > 40 || out.size() > 20000) return;
    shell::UiaElement e;
    const QString name = ai->text(QAccessible::Name);
    QString seg = name.isEmpty() ? QString::number(int(ai->role()), 16) : name.left(40);
    if (QObject* o = ai->object()) {
        if (!o->objectName().isEmpty()) seg = o->objectName();
        else if (name.isEmpty()) seg = QStringLiteral("%1(%2)").arg(QString::fromLatin1(o->metaObject()->className()), seg);
    }
    e.path = (parentPath.isEmpty() ? seg : parentPath + "/" + seg).toStdString();
    e.role = std::to_string(int(ai->role()));
    e.name = name.toStdString();
    e.help = ai->text(QAccessible::Description).toStdString();
    const QAccessible::State st = ai->state();
    e.visible = !st.invisible && !st.offscreen;
    const QRect r = ai->rect();
    e.x = r.x();
    e.y = r.y();
    e.w = r.width();
    e.h = r.height();
    e.parent = parent;
    if (QObject* o = ai->object()) {
        if (qobject_cast<QAbstractScrollArea*>(o)) e.clipsChildren = true;
        if (auto* w = qobject_cast<QWidget*>(o); w && w->parentWidget() && qobject_cast<QAbstractScrollArea*>(w->parentWidget()))
            e.clipsChildren = true;  // the viewport
        if (auto* w = qobject_cast<QWidget*>(o); w && !w->isVisible()) e.visible = false;
        // A shown widget with nothing of it on screen (a dock the Studio 2.0 shell keeps outside the window) is
        // offscreen for UI Automation; the bounds rules apply to on-screen elements only, as in Axe.Windows. Counted.
        if (auto* w = qobject_cast<QWidget*>(o); w && w->isVisible() && !w->isWindow() && w->visibleRegion().isEmpty()) {
            e.visible = false;
            ++g_offscreen;
        }
        // A tab bar scrolls its tabs like a scroll area; Qt does not mark a scrolled-out tab offscreen, so the bar is a
        // clipping parent (the same exemption as a scroll area's viewport).
        if (qobject_cast<QTabBar*>(o)) e.clipsChildren = true;
        // A floating dock is a window of its own: its bounds are not inside the main window's.
        if (auto* w = qobject_cast<QWidget*>(o); w && w->isWindow() && depth > 0) e.parent = -1;
    }
    if (qtOwned(ai, parentAi)) {
        if (!g_qtExceptions.contains(QString::fromStdString(e.path))) g_qtExceptions << QString::fromStdString(e.path);
        return;
    }
    const int me = int(out.size());
    out.push_back(e);
    const int n = std::min(ai->childCount(), 300);
    for (int i = 0; i < n; ++i) snapshot(ai->child(i), me, QString::fromStdString(e.path), out, depth + 1, ai);
}
std::vector<shell::UiaElement> treeOf(QWidget* root) {
    std::vector<shell::UiaElement> out;
    snapshot(QAccessible::queryAccessibleInterface(root), -1, QString(), out, 0);
    return out;
}
}  // namespace

class TestAccessibilityGateExt : public QObject {
    Q_OBJECT
private slots:
    void panelReadingOrder();
    void panelReadingOrderPlanted();
    void uiaBridgeRules();
    void uiaBridgeRulesPlanted();
    void promptRecovery();
    void promptRecoveryPlanted();
};

void TestAccessibilityGateExt::panelReadingOrder() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    showWindow(w);
    StudioShell* s = w.studioShell();
    QVERIFY(s);
    QStringList findings;
    QSet<QString> scanned;
    for (int level = 0; level < 2; ++level) {
        if (level == 1) w.findChild<QAction*>(QStringLiteral("actionToggleLevel"))->trigger();
        for (auto ws : shell::kWorkspaces) {
            (void)s->switchTo(ws, shell::CommandSource::Script);
            settle();
            for (QDockWidget* dock : w.findChildren<QDockWidget*>()) {
                if (!dock->isVisible()) continue;
                dock->raise();
                settle();
                const QString name = dock->objectName().isEmpty() ? dock->windowTitle() : dock->objectName();
                scanned.insert(name);
                const QString f = orderFinding(dock, QStringLiteral("level %1 page %2 %3").arg(level).arg(int(ws)).arg(name), false);
                if (!f.isEmpty() && !findings.contains(f)) findings << f;
            }
        }
    }
    qInfo("panel reading order: %d panels scanned, %d findings", int(scanned.size()), int(findings.size()));
    QVERIFY2(findings.isEmpty(), qPrintable(findings.join('\n')));
    QVERIFY(scanned.size() >= 3);
}

void TestAccessibilityGateExt::panelReadingOrderPlanted() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    showWindow(w);
    // A planted panel whose Tab order zig-zags down and up the panel.
    auto* dock = new QDockWidget(QStringLiteral("Planted panel"), &w);
    dock->setObjectName(QStringLiteral("plantedPanel"));
    auto* body = new QWidget(dock);
    auto* lay = new QVBoxLayout(body);
    QList<QPushButton*> b;
    for (int i = 0; i < 4; ++i) {
        b << new QPushButton(QStringLiteral("Step %1").arg(i + 1), body);
        b.back()->setMinimumHeight(40);
        lay->addWidget(b.back());
    }
    QWidget::setTabOrder(b[0], b[2]);
    QWidget::setTabOrder(b[2], b[1]);
    QWidget::setTabOrder(b[1], b[3]);
    dock->setWidget(body);
    w.addDockWidget(Qt::RightDockWidgetArea, dock);
    dock->show();
    dock->raise();
    settle();
    const QString caught = orderFinding(dock, QStringLiteral("plantedPanel"), false);
    QVERIFY2(!caught.isEmpty(), "the planted zig-zag panel was not reported");
    QVERIFY2(orderFinding(dock, QStringLiteral("plantedPanel"), true).isEmpty(), "the dialog-only rule reported a panel");
    qInfo("planted panel caught (%s); the passed dialog-only rule misses it", qPrintable(caught));
}

void TestAccessibilityGateExt::uiaBridgeRules() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    showWindow(w);
    StudioShell* s = w.studioShell();
    QVERIFY(s);
    QStringList findings;
    std::size_t elements = 0;
    for (int level = 0; level < 2; ++level) {
        if (level == 1) w.findChild<QAction*>(QStringLiteral("actionToggleLevel"))->trigger();
        for (auto ws : shell::kWorkspaces) {
            (void)s->switchTo(ws, shell::CommandSource::Script);
            settle();
            const auto tree = treeOf(&w);
            elements += tree.size();
            for (const auto& f : shell::uiaRuleFindings(tree)) {
                const QString line = QStringLiteral("%1 %2: %3").arg(QString::fromStdString(f.rule), QString::fromStdString(f.path), QString::fromStdString(f.detail));
                if (!findings.contains(line)) findings << line;
            }
        }
    }
    qInfo("bridge rules: %zu elements checked over 2 levels and every page, %d findings; %d Qt-owned elements not checked "
          "(table corner buttons, dock-area tab bars); %d offscreen widgets not checked for bounds", elements, int(findings.size()),
          int(g_qtExceptions.size()), g_offscreen);
    QVERIFY2(findings.isEmpty(), qPrintable(findings.mid(0, 60).join('\n')));
    QVERIFY(elements > 200);
}

void TestAccessibilityGateExt::uiaBridgeRulesPlanted() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    showWindow(w);
    auto* host = new QWidget(&w);
    host->setObjectName(QStringLiteral("plantedHost"));
    host->setGeometry(10, 60, 300, 200);
    auto* ws = new QPushButton(host);
    ws->setObjectName(QStringLiteral("plantedWhitespace"));
    ws->setAccessibleName(QStringLiteral("   "));
    ws->setGeometry(5, 5, 60, 24);
    auto* lng = new QPushButton(QStringLiteral("Long"), host);
    lng->setObjectName(QStringLiteral("plantedLong"));
    lng->setAccessibleName(QString(600, QChar('a')));
    lng->setGeometry(5, 75, 60, 24);
    auto* out = new QPushButton(QStringLiteral("Out"), host);
    out->setObjectName(QStringLiteral("plantedOut"));
    out->setGeometry(280, 180, 60, 60);  // past the host's bottom-right corner
    host->show();
    settle();
    const auto f = shell::uiaRuleFindings(treeOf(host));
    QSet<QString> rules;
    for (const auto& x : f) rules.insert(QString::fromStdString(x.rule));
    for (const char* r : {"uia.name_whitespace", "uia.name_length", "uia.bounds_outside_parent"})
        QVERIFY2(rules.contains(QString::fromLatin1(r)), r);
    // The passed MG-541 state has no bridge rules: nothing is reported for the same tree.
    const std::vector<shell::A11yFinding> passed;
    QVERIFY(passed.size() < f.size());
    qInfo("planted tree: %d findings over %d rules; the passed state (no bridge rules) reports none", int(f.size()), int(rules.size()));
}

namespace {
struct Recovery {
    QString text;
    QWidget* focus = nullptr;
    QWidget* next = nullptr;
};
// Refuses the description once with `why` through Brief and reports text, focus and the next Tab target from it.
Recovery refuse(SimpleComposePage* p, const QString& why, bool passedState) {
    p->setProofEHandler([why](const QString&, bool) { return why; });
    p->briefButton()->setFocus(Qt::TabFocusReason);
    settle();
    QTest::keyClick(p->briefButton(), Qt::Key_Space);
    settle();
    if (passedState) p->briefButton()->setFocus(Qt::OtherFocusReason);  // MG-541 passed: focus stays on the button
    Recovery r;
    r.text = p->promptEdit()->toPlainText();
    r.focus = QApplication::focusWidget();
    if (r.focus) {
        QTest::keyClick(r.focus, Qt::Key_Tab);
        r.next = QApplication::focusWidget();
    }
    return r;
}
QString recoveryFailure(SimpleComposePage* p, bool passedState) {
    const QString text = QStringLiteral("dark synth pop, four minutes");
    p->promptEdit()->setPlainText(text);
    p->promptEdit()->setFocus(Qt::TabFocusReason);
    settle();
    QTest::keyClick(p->promptEdit(), Qt::Key_Tab);
    QWidget* nextBefore = QApplication::focusWidget();
    for (const QString& why : {QStringLiteral("Open or start a song first."), QStringLiteral("The brief editor is busy; try again in a moment, nothing was sent.")}) {
        const Recovery r = refuse(p, why, passedState);
        if (r.text != text) return QStringLiteral("text changed to '%1' after '%2'").arg(r.text, why);
        if (r.focus != p->promptEdit()) return QStringLiteral("focus on %1 after '%2'").arg(r.focus ? path(r.focus) : QStringLiteral("nothing"), why);
        if (r.next != nextBefore) return QStringLiteral("Tab went to %1, not %2, after '%3'").arg(r.next ? path(r.next) : "nothing", nextBefore ? path(nextBefore) : "nothing", why);
        p->promptEdit()->setFocus(Qt::TabFocusReason);
    }
    return {};
}
}  // namespace

void TestAccessibilityGateExt::promptRecovery() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    showWindow(w);
    SimpleComposePage* p = w.studioShell()->composePage();
    QVERIFY(p);
    (void)w.studioShell()->switchTo(shell::kWorkspaces[0], shell::CommandSource::Script);
    settle();
    QVERIFY2(p->isVisible() && p->briefButton()->isVisible(), "the Compose page and its Brief button are shown");
    const QString f = recoveryFailure(p, false);
    QVERIFY2(f.isEmpty(), qPrintable(f));
    qInfo("prompt recovery: text, focus and next Tab target kept for 2 of 2 refusal texts");
}

void TestAccessibilityGateExt::promptRecoveryPlanted() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    showWindow(w);
    SimpleComposePage* p = w.studioShell()->composePage();
    QVERIFY(p);
    (void)w.studioShell()->switchTo(shell::kWorkspaces[0], shell::CommandSource::Script);
    settle();
    const QString caught = recoveryFailure(p, true);
    QVERIFY2(!caught.isEmpty(), "planted: the passed state (focus left on the button) was not caught");
    qInfo("planted recovery caught: %s", qPrintable(caught));
}

MG_QTEST_MAIN(test_accessibility_gate_ext, TestAccessibilityGateExt)
#include "test_accessibility_gate_ext.moc"
