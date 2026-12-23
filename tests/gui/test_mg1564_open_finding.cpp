// MG-1564 (backlog.cap_0197.ac05_open_finding_in_roll): More, List voice-leading findings, lists the parallel fifth of bar 30;
// Enter on it makes the finding's track active, shows the bar and selects the notes that can be edited; the other one is
// named by its track. Studio window, offscreen.
#include "mg_test_main.h"
#include "mg1564_window.h"

#include <QListWidget>

using namespace mg;

namespace {

constexpr Tick kBar = 1920;
constexpr int kFindingBar = 30;  // as the person counts

// Soprano and Bass hold a third for 40 bars; at beat 2 of bar 30 both have gone up a tone in fifths. A third part alone.
Composition song() {
    Composition c;
    c.title = "Fifths";
    mg1564::addTrack(c, "Soprano", TrackRole::Lead);
    mg1564::addTrack(c, "Bass", TrackRole::Bass);
    mg1564::addTrack(c, "Work", TrackRole::Pad);
    for (int bar = 0; bar < 40; ++bar) {
        const bool here = bar + 1 == kFindingBar;
        for (int beat = 0; beat < 4; ++beat) {
            const int up = here && beat == 1 ? 2 : 0;
            const int apart = here && beat < 2 ? 7 : 4;
            mg1564::addNote(c, c.tracks[0], bar * kBar + beat * 480, 480, 60 + apart + up);
            mg1564::addNote(c, c.tracks[1], bar * kBar + beat * 480, 480, 60 + up);
        }
    }
    mg1564::addNote(c, c.tracks[2], 0, 1920, 72);
    return c;
}

}  // namespace

class TestMg1564OpenFinding : public QObject {
    Q_OBJECT
private slots:
    void enterShowsBarAndNotes();
    void nothingToList();
};

void TestMg1564OpenFinding::enterShowsBarAndNotes() {
    mg1564::Studio r(song());
    QVERIFY(r.ready(90));
    const StableId soprano = r.song().tracks[0].id, bass = r.song().tracks[1].id, work = r.song().tracks[2].id;
    const std::string before = r.json();
    auto* editor = r.w->studioShell()->rollEditor();
    QVERIFY(editor->setActiveTrack(work).ok());
    QListWidget* list = r.roll->voiceFindingsList();
    QVERIFY(list && list->isHidden());

    QVERIFY(r.choose("rollVoiceFindings"));
    QVERIFY2(!list->isHidden(), qPrintable(r.roll->statusText()));
    int row = -1;
    for (int i = 0; i < list->count(); ++i)
        if (list->item(i)->text().startsWith(QStringLiteral("vl.parallel_fifths, bar 30 beat "))) row = i;
    QVERIFY2(row >= 0, qPrintable(r.roll->statusText()));
    QCOMPARE(r.roll->gesture().activeTrack(), work);  // the list alone moves nothing
    QCOMPARE(r.roll->viewport().scrollX, std::int64_t(0));

    const auto open = [&] {
        list->setFocus();
        list->setCurrentRow(row);
        QTest::keyClick(list, Qt::Key_Return);
    };
    const auto barInView = [&] {
        const auto& vp = r.roll->viewport();
        return vp.xOfTick((kFindingBar - 1) * kBar) >= 0 && vp.xOfTick(kFindingBar * kBar) <= vp.width;
    };
    const auto trackOf = [&](StableId note) {
        for (const Track& t : r.song().tracks)
            for (const Note& n : t.notes)
                if (n.id == note) return n.start / kBar == kFindingBar - 1 ? t.id : StableId(0);
        return StableId(0);
    };
    // Focus mode: the first note's track becomes active, the other note cannot be edited there.
    open();
    QCOMPARE(r.roll->gesture().activeTrack(), soprano);
    QCOMPARE(editor->layers().active(), soprano);
    QVERIFY2(barInView(), "bar 30 is not in view");  // planted fault "open without scroll" fails here
    QCOMPARE(r.selected().size(), std::size_t(1));
    QCOMPARE(trackOf(r.selected()[0]), soprano);
    QCOMPARE(r.roll->gesture().cursor(), r.selected()[0]);
    const auto* note = r.roll->scene()->findNote(r.selected()[0]);
    const std::int64_t y = r.roll->viewport().yOfPitch(note->pitch);
    QVERIFY2(y >= 0 && y + 10 <= list->y(), "the note is out of sight or behind the list");
    QVERIFY2(r.roll->statusText().contains(QStringLiteral("The finding's other note is on Bass; include it in a multi-track edit to select it")),
             qPrintable(r.roll->statusText()));

    // Both tracks in a multi-track edit: both notes.
    editor->setMultiTrack({soprano, bass});
    open();
    QCOMPARE(r.selected().size(), std::size_t(2));
    QVERIFY(trackOf(r.selected()[0]) != 0 && trackOf(r.selected()[1]) != 0 && trackOf(r.selected()[0]) != trackOf(r.selected()[1]));
    QVERIFY(barInView());
    QVERIFY(!r.roll->statusText().contains(QStringLiteral("other note")));
    QCOMPARE(r.json(), before);  // looking is no edit

    // A multi-track edit without the first track: refused with its name, the selection stays.
    editor->setMultiTrack({bass, work});
    QSignalSpy refused(r.roll, &gui::LayeredRollWidget::editRefused);
    const auto kept = r.selected();
    open();
    QCOMPARE(refused.count(), 1);
    QCOMPARE(refused.at(0).at(0).toString(), QStringLiteral("pianoroll.finding_out_of_scope"));
    QVERIFY(refused.at(0).at(1).toString().contains(QStringLiteral("Soprano")));
    QCOMPARE(r.selected(), kept);

    // A locked first note is shown and read, not selected.
    editor->setFocusMode();
    QVERIFY(r.doc().apply(QStringLiteral("lock"), [&](Composition& c) {
        for (Note& n : c.tracks[0].notes) n.locked = true;
        return okStatus();
    }));
    open();
    QVERIFY(r.selected().empty());
    QVERIFY(r.roll->statusText().contains(QStringLiteral("(locked, read only)")));

    QVERIFY(r.choose("rollVoiceFindings"));
    QVERIFY(list->isHidden());
}

// Nothing found, or a song the rules do not read: said in words, no list, and the menu entry is not left marked.
void TestMg1564OpenFinding::nothingToList() {
    Composition c = song();
    for (Track& t : c.tracks) std::erase_if(t.notes, [](const Note& n) { return n.start >= (kFindingBar - 1) * kBar; });
    mg1564::Studio r(c);
    QVERIFY(r.ready(90));
    auto* entry = r.w->findChild<QAction*>(QStringLiteral("rollVoiceFindings"));
    QVERIFY(entry);
    entry->trigger();
    QVERIFY(r.roll->voiceFindingsList()->isHidden() && !entry->isChecked());
    QCOMPARE(r.roll->statusText(), QStringLiteral("No voice-leading findings between the tracks shown."));
    QVERIFY(r.doc().apply(QStringLiteral("off the grid"), [](Composition& s) { s.tracks[0].notes[3].start += 7; s.tracks[0].notes[3].duration -= 7; return okStatus(); }));
    entry->trigger();
    QVERIFY(!entry->isChecked());
    QVERIFY(r.roll->statusText().startsWith(QStringLiteral("Not checked: ")));
}

MG_QTEST_MAIN(test_mg1564_open_finding, TestMg1564OpenFinding)
#include "test_mg1564_open_finding.moc"
