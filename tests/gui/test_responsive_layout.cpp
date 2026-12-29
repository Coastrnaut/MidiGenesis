// MG-402 responsive layout of the Studio 2.0 shell (--shell=studio2). CTest runs this executable at QT_SCALE_FACTOR 1,
// 1.5 and 2 (test_responsive_layout, _150, _200; offscreen). Acceptance: no inaccessible critical controls under
// DPI 100/150/200%; screenshots from the real host (capture mode, run separately on the Windows platform).
// - every workspace x level at 1280x720 logical: each critical control (mg::shell::criticalControls) is visible, lies
//   inside the window and is not clipped (MG-534 clip scan); the window needs no more than 1280x720; visible docks
//   pass the clip scan;
// - fold/unfold of each area (menu command, dispatcher) restores the same open and front panels; Focus on editor;
//   View > Panels on a folded area unfolds it; the song revision and the transport state never change;
// - fold state saved per workspace and level, restored after restart, malformed saved text ignored;
// - Edit splitter: roll not collapsible, sizes saved per level and restored, corrupt state ignored, Reset layout;
// - automatic fold on a 1000x600 window (bottom, then right, then left) and unfold on 1600x900, user folds untouched;
// - capture mode (argument "capture" with MG_CAPTURE_DIR): writes window renders of every workspace at 1280x720.
#include "mg_test_main.h"
#include <QAction>
#include <QComboBox>
#include <QDir>
#include <QDockWidget>
#include <QImage>
#include <QMenuBar>
#include <QPushButton>
#include <QScrollArea>
#include <QScopeGuard>
#include <QScreen>
#include <algorithm>
#include <QSettings>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <set>

#include "clip_scan.h"
#include "document.h"
#include "fit_label.h"
#include "mainwindow.h"
#include "midigenesis/arrange/section_edit.h"
#include "midigenesis/qt/transport.h"
#include "midigenesis/shell/layout.h"
#include "midigenesis/shell/responsive.h"
#include "section_edit_panel.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::Level;
using mg::shell::PanelArea;
using mg::shell::Workspace;

namespace {
double requestedScale() {
    bool ok = false;
    const double f = qEnvironmentVariable("QT_SCALE_FACTOR").toDouble(&ok);
    return ok && f > 0 ? f : 1.0;
}
QString label() { return QString("[scale %1%]").arg(int(requestedScale() * 100 + 0.5)); }

MainWindow::Options opts(const QString& dir) {
    MainWindow::Options o;
    o.settingsFile = dir + "/settings.ini";
    o.journalPath = dir + "/recovery.mgj";
    o.libraryPath = dir + "/library.sqlite";
    o.extensionDir = dir + "/extensions";
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}
Composition song() {
    Composition c;
    c.title = "Responsive fixture";
    c.sections = {Section{"Intro", "intro", 0, 4, 0.3, 0.3, false}, Section{"Verse", "verse", 4, 4, 0.5, 0.5, false}};
    for (int t = 0; t < 3; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "Lead" : t == 1 ? "Bass" : "Pad";
        tr.channel = t;
        for (int bar = 0; bar < 8; ++bar) tr.notes.push_back({c.allocateId(), Tick(bar) * 1920, 960, 60 - 7 * t + bar % 5, 90});
        c.tracks.push_back(tr);
    }
    return c;
}
void settle() {
    for (int i = 0; i < 8; ++i) QCoreApplication::processEvents();
}
QString qs(std::string_view v) { return QString::fromUtf8(v.data(), int(v.size())); }
Qt::DockWidgetArea qtArea(PanelArea a) {
    return a == PanelArea::Left ? Qt::LeftDockWidgetArea : a == PanelArea::Right ? Qt::RightDockWidgetArea : Qt::BottomDockWidgetArea;
}
std::set<QString> openIn(MainWindow& w, PanelArea a) {
    std::set<QString> out;
    for (auto* d : w.findChildren<QDockWidget*>())
        if (!d->isHidden() && !d->isFloating() && w.dockWidgetArea(d) == qtArea(a)) out.insert(d->objectName());
    return out;
}
std::set<QString> frontIn(MainWindow& w, PanelArea a) {
    std::set<QString> out;
    for (auto* d : w.findChildren<QDockWidget*>())
        if (!d->isHidden() && !d->isFloating() && w.dockWidgetArea(d) == qtArea(a) && d->isVisible() && !d->visibleRegion().isEmpty())
            out.insert(d->objectName());
    return out;
}
bool trigger(MainWindow& w, const char* name) {
    auto* a = w.findChild<QAction*>(QString::fromLatin1(name));
    if (!a) return false;
    a->trigger();
    settle();
    return true;
}
// A critical control is accessible when it exists in the current workspace (header or current page), is visible, lies
// inside the window and is not reported by the clip scan.
QStringList inaccessible(MainWindow& w, Workspace ws) {
    QStringList bad;
    StudioShell* sh = w.studioShell();
    QWidget* page = sh->page(ws);
    const QRect win(QPoint(0, 0), w.size());
    for (auto nameV : shell::criticalControls(ws)) {
        const QString name = qs(nameV);
        QWidget* c = nullptr;
        for (QWidget* cand : w.findChildren<QWidget*>(name))
            if (cand->isVisible() && (page->isAncestorOf(cand) || !sh->pages()->isAncestorOf(cand))) c = cand;
        if (!c) {
            bad << name + ": not visible";
            continue;
        }
        const QRect r(c->mapTo(&w, QPoint(0, 0)), c->size());
        if (!win.contains(r)) bad << QString("%1: outside the window (%2,%3 %4x%5)").arg(name).arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height());
        // The control itself (judged relative to its parent) and every control inside it.
        QList<ClipFinding> fs;
        for (const auto& f : clipFindings(c->parentWidget()))
            if (f.path == name || f.path.startsWith(name + '/')) fs << f;
        for (const auto& f : fs)
            bad <<QString("%1: %2 (%3x%4 < %5x%6)").arg(name, f.reason).arg(f.actual.width()).arg(f.actual.height()).arg(f.needed.width()).arg(f.needed.height());
    }
    return bad;
}
}  // namespace

class TestResponsiveLayout : public QObject {
    Q_OBJECT
private slots:
    void scaleIsApplied();
    void criticalControlsAt1280x720();
    void foldAndUnfoldEachArea();
    void foldStatePersistsPerWorkspaceAndLevel();
    void editSplitter();
    void automaticFoldOnSmallWindow();
    void elidedHeaderTextStaysWhole();
    void capture();
    void sectionPanelReachable();
    void foldStateBelongsToItsLevel();
    void nothingFoldsBehindThePanelsTab();
};

void TestResponsiveLayout::scaleIsApplied() {
    QWidget w;
    w.resize(100, 100);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    qInfo().noquote() << label() << "device pixel ratio" << w.devicePixelRatioF();
    QVERIFY(std::abs(w.devicePixelRatioF() - requestedScale()) < 1e-6);
}

void TestResponsiveLayout::criticalControlsAt1280x720() {
    QTemporaryDir d;
    MainWindow w(opts(d.path()));
    w.resize(shell::kMinViewportWidth, shell::kMinViewportHeight);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(), "responsive");
    settle();
    int judged = 0, combos = 0;
    QStringList all;
    for (Level l : {Level::Simple, Level::Professional}) {
        QVERIFY(w.studioShell()->setLevel(l));
        for (Workspace ws : shell::kWorkspaces) {
            QVERIFY(w.studioShell()->switchTo(ws));
            settle();
            if (w.size() != QSize(1280, 720)) {  // name the widest parts so a regression is easy to find
                for (const char* n : {"shellHeader", "projectHeader", "globalTransport", "workspaceTabs", "workspacePages", "studioShell"})
                    if (auto* x = w.findChild<QWidget*>(n))
                        qWarning().noquote() << label() << n << "minimum" << x->minimumSizeHint() << "hint" << x->sizeHint();
                for (auto* dock : w.findChildren<QDockWidget*>())
                    if (dock->isVisible()) qWarning().noquote() << label() << dock->objectName() << "minimum" << dock->minimumSizeHint();
            }
            QCOMPARE(w.size(), QSize(1280, 720));
            const QString where = QString("%1/%2").arg(qs(shell::workspaceId(ws)), qs(shell::levelId(l)));
            for (const auto& b : inaccessible(w, ws)) all << where + ": " + b;
            judged += int(shell::criticalControls(ws).size());
            for (auto* dock : w.findChildren<QDockWidget*>())
                if (dock->isVisible() && !dock->visibleRegion().isEmpty())
                    for (const auto& f : clipFindings(dock)) all << QString("%1: dock %2: %3 %4").arg(where, dock->objectName(), f.path, f.reason);
            const QSize minWin = w.minimumSizeHint();
            if (minWin.width() > 1280 || minWin.height() > 720)
                all << QString("%1: window needs %2x%3").arg(where).arg(minWin.width()).arg(minWin.height());
            ++combos;
        }
    }
    for (const auto& b : all) qWarning().noquote() << label() << "inaccessible:" << b;
    qInfo().noquote() << label() << QString("1280x720: %1 workspace/level combinations, %2 critical controls judged, %3 inaccessible")
                                        .arg(combos).arg(judged).arg(all.size());
    QCOMPARE(combos, 10);
    QVERIFY2(all.isEmpty(), qPrintable(all.join("\n")));
}

void TestResponsiveLayout::foldAndUnfoldEachArea() {
    QTemporaryDir d;
    MainWindow w(opts(d.path()));
    w.resize(1920, 1200);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(), "responsive");
    settle();
    QVERIFY(w.studioShell()->setLevel(Level::Professional));
    const QString rev = w.document()->displayToken();
    const auto snap = w.transport()->snapshot();
    int checked = 0;
    for (Workspace ws : shell::kWorkspaces) {
        QVERIFY(w.studioShell()->switchTo(ws));
        settle();
        for (const auto& cmd : shell::foldCommands()) {
            if (!cmd.area) continue;
            const PanelArea a = *cmd.area;
            const auto open = openIn(w, a);
            const auto front = frontIn(w, a);
            if (open.empty()) continue;
            QVERIFY(trigger(w, cmd.id.data()));
            QVERIFY(w.studioShell()->folded(a));
            QVERIFY(openIn(w, a).empty());
            QVERIFY(w.findChild<QAction*>(qs(cmd.id))->isChecked());
            QVERIFY(trigger(w, cmd.id.data()));
            QVERIFY2(!w.studioShell()->folded(a), qPrintable(QString("%1 %2 still folded (mode %3), window %4x%5")
                                                                 .arg(qs(shell::workspaceId(ws)), qs(cmd.id))
                                                                 .arg(int(w.studioShell()->foldState().at(a).mode))
                                                                 .arg(w.width()).arg(w.height())));
            QCOMPARE(openIn(w, a), open);
            QCOMPARE(frontIn(w, a), front);
            ++checked;
        }
        // Focus on editor folds every area with panels, and again restores them all.
        std::array<std::set<QString>, 3> before{openIn(w, PanelArea::Left), openIn(w, PanelArea::Right), openIn(w, PanelArea::Bottom)};
        QVERIFY(trigger(w, "actionFocusEditor"));
        for (PanelArea a : shell::kPanelAreas) QVERIFY(openIn(w, a).empty());
        QVERIFY(trigger(w, "actionFocusEditor"));
        for (PanelArea a : shell::kPanelAreas) QCOMPARE(openIn(w, a), before[static_cast<std::size_t>(a)]);
    }
    // View > Panels on a folded area unfolds it (with its panels) and shows the requested one.
    QVERIFY(w.studioShell()->switchTo(Workspace::Edit));
    settle();
    const auto left = openIn(w, PanelArea::Left);
    QVERIFY(!left.empty());
    QVERIFY(trigger(w, "actionFoldLeft"));
    w.showPanel(*left.begin());
    settle();
    QVERIFY(!w.studioShell()->folded(PanelArea::Left));
    QCOMPARE(openIn(w, PanelArea::Left), left);
    QCOMPARE(w.document()->displayToken(), rev);
    const auto after = w.transport()->snapshot();
    QCOMPARE(int(after.owner), int(snap.owner));
    QCOMPARE(int(after.state), int(snap.state));
    qInfo().noquote() << label() << "fold/unfold:" << checked << "area folds restored the same panels; revision unchanged";
    QVERIFY(checked >= 8);
}

void TestResponsiveLayout::foldStatePersistsPerWorkspaceAndLevel() {
    QTemporaryDir d;
    {
        MainWindow w(opts(d.path()));
        w.resize(1920, 1200);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        settle();
        QVERIFY(w.studioShell()->setLevel(Level::Professional));
        QVERIFY(w.studioShell()->switchTo(Workspace::Arrange));
        settle();
        QVERIFY(trigger(w, "actionFoldBottom"));
        QVERIFY(w.studioShell()->switchTo(Workspace::Edit));
        settle();
        QVERIFY(!w.studioShell()->folded(PanelArea::Bottom));  // per workspace
        QVERIFY(w.studioShell()->switchTo(Workspace::Arrange));
        settle();
        QVERIFY(w.studioShell()->folded(PanelArea::Bottom));
        QVERIFY(openIn(w, PanelArea::Bottom).empty());
    }
    {
        MainWindow w(opts(d.path()));
        w.resize(1920, 1200);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        settle();
        QCOMPARE(w.studioShell()->workspace(), Workspace::Arrange);
        QVERIFY(w.studioShell()->folded(PanelArea::Bottom));  // after restart
        QVERIFY(trigger(w, "actionFoldBottom"));
        QVERIFY(!openIn(w, PanelArea::Bottom).empty());  // the remembered panels came back
    }
    {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        s.setValue(QString::fromStdString(shell::foldSettingKey(Workspace::Arrange, Level::Professional)), "v9;garbage");
        s.sync();
    }
    MainWindow w(opts(d.path()));
    w.resize(1920, 1200);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    settle();
    QVERIFY(!w.studioShell()->folded(PanelArea::Bottom));  // malformed saved text ignored
}

void TestResponsiveLayout::editSplitter() {
    QTemporaryDir d;
    QList<int> moved;
    {
        MainWindow w(opts(d.path()));
        w.resize(1920, 1200);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        w.document()->setComposition(song(), "responsive");
        QVERIFY(w.studioShell()->setLevel(Level::Professional));
        QVERIFY(w.studioShell()->switchTo(Workspace::Edit));
        settle();
        const QString rev = w.document()->displayToken();
        QSplitter* sp = w.studioShell()->editSplitter();
        QVERIFY(sp);
        QCOMPARE(sp->count(), 4);
        auto revisionKept = qScopeGuard([&] { QCOMPARE(w.document()->displayToken(), rev); });  // SC-003: dividers never change the song
        const int roll = w.studioShell()->editSplitterRollIndex();
        QVERIFY(!sp->isCollapsible(roll));
        QVERIFY(sp->isCollapsible(0));
        // Collapsing everything else leaves the roll its room; the roll itself cannot reach zero.
        QList<int> s = sp->sizes();
        QList<int> zero(s.size(), 0);
        sp->setSizes(zero);
        settle();
        QVERIFY(sp->sizes().at(roll) > 0);
        QList<int> want = {60, 500, 120, 80};
        sp->setSizes(want);
        settle();
        moved = sp->sizes();
        w.studioShell()->saveEditSplitter();
    }
    {
        MainWindow w(opts(d.path()));
        w.resize(1920, 1200);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        settle();
        QVERIFY(w.studioShell()->switchTo(Workspace::Edit));
        settle();
        const QList<int> again = w.studioShell()->editSplitter()->sizes();
        qInfo().noquote() << label() << "splitter saved" << moved << "restored" << again;
        // Restored after restart: the strip and lanes exactly; the roll (stretch part) takes whatever room the window
        // gives it, which can differ by a few pixels with the window's chrome.
        QCOMPARE(again.size(), moved.size());
        for (int i : {0, 2, 3}) QCOMPARE(again.at(i), moved.at(i));
        QVERIFY(std::abs(again.at(1) - moved.at(1)) <= 16);
        QVERIFY(trigger(w, "actionResetLayout"));
        QVERIFY(w.studioShell()->editSplitter()->sizes().at(0) != moved.at(0));
    }
    {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        s.setValue(QString::fromStdString(shell::editSplitterSettingKey(Level::Professional)), QByteArray("not a splitter state"));
        s.sync();
    }
    MainWindow w(opts(d.path()));
    w.resize(1920, 1200);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    settle();
    QVERIFY(w.studioShell()->switchTo(Workspace::Edit));
    settle();
    QVERIFY(w.studioShell()->editSplitter()->sizes().at(w.studioShell()->editSplitterRollIndex()) > 0);  // default kept
}

void TestResponsiveLayout::automaticFoldOnSmallWindow() {
    QTemporaryDir d;
    MainWindow w(opts(d.path()));
    w.resize(1920, 1200);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(), "responsive");
    QVERIFY(w.studioShell()->setLevel(Level::Professional));
    QVERIFY(w.studioShell()->switchTo(Workspace::Arrange));  // left, right (via splits) and bottom panels
    settle();
    const QString rev = w.document()->displayToken();
    QVERIFY(trigger(w, "actionFoldLeft"));  // the musician's fold
    // A narrow window: the right area folds automatically (the width is short; the bottom area cannot help it).
    w.resize(900, 560);
    QTest::qWait(250);
    settle();
    const auto st = w.studioShell()->foldState();
    qInfo().noquote() << label() << "window" << w.size() << "fold" << QString::fromStdString(shell::encodeFoldState(st));
    QCOMPARE(st.at(PanelArea::Left).mode, shell::FoldMode::User);
    QCOMPARE(st.at(PanelArea::Right).mode, shell::FoldMode::Automatic);
    QVERIFY(w.statusBar()->currentMessage().contains(QStringLiteral("folded")));
    QVERIFY(w.findChild<QAction*>("actionFoldRight")->isChecked());
    // The musician brings the right area back: it is pinned and stays while the window keeps this size.
    QVERIFY(trigger(w, "actionFoldRight"));
    QVERIFY(!w.studioShell()->folded(PanelArea::Right));
    w.resize(w.width() + 10, w.height());
    QTest::qWait(250);
    settle();
    QVERIFY(!w.studioShell()->folded(PanelArea::Right));
    // Fold it again by hand, then a wide window: only automatic folds would come back; the musician's stay.
    QVERIFY(trigger(w, "actionFoldRight"));
    w.resize(950, 560);
    QTest::qWait(250);
    settle();
    w.resize(1900, 1150);
    QTest::qWait(250);
    settle();
    const auto st2 = w.studioShell()->foldState();
    QCOMPARE(st2.at(PanelArea::Left).mode, shell::FoldMode::User);  // never unfolded automatically
    QCOMPARE(st2.at(PanelArea::Right).mode, shell::FoldMode::User);
    for (PanelArea a : shell::kPanelAreas) QVERIFY(st2.at(a).mode != shell::FoldMode::Automatic);
    // An automatic fold comes back by itself when the window has room again.
    QVERIFY(trigger(w, "actionFoldRight"));  // unfold (the musician's fold)
    w.resize(900, 560);
    QTest::qWait(250);
    settle();
    QCOMPARE(w.studioShell()->foldState().at(PanelArea::Right).mode, shell::FoldMode::Automatic);
    w.resize(1900, 1150);
    QTest::qWait(250);
    settle();
    QCOMPARE(w.studioShell()->foldState().at(PanelArea::Right).mode, shell::FoldMode::None);
    QVERIFY(w.statusBar()->currentMessage().contains(QStringLiteral("unfolded")));
    QCOMPARE(w.document()->displayToken(), rev);
}

// Secondary header text elides in a narrow header but keeps its whole text (the label text, which is its spoken text,
// and the tooltip); the clip scan does not count it, while the position label never elides.
void TestResponsiveLayout::elidedHeaderTextStaysWhole() {
    QTemporaryDir d;
    MainWindow w(opts(d.path()));
    w.resize(1280, 720);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(), "responsive");
    settle();
    auto* title = w.findChild<FitLabel*>(QStringLiteral("headerSong"));
    QVERIFY(title);
    // (The MG-397 header already shortens very long titles by characters; this sets a long text on the label itself.)
    title->setText(QStringLiteral("A deliberately long song title that cannot fit beside the save state in a narrow row"));
    QVERIFY(title->text().contains(QStringLiteral("cannot fit beside")));
    title->resize(120, title->height());  // as a narrow row would lay it out
    QVERIFY(title->elided());
    QVERIFY(title->minimumSizeHint().width() <= 120);
    QImage img(title->size() * title->devicePixelRatioF(), QImage::Format_ARGB32);
    img.setDevicePixelRatio(title->devicePixelRatioF());
    title->render(&img);  // paints the elided form and keeps the whole text
    QVERIFY(title->text().contains(QStringLiteral("cannot fit beside")));
    QVERIFY(!title->toolTip().isEmpty());  // the project header's tooltip (or the whole text when it had none)
    const QList<ClipFinding> fs = clipFindings(title->parentWidget());
    QVERIFY(std::none_of(fs.begin(), fs.end(), [](const ClipFinding& f) { return f.path == QStringLiteral("headerSong"); }));
    QVERIFY(!qobject_cast<FitLabel*>(w.findChild<QLabel*>(QStringLiteral("transportPosition"))));
    QVERIFY(!qobject_cast<FitLabel*>(w.findChild<QLabel*>(QStringLiteral("headerSaveState"))));
}

// Capture mode (MG_CAPTURE_DIR set; run on the Windows platform): window renders of the studio2 shell asked to be
// 1280x720 logical, plus the critical-control check of the live window on that host. The window manager may keep the
// window smaller than asked when the screen's logical size is smaller (e.g. 150% or 200% on a 1920x1080 screen); the
// file name and the log give the actual logical size and device pixel ratio, never the requested one.
void TestResponsiveLayout::capture() {
    const QString dir = qEnvironmentVariable("MG_CAPTURE_DIR");
    if (dir.isEmpty()) QSKIP("capture mode: set MG_CAPTURE_DIR (run on the Windows platform for real-host renders)");
    QTemporaryDir d;
    MainWindow w(opts(d.path()));
    w.resize(1280, 720);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(), "responsive");
    const int pct = int(requestedScale() * 100 + 0.5);
    const QScreen* screen = w.screen();
    qInfo().noquote() << "host" << QGuiApplication::platformName() << "screen" << screen->name() << "logical"
                      << screen->geometry().size() << "available" << screen->availableGeometry().size() << "device pixel ratio"
                      << screen->devicePixelRatio() << "toolkit scale" << pct << "%";
    struct Shot {
        Workspace ws;
        Level level;
    };
    for (const Shot s : {Shot{Workspace::Compose, Level::Simple}, Shot{Workspace::Edit, Level::Professional}, Shot{Workspace::Arrange, Level::Professional}}) {
        QVERIFY(w.studioShell()->setLevel(s.level));
        QVERIFY(w.studioShell()->switchTo(s.ws));
        QTest::qWait(300);
        settle();
        const QStringList bad = inaccessible(w, s.ws);
        const QImage img = w.grab().toImage();
        const QString file = QString("%1/mg-402-%2-%3-%4x%5-scale%6-%7.png")
                                 .arg(dir, qs(shell::workspaceId(s.ws)), qs(shell::levelId(s.level)))
                                 .arg(w.width())
                                 .arg(w.height())
                                 .arg(pct)
                                 .arg(QGuiApplication::platformName());
        QVERIFY(img.save(file));
        qInfo().noquote() << "captured" << QDir(dir).relativeFilePath(file) << "logical" << w.size() << "device pixels"
                          << img.size() << "critical controls" << shell::criticalControls(s.ws).size() << "inaccessible" << bad.size()
                          << bad.join("; ") << "status:" << w.statusBar()->currentMessage();
    }
}

// MG-2936: Preview and Commit of the section panel at 1280x720, also after the right panels were folded away.
void TestResponsiveLayout::sectionPanelReachable() {
    QTemporaryDir d;
    MainWindow w(opts(d.path()));
    w.resize(shell::kMinViewportWidth, shell::kMinViewportHeight);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(), "responsive");
    QVERIFY(w.studioShell()->switchTo(Workspace::Arrange));
    settle();
    w.showPanel(QStringLiteral("dockSectionEdit"));
    settle();
    QCOMPARE(w.size(), QSize(1280, 720));
    auto* dock = w.findChild<QDockWidget*>(QStringLiteral("dockSectionEdit"));
    auto* panel = w.findChild<SectionEditPanel*>(QStringLiteral("sectionEditPanel"));
    QVERIFY(dock && panel);
    QCOMPARE(w.dockWidgetArea(dock), Qt::RightDockWidgetArea);
    auto* scroll = qobject_cast<QScrollArea*>(dock->widget());
    auto* preview = panel->findChild<QPushButton*>(QStringLiteral("sectionEditPreview"));
    auto* commit = panel->findChild<QPushButton*>(QStringLiteral("sectionEditCommit"));
    QVERIFY(scroll && preview && commit);
    const auto reachable = [&](QPushButton* b) {  // seen in full, at most after scrolling inside the panel
        scroll->ensureWidgetVisible(b, 0, 0);
        settle();
        return b->isVisible() && b->visibleRegion().boundingRect() == b->rect() &&
               w.rect().contains(QRect(b->mapTo(&w, QPoint(0, 0)), b->size()));
    };
    QVERIFY2(reachable(preview), qPrintable(label()));
    QVERIFY2(reachable(commit), qPrintable(label()));
    QCOMPARE(w.size(), QSize(1280, 720));

    panel->findChild<QComboBox*>(QStringLiteral("sectionEditOperation"))->setCurrentIndex(1);  // duplicate after itself
    panel->setSection(0);
    QVERIFY(reachable(preview));
    const Composition before = w.document()->comp();
    const QString revision = w.document()->displayToken();
    QTest::mouseClick(preview, Qt::LeftButton);
    QVERIFY2(panel->hasValidPreview(), qPrintable(panel->summaryText()));
    const QString shown = panel->summaryText();
    const auto expected = arrange::previewSectionEdit(before, panel->request());
    QVERIFY(expected.ok());

    // Folded away: nothing is committed or discarded.
    QVERIFY(trigger(w, "actionFoldRight"));
    QVERIFY(w.studioShell()->folded(PanelArea::Right));
    QVERIFY(!panel->isVisible());
    QVERIFY(panel->hasValidPreview());
    QCOMPARE(w.document()->displayToken(), revision);

    w.showPanel(QStringLiteral("dockSectionEdit"));
    settle();
    QVERIFY(!w.studioShell()->folded(PanelArea::Right));
    QVERIFY2(reachable(preview), qPrintable(label()));
    QCOMPARE(panel->summaryText(), shown);
    QCOMPARE(w.document()->displayToken(), revision);
    QVERIFY2(reachable(commit), qPrintable(label()));
    QVERIFY(commit->isEnabled());
    QCOMPARE(w.size(), QSize(1280, 720));
    QTest::mouseClick(commit, Qt::LeftButton);
    QCOMPARE(toJson(w.document()->comp()).dump(), toJson(expected->result).dump());
    w.document()->undo();
    QCOMPARE(toJson(w.document()->comp()).dump(), toJson(before).dump());
}

// MG-402 FR-005: a fold is kept per level too: what was folded at Professional is not folded at Simple, and is there again
// when the person comes back.
void TestResponsiveLayout::foldStateBelongsToItsLevel() {
    QTemporaryDir d;
    MainWindow w(opts(d.path()));
    w.resize(1920, 1200);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StudioShell* sh = w.studioShell();
    QVERIFY(sh->setLevel(Level::Professional));
    QVERIFY(sh->switchTo(Workspace::Arrange));
    settle();
    QVERIFY(!openIn(w, PanelArea::Bottom).empty());
    QVERIFY(trigger(w, "actionFoldBottom"));
    QVERIFY(sh->folded(PanelArea::Bottom));
    QVERIFY(sh->setLevel(Level::Simple));
    settle();
    QVERIFY(!sh->folded(PanelArea::Bottom));
    QVERIFY(sh->setLevel(Level::Professional));
    settle();
    QCOMPARE(sh->foldState().at(PanelArea::Bottom).mode, shell::FoldMode::User);
}

// MG-597 FR-007: while the Panels tab is shown the window's size folds and unfolds nothing; back on the Studio pages it does.
void TestResponsiveLayout::nothingFoldsBehindThePanelsTab() {
    QTemporaryDir d;
    MainWindow w(opts(d.path()));
    w.resize(1920, 1200);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StudioShell* sh = w.studioShell();
    QVERIFY(sh->setLevel(Level::Professional));
    QVERIFY(sh->switchTo(Workspace::Arrange));
    settle();
    QVERIFY(trigger(w, "actionFoldLeft"));  // as in automaticFoldOnSmallWindow: only the right area can give room
    w.resize(900, 560);
    QTRY_COMPARE(sh->foldState().at(PanelArea::Right).mode, shell::FoldMode::Automatic);
    QVERIFY(sh->showTopTab(shell::TopTab::Panels));
    w.resize(1900, 1150);  // room for every area again
    settle();
    // The window's own check comes 60 ms after a resize; this timer is started later and is due later, so it fires after it.
    bool checkIsOver = false;
    QTimer::singleShot(200, &w, [&checkIsOver] { checkIsOver = true; });
    QTRY_VERIFY(checkIsOver);
    QCOMPARE(sh->foldState().at(PanelArea::Right).mode, shell::FoldMode::Automatic);
    QVERIFY2(openIn(w, PanelArea::Right).empty(), "a Studio dock came back beside the Panels tab");
    QVERIFY(sh->showTopTab(shell::TopTab::Studio));
    QTRY_COMPARE(sh->foldState().at(PanelArea::Right).mode, shell::FoldMode::None);
}

MG_QTEST_MAIN(test_responsive_layout, TestResponsiveLayout)
#include "test_responsive_layout.moc"
