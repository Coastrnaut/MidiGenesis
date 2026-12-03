// MG-427 proposal overlay through the real widget (offscreen): LayeredRollWidget bound to a StudioDocument through
// LayeredRollEditor. A candidate's diff is shown read-only over the roll; the song bytes and undo state are unchanged
// after 100 show/scroll/zoom/clear cycles; overlay rectangles are never hit targets (clicking an added note's place
// selects nothing new and edits nothing); a song change drops the preview with a notice, an identical rebuild keeps
// it; a diff made for another song version is refused; the accessible description carries the summary and lines.
#include "mg_test_main.h"
#include <QSignalSpy>
#include <set>
#include <QtTest>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "midigenesis/pianoroll/proposal.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {

struct Rig {
    Composition song;
    StableId lead = 0, bass = 0;
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    Rig() {
        {
            Track& t = mtf::fxTrack(song, "Lead");
            t.notes = {mtf::fxNote(song, 0, 480, 62), mtf::fxNote(song, 480, 480, 64), mtf::fxNote(song, 960, 480, 65)};
            lead = t.id;
        }
        {
            Track& t = mtf::fxTrack(song, "Bass");
            t.notes = {mtf::fxNote(song, 0, 1920, 38)};
            bass = t.id;
        }
        doc.setComposition(song, QStringLiteral("fixture"));
        view.resize(800, 300);
        view.show();
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        Viewport vp = view.viewport();
        vp.rowHeight = 8;
        vp.zoom = {1, 4};
        vp.scrollY = std::int64_t(127 - 72) * vp.rowHeight;
        view.setViewport(vp);
    }
    Composition candidate() const {
        Composition c = doc.comp();
        Track& l = c.tracks[0];
        l.notes[0].pitch = 67;                 // changed
        l.notes.erase(l.notes.begin() + 2);    // removed
        Note n;
        n.id = c.allocateId();
        n.start = 1440;
        n.duration = 480;
        n.pitch = 60;
        n.velocity = 90;
        c.tracks[1].notes.push_back(n);        // added (Bass, pitch 60 at tick 1440)
        return c;
    }
    std::string json() const { return toJson(doc.comp()).dump(); }
    bool show() {
        auto d = diffProposal(doc.comp(), candidate());
        if (!d.ok()) return false;
        QStringList lines;
        for (const std::string& s : proposalLines(d.value(), doc.comp())) lines << QString::fromStdString(s);
        return view.setProposalPreview(d.value(), lines);
    }
};

}  // namespace

class TestLayeredRollProposal : public QObject {
    Q_OBJECT
private slots:
    void showsOverlayReadOnly();
    void overlayIsNeverAHitTarget();
    void staleSceneDropsPreview();
    void refusesDiffForAnotherVersion();
};

void TestLayeredRollProposal::showsOverlayReadOnly() {
    Rig r;
    const std::string before = r.json();
    const bool undoBefore = r.doc.canUndo();
    QSignalSpy changes(&r.doc, &gui::StudioDocument::changed);
    const Viewport home = r.view.viewport();
    for (int i = 0; i < 100; ++i) {
        r.view.setViewport(home);  // each cycle starts at the fixture view (pan/zoom below drift it)
        QVERIFY(r.show());
        QVERIFY(r.view.hasProposalPreview());
        const DrawList dl = r.view.currentDrawList();
        std::size_t overlay = 0;
        for (const DrawBatch& b : dl.batches)
            if (b.layer == DrawLayer::Overlay) overlay += b.rects.size();
        QVERIFY2(overlay >= 3, qPrintable(QStringLiteral("i=%1 overlay=%2 scrollX=%3 zoom=%4/%5").arg(i).arg(overlay).arg(r.view.viewport().scrollX).arg(r.view.viewport().zoom.num).arg(r.view.viewport().zoom.den)));  // added, removed, changed (old + new)
        r.view.panView(i % 2 ? 40 : -40, 0);
        r.view.zoomTime(i % 2 ? 1 : -1, 100);
        (void)r.view.grab();  // real raster paint of the overlay
        r.view.clearProposalPreview();
        QVERIFY(!r.view.hasProposalPreview());
    }
    QCOMPARE(r.json(), before);
    QCOMPARE(r.doc.canUndo(), undoBefore);
    QCOMPARE(changes.count(), 0);
    QVERIFY(r.show());
    const QString acc = r.view.accessibleDescription();
    QVERIFY(acc.contains(QStringLiteral("Proposal: 1 added, 1 removed, 1 changed in 2 tracks (preview only).")));
    QVERIFY(acc.contains(QStringLiteral("Added: track %1 Bass").arg(r.bass)));
    QVERIFY(acc.contains(QStringLiteral("Removed: track %1 Lead").arg(r.lead)));
}

void TestLayeredRollProposal::overlayIsNeverAHitTarget() {
    Rig r;
    QVERIFY(r.show());
    const std::string before = r.json();
    // Centre of every overlay rectangle: hit testing (all policies) never returns a note that is not in the song.
    const DrawList dl = r.view.currentDrawList();
    std::set<StableId> songIds;
    for (const Track& t : r.doc.comp().tracks)
        for (const Note& n : t.notes) songIds.insert(n.id);
    int checked = 0;
    for (const DrawBatch& b : dl.batches) {
        if (b.layer != DrawLayer::Overlay) continue;
        for (const RectCmd& rc : b.rects) {
            for (HitPolicy pol : {HitPolicy::ActiveTrackOnly, HitPolicy::AllEditable, HitPolicy::Inspect}) {
                const HitResult h = hitTest(*r.view.scene(), r.view.layerOrder(), r.view.viewport(), rc.x + rc.w / 2, rc.y + rc.h / 2, pol);
                for (const HitCandidate& c : h.candidates) QVERIFY(songIds.count(c.noteId) == 1);
            }
            ++checked;
        }
    }
    QVERIFY(checked >= 3);
    // A click on the added note's place (empty in the song) edits nothing.
    const Viewport vp = r.view.viewport();
    NoteItem added;
    added.start = 1440;
    added.duration = 480;
    added.pitch = 60;
    const PixelRect pr = vp.noteRect(added);
    const QPoint at(int(pr.x + pr.w / 2), int(pr.y + pr.h / 2));
    QTest::mouseClick(&r.view, Qt::LeftButton, Qt::NoModifier, at);
    QCOMPARE(r.json(), before);
}

void TestLayeredRollProposal::staleSceneDropsPreview() {
    Rig r;
    QVERIFY(r.show());
    // Identical rebuild (refresh from the same document): kept.
    r.editor->refresh();
    QVERIFY(r.view.hasProposalPreview());
    // A real song change through the document: dropped with the notice.
    QVERIFY(r.doc.apply(QStringLiteral("nudge"), [](Composition& c) {
        c.tracks[0].notes[0].start += 10;
        return okStatus();
    }));
    r.editor->refresh();
    QVERIFY(!r.view.hasProposalPreview());
    QVERIFY(r.view.proposalNotice().contains(QStringLiteral("Proposal preview removed: the song changed after it was made.")));
    QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Proposal preview removed")));
    // Undo back to identical content: a new preview can be shown again (fresh diff).
    r.doc.undo();
    r.editor->refresh();
    QVERIFY(r.show());
}

void TestLayeredRollProposal::refusesDiffForAnotherVersion() {
    Rig r;
    Composition other = r.doc.comp();
    other.tracks[1].notes[0].velocity = 11;
    auto d = diffProposal(other, r.candidate());
    QVERIFY(d.ok());
    QVERIFY(!r.view.setProposalPreview(d.value(), {}));
    QVERIFY(!r.view.hasProposalPreview());
    QVERIFY(r.view.proposalNotice().contains(QStringLiteral("different version of the song")));
}

MG_QTEST_MAIN(test_layered_roll_proposal, TestLayeredRollProposal)
#include "test_layered_roll_proposal.moc"
