// MG-534 display scaling (offscreen). CTest runs this executable four times with QT_SCALE_FACTOR 1, 1.25, 1.5 and 2
// (test_dpi_scaling_100/125/150/200); each run first proves the scale was applied (device pixel ratio). At each scale:
// the studio's default layout (1280x800 logical, every tabbed panel raised in turn) has no clipped control at the
// normal and a 1.5x application font; clicks on the legacy piano roll, the piano key strip and the arrangement
// timeline select the item drawn under the pointer, and the rendered pixel at that point (times the device pixel
// ratio) shows the item. Toolkit scaling on the offscreen platform; real monitors are owner-pending.
#include "mg_test_main.h"
#include <QApplication>
#include <QDockWidget>
#include <QImage>
#include <QPushButton>
#include <QTemporaryDir>
#include <QApplication>
#include <QDir>
#include <QtTest>
#include <cmath>

#include "clip_scan.h"
#include "document.h"
#include "editors.h"
#include "key_audition.h"
#include "mainwindow.h"
#include "midigenesis/qt/transport.h"
#include "midigenesis/timeline/lanes.h"
#include "midigenesis/timeline/selection.h"
#include "timeline_view.h"

using namespace mg;
using namespace mg::gui;

namespace {

double requestedScale() {
    bool ok = false;
    const double f = qEnvironmentVariable("QT_SCALE_FACTOR").toDouble(&ok);
    return ok && f > 0 ? f : 1.0;
}
QString label() { return QString("[scale %1%]").arg(int(requestedScale() * 100 + 0.5)); }

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}

Composition song() {
    Composition c;
    c.title = "DPI fixture";
    c.sections = {Section{"Intro", "intro", 0, 4, 0.3, 0.3, false}, Section{"Verse", "verse", 4, 4, 0.5, 0.5, false},
                  Section{"Chorus", "chorus", 8, 4, 0.8, 0.6, false}};
    for (int t = 0; t < 3; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "Lead" : t == 1 ? "Bass" : "Pad";
        tr.channel = t;
        for (int bar = 0; bar < 12; ++bar) tr.notes.push_back({c.allocateId(), Tick(bar) * 1920, 960, 60 - 7 * t + bar % 5, 90});
        c.tracks.push_back(tr);
    }
    return c;
}

void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}

QStringList render(const QList<ClipFinding>& fs) {
    QStringList out;
    for (const auto& f : fs)
        out << QString("%1: %2x%3 < %4x%5 (%6)").arg(f.path).arg(f.actual.width()).arg(f.actual.height()).arg(f.needed.width()).arg(f.needed.height()).arg(f.reason);
    return out;
}

QColor pixelAt(QWidget* w, QPointF logical) {
    const QImage img = w->grab().toImage();
    const qreal dpr = img.devicePixelRatio();
    return img.pixelColor(QPoint(int(logical.x() * dpr), int(logical.y() * dpr)));
}

// The item's colour, with a little room for rounding.
bool sameColour(const QColor& a, const QColor& b) {
    return std::abs(a.red() - b.red()) + std::abs(a.green() - b.green()) + std::abs(a.blue() - b.blue()) <= 6;
}

}  // namespace

class TestDpiScaling : public QObject {
    Q_OBJECT
private slots:
    void scaleIsApplied() {
        QWidget w;
        w.resize(100, 100);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        const double dpr = w.devicePixelRatioF();
        qInfo().noquote() << label() << "device pixel ratio" << dpr;
        QVERIFY(std::abs(dpr - requestedScale()) < 1e-6);
    }

    void noClippedControls_data() {
        QTest::addColumn<double>("fontFactor");
        QTest::newRow("font x1") << 1.0;
        QTest::newRow("font x1.5") << 1.5;
    }
    void noClippedControls() {
        QFETCH(double, fontFactor);
        const QFont original = QApplication::font();
        QFont f = original;
        f.setPointSizeF(original.pointSizeF() * fontFactor);
        QApplication::setFont(f);
        {
            QTemporaryDir d;
            MainWindow w(opts(d));
            w.resize(1280, 800);
            w.show();
            QVERIFY(QTest::qWaitForWindowExposed(&w));
            w.document()->setComposition(song(), "dpi");
            settle();
            QList<ClipFinding> all = clipFindings(&w);
            int scanned = clipScannedCount(&w);
            for (auto* dock : w.findChildren<QDockWidget*>()) {
                if (!dock->isVisible() && w.tabifiedDockWidgets(dock).isEmpty()) continue;
                if (w.tabifiedDockWidgets(dock).isEmpty()) continue;
                dock->raise();
                settle();
                all += clipFindings(dock);
                scanned += clipScannedCount(dock);
            }
            // The default layout must fit the 1280x800 logical window: a taller minimum would push controls off a
            // 1280x800 screen (a 1920x1200 laptop at 150%).
            const QSize minWin = w.minimumSizeHint();
            for (auto* dock : w.findChildren<QDockWidget*>())
                if (dock->isVisible() && dock->minimumSizeHint().height() > 400)  // only docks that could push the window
                    qInfo().noquote() << label() << "dock" << dock->objectName() << "area" << int(w.dockWidgetArea(dock)) << "minimum"
                                      << dock->minimumSizeHint().width() << "x" << dock->minimumSizeHint().height();
            if (minWin.height() > 800 || minWin.width() > 1280)
                all << ClipFinding{QStringLiteral("MainWindow"), QSize(1280, 800), minWin, QStringLiteral("default layout larger than 1280x800")};
            const QStringList lines = render(all);
            for (const auto& l : lines) qWarning().noquote() << label() << "clipped:" << l;
            qInfo().noquote() << label() << QString("font x%1: %2 controls judged, %3 clipped, window %4x%5 logical")
                                                .arg(fontFactor)
                                                .arg(scanned)
                                                .arg(all.size())
                                                .arg(w.width())
                                                .arg(w.height());
            QVERIFY(scanned > 100);
            QVERIFY2(all.isEmpty(), qPrintable(lines.join("\n")));
        }
        QApplication::setFont(original);
    }

    void plantedClipIsReported() {
        QWidget root;
        auto* b = new QPushButton("A rather long button caption", &root);
        b->setGeometry(0, 0, 20, 10);  // far below its minimum size
        root.show();
        QVERIFY(QTest::qWaitForWindowExposed(&root));
        const auto fs = clipFindings(&root);
        QCOMPARE(fs.size(), 1);
        QCOMPARE(fs.front().reason, QString("below minimum size"));
    }

    void legacyRollHitTest() {
        StudioDocument doc;
        doc.setComposition(song(), "dpi");
        PianoRollWidget roll(&doc);
        roll.resize(900, 400);
        roll.setTrack(doc.comp().tracks[0].id);
        roll.show();
        QVERIFY(QTest::qWaitForWindowExposed(&roll));
        int probes = 0;
        for (std::size_t i : {std::size_t(0), std::size_t(1), std::size_t(2)}) {
            const Note& n = doc.comp().tracks[0].notes[i];
            const QPointF tl = roll.notePos(n.start, n.pitch);
            const QPointF centre(tl.x() + n.duration * roll.pxPerTick() / 2.0, tl.y() + roll.noteHeight() / 2.0);
            if (centre.x() >= roll.width() || centre.y() >= roll.height() || centre.y() < 0) continue;
            const QColor bg = pixelAt(&roll, QPointF(centre.x(), centre.y() - roll.noteHeight() * 3));  // rows above: background
            const QColor px = pixelAt(&roll, centre);
            QVERIFY2(px != bg, qPrintable(label() + " note pixel equals background"));
            // MG-534 FR-004: the note's own colour, a quarter into the note (its centre lies on a beat line).
            const QColor base = roll.palette().base().color(), ink = roll.palette().highlight().color();
            const double a = (80 + n.velocity) / 255.0;
            const auto mix = [a](int under, int over) { return int(std::lround(under * (1 - a) + over * a)); };
            const QColor want(mix(base.red(), ink.red()), mix(base.green(), ink.green()), mix(base.blue(), ink.blue()));
            const QColor got = pixelAt(&roll, QPointF(tl.x() + n.duration * roll.pxPerTick() / 4.0, centre.y()));
            QVERIFY2(sameColour(got, want), qPrintable(label() + " note pixel " + got.name() + " vs " + want.name()));
            QTest::mouseClick(&roll, Qt::LeftButton, Qt::NoModifier, centre.toPoint());
            QCOMPARE(roll.selected(), n.id);
            ++probes;
        }
        QVERIFY(probes >= 2);
        qInfo().noquote() << label() << "legacy roll:" << probes << "notes hit and drawn at their positions";
    }

    void keyStripHitTest() {
        StudioDocument doc;
        doc.setComposition(song(), "dpi");
        qt::TransportService transport(false);
        KeyAuditioner aud(&doc, &transport, [] { return nullptr; }, [&doc] { return doc.comp().tracks[0].id; });
        KeyAuditionStrip strip(&aud);
        strip.setRowMapping(84, 12);
        strip.resize(44, 400);
        strip.show();
        QVERIFY(QTest::qWaitForWindowExposed(&strip));
        for (int pitch : {84, 77, 60}) {
            const int y = strip.yOfPitch(pitch) + 6;
            QCOMPARE(strip.pitchAtY(y), pitch);
            QTest::mousePress(&strip, Qt::LeftButton, Qt::NoModifier, QPoint(20, y));
            QCOMPARE(strip.focusedPitch(), pitch);
            QTest::mouseRelease(&strip, Qt::LeftButton, Qt::NoModifier, QPoint(20, y));
        }
        // Rendered: a white key row (C4) and the black key row above it (C#4) differ at the scaled position.
        QVERIFY(pixelAt(&strip, QPointF(6, strip.yOfPitch(60) + 6)) != pixelAt(&strip, QPointF(6, strip.yOfPitch(61) + 6)));
        // MG-534 FR-004: and each shows its own colour (D4 and C#4 carry no label and no focus outline).
        QVERIFY(sameColour(pixelAt(&strip, QPointF(20, strip.yOfPitch(62) + 6)), strip.palette().base().color()));
        QVERIFY(sameColour(pixelAt(&strip, QPointF(20, strip.yOfPitch(61) + 6)), strip.palette().text().color()));
        qInfo().noquote() << label() << "key strip: 3 keys hit";
    }

    void timelineHitTest() {
        StudioDocument doc;
        doc.setComposition(song(), "dpi");
        tl::SharedSelection sel;
        ArrangementTimelineView view(&doc);
        view.setSelectionModel(&sel);
        view.resize(760, 220);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const auto& lay = view.layout();
        const auto cv = lay.canvasViewport(view.viewport());
        // Rendered (before any click, so no selection band covers them): near each marker's lower left corner, inside it
        // and below its label, the pixel at the scaled position is the marker fill.
        for (std::size_t i = 0; i < view.markers().size(); ++i) {
            const auto& m = view.markers()[i];
            const QColor want = [&] {
                const auto dl = view.currentDrawList();
                for (const auto& b : dl.batches)
                    if (b.layer == roll::DrawLayer::Active)
                        for (const auto& r : b.rects)
                            if (r.y == lay.markerRowY()) {
                                const auto& f = dl.styles[b.style].fill;
                                return QColor(f.r, f.g, f.b);
                            }
                return QColor();
            }();
            const QPointF inside(lay.headerWidth + cv.xOfTick(m.begin) + 4, lay.markerRowY() + lay.markerRowHeight - 4);
            const QColor got = pixelAt(&view, inside);
            QVERIFY2(std::abs(got.red() - want.red()) + std::abs(got.green() - want.green()) + std::abs(got.blue() - want.blue()) <= 6,
                     qPrintable(label() + " marker pixel " + got.name() + " vs fill " + want.name()));
        }
        for (std::size_t i = 0; i < view.markers().size(); ++i) {
            const auto& m = view.markers()[i];
            const int cx = int(lay.headerWidth + (cv.xOfTick(m.begin) + cv.xOfTick(m.end)) / 2);
            QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, QPoint(cx, lay.markerRowY() + lay.markerRowHeight / 2));
            QCOMPARE(view.focusedMarker(), std::optional<std::size_t>(i));
        }
        for (std::size_t lane = 0; lane < 3; ++lane) {
            QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, QPoint(10, tl::laneTop(lay, lane) + lay.laneHeight / 2));
            QCOMPARE(sel.activeTrack(), doc.comp().tracks[lane].id);
        }
        // Rendered: the centre of the first clip of lane 1 shows the clip, not the lane background.
        const auto& clip = view.timeline()->lanes()[1].clips.front();
        const auto r = tl::clipRect(clip, cv, tl::laneTop(lay, 1), lay.laneHeight);
        const QPointF centre(lay.headerWidth + r.x + r.w / 2.0, r.y + 3);
        const QPointF outside(lay.headerWidth + r.x + r.w / 2.0, tl::laneTop(lay, 1) + 1);
        QVERIFY(pixelAt(&view, centre) != pixelAt(&view, outside));
        qInfo().noquote() << label() << "timeline:" << view.markers().size() << "markers and 3 lanes hit; clip drawn at its rectangle";
    }
};

// Text cues and text sizes need real glyphs: the offscreen platform ships no fonts, so the Windows font folder is
// used when present (otherwise text draws nothing and every text badge would look identical).
MG_TEST_MAIN_ARGS(test_dpi_scaling, int argc, char** argv) {
    if (qEnvironmentVariableIsEmpty("QT_QPA_FONTDIR")) {
        const QString fonts = qEnvironmentVariable("SystemRoot") + QStringLiteral("/Fonts");
        if (QDir(fonts).exists()) qputenv("QT_QPA_FONTDIR", fonts.toUtf8());
    }
    QApplication app(argc, argv);
    TestDpiScaling test;
    QTEST_SET_MAIN_SOURCE_PATH
    return QTest::qExec(&test, argc, argv);
}
#include "test_dpi_scaling.moc"
