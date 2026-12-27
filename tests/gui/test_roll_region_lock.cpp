// MG-3928: region locks on the layered roll's own edit path (found by the lead check of 2026-12-22, beside MG-443 and
// MG-1559).
// A region lock is added through the studio's Region locks panel (Notes of track A over bar 1, protecting everything, the
// time only or the edits only). Then each roll edit is made on a protected note through real widget input, by keyboard
// (Up, Right, Alt+Shift+Right, =, Delete) and by mouse (drag the body, drag the start edge, click with the draw tool),
// in a classic song saved as .mgproj and in a song folder (workspace). For every case the test records whether the edit
// reached the song shown, whether the refusal names the lock, and what is on disk afterwards (the .mgproj read back, or the
// workspace head). Expected (MG-443, MG-1559): "all" refuses every edit; "time" refuses move, resize, delete and add and
// allows pitch and velocity; "edit" refuses pitch, velocity, delete and add and allows move and resize.
// AC-3 works on the core function itself (independent of any later document-level check): the edits the roll submits are
// replayed on roll::applyEdit, which must refuse each protected one with pianoroll.region_locked; planted, the same edit
// applied with the check removed (the region-lock value taken out of the song, MG-3928 reverted) breaks the lock.
#include "mg_test_main.h"
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>

#include <optional>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "midigenesis/core/region_locks.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "region_lock_panel.h"

#include "midigenesis/pianoroll/edit.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {

enum class Edit { KeyPitch, KeyMove, KeyResize, KeyVelocity, KeyDelete, MouseMove, MouseResize, MouseAdd };
const char* editName(Edit e) {
    switch (e) {
        case Edit::KeyPitch: return "key pitch (Up)";
        case Edit::KeyMove: return "key move (Right)";
        case Edit::KeyResize: return "key resize (Alt+Shift+Right)";
        case Edit::KeyVelocity: return "key velocity (=)";
        case Edit::KeyDelete: return "key delete (Delete)";
        case Edit::MouseMove: return "mouse move (drag)";
        case Edit::MouseResize: return "mouse resize (start edge)";
        case Edit::MouseAdd: return "mouse add (draw click)";
    }
    return "?";
}
const Edit kEdits[] = {Edit::KeyPitch,  Edit::KeyMove,   Edit::KeyResize,   Edit::KeyVelocity,
                       Edit::KeyDelete, Edit::MouseMove, Edit::MouseResize, Edit::MouseAdd};

// Whether MG-443 / MG-1559 refuse this edit under a lock that protects `aspect`.
bool expectRefused(const QString& aspect, Edit e) {
    const bool timeEdit = e == Edit::KeyMove || e == Edit::KeyResize || e == Edit::MouseMove || e == Edit::MouseResize;
    const bool attrEdit = e == Edit::KeyPitch || e == Edit::KeyVelocity;
    if (aspect == QLatin1String("time")) return !attrEdit;
    if (aspect == QLatin1String("edit")) return !timeEdit;
    return true;
}

struct Rig {
    QTemporaryDir dir;
    StableId A = 0, n0 = 0;
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    // Records each edit the roll submits and passes it on to the studio's editor (AC-3 replays them on the core).
    struct RecordingSink : roll::EditSink {
        roll::EditSink* inner = nullptr;
        std::vector<std::pair<roll::NoteEdit, roll::EditScope>> seen;
        Status submit(const roll::NoteEdit& edit, const roll::EditScope& scope) override {
            seen.emplace_back(edit, scope);
            return inner->submit(edit, scope);
        }
    } recorder;
    void record() {
        recorder.inner = editor.get();
        view.setEditSink(&recorder);
    }
    explicit Rig(bool workspace) {
        Composition song;
        mtf::fxTrack(song, "A");
        mtf::fxTrack(song, "B");
        A = song.tracks[0].id;
        song.tracks[0].notes = {mtf::fxNote(song, 960, 480, 64)};
        song.tracks[1].notes = {mtf::fxNote(song, 3840, 480, 66)};
        n0 = song.tracks[0].notes[0].id;
        if (workspace && !doc.attachWorkspace(dir.filePath("song"), QStringLiteral("Region locks")).ok()) qFatal("workspace attach failed");
        doc.setComposition(song, QStringLiteral("fixture"));
        view.resize(320, 120);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        (void)editor->setActiveTrack(A);
        view.setViewport(mtf::multiTrackView());  // 8 ticks/px, 8 px rows, pitch 72 at the top
        view.setSnapSettings({false, noteDivision(16)});
    }
    // Through the studio's panel: notes of track A over bar 1 (ticks 0-1920).
    bool lock(const QString& aspect, QString* status) {
        gui::RegionLockPanel panel(&doc);
        auto* scope = panel.findChild<QComboBox*>("regionLockScope");
        auto* track = panel.findChild<QComboBox*>("regionLockTrack");
        auto* aspects = panel.findChild<QComboBox*>("regionLockAspect");
        scope->setCurrentIndex(scope->findData(int(arrange::RegionScope::Note)));
        panel.findChild<QSpinBox*>("regionLockStartBar")->setValue(1);
        panel.findChild<QSpinBox*>("regionLockEndBar")->setValue(1);
        track->setCurrentIndex(track->findData(QVariant::fromValue<qulonglong>(A)));
        aspects->setCurrentIndex(aspects->findData(aspect));
        panel.findChild<QLineEdit*>("regionLockReason")->setText(QStringLiteral("groove approved"));
        const bool ok = panel.addLock();
        *status = panel.statusText();
        return ok;
    }
    const Note* note(const Composition& c) const {
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes)
                if (n.id == n0) return &n;
        return nullptr;
    }
    QPoint body() const {
        const Note* n = note(doc.comp());
        return QPoint(int(view.viewport().xOfTick(n->start + n->duration / 2)), int(view.viewport().yOfPitch(n->pitch) + 3));
    }
    QPoint startEdge() const {
        const Note* n = note(doc.comp());
        return QPoint(int(view.viewport().xOfTick(n->start)) + 1, int(view.viewport().yOfPitch(n->pitch) + 3));
    }
    void drag(QPoint from, QPoint to) {
        QTest::mousePress(&view, Qt::LeftButton, {}, from);
        QMouseEvent ev(QEvent::MouseMove, QPointF(to), view.mapToGlobal(QPointF(to)), Qt::NoButton, Qt::LeftButton, {});
        QApplication::sendEvent(&view, &ev);
        QTest::mouseRelease(&view, Qt::LeftButton, {}, to);
    }
    void run(Edit e) {
        view.setFocus();
        if (e != Edit::MouseAdd) view.adoptSelection({n0});
        switch (e) {
            case Edit::KeyPitch: QTest::keyClick(&view, Qt::Key_Up); break;
            case Edit::KeyMove: QTest::keyClick(&view, Qt::Key_Right); break;
            case Edit::KeyResize: QTest::keyClick(&view, Qt::Key_Right, Qt::AltModifier | Qt::ShiftModifier); break;
            case Edit::KeyVelocity: QTest::keyClick(&view, Qt::Key_Equal); break;
            case Edit::KeyDelete: QTest::keyClick(&view, Qt::Key_Delete); break;
            case Edit::MouseMove: drag(body(), body() + QPoint(40, 0)); break;
            case Edit::MouseResize: drag(startEdge(), startEdge() + QPoint(20, 0)); break;
            case Edit::MouseAdd: {
                view.setTool(RollTool::Draw);
                const QPoint p(int(view.viewport().xOfTick(240)), int(view.viewport().yOfPitch(60) + 3));
                QTest::mouseClick(&view, Qt::LeftButton, {}, p);
                view.setTool(RollTool::Select);
                break;
            }
        }
        QCoreApplication::processEvents();
    }
};

// The protected material of track A in bar 1 as text (notes sorted by start, pitch).
QString bar1(const Composition& c) {
    QStringList out;
    for (const auto& n : c.tracks[0].notes)
        if (n.start < 1920) out << QStringLiteral("%1/%2/%3/%4").arg(n.start).arg(n.duration).arg(n.pitch).arg(n.velocity);
    out.sort();
    return out.join(' ');
}

struct Outcome {
    bool shownChanged = false, storedChanged = false, lockNamed = false, timingWrong = false;
    bool undoReachesLock = true;  // classic: one undo after the edit takes the lock out again (no undo step was added)
    QString message, stored;
};

// Where the song is and how an edit gets there: Delayed is the studio's own way, a store 500 ms after the edit (MG-3934).
enum class Way { Classic, Folder, Delayed };

Outcome probe(Way way, const QString& aspect, Edit e) {
    const bool workspace = way != Way::Classic;
    Outcome o;
    Rig r(workspace);
    if (way == Way::Delayed && !r.doc.setAutosaveOptions({500, 2000}).ok()) {
        o.message = "no delay";
        return o;
    }
    QString status;
    if (!r.lock(aspect, &status)) {
        o.message = "lock not added: " + status;
        return o;
    }
    if (way == Way::Delayed && !r.doc.flushAutosave()) {
        o.message = "lock not stored";
        return o;
    }
    const auto versions = [&] { return r.doc.historyEntries().size(); };
    const auto versionsBefore = workspace ? versions() : 0;
    const QString before = bar1(r.doc.comp());
    QString refused;
    QObject::connect(&r.view, &gui::LayeredRollWidget::editRefused, [&](const QString& code, const QString& msg) { refused = code + ": " + msg; });
    r.run(e);
    o.shownChanged = bar1(r.doc.comp()) != before;
    QString err;
    if (way == Way::Delayed) {
        // Nobody stores: only the delay does. A refused edit leaves nothing waiting and no version behind.
        const bool waits = r.doc.hasPendingEdits();
        if (waits != o.shownChanged) err = "an edit waits that is not shown, or is shown and does not wait";
        QTest::qWait(700);
        if (!QTest::qWaitFor([&] { return !r.doc.hasPendingEdits(); }, 5000)) err = "the edit was not stored after the delay";
        const auto made = versions() - versionsBefore;
        if (made != (o.shownChanged ? 1 : 0)) err = QStringLiteral("%1 new version(s)").arg(made);
        o.timingWrong = !err.isEmpty();
        const auto snap = r.doc.workspaceService()->snapshot("main");
        o.stored = snap.ok() ? bar1(snap.value().envelope.score) : QStringLiteral("(no head)");
    } else if (workspace) {
        (void)r.doc.flushAutosave(&err);
        const auto snap = r.doc.workspaceService()->snapshot("main");
        o.stored = snap.ok() ? bar1(snap.value().envelope.score) : QStringLiteral("(no head)");
    } else {
        const QString path = r.dir.filePath("song.mgproj");
        const Status st = r.doc.save(path);
        gui::StudioDocument back;
        o.stored = st.ok() && back.load(path).ok() ? bar1(back.comp()) : QStringLiteral("(not saved)");
    }
    o.storedChanged = o.stored != before;
    o.message = refused.isEmpty() ? (err.isEmpty() ? r.view.statusText() : err) : refused;
    // FR-002: the id, the kind (time or edit lock; none for a lock of everything) and the reason, all of them.
    o.lockNamed = o.message.contains(QLatin1String("region:rl1")) && o.message.contains(QLatin1String("reason: groove approved")) &&
                  (aspect == QLatin1String("all") || o.message.contains(aspect + QLatin1String(" lock")));
    if (!workspace) {  // FR-003: a refused edit adds no undo step, so the next undo removes the lock added before it
        r.doc.undo();
        const auto left = regionLocksOf(r.doc.comp());
        o.undoReachesLock = left.ok() && left.value().empty();
    }
    if (o.timingWrong) o.message = err;
    return o;
}

// The matrix of one storage mode; returns the cases that differ from MG-443 / MG-1559.
QStringList matrix(Way way) {
    QStringList wrong;
    for (const QString& aspect : {QStringLiteral("all"), QStringLiteral("time"), QStringLiteral("edit")})
        for (Edit e : kEdits) {
            const Outcome o = probe(way, aspect, e);
            const bool refuse = expectRefused(aspect, e);
            const QString line = QStringLiteral("%1 | %2 lock | %3 | shown %4 | stored %5 | lock named %6 | %7")
                                     .arg(way == Way::Classic ? "classic .mgproj" : way == Way::Folder ? "song folder" : "song folder, 500 ms", aspect, editName(e))
                                     .arg(o.shownChanged ? "changed" : "unchanged", o.storedChanged ? "changed" : "unchanged",
                                          o.lockNamed ? "yes" : "no", o.message.left(160));
            qInfo().noquote() << line;
            if (refuse && (o.storedChanged || o.shownChanged || !o.lockNamed)) wrong << "should be refused: " + line;
            if (o.timingWrong) wrong << "stored at the wrong time: " + line;
            if (refuse && !o.undoReachesLock) wrong << "a refused edit added an undo step: " + line;
            if (!refuse && !o.storedChanged) wrong << "should go through: " + line;
        }
    return wrong;
}

}  // namespace

class TestRollRegionLock : public QObject {
    Q_OBJECT
private slots:
    void rollEditsHonourRegionLocksClassic() {  // AC-1
        const QStringList wrong = matrix(Way::Classic);
        QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join('\n')));
    }
    void rollEditsHonourRegionLocksSongFolder() {  // AC-2
        const QStringList wrong = matrix(Way::Folder);
        QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join('\n')));
    }
    void rollEditsHonourRegionLocksDelayed() {  // MG-3934 T005: the same edits, stored by the studio's delay alone
        const QStringList wrong = matrix(Way::Delayed);
        QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join('\n')));
    }
    void rollEditsHonourRegionLocksPlanted() {  // AC-3: on the core function, then with its check removed
        QStringList coreWrong, plantedWrong;
        int replayed = 0;
        for (const QString& aspect : {QStringLiteral("all"), QStringLiteral("time"), QStringLiteral("edit")})
            for (Edit e : kEdits) {
                if (!expectRefused(aspect, e)) continue;
                Rig r(false);
                QString status;
                QVERIFY2(r.lock(aspect, &status), qPrintable(status));
                const Composition before = r.doc.comp();
                r.record();
                r.run(e);
                const QString what = aspect + " lock | " + editName(e);
                if (r.recorder.seen.empty()) {
                    coreWrong << what + ": the roll submitted no edit";
                    continue;
                }
                for (const auto& [edit, scope] : r.recorder.seen) {
                    ++replayed;
                    Composition checked = before;
                    const Status st = roll::applyEdit(checked, edit, scope);
                    if (st.ok() || st.error().code != "pianoroll.region_locked" ||
                        st.error().message.find("region:rl1") == std::string::npos || mg::toJson(checked).dump() != mg::toJson(before).dump())
                        coreWrong << what + ": core answered " + QString::fromStdString(st.ok() ? std::string("ok") : st.error().code);
                    Composition unchecked = before;  // MG-3928 reverted: the edit applied as if no region lock were stored
                    const std::string locks = unchecked.metadata[kRegionLocksKey];
                    unchecked.metadata.erase(kRegionLocksKey);
                    const Status pst = roll::applyEdit(unchecked, edit, scope);
                    unchecked.metadata[kRegionLocksKey] = locks;
                    if (pst.ok() && !regionLockViolations(before, unchecked).empty()) plantedWrong << what + ": went through, lock broken";
                }
            }
        qInfo().noquote() << replayed << "edit(s) replayed on roll::applyEdit;" << plantedWrong.size() << "broke the lock with the check removed";
        QVERIFY2(coreWrong.isEmpty(), qPrintable(coreWrong.join('\n')));
        QVERIFY2(!plantedWrong.isEmpty(), "with the check removed no protected edit broke the lock (the plant proves nothing)");
        QVERIFY2(plantedWrong.join('\n').contains("all lock | key delete (Delete)"), qPrintable(plantedWrong.join('\n')));
    }
};

MG_QTEST_MAIN(test_roll_region_lock, TestRollRegionLock)
#include "test_roll_region_lock.moc"
