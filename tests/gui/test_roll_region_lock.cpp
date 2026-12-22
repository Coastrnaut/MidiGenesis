// MG-3928: region locks on the layered roll's own edit path (found by the lead check of 2026-12-22, beside MG-443 and
// MG-1559).
// A region lock is added through the studio's Region locks panel (Notes of track A over bar 1, protecting everything, the
// time only or the edits only). Then each roll edit is made on a protected note through real widget input, by keyboard
// (Up, Right, Alt+Shift+Right, =, Delete) and by mouse (drag the body, drag the start edge, click with the draw tool),
// in a classic song saved as .mgproj and in a song folder (workspace). For every case the test records whether the edit
// reached the song shown, whether the refusal names the lock, and what is on disk afterwards (the .mgproj read back, or the
// workspace head). Expected (MG-443, MG-1559): "all" refuses every edit; "time" refuses move, resize, delete and add and
// allows pitch and velocity; "edit" refuses pitch, velocity, delete and add and allows move and resize.
// Planted (AC-3): a test-only edit sink applies the edit as before MG-3928, on a copy without the stored region locks
// that are then put back; the classic matrix must then report broken locks.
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
    // The edit applied without the region-lock check (MG-3928 reverted): the stored locks are taken out, the edit is
    // applied, and the locks are put back, through the document's own commit.
    struct UncheckedSink : roll::EditSink {
        gui::StudioDocument* doc = nullptr;
        Status submit(const roll::NoteEdit& edit, const roll::EditScope& scope) override {
            QString err;
            const bool ok = doc->apply(QStringLiteral("unchecked"), [&](Composition& c) {
                const auto it = c.metadata.find(kRegionLocksKey);
                const std::optional<std::string> locks = it == c.metadata.end() ? std::nullopt : std::optional<std::string>(it->second);
                c.metadata.erase(kRegionLocksKey);
                Status st = roll::applyEdit(c, edit, scope);
                if (locks) c.metadata[kRegionLocksKey] = *locks;
                return st;
            }, &err);
            return ok ? okStatus() : Status::fail("pianoroll.apply_failed", err.toStdString());
        }
    } unchecked;
    void plantUnchecked() {
        unchecked.doc = &doc;
        view.setEditSink(&unchecked);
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
    bool shownChanged = false, storedChanged = false, lockNamed = false;
    QString message, stored;
};

Outcome probe(bool workspace, const QString& aspect, Edit e, bool planted = false) {
    Outcome o;
    Rig r(workspace);
    if (planted) r.plantUnchecked();
    QString status;
    if (!r.lock(aspect, &status)) {
        o.message = "lock not added: " + status;
        return o;
    }
    const QString before = bar1(r.doc.comp());
    QString refused;
    QObject::connect(&r.view, &gui::LayeredRollWidget::editRefused, [&](const QString& code, const QString& msg) { refused = code + ": " + msg; });
    r.run(e);
    o.shownChanged = bar1(r.doc.comp()) != before;
    QString err;
    if (workspace) {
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
    o.lockNamed = o.message.contains(QLatin1String("rl1")) || o.message.contains(QLatin1String("groove approved"));
    return o;
}

// The matrix of one storage mode; returns the cases that differ from MG-443 / MG-1559.
QStringList matrix(bool workspace, bool planted) {
    QStringList wrong;
    for (const QString aspect : {QStringLiteral("all"), QStringLiteral("time"), QStringLiteral("edit")})
        for (Edit e : kEdits) {
            const Outcome o = probe(workspace, aspect, e, planted);
            const bool refuse = expectRefused(aspect, e);
            const QString line = QStringLiteral("%1%2 | %3 lock | %4 | shown %5 | stored %6 | lock named %7 | %8")
                                     .arg(planted ? "planted | " : "", workspace ? "song folder" : "classic .mgproj", aspect, editName(e))
                                     .arg(o.shownChanged ? "changed" : "unchanged", o.storedChanged ? "changed" : "unchanged",
                                          o.lockNamed ? "yes" : "no", o.message.left(160));
            qInfo().noquote() << line;
            if (refuse && (o.storedChanged || o.shownChanged || !o.lockNamed)) wrong << "should be refused: " + line;
            if (!refuse && !o.storedChanged) wrong << "should go through: " + line;
        }
    return wrong;
}

}  // namespace

class TestRollRegionLock : public QObject {
    Q_OBJECT
private slots:
    void rollEditsHonourRegionLocksClassic() {  // AC-1
        const QStringList wrong = matrix(false, false);
        QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join('\n')));
    }
    void rollEditsHonourRegionLocksSongFolder() {  // AC-2
        const QStringList wrong = matrix(true, false);
        QVERIFY2(wrong.isEmpty(), qPrintable(wrong.join('\n')));
    }
    void rollEditsHonourRegionLocksPlanted() {  // AC-3: the edit step without the check
        const QStringList wrong = matrix(false, true);
        qInfo().noquote() << wrong.size() << "case(s) wrong with the check removed";
        QVERIFY2(!wrong.isEmpty(), "the classic matrix passed with the region-lock check removed");
        QVERIFY(wrong.join('\n').contains(QLatin1String("should be refused: planted | classic .mgproj | all lock")));
    }
};

MG_QTEST_MAIN(test_roll_region_lock, TestRollRegionLock)
#include "test_roll_region_lock.moc"
