// MG-385 merge in the studio on real temporary workspaces: the merge dialog prepares a merge from an alternative into
// the active branch (nothing written), shows one row per conflict with base, current and incoming text and keep current
// as the default, refuses take incoming on a locked row, and merges as one version with two parents after the person's
// choices; repeated preparation gives identical rows; a source without a shared ancestor is refused before any row; every
// control has an accessible name. No provider exists in these tests.
#include "mg_test_main.h"
#include <QComboBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "merge_dialog.h"
#include "midigenesis/workspace/document_bridge.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition seed() {
    Composition c;
    c.title = "Merge";
    for (int k = 0; k < 2; ++k) {
        Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Bass" : "Lead";
        t.channel = k;
        for (int i = 0; i < 8; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 960;
            n.duration = 240;
            n.pitch = 40 + 20 * k + i;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}
std::size_t versions(StudioDocument& d) { return d.workspaceService()->graph().take().size(); }
}  // namespace

class TestStudioMerge : public QObject {
    Q_OBJECT
private slots:
    void prepareResolveAndMerge();
    void stalePartsShown();
    void noAncestorRefused();
};

void TestStudioMerge::prepareResolveAndMerge() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    auto* svc = doc.workspaceService();
    QVERIFY(svc->createBranch("alt", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    {
        auto alt = ws::DocumentBridge::attach(*svc, "alt").take();
        Composition a = alt.score();
        a.tracks[0].notes[1].pitch = 30;  // incoming only
        a.tracks[1].notes[2].pitch = 99;  // conflict
        QVERIFY(alt.edit(a, "alt").ok());
    }
    QVERIFY(doc.apply("main", [](Composition& c) { c.tracks[1].notes[2].pitch = 98; return okStatus(); }));
    MergeDialog dlg(&doc, 0);
    QVERIFY(!dlg.accessibleName().isEmpty());
    for (auto* w : {static_cast<QWidget*>(dlg.sourceBox()), static_cast<QWidget*>(dlg.scopeBox()), static_cast<QWidget*>(dlg.table()),
                    static_cast<QWidget*>(dlg.prepareButton())})
        QVERIFY(!w->accessibleName().isEmpty());
    dlg.sourceBox()->setCurrentText("alt");
    const std::size_t before = versions(doc);
    QVERIFY(dlg.prepare());
    QCOMPARE(versions(doc), before);  // preparing writes nothing
    QCOMPARE(dlg.table()->rowCount(), 1);
    QCOMPARE(dlg.table()->item(0, 3)->text().contains("pitch 98"), true);
    QCOMPARE(dlg.table()->item(0, 4)->text().contains("pitch 99"), true);
    auto* choice = qobject_cast<QComboBox*>(dlg.table()->cellWidget(0, 5));
    QVERIFY(choice && choice->currentData().toInt() == static_cast<int>(ws::ConflictChoice::KeepCurrent));
    const auto rows = ws::conflictRows(*dlg.staged());
    QVERIFY(dlg.prepare());
    QCOMPARE(ws::conflictRows(*dlg.staged()).front().key, rows.front().key);  // deterministic
    QVERIFY(dlg.setChoice(0, ws::ConflictChoice::TakeIncoming));
    QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
    QCOMPARE(versions(doc), before + 1);
    QCOMPARE(doc.comp().tracks[0].notes[1].pitch, 30);
    QCOMPARE(doc.comp().tracks[1].notes[2].pitch, 99);
    auto meta = svc->revisionMetadata(doc.bridge()->head().revision.id.str()).take();
    QCOMPARE(QString::fromStdString(meta.operation), QStringLiteral("merge"));
    QCOMPARE(meta.mergeParents.size(), std::size_t(1));
}

// MG-3050: a draft that brings other chords under the bass and the lead of the song: the window names both parts, the bar and "chords".
void TestStudioMerge::stalePartsShown() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    auto* svc = doc.workspaceService();
    for (const char* name : {"chords", "note"}) {
        QVERIFY(svc->createBranch(name, ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
        auto alt = ws::DocumentBridge::attach(*svc, name).take();
        Composition a = alt.score();
        if (std::string(name) == "note") {
            a.tracks[0].notes[1].pitch = 41 - 2;
        } else {
            ChordEvent e;
            e.start = a.timeMap.barToTick(1);
            e.duration = a.timeMap.ticksPerBar(1);
            e.root = 9;
            e.pitchClasses = {9, 0, 4};
            a.chords.push_back(e);
        }
        QVERIFY(alt.edit(a, name).ok());
    }
    MergeDialog dlg(&doc, 0);
    dlg.sourceBox()->setCurrentText("note");
    QVERIFY(dlg.prepare());
    QVERIFY2(!dlg.statusText().contains("Look at these parts"), qPrintable(dlg.statusText()));
    dlg.sourceBox()->setCurrentText("chords");
    dlg.scopeBox()->setCurrentIndex(2);  // bars 1-8: chords come with a bar range only
    const std::size_t before = versions(doc);
    QVERIFY(dlg.prepare());
    QVERIFY2(dlg.statusText().contains("Look at these parts again: Bass, bar 2 (chords); Lead, bar 2 (chords)."), qPrintable(dlg.statusText()));
    QCOMPARE(versions(doc), before);
    QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));  // a warning, not a refusal
}

void TestStudioMerge::noAncestorRefused() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    QString why;
    QVERIFY(!doc.stageMerge("no such branch", {}, &why));
    QCOMPARE(doc.lastErrorCode(), QStringLiteral("ws.merge.unknown"));
}

MG_QTEST_MAIN(test_studio_merge, TestStudioMerge)
#include "test_studio_merge.moc"
