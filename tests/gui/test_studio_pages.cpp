// MG-596 Studio tab task pages in the Studio 2.0 shell (default; classic via --shell=classic):
// - four page tabs Create, Edit, Arrange, Review (Ctrl+1..Ctrl+4; Ctrl+5 = Review > History) with accessible names;
// - Create puts Compose with AI first (MG-592 flow, the start screen's entry) with the offline form beside it;
// - each page x level shows exactly its default panels (midigenesis/shell/layout.h table, from the IA catalogue);
// - the four built panels that were unreachable are hosted on their pages;
// - no primary catalogue item depends on the View menu;
// - one Review page whose content is the MG-600 Review hub (History section = History workspace and Ctrl+5; every
//   other section = Analyze, Ctrl+4 from History opens Approvals); the hub follows the MG-602 level;
// - no stale dock-area tab strip of the main window floats over a page (shown window, every page x level, the Panels
//   tab and back, fold and unfold): a visible tab strip always names at least one open dock and lies outside the page;
// - switching pages and sections keeps song, revision, selection, locks and transport (playing);
// - the page seam for MG-598..602 (addToPage, review sections); the classic shell has no pages.
#include "mg_test_main.h"
#include <QAction>
#include <QDockWidget>
#include <QElapsedTimer>
#include <QThread>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QSettings>
#include <QMetaMethod>
#include <QPointer>
#include <QTimer>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>
#include <set>

#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/ia_catalogue.h"
#include "midigenesis/shell/layout.h"
#include "midigenesis/shell/pages.h"
#include "midigenesis/shell/review_hub.h"
#include "pianoroll_raster.h"
#include "review_hub.h"
#include "simple_compose_page.h"
#include "studio_pages.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::Level;
using mg::shell::StudioPage;
using mg::shell::Workspace;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& shellName = QStringLiteral("studio2")) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shellName;
    return o;
}
Composition song() {
    Composition c;
    c.title = "Pages";
    for (int k = 0; k < 2; ++k) {
        Track t;
        t.id = c.allocateId();
        t.name = k ? "Bass" : "Lead";
        t.role = k ? TrackRole::Bass : TrackRole::Lead;
        for (int i = 0; i < 16; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 480;
            n.pitch = (k ? 40 : 64) + i % 5;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
std::string canon(const Composition& c) { return toJson(c).dump(); }
QString q(std::string_view s) { return QString::fromUtf8(s.data(), qsizetype(s.size())); }
// Menu path of every action reachable from the menu bar ("File", "View/Panels", ...).
void collect(QMenu* m, const QString& path, std::map<QAction*, QStringList>& out) {
    for (QAction* a : m->actions()) {
        if (a->menu()) collect(a->menu(), path + "/" + a->menu()->title().remove('&'), out);
        else if (!a->objectName().isEmpty()) out[a] << path;
    }
}
std::map<QAction*, QStringList> menuPaths(MainWindow& w) {
    std::map<QAction*, QStringList> out;
    for (QAction* a : w.menuBar()->actions())
        if (a->menu()) collect(a->menu(), a->menu()->title().remove('&'), out);
    return out;
}
bool onSomePage(std::string_view dock) {
    for (Workspace ws : shell::kWorkspaces)
        for (Level l : {Level::Simple, Level::Professional})
            for (auto d : shell::defaultPanels(ws, l))
                if (d == dock) return true;
    return false;
}
}  // namespace

class TestStudioPages : public QObject {
    Q_OBJECT
private slots:
    void fourPageTabs();
    void createIsAiFirst();
    void composeWithAiFromCreate();
    void layoutPerPageAndLevel();
    void builtPanelsHosted();
    void primaryWithoutViewMenu();
    void reviewSectionsAndKeys();
    void switchingKeepsSongSelectionTransport();
    void transportHasOneReturnToStart();
    void addToPageSeam();
    void classicHasNoPages();
    void noStaleDockTabStrips();
    void resizeButtonsInTheEditPage();
    void rollRefusalInTheStatusBar();
};

void TestStudioPages::fourPageTabs() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    QVERIFY(s && s->studioPages());
    QTabBar* tabs = s->studioPages()->pageTabs();
    QCOMPARE(tabs, s->workspaceTabs());
    QCOMPARE(tabs->count(), 4);
    const QStringList labels{"Create", "Edit", "Arrange", "Review"};
    const QStringList names{"createPage", "editPage", "arrangePage", "reviewPage"};
    const char* actions[] = {"actionWorkspaceCompose", "actionWorkspaceEdit", "actionWorkspaceArrange", "actionWorkspaceAnalyze"};
    for (int i = 0; i < 4; ++i) {
        const StudioPage p = shell::kStudioPages[std::size_t(i)];
        QCOMPARE(tabs->tabText(i), labels[i]);
        QCOMPARE(tabs->accessibleTabName(i), labels[i] + " page");
        QVERIFY(tabs->tabToolTip(i).contains(QString("Ctrl+%1").arg(i + 1)));
        QCOMPARE(tabs->tabData(i).toString(), q(shell::pageId(p)));
        QCOMPARE(s->studioPages()->pageWidget(p)->objectName(), names[i]);
        auto* a = w.findChild<QAction*>(actions[i]);
        QVERIFY2(a, actions[i]);
        QCOMPARE(a->shortcut(), QKeySequence(QString("Ctrl+%1").arg(i + 1)));
    }
    auto* history = w.findChild<QAction*>("actionWorkspaceHistory");
    QVERIFY(history);
    QCOMPARE(history->shortcut(), QKeySequence("Ctrl+5"));
    QVERIFY(history->text().remove('&').contains("History"));
    QVERIFY(w.findChild<QAction*>("actionWorkspaceAnalyze")->text().remove('&').contains("Review"));
    QVERIFY(w.findChild<QAction*>("actionWorkspaceCompose")->text().remove('&').contains("Create"));
    // the same page widget for both Review workspaces
    QCOMPARE(s->page(Workspace::Analyze), s->page(Workspace::History));
    QCOMPARE(s->page(Workspace::Analyze)->objectName(), QString("reviewPage"));
    QCOMPARE(s->currentPage(), StudioPage::Create);
}

void TestStudioPages::createIsAiFirst() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.resize(1600, 1000);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StudioShell* s = w.studioShell();
    QVERIFY(s->switchTo(Workspace::Compose));
    settle();
    QWidget* create = s->page(Workspace::Compose);
    QCOMPARE(create->objectName(), QString("createPage"));
    auto* card = create->findChild<QWidget*>("createAiCard");
    auto* button = create->findChild<QPushButton*>("createComposeWithAi");
    auto* words = create->findChild<QLabel*>("createAiConnection");
    QVERIFY(card && button && words);
    QVERIFY(create->isAncestorOf(s->composePage()));  // the offline path beside the AI card
    QVERIFY(card->isVisible() && s->composePage()->isVisible());
    // AI first: the card comes before the offline form in reading order (above it) and in Tab order
    QVERIFY(card->mapTo(create, QPoint(0, 0)).y() < s->composePage()->mapTo(create, QPoint(0, 0)).y());
    QWidget* next = button->nextInFocusChain();
    QVERIFY(next == s->composePage() || s->composePage()->isAncestorOf(next));
    // the card never widens the page (docks beside it keep their room)
    QCOMPARE(card->sizePolicy().horizontalPolicy(), QSizePolicy::Ignored);
    QVERIFY(!button->accessibleName().isEmpty());
    QVERIFY(!words->text().isEmpty());  // the connection state in words
    QVERIFY(button->text().contains("Compose with AI"));
    // Simple: the Create page alone (full window width, as before MG-596); the card opens the AI composer.
    // Professional: the AI composer is shown on Create by default.
    auto* composer = w.findChild<QDockWidget*>("dockComposer");
    QVERIFY(composer && composer->isHidden());
    QVERIFY(s->setLevel(Level::Professional));
    settle();
    QVERIFY(!composer->isHidden());
}

void TestStudioPages::composeWithAiFromCreate() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    QVERIFY(s->switchTo(Workspace::Edit));
    QVERIFY(s->switchTo(Workspace::Compose));
    settle();
    auto* composer = w.findChild<QDockWidget*>("dockComposer");
    auto* tabs = composer->findChild<QTabWidget*>("composerTabs");
    QVERIFY(tabs);
    tabs->setCurrentIndex(tabs->count() - 1);
    const bool acceptedBefore = s->onlineOffer().aiRecommended();
    QTest::mouseClick(s->page(Workspace::Compose)->findChild<QPushButton*>("createComposeWithAi"), Qt::LeftButton);
    settle();
    QVERIFY(!composer->isHidden());
    // The MG-592 flow starts: its step tab, or the Brief tab when the flow's first step is writing the brief.
    const QString front = tabs->currentWidget()->property("mgTab").toString();
    QVERIFY2(front == "ai_song" || front == "brief", qPrintable(front));
    QCOMPARE(s->workspace(), Workspace::Compose);
    QCOMPARE(s->onlineOffer().aiRecommended(), acceptedBefore);  // showing the flow decides nothing
}

void TestStudioPages::layoutPerPageAndLevel() {
    QTemporaryDir d;
    MainWindow w(opts(d));  // not shown: no automatic folding, the layout table alone decides
    StudioShell* s = w.studioShell();
    int checked = 0;
    for (Level l : {Level::Simple, Level::Professional}) {
        QVERIFY(s->setLevel(l));
        for (Workspace ws : shell::kWorkspaces) {
            QVERIFY(s->switchTo(ws));
            settle();
            QCOMPARE(s->currentPage(), shell::pageForWorkspace(ws));
            QCOMPARE(s->pages()->currentWidget(), s->page(ws));
            const auto defaults = shell::defaultPanels(ws, l);
            for (const auto& p : shell::panelCatalog()) {
                auto* dock = w.findChild<QDockWidget*>(q(p.dock));
                if (!dock) continue;
                const bool expected = std::find(defaults.begin(), defaults.end(), p.dock) != defaults.end();
                QVERIFY2(dock->isHidden() != expected,
                         qPrintable(QString("%1 on %2/%3: hidden=%4").arg(q(p.dock), q(shell::workspaceId(ws)), q(shell::levelId(l))).arg(dock->isHidden())));
                ++checked;
            }
        }
    }
    QVERIFY(checked >= 2 * 5 * 25);
}

void TestStudioPages::builtPanelsHosted() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    const std::map<std::string, const char*> cls{{"RegionLockPanel", "mg::gui::RegionLockPanel"},
                                                 {"ArrangementTemplatePanel", "mg::gui::ArrangementTemplatePanel"},
                                                 {"TimelineComparePanel", "mg::gui::TimelineComparisonPanel"},
                                                 {"AgentOverlayPanel", "mg::gui::AgentOverlayPanel"}};
    QVERIFY(s->setLevel(Level::Professional));
    for (const auto& b : shell::builtPanelDocks()) {
        auto* dock = w.findChild<QDockWidget*>(q(b.dock));
        QVERIFY2(dock, qPrintable(q(b.dock)));
        bool found = false;
        for (QWidget* x : dock->findChildren<QWidget*>())
            found = found || QString::fromLatin1(x->metaObject()->className()) == QLatin1String(cls.at(std::string(b.panelClass)));
        QVERIFY2(found, qPrintable(q(b.panelClass)));
        // shown on its page at the professional level
        const Workspace ws = b.page == StudioPage::Review ? Workspace::History : shell::workspaceForPage(b.page);
        QVERIFY(s->switchTo(ws));
        settle();
        QVERIFY2(!dock->isHidden(), qPrintable(q(b.dock)));
        QVERIFY(!dock->accessibleName().isEmpty());
    }
}

void TestStudioPages::primaryWithoutViewMenu() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    // Count every View menu action trigger: reaching the primary items must not need any.
    int viewTriggers = 0;
    const auto paths = menuPaths(w);
    for (const auto& [a, ps] : paths)
        for (const QString& p : ps)
            if (p.startsWith("View")) connect(a, &QAction::triggered, this, [&viewTriggers] { ++viewTriggers; });
    const shell::IaCatalogue& cat = shell::iaCatalogue();
    QVERIFY(shell::iaCatalogueError().empty());
    int primary = 0;
    QStringList problems;
    for (const auto& it : cat.items) {
        if (!it.primary) continue;
        if (it.movedBy == "MG-597" || it.movedBy == "MG-598") continue;  // the Panels tab and the palette are their own features
        ++primary;
        const QString id = QString::fromStdString(it.id);
        if (it.kind == "page") {
            if (it.homeType == "studio") {
                auto p = shell::parsePage(it.homeTarget);
                if (!p) { problems << id + ": unknown page"; continue; }
                QTabBar* tabs = s->workspaceTabs();
                tabs->setCurrentIndex(shell::pageDigit(*p) - 1);  // one click on the page tab (button source)
                settle();
                if (s->currentPage() != *p) problems << id + ": page tab did not switch";
            } else if (it.homeTarget.rfind("start/", 0) == 0) {
                if (!w.findChild<QAction*>("actionStartScreen")) problems << id + ": no start screen";
            }
        } else if (it.kind == "area") {
            const std::map<std::string, const char*> widgets{{"area:header", "shellHeader"}, {"area:pageTabs", "workspaceTabs"}, {"area:transport", "transportRow"}};
            auto f = widgets.find(it.id);
            if (f == widgets.end() || !w.findChild<QWidget*>(f->second)) problems << id + ": header area missing";
        } else if (it.kind == "dock" || it.kind == "tab" || it.kind == "panel") {
            auto ref = shell::panelRefForItem(it.id);
            if (!ref) { problems << id + ": no dock"; continue; }
            const bool inReview = shell::reviewHubDock(ref->dock) || (ref->dock == "dockComposer" && s->reviewHub() && s->reviewHub()->view(QString::fromStdString(ref->tab)));
            if (!inReview && (shell::panelsTabOnlyDock(ref->dock) || !onSomePage(ref->dock))) problems << id + ": not on any page";
        } else if (it.kind == "action") {
            const QString name = id.mid(id.indexOf(':') + 1);
            auto* a = w.findChild<QAction*>(name);
            if (!a) { problems << id + ": action missing"; continue; }
            auto pit = paths.find(a);
            bool outsideView = false;
            if (pit != paths.end())
                for (const QString& p : pit->second) outsideView = outsideView || !p.startsWith("View");
            if (!outsideView) problems << id + ": only in the View menu";
        }
    }
    QVERIFY(primary >= 25);
    QCOMPARE(viewTriggers, 0);
    QVERIFY2(problems.isEmpty(), qPrintable(problems.join("; ")));
}

void TestStudioPages::reviewSectionsAndKeys() {
    QTemporaryDir d;
    {
        MainWindow w(opts(d));
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        StudioShell* s = w.studioShell();
        StudioPages* pages = s->studioPages();
        ReviewHub* hub = pages->reviewHub();
        QVERIFY(hub);
        QCOMPARE(hub, s->reviewHub());
        QVERIFY(pages->pageWidget(StudioPage::Review)->isAncestorOf(hub));
        QCOMPARE(pages->reviewSectionIds().size(), int(shell::review::sections().size()));
        // the Round 3 Analyze and History pages are the hub's Summary and Versions views (adoptPages)
        QCOMPARE(hub->view("summary")->objectName(), QString("analyzePage"));
        QCOMPARE(hub->view("versions")->objectName(), QString("historyPage"));
        QVERIFY(hub->isAncestorOf(s->historyList()) && hub->isAncestorOf(s->analyzeSummary()));
        QTest::keyClick(&w, Qt::Key_5, Qt::ControlModifier);
        settle();
        QCOMPARE(s->workspace(), Workspace::History);
        QCOMPARE(s->currentPage(), StudioPage::Review);
        QCOMPARE(pages->reviewSection(), QString("history"));
        QCOMPARE(s->workspaceTabs()->currentIndex(), 3);
        QCOMPARE(hub->currentSection(), QString("history"));  // Ctrl+5 -> ReviewHub::showHistory
        QTest::keyClick(&w, Qt::Key_4, Qt::ControlModifier);  // the hub's default section, even from History
        settle();
        QCOMPARE(s->workspace(), Workspace::Analyze);
        QCOMPARE(pages->reviewSection(), QString("approvals"));
        QVERIFY(hub->showSection("history"));  // a section chosen in the hub (its list) sets the workspace
        settle();
        QCOMPARE(s->workspace(), Workspace::History);
        QVERIFY(pages->showReviewSection("compare"));
        QCOMPARE(s->workspace(), Workspace::Analyze);
        QCOMPARE(hub->currentSection(), QString("compare"));
        // a dock whose content the hub adopted opens in Review (View > Panels mirror)
        QVERIFY(s->switchTo(Workspace::Edit));
        w.showPanel("dockQuality");
        settle();
        QCOMPARE(s->currentPage(), StudioPage::Review);
        QCOMPARE(hub->currentSection(), QString("analysis"));
        QVERIFY(hub->viewHere("quality"));
        QVERIFY(!pages->showReviewSection("nope"));
        QVERIFY(pages->showReviewSection("history"));
    }
    MainWindow again(opts(d));  // restart: Review > History restored
    QCOMPARE(again.studioShell()->workspace(), Workspace::History);
    QCOMPARE(again.studioShell()->studioPages()->reviewSection(), QString("history"));
}

void TestStudioPages::switchingKeepsSongSelectionTransport() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    w.document()->setComposition(song(), "seed");
    const std::string music = canon(w.document()->comp());
    const QString rev = w.document()->revisionToken();
    QVERIFY(s->selection().selectTrack(w.document()->comp().tracks[0].id));
    const auto selSerial = s->selection().serial();
    w.findChild<QAction*>("actionPlay")->trigger();
    QVERIFY(w.transport()->isPlaying());
    double last = w.transport()->snapshot().position;
    for (int round = 0; round < 3; ++round) {
        for (StudioPage p : shell::kStudioPages) {
            QVERIFY(s->studioPages()->showPage(p, shell::CommandSource::Button));
            settle();
            QCOMPARE(s->currentPage(), p);
            QVERIFY2(w.transport()->isPlaying(), "switching stopped playback");
            const double pos = w.transport()->snapshot().position;
            QVERIFY2(pos >= last, "switching rewound the playhead");
            last = pos;
            QCOMPARE(canon(w.document()->comp()), music);  // tracks, notes and locks are in the composition
            QCOMPARE(w.document()->revisionToken(), rev);
            QCOMPARE(s->selection().serial(), selSerial);
        }
        QVERIFY(s->studioPages()->showReviewSection("history"));
        QVERIFY(s->studioPages()->showReviewSection("approvals"));
        QCOMPARE(canon(w.document()->comp()), music);
        QVERIFY(w.transport()->isPlaying());
    }
    w.findChild<QAction*>("actionStop")->trigger();
}

void TestStudioPages::transportHasOneReturnToStart() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    int count = 0;
    for (const auto& [a, ps] : menuPaths(w))
        for (const QString& p : ps)
            if (p == "Transport" && a->text().remove('&').contains("Return to start")) ++count;
    QCOMPARE(count, 1);
    QVERIFY(w.findChild<QAction*>("actionReturnToStart"));
    QCOMPARE(w.findChild<QAction*>("actionReturnToStart")->shortcut(), QKeySequence("Ctrl+Home"));
    // the shell command id stays for scripts and the transport bar
    QVERIFY(w.presentation()->dispatcher().has("actionTransportToStart"));
}

void TestStudioPages::addToPageSeam() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    StudioPages* pages = s->studioPages();
    auto* dock = new QDockWidget(QStringLiteral("Seam"), &w);
    dock->setObjectName(QStringLiteral("dockTestSeam"));
    dock->setWidget(new QLabel(QStringLiteral("seam"), dock));
    w.addDockWidget(Qt::RightDockWidgetArea, dock);
    auto* unnamed = new QDockWidget(&w);
    QVERIFY(!pages->addToPage(StudioPage::Arrange, nullptr, StudioPages::Area::Right));
    QVERIFY(!pages->addToPage(StudioPage::Arrange, unnamed, StudioPages::Area::Right));
    QVERIFY(pages->addToPage(StudioPage::Arrange, dock, StudioPages::Area::Right, StudioPages::Levels::ProfessionalOnly));
    QCOMPARE(pages->addedPanels(StudioPage::Arrange, Level::Professional), QStringList{"dockTestSeam"});
    QVERIFY(pages->addedPanels(StudioPage::Arrange, Level::Simple).isEmpty());
    QVERIFY(s->setLevel(Level::Professional));
    QVERIFY(s->switchTo(Workspace::Arrange));
    settle();
    QVERIFY(!dock->isHidden());
    QVERIFY(s->switchTo(Workspace::Edit));
    settle();
    QVERIFY(dock->isHidden());
    QVERIFY(s->setLevel(Level::Simple));
    QVERIFY(s->switchTo(Workspace::Arrange));
    settle();
    QVERIFY(dock->isHidden());
    // review sections (the MG-600 hub's)
    QSignalSpy sectionSpy(pages, &StudioPages::reviewSectionChanged);
    QVERIFY(!pages->showReviewSection("nope"));
    QVERIFY(pages->showReviewSection("proposals"));
    settle();
    QCOMPARE(s->workspace(), Workspace::Analyze);
    QCOMPARE(pages->reviewSection(), QString("proposals"));
    QVERIFY(sectionSpy.count() >= 1);
    QSignalSpy pageSpy(pages, &StudioPages::pageChanged);
    QVERIFY(pages->showPage(StudioPage::Edit));
    QCOMPARE(pageSpy.count(), 1);
    QCOMPARE(pageSpy.takeFirst().at(0).toInt(), int(StudioPage::Edit));
}

void TestStudioPages::classicHasNoPages() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("classic")));
    QVERIFY(w.studioShell() == nullptr);
    QVERIFY(!w.findChild<QWidget*>("reviewPage"));
    QVERIFY(!w.findChild<QWidget*>("createPage"));
    QVERIFY(!w.findChild<QTabBar*>("workspaceTabs"));
    QVERIFY(!w.findChild<QDockWidget*>("dockRegionLocks"));
    QVERIFY(w.findChild<QAction*>("actionReturnToStart"));
}

// The 2026-12-03 native capture showed dock-area tab strips of the main window ("Cho... | Inspec...", "AI pr... | AI
// co...") over the Create page while none of their docks was open. They are QMainWindow layout tab bars (direct
// QTabBar children of the window) that the layout retired while the window was built: Qt deletes them later only, and
// a caller without a running event loop (the screenshot tool) never gets there. This drives the window as that tool
// does (events only, never a deferred delete) through every page x level, the Panels tab, folds, an automatic fold
// and a saved layout: a tab strip inside the window always names an open dock and never lies over the Studio page.
void TestStudioPages::noStaleDockTabStrips() {
    auto pump = [](int ms) {  // QTest::qWait would also run the deferred deletes
        QElapsedTimer t;
        t.start();
        while (t.elapsed() < ms) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
            QThread::msleep(5);
        }
    };
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    // Events only, until the window is settled: the automatic fit (a 60 ms single shot after every layout, level, page
    // or size change) has run and so has the layout pass it posts. A fixed wait was not enough (gate T known-flaky,
    // 2026-12-04): on a loaded machine one event pass can outlast the window, the fit then folds an area in the last
    // pass, and the check saw that area's tab strip before the posted layout pass hid it ("names no open dock").
    // MG_TEST_STUDIO_PAGES_LATE_FIT=1 forces that order (the fit held during the window and run right after it).
    const bool lateFit = qEnvironmentVariableIsSet("MG_TEST_STUDIO_PAGES_LATE_FIT");
    auto settleWindow = [&](int ms) {
        QTimer* heldFit = nullptr;
        if (lateFit)
            for (QTimer* t : s->findChildren<QTimer*>(Qt::FindDirectChildrenOnly))
                if (t->isSingleShot() && t->interval() == 60 && t->isActive()) heldFit = t;
        if (heldFit) heldFit->stop();
        pump(ms);
        if (heldFit) QMetaMethod::fromSignal(&QTimer::timeout).invoke(heldFit, Qt::DirectConnection);
        QElapsedTimer t;
        t.start();
        while (s->fitPending() && t.elapsed() < 10000) pump(10);
        QVERIFY2(!s->fitPending(), "the automatic fit did not run within 10 s");
        pump(50);  // at least one more pass: the posted layout pass of the fit's folds or unfolds
    };
    w.resize(1400, 900);
    w.show();
    pump(200);
    w.document()->setComposition(song(), "seed");
    int checkedStates = 0;
    auto check = [&](const QString& where) {
        settleWindow(250);  // posted layout requests, the automatic fit and its layout pass have run
        if (QTest::currentTestFailed()) return;
        QRect page;
        if (s->pages()->isVisible()) page = QRect(s->pages()->mapTo(&w, QPoint(0, 0)), s->pages()->size());
        const auto docks = w.findChildren<QDockWidget*>();
        for (QTabBar* bar : w.findChildren<QTabBar*>(Qt::FindDirectChildrenOnly)) {
            const QRect g = bar->geometry();
            if (!bar->isVisible() || !g.intersects(w.rect())) continue;  // hidden, or parked outside by the layout
            QStringList names;
            bool anyOpen = false;
            for (int i = 0; i < bar->count(); ++i) {
                names << bar->tabText(i);
                for (QDockWidget* dock : docks)
                    if (dock->windowTitle() == bar->tabText(i) && dock->isVisible() && !dock->isFloating()) anyOpen = true;
            }
            QString what = QString("%1: tab strip [%2] at %3,%4 %5x%6").arg(where, names.join(" | ")).arg(g.x()).arg(g.y()).arg(g.width()).arg(g.height());
            if (!anyOpen || g.intersects(page)) {
                QStringList state;
                for (int i = 0; i < bar->count(); ++i)
                    for (QDockWidget* dock : docks)
                        if (dock->windowTitle() == bar->tabText(i))
                            state << QString("%1 hidden=%2 visible=%3 floating=%4").arg(dock->objectName()).arg(dock->isHidden()).arg(dock->isVisible()).arg(dock->isFloating());
                QStringList folds;
                for (auto a : shell::kPanelAreas) folds << QString::number(s->folded(a));
                const QString status = w.statusBar() ? w.statusBar()->currentMessage() : QString();
                QPointer<QTabBar> guard(bar);
                pump(1000);
                const bool later = guard && guard->isVisible() && guard->geometry().intersects(w.rect());
                what += QString(" {docks: %1; folds %2; status '%3'; strip still shown after 1 s more: %4}")
                            .arg(state.join(", "), folds.join(','), status).arg(later);
            }
            QVERIFY2(anyOpen, qPrintable(what + " names no open dock"));
            QVERIFY2(!g.intersects(page), qPrintable(what + " lies over the Studio page"));
        }
        ++checkedStates;
    };
    for (int round = 0; round < 2; ++round) {
        for (Level l : {Level::Simple, Level::Professional}) {
            QVERIFY(s->setLevel(l));
            for (Workspace ws : shell::kWorkspaces) {
                QVERIFY(s->switchTo(ws));
                check(QString("round %1 %2/%3").arg(round).arg(q(shell::workspaceId(ws)), q(shell::levelId(l))));
                if (QTest::currentTestFailed()) return;
            }
        }
        // The Panels tab and back (the Studio docks step aside and return), then fold and unfold every area.
        QVERIFY(s->showTopTab(shell::TopTab::Panels));
        pump(60);
        QVERIFY(s->showTopTab(shell::TopTab::Studio));
        check(QStringLiteral("after the Panels tab"));
        if (QTest::currentTestFailed()) return;
        for (auto a : shell::kPanelAreas) {
            s->toggleFold(a);
            check(QStringLiteral("area folded"));
            if (QTest::currentTestFailed()) return;
            s->toggleFold(a);
            check(QStringLiteral("area unfolded"));
            if (QTest::currentTestFailed()) return;
        }
        w.resize(1000, 600);  // automatic folds
        check(QStringLiteral("1000x600"));
        if (QTest::currentTestFailed()) return;
        w.resize(1400, 900);
        if (round == 0) {
            // A saved arrangement: applying it (restoreState) rebuilds every tab group of the window.
            QVERIFY(s->setLevel(Level::Professional));
            QVERIFY(s->switchTo(Workspace::Edit));
            settleWindow(250);
            s->saveCurrentLayout();
            QVERIFY(s->switchTo(Workspace::Compose));
            check(QStringLiteral("before the saved layout"));
            QVERIFY(s->switchTo(Workspace::Edit));
            check(QStringLiteral("saved layout applied"));
            if (QTest::currentTestFailed()) return;
        }
    }
    QVERIFY(checkedStates >= 38);
}

// MG-2495 FR-004, FR-006, FR-007: the buttons stand in the editor tab row, only for the layered roll, at 1280x720.
void TestStudioPages::resizeButtonsInTheEditPage() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.document()->setComposition(song(), QStringLiteral("pages"));
    w.resize(1280, 720);
    w.show();
    settle();
    QVERIFY(w.studioShell()->switchTo(Workspace::Edit));
    settle();
    QVERIFY2(w.width() <= 1280 && w.height() <= 720, qPrintable(QStringLiteral("%1x%2").arg(w.width()).arg(w.height())));
    QTabWidget* views = w.studioShell()->editViews();
    auto* bar = views->findChild<QWidget*>(QStringLiteral("rollResizeBar"));
    QVERIFY(bar);
    QCOMPARE(views->cornerWidget(Qt::TopRightCorner), bar);
    const QRect page(QPoint(0, 0), views->size());
    const int rollTop = views->currentWidget()->mapTo(views, QPoint(0, 0)).y();
    for (const char* name : {"rollStartEarlier", "rollStartLater", "rollEndEarlier", "rollEndLater"}) {
        auto* b = bar->findChild<QToolButton*>(QLatin1String(name));
        QVERIFY2(b && b->isVisible(), name);
        const QRect at(b->mapTo(views, QPoint(0, 0)), b->size());
        QVERIFY2(page.contains(at) && at.bottom() <= rollTop + 1, name);  // beside the tabs, not over the roll
        QCOMPARE(b->focusPolicy(), Qt::TabFocus);
        QVERIFY(b->accessibleName().startsWith(b->text()));
        QVERIFY(b->shortcut().isEmpty() && !b->text().contains(QLatin1Char('&')));  // no shortcut, no access key
        QVERIFY(!b->isEnabled());  // nothing selected
    }
    if (views->count() > 1) {
        views->setCurrentIndex(1);
        settle();
        QVERIFY(!bar->isVisible());
        views->setCurrentIndex(0);
        settle();
        QVERIFY(bar->isVisible());
    }
}

// MG-2161 FR-008: the window says why the layered roll refused something, in the words of the roll.
void TestStudioPages::rollRefusalInTheStatusBar() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.document()->setComposition(song(), QStringLiteral("pages"));
    w.show();
    settle();
    QVERIFY(w.studioShell()->switchTo(Workspace::Edit));
    settle();
    auto* roll = w.studioShell()->editViews()->findChild<mg::gui::LayeredRollWidget*>();
    QVERIFY(roll);
    w.statusBar()->clearMessage();
    QSignalSpy refused(roll, &mg::gui::LayeredRollWidget::editRefused);
    roll->submitEdit(mg::roll::NoteEdit{});  // an empty edit is refused
    QCOMPARE(refused.size(), 1);
    const QString message = refused.at(0).at(1).toString();
    QVERIFY(!message.isEmpty());
    // MG-2161 FR-008 asks for the roll's own words in the status bar; MG-2522 FR-004 (later) announces the refusal there
    // with a next step after those words. Both hold: the status text starts with the roll's words, unchanged.
    const QString shown = w.statusBar()->currentMessage();
    qInfo().noquote() << "roll:" << message << "| status bar:" << shown;
    QVERIFY2(shown.startsWith(message), qPrintable(shown));
    QVERIFY2(shown.contains(QStringLiteral("Choose another note with Ctrl+Right")), qPrintable(shown));
}

MG_QTEST_MAIN(test_studio_pages, TestStudioPages)
#include "test_studio_pages.moc"
