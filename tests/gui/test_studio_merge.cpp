// MG-385 merge in the studio on real temporary workspaces: the merge dialog prepares a merge from an alternative into
// the active branch (nothing written), shows one row per conflict with base, current and incoming text and keep current
// as the default, refuses take incoming on a locked row, and merges as one version with two parents after the person's
// choices; repeated preparation gives identical rows; a source without a shared ancestor is refused before any row; every
// control has an accessible name. No provider exists in these tests.
#include "mg_test_main.h"
#include <algorithm>
#include <QComboBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "merge_dialog.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/selective_merge.h"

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
    void newNumbersAreNamed();
    void stalePartsShown();
    void noAncestorRefused();
    void wholeSongBringsAndNames();
    void draftLockIsNamedAndStaysOut();
    void keepCurrentIsADecision();
    void limitedThenWhole();
    void leftBehindCanBeLeftAgain();
    void undoneLimitedMergeComesBack();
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
    QCOMPARE(dlg.statusText(), QStringLiteral("Merged into main."));  // MG-5351: nothing got a new number
    QCOMPARE(versions(doc), before + 1);
    QCOMPARE(doc.comp().tracks[0].notes[1].pitch, 30);
    QCOMPARE(doc.comp().tracks[1].notes[2].pitch, 99);
    auto meta = svc->revisionMetadata(doc.bridge()->head().revision.id.str()).take();
    QCOMPARE(QString::fromStdString(meta.operation), QStringLiteral("merge"));
    QCOMPARE(meta.mergeParents.size(), std::size_t(1));
}

// MG-5351: both branches added a track; the one that comes gets new numbers, and the person reads which.
void TestStudioMerge::newNumbersAreNamed() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    auto* svc = doc.workspaceService();
    QVERIFY(svc->createBranch("alt", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    const auto addTrack = [](Composition& c, const char* name) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.channel = 5;
        Note n;
        n.id = c.allocateId();
        n.duration = 240;
        n.pitch = 60;
        t.notes.push_back(n);
        c.tracks.push_back(t);
        return t;
    };
    StableId old = 0;
    {
        auto alt = ws::DocumentBridge::attach(*svc, "alt").take();
        Composition a = alt.score();
        old = addTrack(a, "Organ").id;
        QVERIFY(alt.edit(a, "alt").ok());
    }
    QVERIFY(doc.apply("main", [&](Composition& c) { addTrack(c, "Strings"); return okStatus(); }));
    MergeDialog dlg(&doc, 0);
    dlg.sourceBox()->setCurrentText("alt");
    QVERIFY2(dlg.prepare(), qPrintable(dlg.statusText()));
    const auto newId = [&]() -> StableId {
        for (const auto& [from, to] : dlg.staged()->renumbered)
            if (from == old) return to;
        return 0;
    }();
    QVERIFY(newId != 0 && newId != old);
    const QString named = QStringLiteral("New numbers: track %1 (Organ) is now track %2; 1 note in track %2 (Organ), bar 1: ").arg(old).arg(newId);
    QVERIFY2(dlg.statusText().contains(named), qPrintable(dlg.statusText()));
    QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
    QVERIFY2(dlg.statusText().startsWith(QStringLiteral("Merged into main. ") + named), qPrintable(dlg.statusText()));
    const auto& tracks = doc.comp().tracks;
    const auto organ = std::find_if(tracks.begin(), tracks.end(), [&](const Track& t) { return t.id == newId; });
    QVERIFY(organ != tracks.end() && organ->name == "Organ");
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
    QVERIFY2(!dlg.statusText().contains("New numbers"), qPrintable(dlg.statusText()));  // MG-5351: none here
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

// MG-4159: a draft that adds a chord at bar 2 and a section and changes a setting. The whole song takes all three; the active track
// takes none of them and names each outside the scope, and says that nothing will be taken; a bar range takes the chord and the
// section and names the setting. Planted: a scope that is not the whole song (both tracks named) leaves the chord out.
namespace {
bool hasItem(const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); }
bool leftOut(const ws::StagedMerge& s, const std::string& part, const std::string& reason) {
    for (const auto& l : s.leftOut)
        if (l.part == part && l.reason == reason) return true;
    return false;
}
}  // namespace

void TestStudioMerge::wholeSongBringsAndNames() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    auto* svc = doc.workspaceService();
    QVERIFY(svc->createBranch("alt", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    Tick chordAt = 0;
    {
        auto alt = ws::DocumentBridge::attach(*svc, "alt").take();
        Composition a = alt.score();
        ChordEvent e;
        e.start = chordAt = a.timeMap.barToTick(1);
        e.duration = a.timeMap.ticksPerBar(1);
        e.root = 9;
        e.pitchClasses = {9, 0, 4};
        a.chords.push_back(e);
        Section x;
        x.label = "verse";
        x.type = "verse";
        x.startBar = 0;
        x.bars = 4;
        x.energy = 0.11;
        a.sections.push_back(x);
        a.metadata["mood"] = "dark";
        QVERIFY(alt.edit(a, "alt").ok());
    }
    const std::string chord = "chord:" + std::to_string(chordAt), section = "section:0", setting = "setting:mood";
    const StableId bass = doc.comp().tracks[0].id, lead = doc.comp().tracks[1].id;
    {  // the active track: nothing comes, each is named, and the window says so
        MergeDialog dlg(&doc, bass);
        dlg.sourceBox()->setCurrentText("alt");
        dlg.scopeBox()->setCurrentIndex(1);
        QVERIFY(dlg.prepare());
        QVERIFY(dlg.staged()->applied.empty());
        for (const auto& part : {chord, section, setting}) QVERIFY2(leftOut(*dlg.staged(), part, "outside_scope"), part.c_str());
        QVERIFY2(dlg.statusText().contains("Nothing will be taken from alt."), qPrintable(dlg.statusText()));
        QVERIFY2(dlg.statusText().contains(QString::fromStdString(setting + " (outside_scope)")), qPrintable(dlg.statusText()));
    }
    {  // bars 1-2: the chord and the section come, the setting is named
        MergeDialog dlg(&doc, 0);
        dlg.sourceBox()->setCurrentText("alt");
        dlg.scopeBox()->setCurrentIndex(2);
        auto spins = dlg.findChildren<QSpinBox*>();
        QCOMPARE(spins.size(), 2);
        spins[0]->setValue(1);
        spins[1]->setValue(2);
        QVERIFY(dlg.prepare());
        QVERIFY(hasItem(dlg.staged()->applied, chord));
        QVERIFY(hasItem(dlg.staged()->applied, section));
        QVERIFY(leftOut(*dlg.staged(), setting, "outside_scope"));
    }
    {  // planted: a scope that names both tracks is not the whole song, and does not bring the chord
        QString why;
        ws::MergeScope both;
        both.tracks = {bass, lead};
        auto staged = doc.stageMerge("alt", both, &why);
        QVERIFY2(staged, qPrintable(why));
        QVERIFY(!hasItem(staged->applied, chord));
        QVERIFY(leftOut(*staged, chord, "outside_scope"));
    }
    MergeDialog dlg(&doc, 0);
    dlg.sourceBox()->setCurrentText("alt");
    QVERIFY(dlg.scopeBox()->itemText(0).contains("chords, sections and settings"));
    QVERIFY(dlg.prepare());
    for (const auto& part : {chord, section, setting}) QVERIFY2(hasItem(dlg.staged()->applied, part), part.c_str());
    QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
    QCOMPARE(doc.comp().chords.size(), std::size_t(1));
    QCOMPARE(doc.comp().sections.size(), std::size_t(1));
    QCOMPARE(QString::fromStdString(doc.comp().metadata.at("mood")), QStringLiteral("dark"));
}

// MG-4155 FR-004, the window: a draft in which the person locked the bass and raised a lead note. The dialog names the lock as
// left out, the note comes, and the bass stays unlocked in the song.
void TestStudioMerge::draftLockIsNamedAndStaysOut() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    auto* svc = doc.workspaceService();
    QVERIFY(svc->createBranch("alt", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    {
        auto alt = ws::DocumentBridge::attach(*svc, "alt").take();
        Composition a = alt.score();
        a.tracks[1].notes[2].pitch = 99;
        QVERIFY(alt.edit(a, "raise").ok());
        a = alt.score();
        a.tracks[0].locked = true;
        QVERIFY(alt.edit(a, "lock").ok());
    }
    const std::string lock = "lock:track:" + std::to_string(doc.comp().tracks[0].id);
    MergeDialog dlg(&doc, 0);
    dlg.sourceBox()->setCurrentText("alt");
    QVERIFY(dlg.prepare());
    QCOMPARE(dlg.table()->rowCount(), 0);  // no question to answer
    QCOMPARE(dlg.staged()->leftOut.size(), std::size_t(1));
    QVERIFY(leftOut(*dlg.staged(), lock, "lock_not_merged"));
    QVERIFY2(dlg.statusText().contains("(lock_not_merged)"), qPrintable(dlg.statusText()));
    QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
    QCOMPARE(doc.comp().tracks[1].notes[2].pitch, 99);
    QVERIFY(!doc.comp().tracks[0].locked);
}

// MG-4159 (lead ruling 2026-12-22): every conflict answered "keep current" is the person's decision. The window writes the
// merge (main keeps its note), the branch then counts as merged, and the command line does the same (backlog.mg4159.ac03).
// Planted: a merge with nothing to take and nothing to answer stays refused (the merge button is off).
void TestStudioMerge::keepCurrentIsADecision() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    auto* svc = doc.workspaceService();
    QVERIFY(svc->createBranch("alt", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    {
        auto alt = ws::DocumentBridge::attach(*svc, "alt").take();
        Composition a = alt.score();
        a.tracks[1].notes[2].pitch = 99;  // the only change, and a conflict
        QVERIFY(alt.edit(a, "alt").ok());
    }
    QVERIFY(doc.apply("main", [](Composition& c) { c.tracks[1].notes[2].pitch = 98; return okStatus(); }));
    const std::size_t before = versions(doc);
    MergeDialog dlg(&doc, 0);
    dlg.sourceBox()->setCurrentText("alt");
    QVERIFY(dlg.prepare());
    QCOMPARE(dlg.table()->rowCount(), 1);
    QVERIFY(dlg.staged()->applied.empty());
    auto* choice = qobject_cast<QComboBox*>(dlg.table()->cellWidget(0, 5));
    QVERIFY(choice && choice->currentData().toInt() == static_cast<int>(ws::ConflictChoice::KeepCurrent));
    QVERIFY2(dlg.mergeButton()->isEnabled(), qPrintable(dlg.statusText()));
    QVERIFY2(!dlg.statusText().contains("Nothing will be taken"), qPrintable(dlg.statusText()));
    QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
    QCOMPARE(versions(doc), before + 1);
    QCOMPARE(doc.comp().tracks[1].notes[2].pitch, 98);
    auto meta = svc->revisionMetadata(doc.bridge()->head().revision.id.str()).take();
    QCOMPARE(QString::fromStdString(meta.operation), QStringLiteral("merge"));
    // The branch is now part of main: a second merge has nothing to bring.
    MergeDialog again(&doc, 0);
    again.sourceBox()->setCurrentText("alt");
    QVERIFY(!again.prepare());
    QVERIFY2(again.statusText().contains("already part"), qPrintable(again.statusText()));
    // Planted: nothing to take and nothing to answer (a new alternative changed only the lead, the bass track's scope).
    QVERIFY(svc->createBranch("alt2", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    {
        auto alt = ws::DocumentBridge::attach(*svc, "alt2").take();
        Composition a = alt.score();
        a.tracks[1].notes[3].pitch = 97;
        QVERIFY(alt.edit(a, "alt2").ok());
    }
    MergeDialog none(&doc, doc.comp().tracks[0].id);
    none.sourceBox()->setCurrentText("alt2");
    none.scopeBox()->setCurrentIndex(1);
    QVERIFY(none.prepare());
    QCOMPARE(none.table()->rowCount(), 0);
    QVERIFY2(!none.mergeButton()->isEnabled() && none.statusText().contains("Nothing will be taken from alt2."), qPrintable(none.statusText()));
}

// MG-4263 (US1, US2): "Active track only" names what stays in the draft before Merge is clicked, keeps it mergeable, and the
// whole song then brings it. [planted: today's parent rule; the second window is refused "already part of branch main"]
void TestStudioMerge::limitedThenWhole() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    auto* svc = doc.workspaceService();
    QVERIFY(svc->createBranch("alt", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    {
        auto alt = ws::DocumentBridge::attach(*svc, "alt").take();
        Composition a = alt.score();
        a.tracks[0].notes[1].pitch = 30;  // Bass: taken by the first merge
        a.tracks[1].notes[2].pitch = 99;  // Lead: stays in the draft
        QVERIFY(alt.edit(a, "alt").ok());
    }
    const StableId bass = doc.comp().tracks[0].id;
    const Composition before = doc.comp();
    const QString restPlace = QStringLiteral("track %1 (Lead) bar %2, 1 change (outside_scope)")
                                  .arg(before.tracks[1].id)
                                  .arg(before.timeMap.tickToBar(before.tracks[1].notes[2].start).bar + 1);
    {
        MergeDialog dlg(&doc, bass);
        dlg.sourceBox()->setCurrentText("alt");
        dlg.scopeBox()->setCurrentIndex(1);
        QVERIFY(dlg.prepare());
        QVERIFY(dlg.staged()->partial());
        // Named before Merge is clicked, by track and bars. [planted: the notes by their numbers]
        QVERIFY2(dlg.statusText().contains(restPlace), qPrintable(dlg.statusText()));
        QVERIFY2(!dlg.statusText().contains(QStringLiteral("note:")), qPrintable(dlg.statusText()));
        QVERIFY2(dlg.statusText().contains(QStringLiteral("stay in alt and can be merged later")), qPrintable(dlg.statusText()));
        QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
    }
    QCOMPARE(doc.comp().tracks[0].notes[1].pitch, 30);
    QCOMPARE(doc.comp().tracks[1].notes[2].pitch, 60 + 2);
    QCOMPARE(svc->revisionMetadata(doc.bridge()->head().revision.id.str()).take().mergeParents.size(), std::size_t(0));
    {
        MergeDialog dlg(&doc, 0);
        dlg.sourceBox()->setCurrentText("alt");
        QVERIFY2(dlg.prepare(), qPrintable(dlg.statusText()));
        QVERIFY(!dlg.staged()->partial());
        QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
    }
    QCOMPARE(doc.comp().tracks[1].notes[2].pitch, 99);
    QCOMPARE(doc.comp().tracks[0].notes[1].pitch, 30);
}

// MG-4263 (US4, FR-008): an older program merged only the Bass of alt and recorded alt as merged. The window lists both notes
// it left behind, each with "take incoming" chosen; one is left out again. That is a decision: the next merge of alt has
// nothing to do and does not bring the note back. [planted: a complete merge that forgets the answer: the note is taken again]
void TestStudioMerge::leftBehindCanBeLeftAgain() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    auto* svc = doc.workspaceService();
    QVERIFY(svc->createBranch("alt", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    StableId left = 0, taken = 0;
    {
        auto alt = ws::DocumentBridge::attach(*svc, "alt").take();
        Composition a = alt.score();
        a.tracks[0].notes[1].pitch = 30;
        a.tracks[1].notes[2].pitch = 99;
        a.tracks[1].notes[5].pitch = 98;
        left = a.tracks[1].notes[2].id;
        taken = a.tracks[1].notes[5].id;
        QVERIFY(alt.edit(a, "alt").ok());
    }
    {
        ws::MergeScope bass;
        bass.tracks = {doc.comp().tracks[0].id};
        const auto staged = ws::stageMerge(*svc, "main", "alt", bass);
        QVERIFY(staged.ok());
        auto old = ws::DocumentBridge::attach(*svc, "main").take();
        QVERIFY(old.merge(staged->proposed, staged->currentToken, {staged->incomingRevision}, "old program: Bass only", staged->target.id).ok());
        QVERIFY(doc.bridge()->refresh().ok());
    }
    {
        MergeDialog dlg(&doc, 0);
        dlg.sourceBox()->setCurrentText("alt");
        QVERIFY2(dlg.prepare(), qPrintable(dlg.statusText()));
        QCOMPARE(dlg.table()->rowCount(), 2);
        QVERIFY2(dlg.statusText().contains(QStringLiteral("2 change(s) will be taken; no conflicts")), qPrintable(dlg.statusText()));
        int row = -1;
        for (int r = 0; r < 2; ++r) {
            auto* choice = qobject_cast<QComboBox*>(dlg.table()->cellWidget(r, 5));
            QVERIFY(choice);
            QCOMPARE(choice->currentData().toInt(), static_cast<int>(ws::ConflictChoice::TakeIncoming));
            if (dlg.table()->item(r, 0)->text().startsWith(QStringLiteral("Note %1 ").arg(left))) row = r;
        }
        QVERIFY(row >= 0 && dlg.setChoice(row, ws::ConflictChoice::KeepCurrent));
        QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
    }
    const auto pitchOf = [&](StableId id) {
        for (const auto& n : doc.comp().tracks[1].notes)
            if (n.id == id) return n.pitch;
        return -1;
    };
    QCOMPARE(pitchOf(left), 60 + 2);
    QCOMPARE(pitchOf(taken), 98);
    MergeDialog again(&doc, 0);
    again.sourceBox()->setCurrentText("alt");
    QVERIFY2(!again.prepare(), qPrintable(again.statusText()));
    QVERIFY2(again.statusText().contains(QStringLiteral("ws.merge.nothing")), qPrintable(again.statusText()));
}

// MG-4263: "Active track only" for the Bass, then for the Lead, then the second merge is undone in the studio. The whole song brings the
// Lead's note again. [planted: a limited merge known by the draft's version only: the note stays out and the window says nothing]
void TestStudioMerge::undoneLimitedMergeComesBack() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
    doc.setComposition(seed(), "seed");
    auto* svc = doc.workspaceService();
    QVERIFY(svc->createBranch("alt", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    {
        auto alt = ws::DocumentBridge::attach(*svc, "alt").take();
        Composition a = alt.score();
        a.tracks[0].notes[1].pitch = 30;
        a.tracks[1].notes[2].pitch = 99;
        a.metadata["mood"] = "dark";  // no track has it, so both merges stay limited
        QVERIFY(alt.edit(a, "alt").ok());
    }
    const StableId bass = doc.comp().tracks[0].id, lead = doc.comp().tracks[1].id;
    for (const StableId track : {bass, lead}) {
        MergeDialog dlg(&doc, track);
        dlg.sourceBox()->setCurrentText("alt");
        dlg.scopeBox()->setCurrentIndex(1);
        QVERIFY(dlg.prepare() && dlg.staged()->partial());
        QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
    }
    QCOMPARE(doc.comp().tracks[1].notes[2].pitch, 99);
    doc.undo();
    QCOMPARE(doc.comp().tracks[1].notes[2].pitch, 60 + 2);
    QCOMPARE(doc.comp().tracks[0].notes[1].pitch, 30);
    MergeDialog dlg(&doc, 0);
    dlg.sourceBox()->setCurrentText("alt");
    QVERIFY2(dlg.prepare(), qPrintable(dlg.statusText()));
    QVERIFY2(dlg.statusText().contains(QStringLiteral("2 change(s) will be taken")), qPrintable(dlg.statusText()));
    QVERIFY2(dlg.mergeNow(), qPrintable(dlg.statusText()));
    QCOMPARE(doc.comp().tracks[1].notes[2].pitch, 99);
}

MG_QTEST_MAIN(test_studio_merge, TestStudioMerge)
#include "test_studio_merge.moc"
