// MG-4079, the person's way: an offscreen Studio 2.0 window over a real song folder. The person clicks in the timeline, chooses
// notes in the roll and starts AI Regenerate from the toolbar. The connected model is a function in this file; nothing is sent.
//   barsAfterANote        note in bar 20, then bars 4-6: window, request, inspector and timeline name bars 4-6
//   noteAfterBars         bars 4-6, then the note, which is made louder: the note stays the target, the roll keeps it selected
//   openWindowKeepsItsBars  something else is selected while the window is open: the request is for the bars in the window
//   sectionBringsItsTracks  Bass lane, then a click on a section with Bass, Keys and an empty Lead: Bass and Keys
//   lockedChoiceStops     the bars' only playing track is locked: no window, no request, and the lock is named
//   clicksInTheRoll       real clicks in the roll: a click on a selected note counts, moving it doesn't
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QContextMenuEvent>
#include <QComboBox>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "../core_standalone/session_mode_fixture.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "context_inspector.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/timeline/lanes.h"
#include "midigenesis/timeline/selection.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"
#include "timeline_view.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;
using mgtest::kModeBar;
using tl::SelectionPart;
namespace mtf = mg::roll::mtfx;

namespace {

class EmptyStore : public qt::CredentialStore {  // no key, so no connection
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "memory (test)"; }
};

// Bass in bars 1-20, Keys in bars 5-12 (the verse), Lead empty.
Composition song() {
    Composition c = mgtest::modeSong();
    Track keys;
    keys.id = c.allocateId();
    keys.name = "Keys";
    keys.role = TrackRole::Piano;
    for (int bar = 4; bar < 12; ++bar) {
        Note n;
        n.id = c.allocateId();
        n.start = bar * kModeBar;
        n.duration = kModeBar / 2;
        n.pitch = 64;
        keys.notes.push_back(n);
    }
    c.tracks.push_back(keys);
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    c.tracks.push_back(lead);
    return c;
}

struct Studio {
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    ContextAiActions* acts = nullptr;
    ArrangementTimelineView* view = nullptr;
    std::vector<std::string> asked;  // the text of each request

    Studio() {
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = dir.filePath("range.mgworkspace");
        o.credentialStore = std::make_shared<EmptyStore>();
        w = std::make_unique<MainWindow>(o);
        w->resize(1500, 1000);
        w->show();
        w->document()->setComposition(song(), QStringLiteral("seed"));
        QString why;
        if (!w->document()->flushAutosave(&why)) qWarning() << why;
        (void)w->studioShell()->switchTo(shell::Workspace::Arrange);
        QCoreApplication::processEvents();
        view = w->studioShell()->arrangeTimeline();
        acts = w->findChild<ContextAiActions*>("contextAiActions");
    }
    tl::SharedSelection& selection() const { return w->studioShell()->selection(); }
    LayeredRollWidget* roll() const { return w->studioShell()->layeredRoll(); }
    std::vector<StableId> shown() const { return roll()->gesture().selectedIds(); }
    const Composition& comp() const { return w->document()->comp(); }
    StableId note(int track, int bar) const {  // 1-based bar
        for (const Note& n : comp().tracks[std::size_t(track)].notes)
            if (n.start == (bar - 1) * kModeBar) return n.id;
        return 0;
    }
    int lane(int track) const {
        const auto& lanes = view->timeline()->lanes();
        for (std::size_t i = 0; i < lanes.size(); ++i)
            if (lanes[i].trackId == comp().tracks[std::size_t(track)].id) return int(i);
        return -1;
    }
    int x(Tick at) const { return int(view->layout().headerWidth + view->layout().canvasViewport(view->viewport()).xOfTick(at) + 3); }
    // A click on bar `from` and Shift+click on bar `to` in the lane of `track`.
    void clickBars(int track, int from, int to) const {
        const int y = tl::laneTop(view->layout(), lane(track)) + 5;
        QTest::mouseClick(view, Qt::LeftButton, Qt::NoModifier, QPoint(x((from - 1) * kModeBar), y));
        QTest::mouseClick(view, Qt::LeftButton, Qt::ShiftModifier, QPoint(x((to - 1) * kModeBar), y));
    }
    void clickSection(std::size_t i) const {
        QTest::mouseClick(view, Qt::LeftButton, Qt::NoModifier, QPoint(x(view->markers()[i].begin), view->layout().markerRowY() + 5));
    }
    void connectStandIn() {
        acts->setProviderSeam([this](const ContextProviderCall& call) -> Result<ContextProviderReply> {
            asked.push_back(call.payload);
            NotePatch p;
            p.add = {NoteAdd{"Bass", 43, 4 * kModeBar + kModeBar / 2 + 240, 240, 90}};  // in bar 5
            ContextProviderReply r;
            r.roleResults = {roleResultDocument("stand-in", {}, p)};
            return r;
        }, QStringLiteral("pp_0011223344556677"), QStringLiteral("stand-in-model"), true);
    }
    // AI Regenerate in the toolbar, with the stand-in as the connected model.
    ContextActionDialog* regenerate() {
        connectStandIn();
        acts->toolbarAction(ContextActionKind::Regenerate)->trigger();
        ContextActionDialog* dlg = acts->lastDialog();
        if (!dlg || !dlg->isVisible()) return nullptr;
        dlg->routeBox()->setCurrentIndex(1);  // Connected model
        dlg->findChild<QPlainTextEdit*>("contextActionWords")->setPlainText(QStringLiteral("a busier bass"));
        return dlg;
    }
    std::pair<int, int> barsOf(const std::string& payload) const {
        const Json scope = Json::parse(payload).value()["region"]["scope"];
        return {int(scope["fromBar"].asInt()), int(scope["toBar"].asInt())};
    }
};

}  // namespace

class TestMg4079ActionRange : public QObject {
    Q_OBJECT
private slots:
    void barsAfterANote() {
        Studio s;
        QVERIFY(s.view && s.acts);
        const StableId x = s.note(0, 20);
        s.roll()->adoptSelection({x});  // as a click on the note does
        QCOMPARE(s.selection().newest(), SelectionPart::Notes);
        s.clickBars(0, 4, 6);
        QCOMPARE(s.selection().newest(), SelectionPart::Range);
        QCOMPARE(s.selection().notes(), std::vector<StableId>{x});
        QCOMPARE(s.shown().size(), std::size_t(3));  // the roll shows the notes of bars 4-6

        ContextActionDialog* dlg = s.regenerate();
        QVERIFY2(dlg, qPrintable(s.acts->statusText()));
        QVERIFY2(dlg->previewText().contains(QStringLiteral("Range: bars 4-6 in 4/4")), qPrintable(dlg->previewText()));
        QVERIFY2(!dlg->previewText().contains(QStringLiteral("bar 20")), qPrintable(dlg->previewText()));
        QVERIFY(dlg->findChild<QLabel*>("contextActionTarget")->text().contains(QStringLiteral("bars 4-6")));
        auto* inspector = w(s)->findChild<ContextInspectorPanel*>("contextInspector");
        QVERIFY(inspector);
        QCOMPARE(inspector->titleLabel()->text(), QStringLiteral("Bars 4-6"));
        QVERIFY(s.view->statusText().contains(QStringLiteral("selected: Bars 4-6")));
        QVERIFY(!s.view->statusText().contains(QStringLiteral("not in use")));

        QVERIFY2(dlg->createButton()->isEnabled(), qPrintable(dlg->statusText()));
        dlg->createButton()->click();
        QCOMPARE(s.asked.size(), std::size_t(1));
        QCOMPARE(s.barsOf(s.asked[0]), std::make_pair(4, 6));

        // The menu offers the bars first; the entries of the hidden note say where it is.
        QContextMenuEvent key(QContextMenuEvent::Keyboard, QPoint(5, 5), s.view->mapToGlobal(QPoint(5, 5)));
        QApplication::sendEvent(s.view, &key);
        QMenu* menu = s.acts->lastMenu();
        QVERIFY(menu && !menu->actions().isEmpty());
        QCOMPARE(menu->actions().first()->text(), QStringLiteral("Regenerate section..."));
        auto* older = menu->findChild<QAction*>("aiActionRegenerateSelection");
        QVERIFY(older);
        QCOMPARE(older->text(), QStringLiteral("Regenerate selection in bar 20..."));
        menu->close();
    }

    void noteAfterBars() {
        Studio s;
        const StableId x = s.note(0, 20);
        s.roll()->adoptSelection({x});
        s.clickBars(0, 4, 6);
        s.roll()->adoptSelection({x});  // the same note again
        QCOMPARE(s.selection().newest(), SelectionPart::Notes);
        QVERIFY2(s.view->statusText().contains(QStringLiteral("these bars are not in use, because notes were chosen later")), qPrintable(s.view->statusText()));

        // Louder: the timeline sets its bars again by itself. That is no choice.
        QVERIFY(s.w->document()->apply(QStringLiteral("louder"), [x](Composition& c) {
            for (Note& n : c.tracks[0].notes)
                if (n.id == x) n.velocity = 111;
            return okStatus();
        }));
        QCOMPARE(s.selection().newest(), SelectionPart::Notes);
        QCOMPARE(s.shown(), std::vector<StableId>{x});
        auto* inspector = w(s)->findChild<ContextInspectorPanel*>("contextInspector");
        QCOMPARE(inspector->titleLabel()->text(), QStringLiteral("1 note in 1 track"));
        ContextActionDialog* dlg = s.regenerate();
        QVERIFY2(dlg, qPrintable(s.acts->statusText()));
        QVERIFY2(dlg->previewText().contains(QStringLiteral("Range: bar 20 in 4/4")), qPrintable(dlg->previewText()));
        dlg->close();

        // The same bars once more, and Escape in the timeline: the note is the target again, and the roll shows it.
        s.clickBars(0, 4, 6);
        QCOMPARE(s.selection().newest(), SelectionPart::Range);
        QTest::keyClick(s.view, Qt::Key_Escape);
        QCOMPARE(s.selection().newest(), SelectionPart::Notes);
        QCOMPARE(s.shown(), std::vector<StableId>{x});
    }

    void openWindowKeepsItsBars() {
        Studio s;
        s.clickBars(0, 4, 6);
        ContextActionDialog* dlg = s.regenerate();
        QVERIFY2(dlg, qPrintable(s.acts->statusText()));
        s.roll()->adoptSelection({s.note(0, 20)});
        s.clickBars(0, 10, 11);
        QVERIFY(dlg->findChild<QLabel*>("contextActionTarget")->text().contains(QStringLiteral("bars 4-6")));
        dlg->createButton()->click();
        QCOMPARE(s.asked.size(), std::size_t(1));
        QCOMPARE(s.barsOf(s.asked[0]), std::make_pair(4, 6));
    }

    void sectionBringsItsTracks() {
        Studio s;
        QTest::mouseClick(s.view, Qt::LeftButton, Qt::NoModifier, QPoint(20, tl::laneTop(s.view->layout(), s.lane(0)) + 5));
        QCOMPARE(s.selection().tracks(), std::vector<StableId>{s.comp().tracks[0].id});
        s.clickSection(1);  // the verse, bars 5-12
        ContextActionDialog* dlg = s.regenerate();
        QVERIFY2(dlg, qPrintable(s.acts->statusText()));
        const QString target = dlg->findChild<QLabel*>("contextActionTarget")->text();
        QVERIFY2(target.contains(QStringLiteral("Bass and Keys, bars 5-12")), qPrintable(target));
        dlg->createButton()->click();
        QCOMPARE(s.asked.size(), std::size_t(1));
        const Json tracks = Json::parse(s.asked[0]).value()["region"]["scope"]["tracks"];
        QCOMPARE(tracks.size(), std::size_t(2));
    }

    void lockedChoiceStops() {
        Studio s;
        QVERIFY(s.w->document()->apply(QStringLiteral("lock"), [](Composition& c) {
            c.tracks[1].locked = true;
            return okStatus();
        }));
        s.roll()->adoptSelection({s.note(0, 20)});
        s.clickBars(1, 5, 6);  // Keys only
        QVERIFY(!s.regenerate());
        QVERIFY2(s.acts->statusText().contains(QStringLiteral("locked (Keys)")), qPrintable(s.acts->statusText()));
        QVERIFY(s.asked.empty());
    }

    void clicksInTheRoll() {
        Composition c;
        mtf::fxTrack(c, "A").notes = {mtf::fxNote(c, 0, 240, 60), mtf::fxNote(c, 960, 240, 64)};
        const StableId a0 = c.tracks[0].notes[0].id, a2 = c.tracks[0].notes[1].id;
        StudioDocument doc;
        doc.setComposition(c, QStringLiteral("fixture"));
        LayeredRollWidget roll;
        roll.resize(320, 120);
        LayeredRollEditor editor(&doc, &roll);
        (void)editor.setActiveTrack(c.tracks[0].id);
        roll.setViewport(mtf::multiTrackView());  // 8 ticks a pixel, 8 pixels a pitch, pitch 72 at the top
        tl::SharedSelection shared;
        editor.setSharedSelection(&shared);
        const auto selected = [&] { return roll.gesture().selectedIds(); };
        const QPoint onA0(15, 100), onA2(135, 68);
        tl::RangeScope range;
        range.begin = 960;
        range.end = 1920;
        range.notes = {a2};
        range.fingerprint = "bars";
        QVERIFY(shared.setRange(range));
        QCOMPARE(selected(), std::vector<StableId>{a2});

        // A click on the note that is shown as selected already.
        QTest::mouseClick(&roll, Qt::LeftButton, {}, onA2);
        QCOMPARE(shared.newest(), SelectionPart::Notes);
        QCOMPARE(shared.notes(), std::vector<StableId>{a2});

        // The bars again, then the note is moved: an edit, not a choice.
        QVERIFY(shared.setRange(range));
        QCOMPARE(shared.newest(), SelectionPart::Range);
        QTest::mousePress(&roll, Qt::LeftButton, {}, onA2);
        const QPoint to = onA2 + QPoint(0, 16);
        QMouseEvent move(QEvent::MouseMove, QPointF(to), roll.mapToGlobal(QPointF(to)), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&roll, &move);
        QTest::mouseRelease(&roll, Qt::LeftButton, {}, to);
        QCOMPARE(doc.comp().tracks[0].notes[1].pitch, 62);
        QCOMPARE(shared.newest(), SelectionPart::Range);

        // Another note, then the bars are derived again with more notes: what the roll shows stays.
        QTest::mouseClick(&roll, Qt::LeftButton, {}, onA0);
        QCOMPARE(shared.newest(), SelectionPart::Notes);
        range.notes = {a0, a2};
        range.fingerprint = "after an edit";
        QVERIFY(shared.setRange(range, tl::SelectionCause::Derived));
        QCOMPARE(selected(), std::vector<StableId>{a0});

        // Escape in the roll: the bars are the target.
        QTest::keyClick(&roll, Qt::Key_Escape);
        QVERIFY(shared.notes().empty());
        QCOMPARE(shared.newest(), SelectionPart::Range);
        editor.setSharedSelection(nullptr);
    }

private:
    static MainWindow* w(const Studio& s) { return s.w.get(); }
};

MG_QTEST_MAIN(test_mg4079_action_range, TestMg4079ActionRange)
#include "test_mg4079_action_range.moc"
