// MG-4126: in the studio window the roll's active track stays the person's after every edit, Undo and Redo. The Track
// manager hands over colours and visibility; the active track is no longer replaced by the first one. Offscreen, no network.
// Cases:
//   drawTwiceOnSecondTrack       second track active, Draw tool, two clicks: both notes in the second track (AC-2)
//   editUndoRedoKeepThirdClassic third track active: a note edit, Undo and Redo keep it (layers, draw track, scope) (AC-1)
//   editUndoRedoKeepThirdFolder  the same in a song folder (AC-1)
//   colourStillReachesRoll       a colour set in the Track manager reaches the roll; the active track is kept (AC-3)
//   deletedOrHiddenGivesAnother  a deleted or a hidden active track gives another active track (AC-4)
//   plantedFirstTrack            planted fault: today's hand-over (a model whose active track is the first) is caught
#include "mg_test_main.h"
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "document.h"
#include "editors.h"
#include "mainwindow.h"
#include "midigenesis/pianoroll/gesture.h"
#include "midigenesis/pianoroll/layers.h"
#include "midigenesis/shell/view_session.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"
#include "track_manager_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {

struct Rig {
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    LayeredRollWidget* roll = nullptr;
    StableId lead = 0, bass = 0, pad = 0;

    explicit Rig(bool folder) {
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        w = std::make_unique<MainWindow>(o);
        w->resize(1600, 1000);
        w->show();
        (void)QTest::qWaitForWindowActive(w.get());
        Composition c;
        c.title = "Active track";
        const auto track = [&c](const char* name, TrackRole role, int channel) {
            Track t;
            t.id = c.allocateId();
            t.name = name;
            t.role = role;
            t.channel = channel;
            c.tracks.push_back(t);
        };
        track("Lead", TrackRole::Lead, 0);
        track("Bass", TrackRole::Bass, 1);
        track("Pad", TrackRole::Pad, 2);
        for (auto& t : c.tracks) {
            Note x;
            x.id = c.allocateId();
            x.start = 0;
            x.duration = 240;
            x.pitch = 60;
            x.velocity = 90;
            t.notes.push_back(x);
        }
        if (folder) {
            if (!w->document()->attachWorkspace(dir.filePath("song"), QStringLiteral("Active track")).ok()) return;
            w->document()->setComposition(c, QStringLiteral("fixture"));
        } else {
            w->document()->loadSong(c, QStringLiteral("fixture"));
        }
        for (const auto& t : w->document()->comp().tracks) {
            if (t.name == "Lead") lead = t.id;
            if (t.name == "Bass") bass = t.id;
            if (t.name == "Pad") pad = t.id;
        }
        roll = w->studioShell()->layeredRoll();
    }
    bool ready() {
        if (!roll || !lead || !bass || !pad || !w->studioShell()->setLevel(shell::Level::Professional) ||
            !w->studioShell()->switchTo(shell::Workspace::Edit))
            return false;
        roll::Viewport v = roll->viewport();
        v.zoom = roll::Zoom{1, 8};  // 8 ticks a pixel
        v.rowHeight = 10;
        v.scrollX = 0;
        v.scrollY = 0;
        v.scrollY = v.yOfPitch(74);
        roll->setViewport(v);
        roll->setFocus();
        return roll->isVisible() && roll->width() > 400 && roll->height() > 200;
    }
    LayeredRollEditor* editor() const { return w->studioShell()->rollEditor(); }
    void activate(StableId id) {
        emit w->trackPanel()->trackActivated(id);
        QApplication::processEvents();
    }
    QPoint at(Tick t, int pitch) const { return QPoint(int(roll->viewport().xOfTick(t)), int(roll->viewport().yOfPitch(pitch)) + 5); }
    void draw(Tick t, int pitch) {
        roll->setTool(roll::RollTool::Draw);
        QTest::mouseClick(roll, Qt::LeftButton, {}, at(t, pitch));
        QApplication::processEvents();
    }
    std::size_t notes(StableId track) const {
        for (const auto& t : w->document()->comp().tracks)
            if (t.id == track) return t.notes.size();
        return 0;
    }
    // The active track as the layer model, the draw track and the edit scope see it.
    bool kept(StableId want, QString* why) const {
        const StableId a = editor()->layers().active();
        const roll::EditScope s = editor()->currentScope();
        *why = QString("active %1, scope %2, want %3").arg(a).arg(QString::fromStdString(s.token())).arg(want);
        return a == want && s.contains(want);
    }
};

}  // namespace

class TestActiveTrackKeptAfterEdit : public QObject {
    Q_OBJECT
private slots:
    void drawTwiceOnSecondTrack() {
        Rig r(false);
        QVERIFY(r.ready());
        r.activate(r.bass);
        QCOMPARE(r.editor()->layers().active(), r.bass);
        const std::size_t lead = r.notes(r.lead), bass = r.notes(r.bass);
        r.draw(3840, 66);
        r.draw(5760, 64);
        QCOMPARE(r.notes(r.bass), bass + 2);  // the second note did not go into the first track
        QCOMPARE(r.notes(r.lead), lead);
        QString why;
        QVERIFY2(r.kept(r.bass, &why), qPrintable(why));
    }
    void editUndoRedoKeepThirdClassic() { editUndoRedo(false); }
    void editUndoRedoKeepThirdFolder() { editUndoRedo(true); }
    void colourStillReachesRoll() {
        Rig r(false);
        QVERIFY(r.ready());
        r.activate(r.pad);
        auto* list = r.w->findChild<QListWidget*>(QStringLiteral("trackManagerList"));
        auto* colour = r.w->findChild<QLineEdit*>(QStringLiteral("trackManagerColor"));
        auto* set = r.w->findChild<QPushButton*>(QStringLiteral("trackManagerSetColor"));
        QVERIFY(list && colour && set);
        list->setCurrentRow(0);  // Lead
        colour->setText(QStringLiteral("#1565C0"));
        set->click();
        QApplication::processEvents();
        const roll::TrackLayer* l = r.editor()->layers().find(r.lead);
        QVERIFY(l);
        QVERIFY2(l->color && *l->color == "#1565C0",
                 qPrintable(r.w->findChild<QLabel*>(QStringLiteral("trackManagerStatus")) ? r.w->findChild<QLabel*>(QStringLiteral("trackManagerStatus"))->text() : QString()));
        QString why;
        QVERIFY2(r.kept(r.pad, &why), qPrintable(why));
    }
    void deletedOrHiddenGivesAnother() {
        Rig r(false);
        QVERIFY(r.ready());
        // Hidden: a restored view hides the active track; another visible track becomes active and an edit keeps it.
        r.activate(r.pad);
        shell::ViewSession v = r.w->studioShell()->captureViewSession();
        v.hiddenTracks = {r.pad};
        r.w->studioShell()->applyViewSession(v);
        QApplication::processEvents();
        const StableId afterHide = r.editor()->layers().active();
        QVERIFY(afterHide != 0 && afterHide != r.pad);
        r.draw(3840, 66);
        QCOMPARE(r.editor()->layers().active(), afterHide);
        // Deleted: the active track is removed in the Track manager; another one becomes active.
        v.hiddenTracks.clear();
        r.w->studioShell()->applyViewSession(v);
        r.activate(r.bass);
        auto* panel = r.w->findChild<TrackManagerPanel*>();
        auto* list = r.w->findChild<QListWidget*>(QStringLiteral("trackManagerList"));
        auto* remove = r.w->findChild<QPushButton*>(QStringLiteral("trackManagerRemove"));
        QVERIFY(panel && list && remove);
        panel->setConfirmer([](const QString&) { return true; });
        list->setCurrentRow(1);  // Bass
        remove->click();
        QApplication::processEvents();
        QCOMPARE(r.notes(r.bass), std::size_t(0));
        bool gone = true;
        for (const auto& t : r.w->document()->comp().tracks) gone &= t.id != r.bass;
        QVERIFY(gone);
        const StableId afterDelete = r.editor()->layers().active();
        QVERIFY2(afterDelete != 0 && afterDelete != r.bass, qPrintable(QString::number(afterDelete)));
    }
    void plantedFirstTrack() {
        Rig r(false);
        QVERIFY(r.ready());
        r.activate(r.pad);
        QString why;
        QVERIFY2(r.kept(r.pad, &why), qPrintable(why));
        // Planted fault: today's hand-over, a layer model whose active track is the first one, given to the roll.
        roll::TrackLayerModel first = r.editor()->layers();
        QVERIFY(first.setActive(r.lead).ok());
        r.editor()->setLayers(first);
        QVERIFY2(!r.kept(r.pad, &why), "planted fault (the first track handed over as active) not caught");
        qInfo("planted fault (the active track replaced by the first when the layers are handed over): caught (%s)", qPrintable(why));
    }

private:
    void editUndoRedo(bool folder) {
        Rig r(folder);
        QVERIFY(r.ready());
        QCOMPARE(r.w->document()->attached(), folder);
        r.activate(r.pad);
        QString why;
        QVERIFY2(r.kept(r.pad, &why), qPrintable(why));
        const std::size_t pad = r.notes(r.pad);
        r.draw(3840, 66);  // a note edit
        QCOMPARE(r.notes(r.pad), pad + 1);
        QVERIFY2(r.kept(r.pad, &why), qPrintable("after the edit: " + why));
        QVERIFY(r.w->document()->canUndo());
        r.w->document()->undo();
        QApplication::processEvents();
        QCOMPARE(r.notes(r.pad), pad);
        QVERIFY2(r.kept(r.pad, &why), qPrintable("after Undo: " + why));
        r.w->document()->redo();
        QApplication::processEvents();
        QCOMPARE(r.notes(r.pad), pad + 1);
        QVERIFY2(r.kept(r.pad, &why), qPrintable("after Redo: " + why));
        // The next note drawn goes into the third track too.
        r.draw(5760, 64);
        QCOMPARE(r.notes(r.pad), pad + 2);
    }
};

MG_QTEST_MAIN(test_active_track_kept_after_edit, TestActiveTrackKeptAfterEdit)
#include "test_active_track_kept_after_edit.moc"
