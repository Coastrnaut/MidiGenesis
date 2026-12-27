// MG-2557 (specs/2557-mg-2557-extends-mg-533-contrast-validation): contrast measured on what the studio draws, beyond
// MG-533's palette audit. Studio 2.0 window on the offscreen platform (nothing shown on screen, nothing contacted).
// - paintedPages (AC-1): every workspace page in three themes; every shown, enabled text widget measured as drawn, 4.5:1.
// - focusSelectionReport (AC-2): focus indicators (push button, line edit, list, tab bar) and list selection measured
//   between two renders, 3:1, written to contrast-capture-report.txt in the temporary folder and printed.
// - tabBarLabels (AC-3): every shown tab bar, three themes, both simulated system schemes, labels 4.5:1.
// - composerTabsApprovals / composerTabsBrief (AC-4, AC-5): the AI composer dock's tab bar with the Approvals or the
//   Brief tab current: labels legible, the current tab marked (3:1 face or a 60 % row line).
// Each planted variant builds a fault of its kind in the same window: the new check reports it while MG-533's passed
// palette audit of that window has no failing row. Design targets only; no conformance claim.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAccessible>
#include <QAction>
#include <QCheckBox>
#include <QRadioButton>
#include <QStyle>
#include <QStyleOption>
#include <QApplication>
#include <QComboBox>
#include <QDockWidget>
#include <QFile>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QStyleFactory>
#include <QStyleHints>
#include <QTabBar>
#include <QTabWidget>
#include <QToolButton>
#include <QTemporaryDir>
#include <QTextStream>
#include <QVBoxLayout>
#include <QtTest>

#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/pianoroll/drawn_contrast.h"
#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/shell/presentation.h"
#include "review_hub.h"
#include "studio_shell.h"
#include "theme_palette.h"

using namespace mg;
using namespace mg::gui;

namespace {
const QStringList kThemes = {"light", "dark", "high-contrast"};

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
// With a song workspace (the composer tabs that need one are created, MG-465).
MainWindow::Options workspaceOpts(QTemporaryDir& d) {
    MainWindow::Options o = opts(d);
    o.workspaceDir = d.filePath("contrast.mgworkspace");
    return o;
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
Composition song() {
    Composition c;
    c.title = "Contrast";
    c.tracks.resize(2);
    for (int t = 0; t < 2; ++t) {
        c.tracks[t].name = "Track " + std::to_string(t + 1);
        Note note;
        note.start = 480 * t;
        note.duration = 480;
        note.pitch = 60 + t * 4;
        c.tracks[t].notes.push_back(note);
    }
    return c;
}
bool showWindow(MainWindow& w) {
    w.resize(1400, 900);
    w.show();
    w.activateWindow();
    const bool shown = QTest::qWaitForWindowExposed(&w, 5000);
    (void)QTest::qWaitForWindowActive(&w, 5000);
    w.document()->setComposition(song(), QStringLiteral("Contrast song"));
    settle();
    return shown;
}

roll::PixelGrid grid(const QImage& src) {
    const QImage img = src.convertToFormat(QImage::Format_RGB32);
    roll::PixelGrid g;
    g.width = img.width();
    g.height = img.height();
    g.px.reserve(std::size_t(g.width) * std::size_t(g.height));
    for (int y = 0; y < g.height; ++y)
        for (int x = 0; x < g.width; ++x) {
            const QRgb c = img.pixel(x, y);
            g.px.push_back({std::uint8_t(qRed(c)), std::uint8_t(qGreen(c)), std::uint8_t(qBlue(c)), 255});
        }
    return g;
}
// Device-independent grab: rendered at scale 1 so a pixel row is a logical row.
roll::PixelGrid grabGrid(QWidget* w, const QRect& r = QRect()) {
    QImage img = w->grab(r.isNull() ? w->rect() : r).toImage();
    if (img.devicePixelRatio() != 1.0) img = img.scaled(img.size() / img.devicePixelRatio(), Qt::IgnoreAspectRatio, Qt::FastTransformation);
    return grid(img);
}
QString hex(roll::Rgba c) { return QString::fromStdString(roll::toHex(c)); }

// MG-533's passed check: the palette audit of the window for the theme (every row passes).
bool mg533Passes(QWidget& w, const QString& theme) {
    for (const auto& r : contrastAudit(w.palette(), theme))
        if (!r.pass) return false;
    return true;
}

QString name(QWidget* w) {
    QStringList parts;
    for (QWidget* p = w; p && !p->isWindow(); p = p->parentWidget())
        if (!p->objectName().isEmpty()) {
            parts.prepend(p->objectName());
            if (parts.size() == 3) break;
        }
    return parts.isEmpty() ? QString::fromLatin1(w->metaObject()->className()) : parts.join('/');
}
// The text a widget draws itself (empty: no glyphs of its own, skipped).
QString ownText(QWidget* w) {
    if (auto* l = qobject_cast<QLabel*>(w)) return l->pixmap().isNull() ? l->text() : QString();
    if (auto* b = qobject_cast<QAbstractButton*>(w)) return b->text();
    if (auto* e = qobject_cast<QLineEdit*>(w)) return e->text().isEmpty() ? e->placeholderText() : e->text();
    if (auto* c = qobject_cast<QComboBox*>(w)) return c->isEditable() ? QString() : c->currentText();
    if (auto* g = qobject_cast<QGroupBox*>(w)) return g->title();
    return {};
}
// The rectangle where a widget draws its own text, so the measure sees only the text and the face behind it (review
// 2026-12-22: over the whole widget the most contrasting colour anywhere, such as a check box's dark indicator, was taken
// for the text, so faint text beside a dark indicator passed).
QRect textArea(QWidget* w) {
    QStyle* st = w->style();
    if (auto* b = qobject_cast<QCheckBox*>(w)) {
        QStyleOptionButton o;
        o.initFrom(b);
        o.text = b->text();
        o.icon = b->icon();
        o.iconSize = b->iconSize();
        return st->subElementRect(QStyle::SE_CheckBoxContents, &o, b);
    }
    if (auto* b = qobject_cast<QRadioButton*>(w)) {
        QStyleOptionButton o;
        o.initFrom(b);
        o.text = b->text();
        o.icon = b->icon();
        o.iconSize = b->iconSize();
        return st->subElementRect(QStyle::SE_RadioButtonContents, &o, b);
    }
    if (auto* g = qobject_cast<QGroupBox*>(w)) {
        QStyleOptionGroupBox o;
        o.initFrom(g);
        o.text = g->title();
        o.lineWidth = 1;
        o.midLineWidth = 0;
        o.textAlignment = g->alignment();
        o.subControls = QStyle::SC_GroupBoxFrame | QStyle::SC_GroupBoxLabel;
        if (g->isCheckable()) o.subControls |= QStyle::SC_GroupBoxCheckBox;
        o.features = g->isFlat() ? QStyleOptionFrame::Flat : QStyleOptionFrame::None;
        return st->subControlRect(QStyle::CC_GroupBox, &o, QStyle::SC_GroupBoxLabel, g);
    }
    if (auto* l = qobject_cast<QLabel*>(w)) return l->contentsRect();
    return w->rect();
}
// The drawn label measured inside its text area (inset 1 there; the whole widget at inset 3 otherwise).
roll::DrawnLabel textContrast(QWidget* c) {
    const QRect a = textArea(c).intersected(c->rect());
    const bool own = a != c->rect();
    return roll::drawnLabelContrast(grabGrid(c, a), own ? 1 : 3);
}
struct PageCounts {
    int measured = 0, exempt = 0, small = 0;
};
// AC-1 oracle over the shown text widgets under `root`. Returns the rows below 4.5:1.
QStringList paintedFailures(QWidget* root, const QString& where, PageCounts* counts) {
    QStringList out;
    for (QWidget* c : root->findChildren<QWidget*>()) {
        if (!c->isVisible() || c->visibleRegion().isEmpty()) continue;
        const QString text = ownText(c).trimmed();
        if (text.isEmpty()) continue;
        if (!c->isEnabled()) {
            ++counts->exempt;  // MG-533 exception: disabled text
            continue;
        }
        if (c->width() < 10 || c->height() < 10) {
            ++counts->small;
            continue;
        }
        const roll::DrawnLabel m = textContrast(c);
        if (!m.measured) {
            ++counts->small;
            continue;
        }
        ++counts->measured;
        if (!(m.ratio >= 4.5))
            out << QStringLiteral("%1 %2 '%3': %4:1 (text %5 on %6)").arg(where, name(c), text.left(40)).arg(m.ratio, 0, 'f', 2).arg(hex(m.text), hex(m.face));
    }
    return out;
}

// AC-3/4/5 oracle on one tab bar. currentMarked: the current tab carries a mark (null to skip).
QStringList tabFailures(QTabBar* bar, const QString& where, int* labels, bool checkMark, bool unselectedOnly = false) {
    QStringList out;
    if (!bar || bar->count() == 0) return out;
    roll::Rgba unselectedFace{};
    bool haveUnselected = false;
    int endSkipped = 0, measuredHere = 0;  // the skip rules may only drop the tabs at the bar's two ends
    bool currentMeasured = false;
    for (int i = 0; i < bar->count(); ++i) {
        const QRect r = bar->tabRect(i);
        if (!bar->isTabVisible(i) || r.isEmpty()) continue;
        if (!bar->rect().intersects(r)) {  // scrolled out of its bar: counted as skipped with its name
            qInfo().noquote() << QStringLiteral("%1 tab '%2' skipped: scrolled out of the bar").arg(where, bar->tabText(i));
            continue;
        }
        // Only the part a person sees: a tab partly under the bar's scroll buttons is measured beside them (batch P,
        // 2026-12-22: Fusion's scroll arrows over the tab after the current one were read as its label, 4.35:1, and a
        // disabled native arrow as 1.64:1; the buttons are not the label).
        QRect seen = r.intersected(bar->rect());
        bool covered = false;
        for (QToolButton* b : bar->findChildren<QToolButton*>(Qt::FindDirectChildrenOnly)) {
            const QRect bg = b->geometry();
            if (!b->isVisible() || !bg.intersects(seen)) continue;
            covered = true;
            if (bg.left() > seen.left()) seen.setRight(bg.left() - 1);
            else seen.setLeft(bg.right() + 1);
        }
        if (seen.width() < seen.height()) {  // too little of it shows to hold a label
            qInfo().noquote() << QStringLiteral("%1 tab '%2' skipped: %3").arg(where, bar->tabText(i),
                                     covered ? QStringLiteral("under the bar's scroll buttons") : QStringLiteral("mostly scrolled out of the bar"));
            ++endSkipped;
            continue;
        }
        const roll::PixelGrid g = grabGrid(bar, seen);
        if (i != bar->currentIndex() && !haveUnselected) unselectedFace = roll::dominantColour(g, 3), haveUnselected = true;
        if (unselectedOnly && i == bar->currentIndex()) continue;
        if (!bar->isTabEnabled(i)) continue;
        const roll::DrawnLabel m = roll::drawnLabelContrast(g, 3);
        if (!m.measured) continue;
        ++*labels;
        ++measuredHere;
        if (i == bar->currentIndex()) currentMeasured = true;
        if (!(m.ratio >= 4.5))
            out << QStringLiteral("%1 tab '%2'%3: %4:1 (text %5 on %6)").arg(where, bar->tabText(i), i == bar->currentIndex() ? " (current)" : "")
                       .arg(m.ratio, 0, 'f', 2).arg(hex(m.text), hex(m.face));
    }
    // A guard on the skip rules themselves: they never drop the current tab, more than the two tabs at the bar's ends, or
    // every label of a bar.
    if (!unselectedOnly && bar->currentIndex() >= 0 && bar->isTabEnabled(bar->currentIndex()) && !currentMeasured)
        out << QStringLiteral("%1 current tab '%2' not measured").arg(where, bar->tabText(bar->currentIndex()));
    if (endSkipped > 2) out << QStringLiteral("%1: %2 tabs in view skipped, at most the 2 at the bar's ends may be").arg(where).arg(endSkipped);
    if (measuredHere == 0) out << QStringLiteral("%1: no tab label measured").arg(where);
    if (checkMark && haveUnselected && bar->currentIndex() >= 0) {
        const QRect r = bar->tabRect(bar->currentIndex()).intersected(bar->rect());
        const roll::TabMarkMeasure mk = roll::currentTabMark(grabGrid(bar, r), unselectedFace);
        if (!mk.marked)
            out << QStringLiteral("%1 current tab '%2' not marked: face %3:1, best row %4 %").arg(where, bar->tabText(bar->currentIndex()))
                       .arg(mk.faceRatio, 0, 'f', 2).arg(int(mk.rowCoverage * 100));
    }
    return out;
}

// Simulated Windows colour scheme, as in MG-533's rendered-controls test.
void simulateSystemScheme(bool dark) {
    QGuiApplication::styleHints()->setColorScheme(dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
    MainWindow::setSystemThemeProbe([dark] { return std::make_pair(dark, false); });
}
void restoreSystemScheme() {
    QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Unknown);
    MainWindow::setSystemThemeProbe({});
}
void useWindows11IfPresent() {
    if (QStyleFactory::keys().contains(QStringLiteral("windows11"), Qt::CaseInsensitive))
        if (QStyle* s = QStyleFactory::create(QStringLiteral("windows11"))) QApplication::setStyle(s);
}

QTabWidget* composerTabs(MainWindow& w) {
    w.showPanel(QStringLiteral("dockComposer"));
    settle();
    return w.findChild<QTabWidget*>(QStringLiteral("composerTabs"));
}
int tabIndex(QTabWidget* t, const QString& label) {
    for (int i = 0; i < t->count(); ++i)
        if (t->tabText(i).remove('&') == label) return i;
    return -1;
}
// The tab's index after making it shown: tabs of the professional level (Approvals, MG-454) need the level toggle.
int shownTab(MainWindow& w, QTabWidget* t, const QString& label) {
    int i = tabIndex(t, label);
    if (i >= 0 && !t->isTabVisible(i)) {
        if (auto* a = w.findChild<QAction*>(QStringLiteral("actionToggleLevel"))) a->trigger();
        settle();
        i = tabIndex(t, label);
    }
    return i >= 0 && t->isTabVisible(i) ? i : -1;
}

// AC-2 oracle: one state change of `c`, rendered before and after.
struct Indicator {
    QString row;
    bool pass = false;
};
// Keyboard focus as a person moves it from the keyboard. Qt draws keyboard focus cues only in a window that has seen
// keyboard navigation; a keyboard-shortcut focus change marks it so on every platform (the offscreen platform's
// synthetic Tab does not), and the window keeps the mark for both renders.
Indicator focusIndicator(QWidget* c, QWidget* away, const QString& theme, const QString& label, const QRect& region = QRect()) {
    away->setFocus(Qt::ShortcutFocusReason);
    settle();
    const roll::PixelGrid before = grabGrid(c, region);
    c->setFocus(Qt::ShortcutFocusReason);
    settle();
    const roll::PixelGrid after = grabGrid(c, region);
    const roll::IndicatorMeasure m = roll::indicatorContrast(before, after);
    Indicator out;
    out.pass = m.pass && c->hasFocus();
    if (!out.pass)
        qInfo().noquote() << label << "focus" << c->hasFocus() << "focusWidget" << (QApplication::focusWidget() ? QApplication::focusWidget()->metaObject()->className() : "none")
                          << "kbdcue" << c->window()->testAttribute(Qt::WA_KeyboardFocusChange) << "active" << c->window()->isActiveWindow() << "style" << c->style()->name();
    out.row = QStringLiteral("%1\t%2\tfocus\t%3\t3.0\t%4 of %5 changed pixels at target\t%6")
                  .arg(theme, label).arg(m.medianRatio, 0, 'f', 2).arg(m.atTarget).arg(m.changed).arg(out.pass ? "pass" : "FAIL");
    return out;
}
}  // namespace

class TestDrawnContrast : public QObject {
    Q_OBJECT
private slots:
    void measures();
    void paintedPages();
    void paintedPagesPlanted();
    void focusSelectionReport();
    void focusSelectionPlanted();
    void focusRingHiddenFromAccessibility();
    void tabBarLabels();
    void tabBarLabelsPlanted();
    void composerTabsApprovals();
    void composerTabsUnmarkedPlanted();
    void composerTabsBrief();
    void composerTabsFaintPlanted();
};

namespace {
// Every accessible interface under `root` (depth-first, bounded) whose object is `target`, as "role name" lines.
void accessibleFind(QAccessibleInterface* iface, QObject* target, int depth, QStringList* hits) {
    if (!iface || depth > 40) return;
    if (iface->object() == target) hits->append(QStringLiteral("role %1, name '%2'").arg(int(iface->role())).arg(iface->text(QAccessible::Name)));
    for (int i = 0; i < iface->childCount(); ++i) accessibleFind(iface->child(i), target, depth + 1, hits);
}
}  // namespace

// MG-2557 (review 2026-12-22): the keyboard focus ring is drawn over the focused control; it must not appear in the
// accessibility tree as a nameless child of that control. Planted: a plain overlay child (the ring as it was) is found.
void TestDrawnContrast::focusRingHiddenFromAccessibility() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(showWindow(w));
    auto* dock = new QDockWidget(QStringLiteral("Ring probe"), &w);
    auto* body = new QWidget(dock);
    auto* lay = new QVBoxLayout(body);
    auto* away = new QPushButton(QStringLiteral("Start"), body);
    auto* button = new QPushButton(QStringLiteral("Render"), body);
    lay->addWidget(away);
    lay->addWidget(button);
    dock->setWidget(body);
    w.addDockWidget(Qt::RightDockWidgetArea, dock);
    dock->show();
    settle();
    away->setFocus(Qt::ShortcutFocusReason);
    settle();
    button->setFocus(Qt::ShortcutFocusReason);
    settle();
    QWidget* ring = nullptr;
    for (QWidget* c : button->findChildren<QWidget*>(QStringLiteral("mgFocusRing"))) ring = c;
    QVERIFY2(ring && ring->isVisible(), "the focus ring does not follow the keyboard focus");
    QStringList hits;
    accessibleFind(QAccessible::queryAccessibleInterface(dock), ring, 0, &hits);
    QAccessibleInterface* b = QAccessible::queryAccessibleInterface(button);
    QVERIFY(b);
    qInfo().noquote() << "focused button: accessible children" << b->childCount() << "| ring in the tree:" << hits.join("; ");
    QVERIFY2(hits.isEmpty(), qPrintable("the focus ring is in the accessibility tree: " + hits.join("; ")));
    QCOMPARE(b->childCount(), 0);
    // planted: the ring as a plain overlay widget, as before the fix
    auto* overlay = new QWidget(button);
    overlay->setObjectName(QStringLiteral("plantedRing"));
    overlay->setAttribute(Qt::WA_TransparentForMouseEvents);
    overlay->setGeometry(button->rect());
    overlay->show();
    settle();
    QStringList planted;
    accessibleFind(QAccessible::queryAccessibleInterface(dock), overlay, 0, &planted);
    qInfo().noquote() << "planted overlay in the tree:" << planted.join("; ");
    QVERIFY2(!planted.isEmpty() && b->childCount() == 1, "a plain overlay child was not found in the accessibility tree");
    delete overlay;
    w.removeDockWidget(dock);
    delete dock;
}

// The Qt-free measure on synthetic grids.
void TestDrawnContrast::measures() {
    auto solid = [](int w, int h, roll::Rgba c) {
        roll::PixelGrid g;
        g.width = w;
        g.height = h;
        g.px.assign(std::size_t(w) * std::size_t(h), c);
        return g;
    };
    const roll::Rgba white{255, 255, 255, 255}, black{0, 0, 0, 255}, grey{200, 200, 200, 255};
    roll::PixelGrid label = solid(20, 12, white);
    for (int x = 5; x < 12; ++x) label.px[std::size_t(6 * 20 + x)] = black;
    roll::DrawnLabel l = roll::drawnLabelContrast(label, 3);
    QVERIFY(l.measured);
    QCOMPARE(l.face, white);
    QCOMPARE(l.text, black);
    QVERIFY(l.ratio > 20.9);
    QVERIFY(!roll::drawnLabelContrast(solid(7, 20, white), 3).measured);
    roll::PixelGrid faint = solid(20, 12, white);
    for (int x = 5; x < 12; ++x) faint.px[std::size_t(6 * 20 + x)] = grey;
    QVERIFY(roll::drawnLabelContrast(faint, 3).ratio < 4.5);

    roll::PixelGrid before = solid(30, 10, white), after = before;
    for (int x = 0; x < 30; ++x) after.px[std::size_t(9 * 30 + x)] = black;  // a bottom line: 30 >= min(30, 10)
    QVERIFY(roll::indicatorContrast(before, after).pass);
    roll::PixelGrid weak = before;
    for (int x = 0; x < 30; ++x) weak.px[std::size_t(9 * 30 + x)] = grey;
    QVERIFY(!roll::indicatorContrast(before, weak).pass);
    roll::PixelGrid dot = before;
    dot.px[0] = black;
    QVERIFY(!roll::indicatorContrast(before, dot).pass);  // one pixel is no indicator
    QVERIFY(!roll::indicatorContrast(before, solid(31, 10, white)).pass);

    roll::PixelGrid tab = solid(40, 20, white);
    QVERIFY(!roll::currentTabMark(tab, white).marked);
    for (int x = 0; x < 30; ++x) tab.px[std::size_t(19 * 40 + x)] = black;  // 75 % underline
    QVERIFY(roll::currentTabMark(tab, white).marked);
    QVERIFY(roll::currentTabMark(solid(40, 20, black), white).marked);  // distinct face
}

void TestDrawnContrast::paintedPages() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY2(showWindow(w), "studio window not shown within 5 s");
    StudioShell* s = w.studioShell();
    QVERIFY(s);
    QStringList failures;
    PageCounts total;
    for (const QString& theme : kThemes) {
        w.applyTheme(theme);
        settle();
        for (auto ws : shell::kWorkspaces) {
            (void)s->switchTo(ws, shell::CommandSource::Script);
            settle();
            PageCounts c;
            const QString where = QStringLiteral("%1 page %2").arg(theme).arg(int(ws));
            for (const QString& f : paintedFailures(&w, where, &c))
                if (!failures.contains(f)) failures << f;
            qInfo().noquote() << QStringLiteral("%1: %2 text widgets measured, %3 disabled (exempt), %4 too small").arg(where).arg(c.measured).arg(c.exempt).arg(c.small);
            QVERIFY2(c.measured > 0, qPrintable(where + ": no text measured"));
            total.measured += c.measured;
            total.exempt += c.exempt;
        }
    }
    for (const QString& f : failures) qWarning().noquote() << "below 4.5:1:" << f;
    qInfo("painted pages: %d text widgets measured over 3 themes, %d below 4.5:1", total.measured, int(failures.size()));
    QVERIFY2(failures.isEmpty(), qPrintable(failures.join('\n')));
}

void TestDrawnContrast::paintedPagesPlanted() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(showWindow(w));
    StudioShell* s = w.studioShell();
    w.applyTheme(QStringLiteral("light"));
    (void)s->switchTo(shell::Workspace::Compose, shell::CommandSource::Script);
    settle();
    QWidget* page = s->page(shell::Workspace::Compose);
    QVERIFY(page);
    auto* faint = new QLabel(QStringLiteral("Planted faint label"), page);
    faint->setObjectName(QStringLiteral("plantedFaintLabel"));
    QPalette p = faint->palette();
    p.setColor(QPalette::WindowText, QColor(205, 205, 205));
    faint->setPalette(p);
    faint->setAutoFillBackground(true);
    faint->resize(faint->sizeHint() + QSize(8, 8));
    faint->move(4, 4);
    faint->show();
    faint->raise();
    settle();
    // Faint text beside a dark indicator or frame (review 2026-12-22): a check box and a group box title.
    QPalette fp = page->palette();
    fp.setColor(QPalette::WindowText, QColor(205, 205, 205));
    fp.setColor(QPalette::ButtonText, QColor(205, 205, 205));
    fp.setColor(QPalette::Text, QColor(205, 205, 205));
    auto* box = new QCheckBox(QStringLiteral("Planted faint check box"), page);
    box->setObjectName(QStringLiteral("plantedFaintCheck"));
    box->setPalette(fp);
    box->resize(box->sizeHint() + QSize(8, 8));
    box->move(4, 60);
    auto* group = new QGroupBox(QStringLiteral("Planted faint group"), page);
    group->setObjectName(QStringLiteral("plantedFaintGroup"));
    group->setPalette(fp);
    group->resize(220, 70);
    group->move(4, 100);
    for (QWidget* x : std::initializer_list<QWidget*>{box, group}) {
        x->show();
        x->raise();
    }
    settle();
    for (QWidget* x : std::initializer_list<QWidget*>{box, group}) {  // what the whole-widget measure saw
        const roll::DrawnLabel whole = roll::drawnLabelContrast(grabGrid(x), 3), own = textContrast(x);
        qInfo().noquote() << x->objectName() << QStringLiteral("whole widget %1:1, text area %2:1").arg(whole.ratio, 0, 'f', 2).arg(own.ratio, 0, 'f', 2);
    }
    PageCounts c;
    const QStringList found = paintedFailures(page, QStringLiteral("light planted"), &c);
    bool caught = false, caughtBox = false, caughtGroup = false;
    for (const QString& f : found) {
        caught = caught || f.contains(QStringLiteral("plantedFaintLabel"));
        caughtBox = caughtBox || f.contains(QStringLiteral("plantedFaintCheck"));
        caughtGroup = caughtGroup || f.contains(QStringLiteral("plantedFaintGroup"));
    }
    QVERIFY2(caught, qPrintable(QStringLiteral("planted faint label not reported; rows: ") + found.join("; ")));
    QVERIFY2(caughtBox, qPrintable(QStringLiteral("planted faint check box not reported; rows: ") + found.join("; ")));
    QVERIFY2(caughtGroup, qPrintable(QStringLiteral("planted faint group box not reported; rows: ") + found.join("; ")));
    QVERIFY2(mg533Passes(w, QStringLiteral("light")), "MG-533's palette audit failed on the planted window");
    qInfo("planted faint label caught; MG-533's palette audit passes the same window");
}

void TestDrawnContrast::focusSelectionReport() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(showWindow(w));
    QStringList rows, failures;
    for (const QString& theme : kThemes) {
        w.applyTheme(theme);
        auto* dock = new QDockWidget(QStringLiteral("Contrast probe"), &w);
        auto* body = new QWidget(dock);
        auto* lay = new QVBoxLayout(body);
        auto* away = new QPushButton(QStringLiteral("Start"), body);
        auto* button = new QPushButton(QStringLiteral("Render"), body);
        auto* edit = new QLineEdit(QStringLiteral("Title"), body);
        auto* list = new QListWidget(body);
        list->addItems({QStringLiteral("Verse"), QStringLiteral("Chorus"), QStringLiteral("Bridge")});
        list->setFixedHeight(90);
        auto* tabs = new QTabBar(body);
        tabs->addTab(QStringLiteral("Brief"));
        tabs->addTab(QStringLiteral("Plan"));
        for (QWidget* c : std::initializer_list<QWidget*>{away, button, edit, list, tabs}) lay->addWidget(c);
        dock->setWidget(body);
        w.addDockWidget(Qt::RightDockWidgetArea, dock);
        dock->show();
        dock->raise();
        settle();
        for (const auto& [c, label] : std::initializer_list<std::pair<QWidget*, QString>>{
                 {button, QStringLiteral("push button")}, {edit, QStringLiteral("line edit")}, {list, QStringLiteral("list")}, {tabs, QStringLiteral("tab bar")}}) {
            const Indicator ind = focusIndicator(c, away, theme, label);
            rows << ind.row;
            if (!ind.pass) failures << ind.row;
        }
        // Selection: the first row unselected, then selected (the list keeps the focus in both renders).
        list->setFocus(Qt::TabFocusReason);
        list->clearSelection();
        list->setCurrentRow(-1);
        settle();
        const QRect r = list->visualItemRect(list->item(0)).translated(list->viewport()->pos());
        const roll::PixelGrid before = grabGrid(list, r);
        list->setCurrentRow(0);
        settle();
        const roll::PixelGrid after = grabGrid(list, r);
        const roll::IndicatorMeasure m = roll::indicatorContrast(before, after);
        const QString row = QStringLiteral("%1\tlist row\tselection\t%2\t3.0\t%3 of %4 changed pixels at target\t%5")
                                .arg(theme).arg(m.medianRatio, 0, 'f', 2).arg(m.atTarget).arg(m.changed).arg(m.pass ? "pass" : "FAIL");
        rows << row;
        if (!m.pass) failures << row;
        w.removeDockWidget(dock);
        delete dock;
        settle();
    }
    QFile report(d.filePath(QStringLiteral("contrast-capture-report.txt")));
    QVERIFY(report.open(QIODevice::WriteOnly | QIODevice::Text));
    QTextStream out(&report);
    out << "# MG-2557 capture report: focus and selection indicators as drawn (design target 3:1; no conformance claim)\n";
    out << "theme\tcontrol\tstate\tmedian ratio\ttarget\tpixels\tresult\n";
    for (const QString& r : rows) out << r << '\n';
    out << QStringLiteral("total %1 rows, %2 below target\n").arg(rows.size()).arg(failures.size());
    out.flush();
    report.close();
    QVERIFY(QFile::exists(report.fileName()));
    QFile back(report.fileName());
    QVERIFY(back.open(QIODevice::ReadOnly | QIODevice::Text));
    qInfo().noquote() << QString::fromUtf8(back.readAll());
    QCOMPARE(rows.size(), 15);
    QVERIFY2(failures.isEmpty(), qPrintable(failures.join('\n')));
}

void TestDrawnContrast::focusSelectionPlanted() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(showWindow(w));
    w.applyTheme(QStringLiteral("light"));
    // Planted, the passed state: a focusable control that draws no focus cue of its own, in a window the studio's focus
    // ring does not follow (a stand-alone window).
    QWidget plain;
    plain.setPalette(w.palette());
    auto* lay = new QVBoxLayout(&plain);
    auto* away = new QPushButton(QStringLiteral("Start"), &plain);
    auto* silent = new QLabel(QStringLiteral("Takes focus, shows nothing"), &plain);
    silent->setFocusPolicy(Qt::StrongFocus);
    silent->setMinimumSize(160, 30);
    lay->addWidget(away);
    lay->addWidget(silent);
    plain.show();
    plain.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&plain, 5000));
    const Indicator planted = focusIndicator(silent, away, QStringLiteral("light"), QStringLiteral("planted label"));
    qInfo().noquote() << planted.row;
    QVERIFY2(silent->hasFocus(), "the planted control did not take the focus");
    QVERIFY2(!planted.pass, "a focus change that draws nothing was not reported");
    QVERIFY2(mg533Passes(w, QStringLiteral("light")), "MG-533's palette audit failed on the planted window");
    plain.hide();
    // The fix: the same kind of control inside the studio window carries the focus ring.
    auto* dock = new QDockWidget(QStringLiteral("Ring probe"), &w);
    auto* body = new QWidget(dock);
    auto* lay2 = new QVBoxLayout(body);
    auto* away2 = new QPushButton(QStringLiteral("Start"), body);
    auto* silent2 = new QLabel(QStringLiteral("Takes focus"), body);
    silent2->setFocusPolicy(Qt::StrongFocus);
    silent2->setMinimumSize(160, 30);
    lay2->addWidget(away2);
    lay2->addWidget(silent2);
    dock->setWidget(body);
    w.addDockWidget(Qt::RightDockWidgetArea, dock);
    dock->show();
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w, 5000));
    settle();
    const Indicator product = focusIndicator(silent2, away2, QStringLiteral("light"), QStringLiteral("studio label"));
    qInfo().noquote() << product.row;
    QVERIFY2(product.pass, "the studio's focus ring did not mark the focused control");
}

void TestDrawnContrast::tabBarLabels() {
    useWindows11IfPresent();
    qInfo().noquote() << "style" << QApplication::style()->name();
    QStringList failures;
    int labels = 0, bars = 0;
    for (const bool dark : {true, false}) {
        simulateSystemScheme(dark);
        QTemporaryDir d;
        MainWindow w(opts(d));
        QVERIFY(showWindow(w));
        (void)composerTabs(w);
        for (int level = 0; level < 2; ++level)
        for (const QString& theme : kThemes) {
            if (level == 1 && theme == kThemes.front())
                if (auto* a = w.findChild<QAction*>(QStringLiteral("actionToggleLevel"))) a->trigger();
            w.applyTheme(theme);
            settle();
            for (QTabBar* bar : w.findChildren<QTabBar*>()) {
                if (!bar->isVisible() || bar->visibleRegion().isEmpty() || bar->inherits("QMainWindowTabBar")) continue;
                ++bars;
                const QString where = QStringLiteral("system %1, level %2, theme %3, %4").arg(dark ? "dark" : "light").arg(level).arg(theme, name(bar));
                for (const QString& f : tabFailures(bar, where, &labels, false))
                    if (!failures.contains(f)) failures << f;
            }
        }
    }
    restoreSystemScheme();
    for (const QString& f : failures) qWarning().noquote() << "below 4.5:1:" << f;
    qInfo("tab bars: %d bar renders, %d labels measured, %d below 4.5:1", bars, labels, int(failures.size()));
    QVERIFY(bars > 0 && labels > 0);
    QVERIFY2(failures.isEmpty(), qPrintable(failures.join('\n')));
}

void TestDrawnContrast::tabBarLabelsPlanted() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(showWindow(w));
    w.applyTheme(QStringLiteral("light"));
    QTabWidget* tabs = composerTabs(w);
    QVERIFY(tabs);
    QTabBar* bar = tabs->tabBar();
    for (int i = 0; i < bar->count(); ++i) bar->setTabTextColor(i, QColor(205, 205, 205));  // planted: faint labels
    settle();
    int labels = 0;
    const QStringList f = tabFailures(bar, QStringLiteral("planted"), &labels, false);
    qInfo().noquote() << f.join('\n');
    QVERIFY2(!f.isEmpty(), "planted faint tab labels not reported");
    QVERIFY2(mg533Passes(w, QStringLiteral("light")), "MG-533's palette audit failed on the planted window");
}

namespace {
// AC-4/AC-5 on the AI composer dock at the Professional level with a song workspace (every composer tab shown), the tab
// `current` made current. reviewApprovals: also the Review hub's Approvals views, where the Approvals tab of the
// 2026-12-01 capture lives since MG-596.
QStringList composerCase(const QString& current, bool unselectedOnly, bool reviewApprovals, int* labels) {
    QStringList failures;
    // The native style, then Fusion: the studio uses Fusion where the native style would ignore the theme (the dark theme
    // on a light Windows 11), and macOS's offscreen runs draw with it.
    for (const QString& style : {QStringLiteral("native"), QStringLiteral("fusion")}) {
        if (style == QLatin1String("fusion")) {
            if (QStyle* f = QStyleFactory::create(style)) QApplication::setStyle(f);
        } else {
            useWindows11IfPresent();
        }
        for (const bool dark : {true, false}) {
            simulateSystemScheme(dark);
            QTemporaryDir d;
            MainWindow w(workspaceOpts(d));
            if (!showWindow(w)) {
                failures << "studio window not shown";
                break;
            }
            (void)w.studioShell()->setLevel(shell::Level::Professional);
            settle();
            QTabWidget* tabs = composerTabs(w);
            if (!tabs || !tabs->isVisible()) {
                failures << "AI composer dock not shown";
                break;
            }
            const int i = shownTab(w, tabs, current);
            if (i < 0) {
                failures << "no " + current + " tab";
                break;
            }
            tabs->setCurrentIndex(i);
            for (const QString& theme : kThemes) {
                w.applyTheme(theme);
                settle();
                const QString where = QStringLiteral("%4 style, system %1, theme %2, AI composer (%3 current)").arg(dark ? "dark" : "light", theme, current, style);
                failures << tabFailures(tabs->tabBar(), where, labels, true, unselectedOnly);
            }
            if (!reviewApprovals) continue;
            ReviewHub* hub = w.studioShell()->reviewHub();
            (void)w.studioShell()->switchTo(shell::Workspace::Analyze, shell::CommandSource::Script);
            settle();
            QTabWidget* views = hub ? hub->viewTabs(QStringLiteral("approvals")) : nullptr;
            if (!hub || !hub->showView(QStringLiteral("approvals")) || !views) {
                failures << "Review hub Approvals view not shown";
                break;
            }
            settle();
            for (const QString& theme : kThemes) {
                w.applyTheme(theme);
                settle();
                const QString where = QStringLiteral("%3 style, system %1, theme %2, Review hub Approvals views").arg(dark ? "dark" : "light", theme, style);
                if (!views->isVisible()) {
                    failures << where + ": not shown";
                    continue;
                }
                failures << tabFailures(views->tabBar(), where, labels, views->count() > 1, false);
            }
        }
    }
    useWindows11IfPresent();  // the style the other slots expect
    restoreSystemScheme();
    return failures;
}
}  // namespace

void TestDrawnContrast::composerTabsApprovals() {
    int labels = 0;
    const QStringList f = composerCase(QStringLiteral("Run controls"), false, true, &labels);
    for (const QString& x : f) qWarning().noquote() << x;
    qInfo("AI composer (Run controls current) and Review hub Approvals: %d labels measured, %d findings", labels, int(f.size()));
    QVERIFY(labels > 0);
    QVERIFY2(f.isEmpty(), qPrintable(f.join('\n')));
}

void TestDrawnContrast::composerTabsBrief() {
    int labels = 0;
    const QStringList f = composerCase(QStringLiteral("Brief"), true, false, &labels);
    for (const QString& x : f) qWarning().noquote() << x;
    qInfo("AI composer, Brief current: %d unselected labels measured, %d findings", labels, int(f.size()));
    QVERIFY(labels > 0);
    QVERIFY2(f.isEmpty(), qPrintable(f.join('\n')));
}

void TestDrawnContrast::composerTabsUnmarkedPlanted() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(showWindow(w));
    w.applyTheme(QStringLiteral("light"));
    QTabWidget* tabs = composerTabs(w);
    QVERIFY(tabs);
    // Planted: the passed state's plain tab widget (no current-tab mark) with the composer's labels, every tab drawn
    // the same (the "none selected" capture).
    auto* dock = new QDockWidget(QStringLiteral("Planted composer"), &w);
    auto* plain = new QTabWidget(dock);
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->isTabVisible(i)) plain->addTab(new QWidget(plain), tabs->tabText(i));
    plain->setCurrentIndex(1);
    plain->tabBar()->setStyleSheet(QStringLiteral("QTabBar::tab { background: #ffffff; color: #000000; border: none; padding: 4px 10px; }"
                                                  "QTabBar::tab:selected { background: #ffffff; color: #000000; border: none; }"));
    dock->setWidget(plain);
    w.addDockWidget(Qt::RightDockWidgetArea, dock);
    dock->show();
    dock->raise();
    settle();
    int labels = 0;
    const QStringList f = tabFailures(plain->tabBar(), QStringLiteral("planted"), &labels, true);
    qInfo().noquote() << f.join('\n');
    bool unmarked = false;
    for (const QString& x : f) unmarked = unmarked || x.contains(QStringLiteral("not marked"));
    QVERIFY2(unmarked, "a current tab drawn like the others was not reported");
    QVERIFY2(mg533Passes(w, QStringLiteral("light")), "MG-533's palette audit failed on the planted window");
    // The fix: the same bar in the product's marked tab widget is marked.
    QVERIFY2(tabFailures(tabs->tabBar(), QStringLiteral("product"), &labels, true).isEmpty(), "the product's composer bar is not marked");
}

void TestDrawnContrast::composerTabsFaintPlanted() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QVERIFY(showWindow(w));
    w.applyTheme(QStringLiteral("dark"));
    QTabWidget* tabs = composerTabs(w);
    QVERIFY(tabs);
    const int brief = shownTab(w, tabs, QStringLiteral("Brief"));
    QVERIFY(brief >= 0);
    tabs->setCurrentIndex(brief);
    // Planted: faint unselected tab labels on the dark theme (a style sheet, so every style draws it).
    tabs->tabBar()->setStyleSheet(QStringLiteral("QTabBar::tab { background: #383a3f; color: #5a5a5a; padding: 4px 10px; }"
                                                 "QTabBar::tab:selected { background: #383a3f; color: #ffffff; }"));
    settle();
    int labels = 0;
    const QStringList f = tabFailures(tabs->tabBar(), QStringLiteral("planted"), &labels, false, true);
    qInfo().noquote() << f.join('\n');
    QVERIFY2(!f.isEmpty(), "faint unselected tabs not reported");
    QVERIFY2(mg533Passes(w, QStringLiteral("dark")), "MG-533's palette audit failed on the planted window");
}

MG_QTEST_MAIN(test_drawn_contrast, TestDrawnContrast)
#include "test_drawn_contrast.moc"
