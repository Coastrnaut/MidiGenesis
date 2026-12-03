// MG-431 piano roll integration gate: seven layered tracks over 160 bars (MG-430 generator, 7,000 notes, 3/4 from
// bar 81, one locked track, locked notes) in the real widgets, attached to a real SQLite workspace (MG-327) in a
// temporary directory:
//  - keyboard-only edits (cursor, select, nudge, move, resize, velocity, copy/paste, create, delete): exactly one
//    version per committed step, none for refusals, undo restores bytes step by step, reopening reproduces the token
//    and the song bytes; no mouse event is used;
//  - locks hold on every path (mouse drag, nudge, delete, velocity, paste into the locked track, multi-track bulk
//    edit, approval of a locked change, locked notes on an editable track);
//  - compare and audition: proposal preview read-only, approval through the workspace, stale approval refused, drum
//    and pitched key audition through the shared transport on the track's channel, playhead from the song transport;
//  - stable colours: every drawn note keeps its track ID's palette colour across reorder and hide/show;
//  - nativeCapture (MIDIGENESIS_GATE_CAPTURE set): grabs keyboard + roll on the running platform into a PNG (evidence).
#include "mg_test_main.h"
#include <QHBoxLayout>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>
#include <thread>

#include "document.h"
#include "key_audition.h"
#include "midigenesis/pianoroll/drums.h"
#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/pianoroll/proposal.h"
#include "midigenesis/pianoroll/stress.h"
#include "pianoroll_edit.h"
#include "pianoroll_keyboard.h"
#include "pianoroll_raster.h"
#include "pianoroll_transport.h"
#include "roll_audition_bridge.h"

using namespace mg;
using namespace mg::roll;

namespace {

constexpr int kGateDrums = 0, kGateLocked = 1, kGatePiano = 2, kGateLockedNotes = 3;

Composition gateSong() {
    Composition c = stressSong(431, 7000, 160);
    c.title = "MG-431 gate";
    c.timeMap.setMeter(80, 3, 4);  // 3/4 from bar 81 (zero-based 80)
    c.tracks[kGateLocked].locked = true;
    for (int i = 0; i < 3; ++i) c.tracks[kGateLockedNotes].notes[std::size_t(10 + i)].locked = true;
    return c;
}

qint64 sequenceOf(const QString& token) { return token.section(QLatin1Char('-'), 1, 1).toLongLong(); }
std::string bytes(const Composition& c) { return toJson(c).dump(); }

struct Rig {
    gui::StudioDocument doc;
    QWidget window;
    gui::PianoKeyboardWidget* kb = nullptr;
    gui::LayeredRollWidget* view = nullptr;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    explicit Rig(const QString& dir, bool seed) {
        auto st = doc.attachWorkspace(dir, QStringLiteral("MG-431 gate"));
        if (!st.ok()) qFatal("attach failed: %s", st.error().message.c_str());
        if (seed) doc.setComposition(gateSong(), QStringLiteral("seed"));
        auto* lay = new QHBoxLayout(&window);
        lay->setContentsMargins(0, 0, 0, 0);
        lay->setSpacing(0);
        kb = new gui::PianoKeyboardWidget(&window);
        kb->setFixedWidth(120);
        view = new gui::LayeredRollWidget(&window);
        lay->addWidget(kb);
        lay->addWidget(view);
        window.resize(1320, 600);
        window.show();
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, view);
        kb->attachRoll(view);
        Viewport vp = view->viewport();
        vp.rowHeight = 8;
        vp.zoom = {1, 13};
        vp.scrollY = std::int64_t(127 - 96) * vp.rowHeight;
        view->setViewport(vp);
    }
    StableId trackId(int index) const { return doc.comp().tracks[std::size_t(index)].id; }
    qint64 seq() const { return sequenceOf(doc.revisionToken()); }
    void key(int k, Qt::KeyboardModifiers m = Qt::NoModifier) {
        view->setFocus();
        QTest::keyClick(view, Qt::Key(k), m);
    }
};

}  // namespace

class TestLayeredRollGate : public QObject {
    Q_OBJECT
private slots:
    void keyboardOnlyEditsAreExactVersions();
    void locksHoldOnEveryPath();
    void compareAndAudition();
    void stableColours();
    void nativeCapture();
};

void TestLayeredRollGate::keyboardOnlyEditsAreExactVersions() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    std::string seeded, finalBytes;
    QString finalToken;
    {
        Rig r(dir.path(), true);
        QVERIFY(r.doc.attached());
        QCOMPARE(r.view->scene()->noteCount(), std::size_t(7000));
        seeded = bytes(r.doc.comp());
        QVERIFY(r.editor->setActiveTrack(r.trackId(kGatePiano)).ok());
        QSignalSpy changes(&r.doc, &gui::StudioDocument::changed);
        const qint64 s0 = r.seq();
        // Navigation and selection: no versions.
        r.key(Qt::Key_Right, Qt::ControlModifier);  // note cursor to the first note; the cursor note becomes the selection
        QVERIFY(!r.view->gesture().selectedIds().empty());
        QCOMPARE(r.seq(), s0);
        // One committed step each.
        struct Step {
            int key;
            Qt::KeyboardModifiers mods;
            const char* what;
        };
        const Step steps[] = {{Qt::Key_Up, Qt::NoModifier, "nudge pitch"},
                              {Qt::Key_Right, Qt::NoModifier, "move one beat"},
                              {Qt::Key_Right, Qt::AltModifier | Qt::ShiftModifier, "resize end"},
                              {Qt::Key_Equal, Qt::NoModifier, "velocity +8"},
                              {Qt::Key_C, Qt::ControlModifier, "copy (no version)"},
                              {Qt::Key_V, Qt::ControlModifier, "paste"},
                              {Qt::Key_Return, Qt::ControlModifier, "create after cursor"},
                              {Qt::Key_Delete, Qt::NoModifier, "delete selection"}};
        int committed = 0;
        for (const Step& s : steps) {
            const qint64 before = r.seq();
            const std::string b = bytes(r.doc.comp());
            r.key(s.key, s.mods);
            const bool changed = bytes(r.doc.comp()) != b;
            QVERIFY2(r.seq() == before + (changed ? 1 : 0), s.what);  // exactly one version per committed step
            if (std::string(s.what) == "copy (no version)") QVERIFY(!changed);
            else QVERIFY2(changed, s.what);
            committed += changed ? 1 : 0;
        }
        QCOMPARE(committed, 7);
        QCOMPARE(int(changes.count()), committed);
        // A refused step adds no version: editing the locked track (scope empty).
        QVERIFY(r.editor->setActiveTrack(r.trackId(kGateLocked)).ok());
        const qint64 beforeRefusal = r.seq();
        r.key(Qt::Key_A, Qt::ControlModifier);
        r.key(Qt::Key_Up);
        QCOMPARE(r.seq(), beforeRefusal);
        // Undo restores step by step; each undo appends one version.
        for (int i = 0; i < committed; ++i) {
            const qint64 before = r.seq();
            QVERIFY(r.doc.canUndo());
            r.doc.undo();
            QCOMPARE(r.seq(), before + 1);
        }
        QCOMPARE(bytes(r.doc.comp()), seeded);
        r.doc.redo();
        finalBytes = bytes(r.doc.comp());
        finalToken = r.doc.revisionToken();
        QVERIFY(finalBytes != seeded);
    }
    // Recover: reopen the workspace in a new document.
    {
        gui::StudioDocument again;
        QVERIFY(again.attachWorkspace(dir.path(), QStringLiteral("MG-431 gate")).ok());
        QCOMPARE(again.revisionToken(), finalToken);
        QCOMPARE(bytes(again.comp()), finalBytes);
    }
}

void TestLayeredRollGate::locksHoldOnEveryPath() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Rig r(dir.path(), true);
    const Track lockedTrack = r.doc.comp().tracks[kGateLocked];
    auto lockedNotes = [&r] {
        std::string s;
        for (const Note& n : r.doc.comp().tracks[kGateLockedNotes].notes)
            if (n.locked) s += std::to_string(n.id) + ":" + std::to_string(n.start) + "/" + std::to_string(n.pitch) + "/" +
                               std::to_string(n.duration) + "/" + std::to_string(n.velocity) + ";";
        return s;
    };
    const std::string lockedNoteState = lockedNotes();
    QVERIFY(!lockedNoteState.empty());
    int paths = 0;
    const StableId lockedId = r.trackId(kGateLocked);
    const Note target = r.doc.comp().tracks[kGateLocked].notes[100];
    // 1-4: active locked track: mouse drag, nudge, delete, velocity.
    QVERIFY(r.editor->setActiveTrack(lockedId).ok());
    Viewport vp = r.view->viewport();
    vp.scrollX = vp.absX(target.start) - 100;
    vp.scrollY = vp.yOfPitch(target.pitch) + vp.scrollY - 200;
    vp.clampScroll();
    r.view->setViewport(vp);
    {
        NoteItem it;
        it.start = target.start;
        it.duration = target.duration;
        it.pitch = target.pitch;
        const PixelRect pr = r.view->viewport().noteRect(it);
        const QPoint from(int(pr.x + std::min<std::int64_t>(pr.w / 2, 20)), int(pr.y + pr.h / 2));
        QTest::mousePress(r.view, Qt::LeftButton, Qt::NoModifier, from);
        QTest::mouseMove(r.view, from + QPoint(60, -16));
        QTest::mouseRelease(r.view, Qt::LeftButton, Qt::NoModifier, from + QPoint(60, -16));
        ++paths;
    }
    r.view->adoptSelection({target.id});
    r.key(Qt::Key_Up);
    ++paths;
    r.key(Qt::Key_Delete);
    ++paths;
    r.key(Qt::Key_Equal);
    ++paths;
    // 5: paste into the locked track (clipboard from an editable track).
    QVERIFY(r.editor->setActiveTrack(r.trackId(kGatePiano)).ok());
    r.view->adoptSelection({r.doc.comp().tracks[kGatePiano].notes[5].id});
    QVERIFY(r.view->copySelection());
    TrackMapping into;
    into.mode = MappingMode::ActiveTrack;
    into.activeTrack = lockedId;
    QVERIFY(!r.view->pasteAtBar(10, into));
    ++paths;
    // 6: multi-track bulk edit including the locked track.
    r.editor->setMultiTrack({r.trackId(kGatePiano), lockedId});
    r.editor->confirmScope();
    r.view->adoptSelection({target.id, r.doc.comp().tracks[kGatePiano].notes[6].id});
    r.key(Qt::Key_Down);
    ++paths;
    r.editor->setFocusMode();
    // 7: approval of a candidate that alters a locked note.
    {
        Composition cand = r.doc.comp();
        cand.tracks[kGateLocked].notes[0].pitch += 1;
        QString err;
        QVERIFY(!r.doc.approve(cand, r.doc.revisionToken(), QStringLiteral("locked change"), &err));
        qInfo("MG-431 locked approval refused: %s", qPrintable(r.doc.lastErrorCode()));
        ++paths;
    }
    // 8: locked notes on an editable track.
    QVERIFY(r.editor->setActiveTrack(r.trackId(kGateLockedNotes)).ok());
    for (const Note& n : r.doc.comp().tracks[kGateLockedNotes].notes)
        if (n.locked) {
            r.view->adoptSelection({n.id});
            r.key(Qt::Key_Up);
            r.key(Qt::Key_Delete);
        }
    ++paths;
    QVERIFY(paths >= 6);
    QVERIFY(r.doc.comp().tracks[kGateLocked] == lockedTrack);
    QCOMPARE(lockedNotes(), lockedNoteState);
}

void TestLayeredRollGate::compareAndAudition() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Rig r(dir.path(), true);
    // Proposal preview is read-only.
    Composition cand = r.doc.comp();
    cand.tracks[kGatePiano].notes[3].pitch += 2;
    cand.tracks[kGatePiano].notes.erase(cand.tracks[kGatePiano].notes.begin() + 7);
    const std::string before = bytes(r.doc.comp());
    const QString base = r.doc.revisionToken();
    auto diff = diffProposal(r.doc.comp(), cand);
    QVERIFY(diff.ok());
    QVERIFY(r.view->setProposalPreview(diff.value(), {}));
    (void)r.view->grab();
    QCOMPARE(bytes(r.doc.comp()), before);
    // Approval through the workspace: one version; the preview then goes stale and is dropped.
    QVERIFY(r.doc.approve(cand, base, QStringLiteral("accept proposal")));
    QCOMPARE(sequenceOf(r.doc.revisionToken()), sequenceOf(base) + 1);
    r.editor->refresh();
    QVERIFY(!r.view->hasProposalPreview());
    // Stale approval refused.
    Composition other = cand;
    other.tracks[kGatePiano].notes[4].pitch += 1;
    QVERIFY(!r.doc.approve(other, base, QStringLiteral("stale")));
    QCOMPARE(r.doc.lastErrorCode(), QStringLiteral("ws.service.stale"));
    // Audition through the shared transport on the active track's channel.
    qt::TransportService transport(false);
    gui::KeyAuditioner auditioner(&r.doc, &transport, [] { return static_cast<const exporter::SynthBackend*>(nullptr); },
                                  [&r] { return r.view->layerOrder().active; });
    gui::TransportAuditionOutput out(&auditioner);
    r.kb->setAuditionOutput(&out);
    QVERIFY(r.editor->setActiveTrack(r.trackId(kGateDrums)).ok());
    QCOMPARE(r.kb->lanePresentation().kind, LaneMode::DrumLanes);
    Viewport vp = r.view->viewport();
    vp.scrollY = vp.yOfPitch(36) + vp.scrollY - 100;
    r.view->setViewport(vp);
    const QPoint drumKey(60, int(r.kb->viewport().yOfPitch(36) + 3));
    QTest::mousePress(r.kb, Qt::LeftButton, Qt::NoModifier, drumKey);
    QVERIFY(auditioner.active());
    QCOMPARE(auditioner.pitch(), 36);
    QVERIFY(transport.isOwner(transport::TransportOwner::InstrumentPreview));
    QCOMPARE(gui::KeyAuditioner::noteComposition(r.doc.comp(), r.trackId(kGateDrums), 36).tracks[0].channel, kPercussionChannel);
    QTest::mouseRelease(r.kb, Qt::LeftButton, Qt::NoModifier, drumKey);
    QVERIFY(!auditioner.active());
    QVERIFY(r.editor->setActiveTrack(r.trackId(kGatePiano)).ok());
    QCOMPARE(gui::KeyAuditioner::noteComposition(r.doc.comp(), r.trackId(kGatePiano), 60).tracks[0].channel,
             r.doc.comp().tracks[kGatePiano].channel);
    r.kb->setAuditionOutput(nullptr);
    // Playhead from the song transport (exact conversion, meter change respected by the text).
    gui::RollTransportBridge bridge(&transport, r.view, &r.doc.comp());
    QVERIFY(transport.claimAndLoad(transport::TransportOwner::Song, QStringLiteral("song"), QStringLiteral("gate"), r.doc.comp()).ok());
    QVERIFY(transport.play().ok());
    transport.pause();
    transport.seek(10.0);
    bridge.refresh();
    QCOMPARE(r.view->playhead().tick, tickAtSeconds(r.doc.comp().timeMap, 10.0));
    QCOMPARE(bytes(r.doc.comp()), bytes(cand));
}

void TestLayeredRollGate::stableColours() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Rig r(dir.path(), true);
    TrackLayerModel layers = r.editor->layers();
    r.view->setTrackPalette(TrackPalette::builtin(), Theme::Light, &layers);
    std::map<StableId, Rgba> expected;
    for (const Track& t : r.doc.comp().tracks) expected[t.id] = r.view->theme().trackColor(t.id);
    QCOMPARE(int(expected.size()), 7);
    auto check = [&](const char* when) {
        const DrawList dl = r.view->currentDrawList();
        int checked = 0;
        for (const DrawBatch& b : dl.batches) {
            if (b.kind != CmdKind::Rects || (b.layer != DrawLayer::Active && b.layer != DrawLayer::Ghost)) continue;
            const DrawStyle& st = dl.styles[b.style];
            for (const RectCmd& rc : b.rects) {
                const NoteItem* n = r.view->scene()->findNote(rc.noteId);
                if (!n) continue;
                const Rgba want = expected.at(n->trackId);
                QVERIFY2(st.fill.r == want.r && st.fill.g == want.g && st.fill.b == want.b, when);
                ++checked;
            }
        }
        QVERIFY2(checked > 0, when);
        for (const auto& [id, c] : expected) QVERIFY2(r.view->theme().trackColor(id) == c, when);
    };
    check("initial");
    // Reorder: move the last track to the top, then the first to the bottom.
    QVERIFY(layers.move(r.trackId(6), 0).ok());
    QVERIFY(layers.move(r.trackId(0), 6).ok());
    r.editor->setLayers(layers);
    r.view->setTrackPalette(TrackPalette::builtin(), Theme::Light, &layers);
    check("reordered");
    QVERIFY(layers.setVisible(r.trackId(kGatePiano), false).ok());
    r.editor->setLayers(layers);
    check("hidden");
    QVERIFY(layers.setVisible(r.trackId(kGatePiano), true).ok());
    r.editor->setLayers(layers);
    check("shown again");
}

void TestLayeredRollGate::nativeCapture() {
    const QByteArray path = qgetenv("MIDIGENESIS_GATE_CAPTURE");
    if (path.isEmpty()) QSKIP("MIDIGENESIS_GATE_CAPTURE not set: native capture is an evidence run, not a CTest step");
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Rig r(dir.path(), true);
    TrackLayerModel layers = r.editor->layers();
    r.view->setTrackPalette(TrackPalette::builtin(), Theme::Light, &layers);
    QVERIFY(r.editor->setActiveTrack(r.trackId(kGateDrums)).ok());
    Viewport vp = r.view->viewport();
    vp.rowHeight = 10;
    vp.zoom = {1, 6};
    vp.scrollX = vp.absX(Tick(79) * 1920);
    vp.scrollY = std::int64_t(127 - 70) * vp.rowHeight;
    r.view->setViewport(vp);
    Composition cand = r.doc.comp();
    for (std::size_t i = 0; i < 40; ++i) cand.tracks[kGatePiano].notes[700 + i].pitch += 1;  // piano holds 1,400 notes
    QVERIFY(r.view->setProposalPreview(diffProposal(r.doc.comp(), cand).value(), {}));
    PlayheadView p;
    p.visible = true;
    p.tick = Tick(80) * 1920 + 960;
    p.loop = {Tick(80) * 1920, Tick(81) * 1920};
    r.view->setPlayhead(p);
    QCoreApplication::processEvents();
    const QImage img = r.window.grab().toImage();
    QVERIFY(!img.isNull());
    QVERIFY(img.save(QString::fromLocal8Bit(path)));
    qInfo("MG-431 capture: %s platform=%s size=%dx%d threads=%u", path.constData(), qPrintable(QGuiApplication::platformName()),
          img.width(), img.height(), std::thread::hardware_concurrency());
}

MG_QTEST_MAIN(test_layered_roll_gate, TestLayeredRollGate)
#include "test_layered_roll_gate.moc"
