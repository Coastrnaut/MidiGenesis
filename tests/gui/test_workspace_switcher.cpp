// MG-393 workspace switcher in the Studio 2.0 shell (migration flag --shell=studio2): five workspace tabs (Compose,
// Edit, Arrange, Analyze, History), one interaction to switch (tab click, Ctrl+1..Ctrl+5, View > Workspaces), the
// selection persisted per user and restored, and the song, revision, selection and transport shared: switching never
// changes music, never stops or rewinds playback and every page reads the same revision. The classic shell stays the
// default and has no workspace tabs.
// MG-596 (conscious update): the tab bar shows the four Round 4 pages (Create, Edit, Arrange, Review); the five
// workspaces stay the persisted view state with their commands and keys; Analyze and History are Review sections.
#include "mg_test_main.h"
#include <QAction>
#include <QLabel>
#include <QSettings>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/switcher.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"
#include "timeline_view.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::Workspace;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& shellName = QStringLiteral("studio2")) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shellName;
    return o;
}
Composition song() {
    Composition c;
    c.title = "Switcher";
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
}  // namespace

class TestWorkspaceSwitcher : public QObject {
    Q_OBJECT
private slots:
    void classicIsDefaultWithoutTabs();
    void pageTabsWithNamesAndKeys();
    void oneInteractionEachWay();
    void stateAndTransportShared();
    void selectionPersistsAcrossRestart();
    void editorsHostedInWorkspaces();
};

void TestWorkspaceSwitcher::classicIsDefaultWithoutTabs() {
    QTemporaryDir d;
    MainWindow::Options o = opts(d, QString());
    MainWindow w(o);
    QVERIFY(w.studioShell() == nullptr);
    QVERIFY(w.findChild<QTabBar*>("workspaceTabs") == nullptr);
    QVERIFY(w.findChild<QAction*>("actionWorkspaceEdit") == nullptr);
    QCOMPARE(w.shellName(), QString("classic"));
    MainWindow bad(opts(d, QStringLiteral("nonsense")));  // unknown value: classic, with a message
    QVERIFY(bad.studioShell() == nullptr);
    QCOMPARE(bad.shellName(), QString("classic"));
}

void TestWorkspaceSwitcher::pageTabsWithNamesAndKeys() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    QCOMPARE(w.shellName(), QString("studio2"));
    StudioShell* s = w.studioShell();
    QVERIFY(s);
    QTabBar* tabs = s->workspaceTabs();
    QCOMPARE(tabs->count(), 4);  // MG-596 pages
    const QStringList pageLabels{"Create", "Edit", "Arrange", "Review"};
    for (int i = 0; i < 4; ++i) {
        QCOMPARE(tabs->tabText(i), pageLabels[i]);
        QCOMPARE(tabs->accessibleTabName(i), pageLabels[i] + " page");
    }
    const QStringList labels{"Compose", "Edit", "Arrange", "Analyze", "History"};
    const QStringList pageOf{"Create", "Edit", "Arrange", "Review", "Review"};
    for (int i = 0; i < 5; ++i) {
        auto* a = w.findChild<QAction*>("actionWorkspace" + labels[i]);
        QVERIFY2(a, qPrintable(labels[i]));
        QCOMPARE(a->shortcut(), QKeySequence(QString("Ctrl+%1").arg(i + 1)));
        QVERIFY(w.presentation()->dispatcher().has(a->objectName().toStdString()));
        QCOMPARE(s->page(shell::kWorkspaces[std::size_t(i)])->accessibleName(), pageOf[i] + " page");
    }
    QCOMPARE(s->workspace(), Workspace::Compose);  // default
    static_assert(shell::kDefaultWorkspace == Workspace::Compose);
}

void TestWorkspaceSwitcher::oneInteractionEachWay() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    StudioShell* s = w.studioShell();
    QTabBar* tabs = s->workspaceTabs();
    // one click on a tab
    QTest::mouseClick(tabs, Qt::LeftButton, {}, tabs->tabRect(1).center());
    QCOMPARE(s->workspace(), Workspace::Edit);
    QCOMPARE(s->pages()->currentWidget(), s->page(Workspace::Edit));
    QVERIFY(w.presentation()->dispatcher().log().back().source == shell::CommandSource::Button);
    // one key
    QTest::keyClick(&w, Qt::Key_3, Qt::ControlModifier);
    settle();
    QCOMPARE(s->workspace(), Workspace::Arrange);
    QCOMPARE(tabs->currentIndex(), 2);
    QTest::keyClick(&w, Qt::Key_5, Qt::ControlModifier);
    settle();
    QCOMPARE(s->workspace(), Workspace::History);
    // one menu command
    w.findChild<QAction*>("actionWorkspaceAnalyze")->trigger();
    QCOMPARE(s->workspace(), Workspace::Analyze);
    QVERIFY(w.findChild<QAction*>("actionWorkspaceAnalyze")->isChecked());
    QVERIFY(w.statusBar()->currentMessage().contains("Review"));
    QTest::keyClick(&w, Qt::Key_1, Qt::ControlModifier);
    settle();
    QCOMPARE(s->workspace(), Workspace::Compose);
    QCOMPARE(s->pages()->currentWidget()->objectName(), QString("createPage"));  // MG-596: AI card + compose page
}

void TestWorkspaceSwitcher::stateAndTransportShared() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    w.document()->setComposition(song(), "seed");
    const std::string music = canon(w.document()->comp());
    const QString rev = w.document()->revisionToken();
    // a shared selection and a playing transport
    const StableId lead = w.document()->comp().tracks[0].id;
    QVERIFY(s->selection().selectTrack(lead));
    const auto selSerial = s->selection().serial();
    w.findChild<QAction*>("actionPlay")->trigger();
    QVERIFY(w.transport()->isPlaying());
    auto* transport = w.transport();
    double last = w.transport()->snapshot().position;
    for (int round = 0; round < 3; ++round) {
        for (Workspace ws : shell::kWorkspaces) {
            QVERIFY(s->switchTo(ws, shell::CommandSource::Shortcut));
            settle();
            QCOMPARE(s->workspace(), ws);
            QVERIFY2(w.transport()->isPlaying(), "switching stopped playback");
            QCOMPARE(w.transport(), transport);
            const double pos = w.transport()->snapshot().position;
            QVERIFY2(pos >= last, "switching rewound the playhead");
            last = pos;
            QCOMPARE(canon(w.document()->comp()), music);
            QCOMPARE(w.document()->revisionToken(), rev);
            QCOMPARE(s->selection().serial(), selSerial);
            QVERIFY(w.presentation()->model().allViewsCurrent());
        }
    }
    // an edit while on Analyze is seen by all five workspace pages at the same revision
    QVERIFY(w.document()->apply("edit", [](Composition& c) { c.tracks[0].notes[0].pitch += 1; return okStatus(); }));
    QVERIFY(w.presentation()->model().allViewsCurrent());
    for (const auto& v : w.presentation()->model().views()) {
        QCOMPARE(QString::fromStdString(v.revision), w.document()->revisionToken());
        QVERIFY(v.song == &w.document()->comp());
    }
    QVERIFY(s->analyzeSummary()->text().contains(w.document()->revisionToken()));
    QVERIFY(s->historyRevision()->text().contains(w.document()->revisionToken()));
    w.findChild<QAction*>("actionStop")->trigger();
}

void TestWorkspaceSwitcher::selectionPersistsAcrossRestart() {
    QTemporaryDir d;
    {
        MainWindow w(opts(d));
        QVERIFY(w.studioShell()->switchTo(Workspace::Analyze));
    }
    {
        MainWindow w(opts(d));  // same per-user settings: a restart
        QCOMPARE(w.studioShell()->workspace(), Workspace::Analyze);
        QCOMPARE(w.studioShell()->workspaceTabs()->currentIndex(), 3);
        QVERIFY(w.studioShell()->switchTo(Workspace::History));
    }
    {
        MainWindow w(opts(d));
        QCOMPARE(w.studioShell()->workspace(), Workspace::History);
    }
    {
        QSettings st(d.filePath("settings.ini"), QSettings::IniFormat);
        st.setValue("shell/workspace", "mixer");  // damaged or future value
        st.sync();
    }
    MainWindow w(opts(d));
    QCOMPARE(w.studioShell()->workspace(), Workspace::Compose);
    QVERIFY(w.statusBar()->currentMessage().contains("not recognised"));
    // the song never stores the workspace
    QVERIFY(w.document()->comp().metadata.count("shell/workspace") == 0);
}

void TestWorkspaceSwitcher::editorsHostedInWorkspaces() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    w.document()->setComposition(song(), "seed");
    QWidget* edit = s->page(Workspace::Edit);
    QVERIFY(edit->isAncestorOf(s->layeredRoll()));
    QVERIFY(edit->isAncestorOf(w.pianoRoll()));  // classic single-track roll kept
    QVERIFY(edit->isAncestorOf(w.timeline()));
    QCOMPARE(s->editViews()->count(), 2);
    QVERIFY(s->page(Workspace::Arrange)->isAncestorOf(s->arrangeTimeline()));
    QVERIFY(s->rollEditor()->layers().active() == w.document()->comp().tracks[0].id);
    QVERIFY(s->layeredRoll()->scene() != nullptr);
    // a layered-roll edit goes through the document: one undo step, published to every page
    const auto before = canon(w.document()->comp());
    roll::NoteEdit e;
    e.kind = roll::EditKind::Delete;
    e.targets = {{w.document()->comp().tracks[0].notes[0].id, w.document()->comp().tracks[0].id}};
    e.scopeToken = s->rollEditor()->currentScope().token();
    s->layeredRoll()->submitEdit(e);
    QVERIFY(canon(w.document()->comp()) != before);
    QVERIFY(w.presentation()->model().allViewsCurrent());
    w.findChild<QAction*>("actionUndo")->trigger();
    QCOMPARE(canon(w.document()->comp()), before);
}

MG_QTEST_MAIN(test_workspace_switcher, TestWorkspaceSwitcher)
#include "test_workspace_switcher.moc"
