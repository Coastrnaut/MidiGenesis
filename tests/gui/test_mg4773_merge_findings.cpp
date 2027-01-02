// MG-4773: the merge window lists the problems that the merged song would have (here parallel fifths), each with its own box, and stores the
// song only when every one is ticked. The list follows the answers to the conflicts. Real window, real song folder in a temporary directory,
// offscreen; no provider.
#include "mg_test_main.h"
#include <algorithm>
#include <string>
#include <vector>

#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "document.h"
#include "merge_dialog.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/merge_conflicts.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr Tick Q = 480;
const std::vector<int> LEAD{72, 74, 76, 77};

void addPart(Composition& c, const std::string& name, const std::vector<int>& pitches) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.channel = static_cast<int>(c.tracks.size());
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = static_cast<Tick>(i) * Q;
        n.duration = Q;
        n.pitch = pitches[i];
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
}

Composition melody() {
    Composition c;
    c.title = "Findings";
    addPart(c, "Lead", LEAD);
    ChordEvent chord;
    chord.start = 0;
    chord.duration = 4 * Q;
    chord.symbol = "C";
    chord.pitchClasses = {0, 4, 7};
    c.chords.push_back(chord);
    return c;
}

template <class Edit>
void draft(StudioDocument& doc, Edit edit) {
    auto* svc = doc.workspaceService();
    QVERIFY(svc->createBranch("idea", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    auto idea = ws::DocumentBridge::attach(*svc, "idea").take();
    Composition c = idea.score();
    edit(c);
    QVERIFY(idea.edit(c, "idea").ok());
}

std::size_t versions(StudioDocument& d) { return d.workspaceService()->graph().take().size(); }
std::string record(StudioDocument& d) { return d.workspaceService()->snapshot("main")->revision.scope; }
// Another writer stores a version of main while the window is open.
bool otherWriter(StudioDocument& d, int note, int pitch) {
    auto b = ws::DocumentBridge::attach(*d.workspaceService(), "main");
    if (!b.ok()) return false;
    Composition c = b->score();
    c.tracks[0].notes[static_cast<std::size_t>(note)].pitch = pitch;
    return b->edit(c, "another writer").ok();
}
// Answers yes to each question about the changed branch (MG-5350) and counts them.
struct SayYes {
    QTimer timer;
    int asked = 0;
    SayYes() {
        QObject::connect(&timer, &QTimer::timeout, [this] {
            if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                ++asked;
                box->button(QMessageBox::Yes)->click();
            }
        });
        timer.start(20);
    }
};
void tick(MergeDialog& w, int line, bool on = true) { w.findings()->item(line)->setCheckState(on ? Qt::Checked : Qt::Unchecked); }
bool ticked(MergeDialog& w, int line) { return w.findings()->item(line)->checkState() == Qt::Checked; }
}  // namespace

class TestMg4773MergeFindings : public QObject {
    Q_OBJECT
private slots:
    void approveEachAndMerge();
    void answersChangeTheList();
    void aWorseFindingIsAskedAgain();
    void anotherSourceIsPreparedAgain();
    void theBranchMovesOnWithTheSameFindings();
    void theBranchMovesOnWithANewFinding();
    void noFindingNoList();
};

void TestMg4773MergeFindings::approveEachAndMerge() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(melody(), "seed");
    draft(doc, [](Composition& c) { addPart(c, "Harmony", {65, 67, 69, 70}); });
    MergeDialog window(&doc, 0);
    window.sourceBox()->setCurrentText("idea");
    const auto before = versions(doc);
    QVERIFY2(window.prepare(), qPrintable(window.statusText()));

    auto* list = window.findings();
    QCOMPARE(list->count(), 3);
    QVERIFY(!list->isHidden());
    QVERIFY(!window.findChild<QLabel*>("mergeFindingsText")->isHidden());
    QVERIFY(!list->accessibleName().isEmpty());
    QVERIFY(list->focusPolicy() & Qt::TabFocus);
    const auto found = ws::semanticFindings(*window.staged());
    QCOMPARE(found.size(), std::size_t(3));
    std::string keys;
    for (int i = 0; i < 3; ++i) {
        const auto& f = found[static_cast<std::size_t>(i)];
        QCOMPARE(list->item(i)->text(), QString::fromStdString(ws::semanticFindingText(f)));  // the words of the command line
        QVERIFY2(list->item(i)->text().contains("Harmony"), qPrintable(list->item(i)->text()));
        QVERIFY(!ticked(window, i));
        QVERIFY(list->item(i)->flags() & Qt::ItemIsUserCheckable);
        if (i) keys += ", ";
        keys += f.key;
    }
    QCOMPARE(versions(doc), before);

    // the space bar ticks the first; one is still open: nothing is stored, the window says how many, the ticks stay
    list->setCurrentRow(0);
    QTest::keyClick(list, Qt::Key_Space);
    QVERIFY(ticked(window, 0));
    tick(window, 1);
    QVERIFY(!window.mergeNow());
    QVERIFY2(window.statusText().contains("1 problem(s) are not ticked"), qPrintable(window.statusText()));
    QCOMPARE(versions(doc), before);
    QCOMPARE(doc.comp().tracks.size(), std::size_t(1));
    QVERIFY(ticked(window, 0) && ticked(window, 1) && !ticked(window, 2));

    tick(window, 2);
    QVERIFY2(window.mergeNow(), qPrintable(window.statusText()));
    QCOMPARE(versions(doc), before + 1);
    QCOMPARE(doc.comp().tracks.size(), std::size_t(2));
    QCOMPARE(QString::fromStdString(record(doc)), QString::fromStdString("merge; accept_semantic=3: " + keys));
}

// Harmony's second note is D4 in the song and G4 in the draft: only the draft's note moves in fifths with Lead.
void TestMg4773MergeFindings::answersChangeTheList() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    Composition song = melody();
    addPart(song, "Harmony", {65, 60});
    doc.setComposition(song, "seed");
    draft(doc, [](Composition& c) { c.tracks[1].notes[1].pitch = 67; });
    QVERIFY(doc.apply("song", [](Composition& c) { c.tracks[1].notes[1].pitch = 62; return okStatus(); }));
    MergeDialog window(&doc, 0);
    window.sourceBox()->setCurrentText("idea");
    const auto before = versions(doc);
    QVERIFY2(window.prepare(), qPrintable(window.statusText()));
    QCOMPARE(window.table()->rowCount(), 1);
    QCOMPARE(window.findings()->count(), 0);  // keep current
    QVERIFY(window.findings()->isHidden());

    QVERIFY(window.setChoice(0, ws::ConflictChoice::TakeIncoming));
    QCOMPARE(window.findings()->count(), 1);
    QVERIFY(!window.findings()->isHidden());
    QVERIFY(!ticked(window, 0));
    tick(window, 0);
    QVERIFY(window.setChoice(0, ws::ConflictChoice::KeepCurrent));
    QCOMPARE(window.findings()->count(), 0);
    QVERIFY(window.setChoice(0, ws::ConflictChoice::TakeIncoming));
    QVERIFY(!ticked(window, 0));  // it was gone, so it is asked again

    tick(window, 0);
    QVERIFY(window.prepare());  // prepared again: every approval is asked again
    QVERIFY(window.setChoice(0, ws::ConflictChoice::TakeIncoming));
    QVERIFY(!ticked(window, 0));

    // the document itself refuses an approval of something else
    const std::vector<ws::ConflictResolution> incoming{{ws::conflictRows(*window.staged()).front().key, ws::ConflictChoice::TakeIncoming, std::nullopt}};
    QString why;
    QVERIFY(!doc.commitMerge(*window.staged(), incoming, "other", &why, nullptr, {{"semantic:other", window.findings()->item(0)->text().toStdString()}}));
    QCOMPARE(doc.lastErrorCode(), QStringLiteral("ws.merge.semantic"));
    QCOMPARE(versions(doc), before);

    tick(window, 0);
    QVERIFY2(window.mergeNow(), qPrintable(window.statusText()));
    QCOMPARE(versions(doc), before + 1);
    QCOMPARE(doc.comp().tracks[1].notes[1].pitch, 67);
}

// Four notes on the chord C. The draft moves the first off the chord; the second note is a conflict, and the draft's value for it is off the
// chord, too. So the chord fit falls by 25% or by 50%, depending on the answer. The key of the finding is the same.
void TestMg4773MergeFindings::aWorseFindingIsAskedAgain() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    Composition song = melody();
    const std::vector<int> onChord{72, 76, 79, 72};
    for (std::size_t i = 0; i < onChord.size(); ++i) song.tracks[0].notes[i].pitch = onChord[i];
    doc.setComposition(song, "seed");
    draft(doc, [](Composition& c) {
        c.tracks[0].notes[0].pitch = 74;
        c.tracks[0].notes[1].pitch = 77;
    });
    QVERIFY(doc.apply("song", [](Composition& c) { c.tracks[0].notes[1].pitch = 79; return okStatus(); }));
    MergeDialog window(&doc, 0);
    window.sourceBox()->setCurrentText("idea");
    const auto before = versions(doc);
    QVERIFY2(window.prepare(), qPrintable(window.statusText()));
    QCOMPARE(window.table()->rowCount(), 1);
    const auto line = [&] { return window.findings()->item(0)->text(); };
    const auto key = [&] { return window.findings()->item(0)->data(Qt::UserRole).toString(); };
    QCOMPARE(window.findings()->count(), 1);
    QVERIFY2(line().contains("falls by 25%"), qPrintable(line()));
    const QString small = line(), sameKey = key();
    tick(window, 0);

    QVERIFY(window.setChoice(0, ws::ConflictChoice::TakeIncoming));
    QCOMPARE(window.findings()->count(), 1);
    QVERIFY2(line().contains("falls by 50%"), qPrintable(line()));
    QCOMPARE(key(), sameKey);
    QVERIFY(!ticked(window, 0));
    QVERIFY(!window.mergeNow());
    QCOMPARE(versions(doc), before);

    // the document refuses the approval of the smaller fall, too
    const std::vector<ws::ConflictResolution> incoming{{ws::conflictRows(*window.staged()).front().key, ws::ConflictChoice::TakeIncoming, std::nullopt}};
    QString why;
    QVERIFY(!doc.commitMerge(*window.staged(), incoming, "smaller", &why, nullptr, {{sameKey.toStdString(), small.toStdString()}}));
    QCOMPARE(doc.lastErrorCode(), QStringLiteral("ws.merge.semantic"));
    QCOMPARE(versions(doc), before);

    tick(window, 0);
    QVERIFY2(window.mergeNow(), qPrintable(window.statusText()));
    QCOMPARE(versions(doc), before + 1);
    QCOMPARE(doc.comp().tracks[0].notes[1].pitch, 77);
}

// Another "Merge from" after Prepare: the prepared merge is gone, so it cannot be stored under the other branch's name.
void TestMg4773MergeFindings::anotherSourceIsPreparedAgain() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(melody(), "seed");
    draft(doc, [](Composition& c) { addPart(c, "Harmony", {65, 67, 69, 70}); });
    QVERIFY(doc.workspaceService()->createBranch("other", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    MergeDialog window(&doc, 0);
    window.sourceBox()->setCurrentText("idea");
    const auto before = versions(doc);
    QVERIFY2(window.prepare(), qPrintable(window.statusText()));
    for (int i = 0; i < 3; ++i) tick(window, i);
    QVERIFY(window.mergeButton()->isEnabled());
    window.sourceBox()->setCurrentText("other");
    QVERIFY(!window.staged());
    QVERIFY(!window.mergeButton()->isEnabled());
    QCOMPARE(window.findings()->count(), 0);
    QVERIFY(!window.mergeNow());
    QCOMPARE(versions(doc), before);
    window.sourceBox()->setCurrentText("idea");
    QVERIFY2(window.prepare(), qPrintable(window.statusText()));
    QVERIFY(!ticked(window, 0));
    window.scopeBox()->setCurrentIndex(2);
    QVERIFY(!window.staged());
    QVERIFY(window.findChildren<QSpinBox*>().size() >= 2);
    for (QSpinBox* bar : window.findChildren<QSpinBox*>()) {  // "from bar" and "to bar"
        QVERIFY2(window.prepare(), qPrintable(window.statusText()));
        QVERIFY(window.staged());
        bar->setValue(bar->value() + (bar->value() < bar->maximum() ? 1 : -1));
        QVERIFY2(!window.staged(), "another bar keeps the old merge");
    }
    QCOMPARE(doc.comp().tracks.size(), std::size_t(1));
}

// Another writer stores a version after the ticks (MG-5350 prepares again by itself): the same findings stay approved, and one merge stores.
void TestMg4773MergeFindings::theBranchMovesOnWithTheSameFindings() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(melody(), "seed");
    draft(doc, [](Composition& c) { addPart(c, "Harmony", {65, 67, 60, 60}); });  // fifths only from the first note to the second
    MergeDialog window(&doc, 0);
    window.sourceBox()->setCurrentText("idea");
    QVERIFY2(window.prepare(), qPrintable(window.statusText()));
    QCOMPARE(window.findings()->count(), 1);
    tick(window, 0);
    QVERIFY(otherWriter(doc, 3, 79));
    const auto before = versions(doc);
    SayYes yes;
    QVERIFY2(window.mergeNow(), qPrintable(window.statusText()));
    QCOMPARE(yes.asked, 1);
    QCOMPARE(versions(doc), before + 1);
    QVERIFY2(record(doc).rfind("merge; accept_semantic=1: ", 0) == 0, record(doc).c_str());
    QCOMPARE(doc.comp().tracks[0].notes[3].pitch, 79);
    QCOMPARE(doc.comp().tracks.size(), std::size_t(2));
}

// The other writer's version brings one more finding: nothing is stored or asked before the person has seen and ticked it.
void TestMg4773MergeFindings::theBranchMovesOnWithANewFinding() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(melody(), "seed");
    draft(doc, [](Composition& c) { addPart(c, "Harmony", {65, 67, 60, 60}); });
    MergeDialog window(&doc, 0);
    window.sourceBox()->setCurrentText("idea");
    QVERIFY2(window.prepare(), qPrintable(window.statusText()));
    QCOMPARE(window.findings()->count(), 1);
    const QString first = window.findings()->item(0)->text();
    tick(window, 0);
    QVERIFY(otherWriter(doc, 2, 67));  // G over the C of Harmony: the second fifth is followed by a third one
    const auto before = versions(doc);
    SayYes yes;
    QVERIFY(!window.mergeNow());
    QCOMPARE(yes.asked, 0);
    QCOMPARE(versions(doc), before);
    QVERIFY2(window.statusText().startsWith("Branch main has a new version, so the merge was prepared again."), qPrintable(window.statusText()));
    QCOMPARE(window.findings()->count(), 2);
    int open = -1;
    for (int i = 0; i < 2; ++i) {
        QCOMPARE(ticked(window, i), window.findings()->item(i)->text() == first);
        if (!ticked(window, i)) open = i;
    }
    QVERIFY(open >= 0);
    tick(window, open);
    QVERIFY2(window.mergeNow(), qPrintable(window.statusText()));
    QCOMPARE(yes.asked, 1);
    QCOMPARE(versions(doc), before + 1);
    QVERIFY2(record(doc).rfind("merge; accept_semantic=2: ", 0) == 0, record(doc).c_str());
}

void TestMg4773MergeFindings::noFindingNoList() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(melody(), "seed");
    draft(doc, [](Composition& c) { c.tracks[0].notes[3].pitch = 79; });
    MergeDialog window(&doc, 0);
    window.sourceBox()->setCurrentText("idea");
    QVERIFY2(window.prepare(), qPrintable(window.statusText()));
    QCOMPARE(window.findings()->count(), 0);
    QVERIFY(window.findings()->isHidden());
    QVERIFY(window.findChild<QLabel*>("mergeFindingsText")->isHidden());
    QVERIFY2(window.mergeNow(), qPrintable(window.statusText()));
    QCOMPARE(doc.comp().tracks[0].notes[3].pitch, 79);
    QCOMPARE(QString::fromStdString(record(doc)), QStringLiteral("merge"));
}

MG_QTEST_MAIN(test_mg4773_merge_findings, TestMg4773MergeFindings)
#include "test_mg4773_merge_findings.moc"
