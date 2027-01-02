// MG-429 render path selection and fallback through the real widget (offscreen platform: no OpenGL context exists
// here, which is itself one of the fallback conditions). Injected probes cover every refusal reason; the software path
// stays default and fully functional; the drawing routine shared by both paths executes exactly the draw list
// (recording tee == digest) and the raster grab equals that routine's image; hit testing and click selection are
// identical before and after a path change and after a simulated context loss (view, selection and overlays kept);
// an earlier loss keeps Auto on software for the session; MIDIGENESIS_ROLL_RENDER is honoured at construction.
#include "mg_test_main.h"
#include <QPainter>
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "pianoroll_accel.h"
#include "pianoroll_edit.h"
#include "mainwindow.h"
#include "pianoroll_raster.h"
#include "roll_smoke.h"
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
    }
    std::vector<HitResult> hits() const {
        std::vector<HitResult> out;
        std::uint64_t s = 99;
        for (int i = 0; i < 10000; ++i) {
            s = s * 6364136223846793005ULL + 1442695040888963407ULL;
            const std::int64_t x = std::int64_t((s >> 20) % 640), y = std::int64_t((s >> 40) % 240);
            out.push_back(hitTest(*view.scene(), view.layerOrder(), view.viewport(), x, y, HitPolicy::Inspect));
        }
        return out;
    }
};

bool sameHits(const std::vector<HitResult>& a, const std::vector<HitResult>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (!(a[i].top == b[i].top) || a[i].candidates != b[i].candidates) return false;
    return true;
}

}  // namespace

class TestLayeredRollAccel : public QObject {
    Q_OBJECT
private slots:
    void softwareIsDefault();
    void everyRefusalKeepsSoftware();
    void sameDrawingRoutineAndOutput();
    void axisLinesFillRasterPixels();
    void hitsIdenticalAcrossPathsAndContextLoss();
    void environmentPreference();
    void realProbeIsReported();
    void glTurnedOffDrawsSoftware();
    void cleanup() { gui::setOpenGlTurnedOff(false); }
};

void TestLayeredRollAccel::softwareIsDefault() {
    Rig r;
    QCOMPARE(r.view.renderPreference(), RenderPreference::Off);
    QVERIFY(!r.view.isAccelerated());
    QCOMPARE(r.view.renderDecision().reason, std::string("preference_off"));
    QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Rendering: Software rendering (acceleration off).")));
}

void TestLayeredRollAccel::everyRefusalKeepsSoftware() {
    struct Case {
        const char* reason;
        RenderProbe probe;
        RenderPreference pref;
    };
    std::vector<Case> cases;
    RenderProbe p = goodProbe();
    p.moduleAvailable = false;
    cases.push_back({"module_unavailable", p, RenderPreference::On});
    p = goodProbe();
    p.remoteSession = true;
    cases.push_back({"remote_session", p, RenderPreference::On});
    p = goodProbe();
    p.contextCreated = false;
    cases.push_back({"no_context", p, RenderPreference::Auto});
    p = goodProbe();
    p.glMajor = 1;
    p.glMinor = 1;
    cases.push_back({"gl_too_old", p, RenderPreference::On});
    p = goodProbe();
    p.renderer = "GDI Generic";
    p.vendor = "Microsoft Corporation";
    cases.push_back({"software_renderer", p, RenderPreference::Auto});
    p = goodProbe();
    p.contextLostBefore = true;
    cases.push_back({"context_lost", p, RenderPreference::Auto});
    cases.push_back({"preference_off", goodProbe(), RenderPreference::Off});
    QCOMPARE(int(cases.size()), 7);
    for (const Case& c : cases) {
        Rig r;
        const std::string before = toJson(r.doc.comp()).dump();
        r.view.setRenderPreference(c.pref, &c.probe);
        QCOMPARE(r.view.renderDecision().reason, std::string(c.reason));
        QVERIFY(!r.view.isAccelerated());
        QVERIFY(r.view.renderPathText().startsWith(QStringLiteral("Software rendering (")));
        // Fully functional software path: paints and edits (delete one note through the normal key path).
        QVERIFY(!r.view.grab().toImage().isNull());
        r.view.adoptSelection({r.doc.comp().tracks[0].notes[0].id});
        r.view.setFocus();
        QTest::keyClick(&r.view, Qt::Key_Delete);
        QVERIFY(toJson(r.doc.comp()).dump() != before);
        QCOMPARE(r.doc.comp().tracks[0].notes.size(), std::size_t(39));
    }
}

void TestLayeredRollAccel::sameDrawingRoutineAndOutput() {
    Rig r;
    const DrawList list = r.view.currentDrawList();
    QImage a(640, 240, QImage::Format_ARGB32_Premultiplied);
    a.fill(Qt::black);
    RecordingBackend rec;
    {
        QPainter p(&a);
        gui::paintRollFrame(p, list, &rec);  // the routine the accelerated surface calls in paintGL
    }
    QCOMPARE(rec.log(), list.digest());       // exactly the draw list's commands
    // The raster widget paints the same routine: its grab equals the routine's image.
    const QImage b = r.view.grab().toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
    QCOMPARE(b.size(), a.size());
    QVERIFY(b == a);
}

// MG-429 T012: an axis-aligned line is filled as exactly the pixels the raster engine's aliased drawLine covers (the
// OpenGL engine strokes such a line one pixel left/up, rectangle fills are identical on both engines).
void TestLayeredRollAccel::axisLinesFillRasterPixels() {
    struct L {
        int x1, y1, x2, y2;
    };
    const L lines[] = {{10, 0, 10, 39}, {10, 39, 10, 0}, {0, 7, 59, 7}, {59, 7, 0, 7}, {25, 5, 25, 5}, {30, 3, 30, 30}, {3, 20, 50, 20}};
    int checked = 0;
    for (int width : {1, 2, 3}) {
        for (const L& l : lines) {
            QImage stroked(64, 48, QImage::Format_ARGB32_Premultiplied), filled(64, 48, QImage::Format_ARGB32_Premultiplied);
            stroked.fill(Qt::white);
            filled.fill(Qt::white);
            {
                QPainter p(&stroked);
                p.setRenderHint(QPainter::Antialiasing, false);
                p.setPen(QPen(Qt::black, width));
                p.drawLine(l.x1, l.y1, l.x2, l.y2);
            }
            const auto r = gui::axisLineRect(LineCmd{l.x1, l.y1, l.x2, l.y2}, width);
            QVERIFY(r.has_value());
            {
                QPainter p(&filled);
                p.fillRect(*r, Qt::black);
            }
            if (stroked != filled) qWarning("width %d line %d,%d-%d,%d differs", width, l.x1, l.y1, l.x2, l.y2);
            QVERIFY(stroked == filled);
            ++checked;
        }
    }
    QCOMPARE(checked, 21);
    QVERIFY(!gui::axisLineRect(LineCmd{0, 0, 5, 5}, 1).has_value());  // diagonal lines keep drawLine
}

void TestLayeredRollAccel::hitsIdenticalAcrossPathsAndContextLoss() {
    Rig r;
    const std::vector<HitResult> software = r.hits();
    // Select a note by clicking it on the software path.
    const NoteItem& n = r.view.scene()->tracks()[0].items[3];
    const PixelRect pr = r.view.viewport().noteRect(n);
    const QPoint at(int(pr.x + pr.w / 2), int(pr.y + pr.h / 2));
    QTest::mouseClick(&r.view, Qt::LeftButton, Qt::NoModifier, at);
    const std::vector<StableId> selSoftware = r.view.gesture().selectedIds();
    QVERIFY(!selSoftware.empty());
    // Ask for the accelerated path with an injected good probe. Offscreen has no real OpenGL: the surface (when the
    // module is built) fails to initialise and the roll falls back; either way, hits and clicks are identical.
    const RenderProbe good = goodProbe();
    r.view.setRenderPreference(RenderPreference::On, &good);
    QCoreApplication::processEvents();
    r.view.repaint();
    QCoreApplication::processEvents();
    qInfo("MG-429 after On with a good probe on platform %s: accelerated %d, decision %s", qPrintable(QGuiApplication::platformName()),
          int(r.view.isAccelerated()), r.view.renderDecision().reason.c_str());
    QVERIFY(sameHits(software, r.hits()));
    r.view.adoptSelection({});
    QTest::mouseClick(&r.view, Qt::LeftButton, Qt::NoModifier, at);
    QCOMPARE(r.view.gesture().selectedIds(), selSoftware);
    // Simulated context loss: software, reason context_lost, view and selection unchanged, Auto stays software.
    const Viewport vp = r.view.viewport();
    Composition cand = r.doc.comp();
    cand.tracks[0].notes[0].pitch += 1;
    QVERIFY(r.view.setProposalPreview(diffProposal(r.doc.comp(), cand).value(), {}));
    r.view.simulateContextLossForTest();
    QVERIFY(r.view.hasProposalPreview());  // overlays live in the roll, not in the surface
    QVERIFY(!r.view.isAccelerated());
    QCOMPARE(r.view.renderDecision().reason, std::string("context_lost"));
    QCOMPARE(r.view.viewport(), vp);
    QCOMPARE(r.view.gesture().selectedIds(), selSoftware);
    QVERIFY(sameHits(software, r.hits()));
    r.view.setRenderPreference(RenderPreference::Auto, &good);
    QCOMPARE(r.view.renderDecision().reason, std::string("context_lost"));
    QVERIFY(!r.view.grab().toImage().isNull());
}

void TestLayeredRollAccel::environmentPreference() {
    qputenv("MIDIGENESIS_ROLL_RENDER", "auto");
    {
        gui::LayeredRollWidget w;
        QCOMPARE(w.renderPreference(), RenderPreference::Auto);
        QVERIFY(!w.renderDecision().reason.empty());
        QVERIFY(w.renderDecision().reason != "preference_off");
    }
    qputenv("MIDIGENESIS_ROLL_RENDER", "bogus");
    {
        gui::LayeredRollWidget w;
        QCOMPARE(w.renderPreference(), RenderPreference::Off);
    }
    qunsetenv("MIDIGENESIS_ROLL_RENDER");
}

void TestLayeredRollAccel::realProbeIsReported() {
    const RenderProbe p = gui::probeRendering(true);
    qInfo("MG-429 probe on this test platform (%s): %s", qPrintable(QGuiApplication::platformName()),
          qPrintable(gui::describeProbe(p)));
#if defined(MG_HAVE_QT_OPENGL)
    QVERIFY(p.moduleAvailable);
#else
    QVERIFY(!p.moduleAvailable);
#endif
    const BackendDecision d = decideBackend(RenderPreference::Auto, p);
    qInfo("MG-429 Auto decision here: %s (%s)", d.reason.c_str(), d.text.c_str());
}

// MG-2329: the check of --smoke-roll --no-gl in the studio window: software, its reason, a drawn frame and no context.
void TestLayeredRollAccel::glTurnedOffDrawsSoftware() {
    gui::setOpenGlTurnedOff(true);
    const int contexts = gui::probeContextAttempts();
    QTemporaryDir dir;
    gui::MainWindow::Options o;
    o.settingsFile = dir.filePath("settings.ini");
    o.journalPath = dir.filePath("recovery.mgj");
    o.libraryPath = dir.filePath("library.sqlite");
    o.extensionDir = dir.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    gui::MainWindow w(o);
    w.resize(1400, 900);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    gui::StudioShell* studio = w.studioShell();
    QVERIFY(studio && studio->layeredRoll());
    gui::LayeredRollWidget& roll = *studio->layeredRoll();
    QCOMPARE(roll.renderDecision().reason, std::string("gl_turned_off"));  // from its first moment, with the preference off
    const RenderProbe good = goodProbe();
    roll.setRenderPreference(RenderPreference::On, &good);  // the person asks for acceleration on a machine that has it
    QCOMPARE(gui::runRollSmoke(&w), 0);
    QCOMPARE(w.document()->comp().tracks.size(), std::size_t(2));
    QVERIFY(roll.isVisible() && roll.paintedFrames() >= 1);
    QCOMPARE(roll.renderPathText(), QStringLiteral("Software rendering (OpenGL turned off at start)"));
    QVERIFY(!roll.renderSurface());
    roll.setRenderPreference(RenderPreference::On);  // with the real probe: it makes no context either
    QCOMPARE(roll.renderDecision().reason, std::string("gl_turned_off"));
    QVERIFY(!gui::probeRendering(true).contextCreated);
    QCOMPARE(gui::probeContextAttempts(), contexts);
    // a roll that never paints, and no window at all: the check fails
    w.hide();
    QCoreApplication::processEvents();
    QCOMPARE(gui::runRollSmoke(&w, 300), 1);
    QCOMPARE(gui::runRollSmoke(nullptr, 300), 1);
    // without the switch everything is as before
    gui::setOpenGlTurnedOff(false);
    roll.setRenderPreference(RenderPreference::Off);
    QCOMPARE(roll.renderDecision().reason, std::string("preference_off"));
}

MG_QTEST_MAIN(test_layered_roll_accel, TestLayeredRollAccel)
#include "test_layered_roll_accel.moc"
