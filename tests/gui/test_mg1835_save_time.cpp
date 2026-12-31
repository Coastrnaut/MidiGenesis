// MG-1835: the save status of an open song holds when the last save was confirmed, on the studio's own clock. The song makes a
// new autosave in three places (song opened, new options, switch of branch); after each of them a stored edit has a new time.
// Offscreen, a song in a temporary folder, nothing sent.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition song(int pitch) {
    Composition c;
    c.title = "Time";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    Note n;
    n.id = c.allocateId();
    n.duration = 480;
    n.pitch = pitch;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestMg1835SaveTime : public QObject {
    Q_OBJECT
    // Stores one edit and returns its confirmed time (-1: none).
    static std::int64_t edit(StudioDocument& doc, int pitch) {
        QTest::qWait(20);  // the clock moves on, so a new time differs from the one before
        doc.setComposition(song(pitch), "edit");
        const ws::SaveBadge b = doc.saveBadge();
        return b.state == ws::BadgeState::Saved && b.confirmedAtMs && b.confirmDelayMs.value_or(-1) >= 0 ? *b.confirmedAtMs : -1;
    }
private slots:
    void everyAutosaveOfTheSongHasTheClock() {
        QTemporaryDir d;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(d.filePath("time.mgworkspace")).ok());
        const std::int64_t opened = edit(doc, 60);
        QVERIFY(opened >= 0);
        QVERIFY(doc.setAutosaveOptions(ws::AutosaveOptions{0, 0}).ok());
        const std::int64_t options = edit(doc, 61);
        QVERIFY2(options > opened, "after new autosave options");
        QVERIFY(doc.workspaceService()->createBranch("alt", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
        QVERIFY(doc.switchBranch("alt"));
        QVERIFY2(edit(doc, 62) > options, "after a switch of branch");
        QVERIFY(doc.shutdown().ok());
    }
};

MG_QTEST_MAIN(test_mg1835_save_time, TestMg1835SaveTime)
#include "test_mg1835_save_time.moc"
