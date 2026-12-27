// MG-1564 (backlog.cap_0197.ac04_keyboard_reaches_dense_notes): Ctrl+Right visits every note of a dense chord passage once,
// the locked chord too. There the roll says "(locked, read only)", nothing is selected, and no edit key or menu changes the
// song. Studio window, offscreen.
#include "mg_test_main.h"
#include "mg1564_window.h"

#include <set>

using namespace mg;

namespace {

Composition denseChords() {
    Composition c;
    c.title = "Dense";
    Track& t = mg1564::addTrack(c, "Keys", TrackRole::Piano);
    for (int bar = 0; bar < 4; ++bar)
        for (const int step : {12, 0, 7, 4, 10})
            mg1564::addNote(c, t, bar * 1920 + (bar == 3 ? 1680 : 0), 240, 60 + bar + step).locked = bar == 1;
    return c;
}

}  // namespace

class TestMg1564DenseKeyboard : public QObject {
    Q_OBJECT
private slots:
    void everyNoteOnceLockedOnesToRead();
};

void TestMg1564DenseKeyboard::everyNoteOnceLockedOnesToRead() {
    mg1564::Studio r(denseChords());
    QVERIFY(r.ready(80));
    const std::string song = r.json();
    const QString revision = r.doc().displayToken();
    QSignalSpy changed(&r.doc(), &gui::StudioDocument::changed);
    QSignalSpy refused(r.roll, &gui::LayeredRollWidget::editRefused);
    const auto noteAt = [&](StableId id) -> const Note& {
        for (const Note& n : r.song().tracks[0].notes)
            if (n.id == id) return n;
        static const Note none;
        return none;
    };
    std::vector<StableId> visited;
    int locked = 0;
    for (int i = 0; i < 25; ++i) {
        QTest::keyClick(r.roll, Qt::Key_Right, Qt::ControlModifier);
        const StableId at = r.roll->gesture().cursor();
        if (!visited.empty() && visited.back() == at) break;
        visited.push_back(at);
        if (!noteAt(at).locked) {
            QCOMPARE(r.selected(), std::vector<StableId>{at});
            QVERIFY(!r.roll->statusText().contains(QStringLiteral("read only")));
            continue;
        }
        ++locked;
        QVERIFY2(r.roll->statusText().endsWith(QStringLiteral("(locked, read only)")), qPrintable(r.roll->statusText()));
        QVERIFY(r.roll->accessibleDescription().contains(QStringLiteral("(locked, read only)")));
        QVERIFY(r.selected().empty());
        refused.clear();
        const std::vector<std::pair<Qt::Key, Qt::KeyboardModifiers>> edits = {
            {Qt::Key_Delete, {}}, {Qt::Key_Up, {}}, {Qt::Key_Right, {}}, {Qt::Key_Plus, {}}, {Qt::Key_F10, Qt::ShiftModifier}};
        for (std::size_t k = 0; k < edits.size(); ++k) {
            QTest::keyClick(r.roll, edits[k].first, edits[k].second);
            QCOMPARE(refused.count(), int(k) + 1);
            QCOMPARE(refused.last().at(0).toString(),
                     edits[k].first == Qt::Key_F10 ? QStringLiteral("pianoroll.note_locked") : QStringLiteral("pianoroll.empty_selection"));
        }
        QCOMPARE(r.roll->gesture().cursor(), at);  // the walk goes on from here
    }
    QCOMPARE(int(visited.size()), 20);  // planted fault "locked skipped" fails here: 15
    QCOMPARE(int(std::set<StableId>(visited.begin(), visited.end()).size()), 20);
    QCOMPARE(locked, 5);
    for (std::size_t i = 1; i < visited.size(); ++i) {
        const Note &a = noteAt(visited[i - 1]), &b = noteAt(visited[i]);
        QVERIFY(a.start < b.start || (a.start == b.start && a.pitch < b.pitch));
    }
    QCOMPARE(changed.count(), 0);
    QCOMPARE(r.doc().displayToken(), revision);
    QCOMPARE(r.json(), song);
}

MG_QTEST_MAIN(test_mg1564_dense_keyboard, TestMg1564DenseKeyboard)
#include "test_mg1564_dense_keyboard.moc"
