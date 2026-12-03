// Found by the MG-552 task success harness: in a song workspace the document shows a pending edit until the autosave
// stores it; storing it makes the document show the stored score (a different object) without a content change, so no
// changed() signal. The layered roll kept pointers into the pending song (time map for the grid, the song for copy and
// paste) and painted from freed memory after the store (the Edit workspace crashed in TimeMap::ticksPerBar). The editor
// must rebind the view whenever the shown song object changes, also on a save-state change.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/generators/song.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"

using namespace mg;

class TestRollCommitRebind : public QObject {
    Q_OBJECT
private slots:
    void viewFollowsTheStoredSong() {
        QTemporaryDir dir;
        gui::StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.filePath(QStringLiteral("song"))));
        gui::LayeredRollWidget view;
        view.resize(800, 400);
        gui::LayeredRollEditor editor(&doc, &view);
        gen::ComposeRequest r;
        r.preset = "synthwave";
        r.form = "intro:4,verse:8";
        r.seed = 5;
        auto song = gen::composeSong(r);
        QVERIFY(song.ok());
        QVERIFY(doc.setAutosaveOptions(ws::AutosaveOptions{500, 2000}).ok());  // the studio's debounce (MainWindow::Options::autosaveDebounceMs)
        doc.setComposition(song.value(), QStringLiteral("song"));
        QVERIFY(doc.hasPendingEdits());
        QCOMPARE(view.timeMap(), &doc.comp().timeMap);  // bound to the pending song
        QVERIFY(doc.flushAutosave());
        QVERIFY(!doc.hasPendingEdits());
        QCOMPARE(view.timeMap(), &doc.comp().timeMap);  // rebound to the stored song
        QVERIFY(!view.grab().isNull());                 // paints from live data
    }
};

MG_QTEST_MAIN(test_roll_commit_rebind, TestRollCommitRebind)
#include "test_roll_commit_rebind.moc"
