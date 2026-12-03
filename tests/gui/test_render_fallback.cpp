// MG-549 render fallback through the real widget. Context loss and remote sessions are SIMULATED (offscreen platform,
// no OpenGL context; the GL surface is not created so the decision logic runs without one): a drag that spans a
// simulated context loss commits exactly the edit of a raster-only control run and leaves selection, viewport and the
// accessible note list equal; a remote session that starts later (injected reader) switches the roll to software
// within the 2 s check; exactly one renderFallback per accelerated -> software transition and none with the preference
// Off; the accessible description names the path; the studio posts the fallback as a polite alert. Real GPU resets and
// Remote Desktop sessions remain owner-pending.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "accessible_alerts.h"
#include "document.h"
#include "mainwindow.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {

RenderProbe goodProbe() {
    RenderProbe p;
    p.moduleAvailable = true;
    p.contextCreated = true;
    p.glMajor = 4;
    p.glMinor = 6;
    p.renderer = "Injected Test GPU";
    p.vendor = "Injected";
    return p;
}

struct Rig {
    Composition song;
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    Rig() {
        Track& t = mtf::fxTrack(song, "A");
        for (int i = 0; i < 40; ++i) t.notes.push_back(mtf::fxNote(song, Tick(i) * 240, 360, 55 + (i * 7) % 20));
        doc.setComposition(song, QStringLiteral("fixture"));
        view.resize(640, 240);
        view.show();
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        Viewport vp = view.viewport();
        vp.rowHeight = 8;
        vp.zoom = {1, 8};
        vp.scrollY = std::int64_t(127 - 78) * vp.rowHeight;
        view.setViewport(vp);
        view.setGlSurfaceEnabledForTest(false);  // simulated: decision logic without a real context
    }
    QPoint centreOf(std::size_t item) const {
        const NoteItem& n = view.scene()->tracks()[0].items[item];
        const PixelRect pr = view.viewport().noteRect(n);
        return QPoint(int(pr.x + pr.w / 2), int(pr.y + pr.h / 2));
    }
    // Press on a note, move in steps, optionally lose the context half-way, release.
    void drag(QPoint from, bool loseContext) {
        QTest::mousePress(&view, Qt::LeftButton, Qt::NoModifier, from);
        QPoint at = from;
        for (int i = 0; i < 6; ++i) {
            at += QPoint(8, 0);
            QMouseEvent move(QEvent::MouseMove, QPointF(at), view.mapToGlobal(QPointF(at)), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
            QCoreApplication::sendEvent(&view, &move);
            if (loseContext && i == 2) view.simulateContextLossForTest();
        }
        QTest::mouseRelease(&view, Qt::LeftButton, Qt::NoModifier, at);
    }
};

std::string notesText(const Composition& c) { return toJson(c).dump(); }

}  // namespace

class TestRenderFallback : public QObject {
    Q_OBJECT
private slots:
    void dragAcrossContextLossCommitsSameEdit() {
        // Control: raster only.
        Rig control;
        const QPoint at = control.centreOf(3);
        control.drag(at, false);
        const std::string expected = notesText(control.doc.comp());
        QVERIFY(expected != notesText(control.song));  // the drag moved a note
        // Accelerated (injected), context lost in the middle of the drag.
        Rig r;
        const RenderProbe good = goodProbe();
        r.view.setRenderPreference(RenderPreference::On, &good);
        QCOMPARE(r.view.renderDecision().path, RenderPath::Accelerated);
        QSignalSpy fallback(&r.view, &gui::LayeredRollWidget::renderFallback);
        r.drag(r.centreOf(3), true);
        QCOMPARE(r.view.renderDecision().path, RenderPath::Software);
        QCOMPARE(r.view.renderDecision().reason, std::string("context_lost"));
        QCOMPARE(notesText(r.doc.comp()), expected);                 // same committed edit
        QCOMPARE(r.view.gesture().selectedIds(), control.view.gesture().selectedIds());
        QCOMPARE(r.view.viewport(), control.view.viewport());
        QVERIFY(r.view.accessibleNoteList().notes == control.view.accessibleNoteList().notes);
        QCOMPARE(fallback.count(), 1);
        QVERIFY(fallback.at(0).at(0).toString().contains(QStringLiteral("the graphics context was lost")));
        QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Rendering: Software rendering")));
        // A second loss while already on software: no new notice.
        r.view.simulateContextLossForTest();
        QCOMPARE(fallback.count(), 1);
    }

    void remoteSessionStartingLaterFallsBack() {
        Rig r;
        bool remote = false;
        r.view.setRemoteSessionReaderForTest([&remote] { return remote; });
        const RenderProbe good = goodProbe();
        r.view.setRenderPreference(RenderPreference::Auto, &good);
        QCOMPARE(r.view.renderDecision().path, RenderPath::Accelerated);
        QSignalSpy fallback(&r.view, &gui::LayeredRollWidget::renderFallback);
        QTest::qWait(300);
        QCOMPARE(r.view.renderDecision().path, RenderPath::Accelerated);  // still local: nothing changes
        remote = true;
        QElapsedTimer t;
        t.start();
        QTRY_COMPARE_WITH_TIMEOUT(r.view.renderDecision().reason, std::string("remote_session"), 3000);
        std::printf("MG-549 simulated remote session detected after %lld ms (check interval %d ms)\n",
                    static_cast<long long>(t.elapsed()), kRemoteRecheckMs);
        QCOMPARE(r.view.renderDecision().path, RenderPath::Software);
        QCOMPARE(fallback.count(), 1);
        QVERIFY(fallback.at(0).at(0).toString().contains(QStringLiteral("remote desktop")));
        // Back to local: no automatic return to acceleration.
        remote = false;
        QTest::qWait(2300);
        QCOMPARE(r.view.renderDecision().path, RenderPath::Software);
    }

    void preferenceOffIsSilent() {
        Rig r;
        bool remote = true;
        r.view.setRemoteSessionReaderForTest([&remote] { return remote; });
        QSignalSpy fallback(&r.view, &gui::LayeredRollWidget::renderFallback);
        r.view.setRenderPreference(RenderPreference::Off, nullptr);
        r.view.recheckRenderEnvironment();
        r.view.simulateContextLossForTest();
        QCOMPARE(fallback.count(), 0);
        QCOMPARE(r.view.renderDecision().reason, std::string("preference_off"));
    }

    void studioPostsAlert() {
        QTemporaryDir d;
        gui::MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        gui::MainWindow w(o);
        QVERIFY(w.studioShell() && w.studioShell()->layeredRoll());
        gui::LayeredRollWidget* roll = w.studioShell()->layeredRoll();
        roll->setGlSurfaceEnabledForTest(false);
        const RenderProbe good = goodProbe();
        roll->setRenderPreference(RenderPreference::On, &good);
        roll->simulateContextLossForTest();
        QVERIFY(!w.alertCenter()->history().empty());
        const gui::Alert& a = w.alertCenter()->history().back();
        QCOMPARE(a.kind, gui::AlertKind::Rendering);
        QCOMPARE(a.level, gui::AlertLevel::Polite);
        QVERIFY(a.text.startsWith(QStringLiteral("Piano roll drawing switched to software rendering")));
    }
};

MG_QTEST_MAIN(test_render_fallback, TestRenderFallback)
#include "test_render_fallback.moc"
