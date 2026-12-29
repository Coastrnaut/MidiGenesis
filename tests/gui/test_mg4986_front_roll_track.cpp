// MG-4986: in the Studio 2.0 shell, the track commands of the main window (Record arm, Regenerate selection, Mark hook,
// Generate into selected track (extension), Private parts, Merge) take the track of the roll in front: the layered roll's
// active track while the Layered roll tab is shown, the single-track roll's track while that tab is shown, and for any
// other tab the roll tab shown last (the layered roll at start). Each command reads the track once, when it starts.
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QListWidget>
#include <QStatusBar>
#include <QTabWidget>
#include <QTimer>
#include <QtTest>

#include "mg1564_window.h"
#include "mg_test_main.h"

#include "editors.h"
#include "panels.h"
#include "merge_dialog.h"
#include "midi_recorder.h"
#include "midigenesis/analysis/hook_recurrence.h"
#include "private_marks_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg1564;

namespace {
// Lead (track 1) and Bass (track 2), with notes in bars 1-2.
Composition twoTracks() {
    Composition c;
    c.timeMap.setTempo(0, 120);
    Track& lead = addTrack(c, "Lead", TrackRole::Lead);
    lead.program = 79;
    Track& bass = addTrack(c, "Bass", TrackRole::Bass);
    bass.program = 37;
    for (Track& t : c.tracks)
        for (int n = 0; n < 8; ++n) addNote(c, t, Tick(n) * 480, 400, (t.role == TrackRole::Bass ? 40 : 64) + (n % 4));
    return c;
}
// The studio of mg1564_window.h, whose extension folder also holds the sample extension (as tests/gui/test_studio.cpp).
struct Rig {
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    LayeredRollWidget* roll = nullptr;
    Rig() {
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        QDir().mkpath(o.extensionDir + "/sample_extension");
        (void)QFile::copy(QString(MG_SAMPLE_EXTENSION), o.extensionDir + "/sample_extension/sample_extension.exe");
        (void)QFile::copy(QString(MG_FIXTURE_DIR) + "/../../plugins/sample_extension/extension.json", o.extensionDir + "/sample_extension/extension.json");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        w = std::make_unique<MainWindow>(o);
        w->resize(1600, 1000);
        w->show();
        (void)QTest::qWaitForWindowActive(w.get());
        w->document()->loadSong(twoTracks(), QStringLiteral("fixture"));
        roll = w->studioShell()->layeredRoll();
    }
    bool attach() {
        // MG-4349: the song shown has unsaved changes, so the window asks first. The person discards them.
        w->document()->setOtherSongQuestion([] { return okStatus(); });
        if (!w->document()->attachWorkspace(dir.filePath("song")).ok()) return false;
        w->document()->loadSong(twoTracks(), QStringLiteral("fixture"));
        return true;
    }
    bool ready(int top) {
        if (!roll || !w->studioShell()->setLevel(shell::Level::Professional) || !w->studioShell()->switchTo(shell::Workspace::Edit)) return false;
        roll->setFocus();
        (void)top;
        return roll->isVisible();
    }
    StudioDocument& doc() const { return *w->document(); }
    const Composition& song() const { return doc().comp(); }
    bool choose(const char* name) const {
        auto* a = w->findChild<QAction*>(QString::fromLatin1(name));
        if (!a || !a->isEnabled()) return false;
        a->trigger();
        return true;
    }
    StudioShell* shell() const { return w->studioShell(); }
    StableId id(int i) const { return song().tracks[std::size_t(i)].id; }
    QString says() const { return w->statusBar()->currentMessage(); }
    QTabWidget* tabs() const { return shell()->editViews(); }
    int tabIndex(const QString& name) const {
        for (int i = 0; i < tabs()->count(); ++i)
            if (tabs()->tabText(i) == name) return i;
        return -1;
    }
    void showTab(const QString& name) const { tabs()->setCurrentIndex(tabIndex(name)); QCoreApplication::processEvents(); }
    // Bass active in the layered roll only, Lead in the single-track roll; bars 1-2 selected in the timeline.
    bool place() {
        if (!ready(72)) return false;
        w->pianoRoll()->setTrack(id(0));
        (void)shell()->rollEditor()->setActiveTrack(id(0));
        QTest::keyClick(roll, Qt::Key_Down, Qt::AltModifier);
        w->timeline()->setSelection(0, song().timeMap.barToTick(2));
        return shell()->rollEditor()->layers().active() == id(1) && w->pianoRoll()->track() == id(0);
    }
    StableId armed() {
        if (w->midiRecorder()->armed()) w->midiRecorder()->disarm();
        (void)choose("actionRecordArm");
        const StableId t = w->midiRecorder()->armedTrack();
        if (w->midiRecorder()->armed()) w->midiRecorder()->disarm();
        return t;
    }
    StableId regenerated() {
        w->discardSelectionProposal();
        if (!w->regenerateSelection(7).ok() || !w->hasSelectionProposal()) return 0;
        const StableId t = w->selectionProposalTrack();
        w->discardSelectionProposal();
        return t;
    }
    StableId hooked() {
        if (!w->markSelectionAsHook().ok()) return 0;
        const auto m = analysis::hookMarkOf(song());
        (void)w->removeHookMark();
        return m ? m->track : 0;
    }
    bool enableExtension() {
        if (!w->extensionHost().enabled("sample_extension")) {
            auto* dlg = w->extensionsDialog();
            for (int i = 0; i < 2; ++i)
                if (dlg->idAt(i) == "sample_extension") (void)dlg->enableRow(i);
        }
        return w->extensionHost().enabled("sample_extension");
    }
    StableId extension() {
        (void)enableExtension();
        w->discardSelectionProposal();
        if (!w->generateFromExtension("sample_extension").ok() || !w->hasSelectionProposal()) return 0;
        const StableId t = w->selectionProposalTrack();
        w->discardSelectionProposal();
        return t;
    }
    // Looks until the dialog is open, so a late dialog never waits for an answer; the timer ends with the function.
    StableId privatePreset() {
        StableId got = 0;
        QTimer look;
        QObject::connect(&look, &QTimer::timeout, &look, [&] {
            if (auto* d = qobject_cast<PrivateMarksDialog*>(QApplication::activeModalWidget())) {
                if (auto* item = d->tracksBox()->currentItem()) got = static_cast<StableId>(item->data(Qt::UserRole).toULongLong());
                d->reject();
            }
        });
        look.start(20);
        (void)choose("actionPrivateParts");
        return got;
    }
    StableId mergeTrack() {
        StableId got = 0;
        QTimer look;
        QObject::connect(&look, &QTimer::timeout, &look, [&] {
            if (auto* d = qobject_cast<MergeDialog*>(QApplication::activeModalWidget())) {
                got = d->activeTrack();  // the track "Active track only" merges
                d->reject();
            }
        });
        look.start(20);
        (void)choose("actionMergeFromBranch");
        return got;
    }
};
}  // namespace

class TestMg4986FrontRollTrack : public QObject {
    Q_OBJECT
private slots:
    void layeredTabUsesLayeredTrack() {
        Rig r;
        QVERIFY(r.attach());
        QVERIFY(r.place());
        r.showTab(QStringLiteral("Layered roll"));
        const StableId bass = r.id(1);
        QCOMPARE(r.armed(), bass);
        QCOMPARE(r.regenerated(), bass);
        QCOMPARE(r.hooked(), bass);
        QCOMPARE(r.extension(), bass);
        QCOMPARE(r.privatePreset(), bass);
        QCOMPARE(r.mergeTrack(), bass);
        QVERIFY(r.choose("actionRecordArm"));
        QCOMPARE(r.says(), QStringLiteral("Armed for recording: Bass"));
        r.w->midiRecorder()->disarm();
    }
    void singleTabUsesSingleTrack() {
        Rig r;
        QVERIFY(r.attach());
        QVERIFY(r.place());
        QVERIFY(r.tabIndex(QStringLiteral("Single-track roll")) >= 0);
        r.showTab(QStringLiteral("Single-track roll"));
        const StableId lead = r.id(0);
        QCOMPARE(r.armed(), lead);
        QCOMPARE(r.regenerated(), lead);
        QCOMPARE(r.hooked(), lead);
        QCOMPARE(r.extension(), lead);
        QCOMPARE(r.privatePreset(), lead);
        QCOMPARE(r.mergeTrack(), lead);
    }
    void otherTabUsesLastRollTab() {
        Rig r;
        QVERIFY(r.place());
        QCOMPARE(r.w->activeTrackInFront(), r.id(1));  // the layered roll at start
        r.showTab(QStringLiteral("Single-track roll"));
        QCOMPARE(r.w->activeTrackInFront(), r.id(0));
        const QString other = QStringLiteral("Another view");  // the studio has only the two roll tabs today
        r.tabs()->addTab(new QWidget, other);
        r.showTab(other);
        QCOMPARE(r.w->activeTrackInFront(), r.id(0));  // the roll tab shown last
        QCOMPARE(r.armed(), r.id(0));
        r.showTab(QStringLiteral("Layered roll"));
        QCOMPARE(r.w->activeTrackInFront(), r.id(1));
        r.showTab(other);
        QCOMPARE(r.w->activeTrackInFront(), r.id(1));
        QCOMPARE(r.armed(), r.id(1));
    }
    void noTrackInFront() {
        Composition empty;
        empty.timeMap.setTempo(0, 120);
        Studio s(empty);
        QVERIFY(s.w->studioShell());
        QCOMPARE(s.w->activeTrackInFront(), StableId{0});
        QVERIFY(!s.w->markSelectionAsHook().ok());
        QVERIFY(!s.w->regenerateSelection(1).ok());
    }
    // The song has tracks and bars are selected, but the layered roll in front has no active track. The single-track roll is on Bass, and
    // no command takes it. The dialog of Private parts starts at the top of its list, with nothing ticked.
    void noActiveTrackInFront() {
        Rig r;
        QVERIFY(r.attach());
        QVERIFY(r.place());
        QVERIFY(r.enableExtension());
        r.w->pianoRoll()->setTrack(r.id(1));
        r.showTab(QStringLiteral("Layered roll"));
        QVERIFY(r.shell()->rollEditor()->setActiveTrack(StableId{0}).ok());
        QCOMPARE(r.w->activeTrackInFront(), StableId{0});
        const std::string before = toJson(r.song()).dump();
        QVERIFY(r.choose("actionRecordArm"));
        QVERIFY(!r.w->midiRecorder()->armed());
        QCOMPARE(r.says(), QStringLiteral("There is no track to arm."));
        QVERIFY(r.choose("actionRegenerate"));
        QCOMPARE(r.says(), QStringLiteral("select a track first"));
        QVERIFY(r.choose("actionMarkHook"));
        QCOMPARE(r.says(), QStringLiteral("The hook mark is unchanged: select a track first"));
        const Status ext = r.w->generateFromExtension("sample_extension");
        QVERIFY(!ext.ok());
        QCOMPARE(QString::fromStdString(ext.error().message), QStringLiteral("select a track first"));
        QVERIFY(!r.w->hasSelectionProposal());
        QCOMPARE(r.privatePreset(), r.id(0));
        QCOMPARE(r.mergeTrack(), StableId{0});
        QCOMPARE(r.w->activeTrackInFront(), StableId{0});  // still none, so all six were asked without one
        QCOMPARE(toJson(r.song()).dump(), before);
    }
    void armKeepsTrackAfterSwitch() {
        Rig r;
        QVERIFY(r.place());
        r.showTab(QStringLiteral("Layered roll"));
        QVERIFY(r.choose("actionRecordArm"));
        QCOMPARE(r.w->midiRecorder()->armedTrack(), r.id(1));
        r.showTab(QStringLiteral("Single-track roll"));
        QCOMPARE(r.w->midiRecorder()->armedTrack(), r.id(1));  // read once, when it started
        r.w->midiRecorder()->disarm();
    }
    void lockedLayeredTrackRefused() {
        Composition c = twoTracks();
        c.tracks[1].locked = true;
        Studio s(c);
        QVERIFY(s.ready(72));
        (void)s.w->studioShell()->rollEditor()->setActiveTrack(c.tracks[1].id);
        s.w->pianoRoll()->setTrack(c.tracks[0].id);
        QCOMPARE(s.w->activeTrackInFront(), c.tracks[1].id);
        QVERIFY(s.choose("actionRecordArm"));
        QVERIFY2(!s.w->midiRecorder()->armed(), "a locked track is never armed");
        QCOMPARE(s.w->statusBar()->currentMessage(), QStringLiteral("The track is locked: unlock it to record into it."));
    }
};

MG_QTEST_MAIN(test_mg4986_front_roll_track, TestMg4986FrontRollTrack)
#include "test_mg4986_front_roll_track.moc"
