// MG-2558 (specs/2558-mg-2558-extends-mg-534-dpi-scaling): MG-534's display-scaling suite extended. CTest runs the
// slots with QT_SCALE_FACTOR 1, 1.25, 1.5 and 2 (offscreen toolkit scaling; real monitors stay owner-pending). Each slot
// first proves the scale was applied.
// - denseRollScreen (AC-1): a 16-track song on the Studio 2.0 piano roll screen (Edit page) has no clipped control at
//   the normal and a 1.5x font.
// - namesAtScale (AC-2): MG-529's naming scan over every workspace page, plus name.elided: no spoken name is a caption
//   cut to fit the scaled layout.
// - boundaryClick (AC-3, run at 125 %): clicks around the boundary of two adjacent 1/16 notes follow the tie rule on
//   the layered and the legacy piano roll (half-open spans; the exact boundary belongs to the later note).
// Each has a planted variant that MG-534's passed behaviour misses.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QDir>
#include <QDockWidget>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <QtTest>

#include <cmath>
#include <functional>

#include "accessible_naming.h"
#include "clip_scan.h"
#include "document.h"
#include "editors.h"
#include "mainwindow.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/shell/presentation.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
double requestedScale() {
    bool ok = false;
    const double f = qEnvironmentVariable("QT_SCALE_FACTOR").toDouble(&ok);
    return ok && f > 0 ? f : 1.0;
}
QString label() { return QStringLiteral("[scale %1%]").arg(int(requestedScale() * 100 + 0.5)); }
bool scaleApplied() {
    QWidget w;
    w.resize(50, 50);
    w.show();
    if (!QTest::qWaitForWindowExposed(&w)) return false;
    qInfo().noquote() << label() << "device pixel ratio" << w.devicePixelRatioF();
    return std::abs(w.devicePixelRatioF() - requestedScale()) < 1e-6;
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
MainWindow::Options opts(QTemporaryDir& d, bool studio2) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    if (studio2) o.shell = QStringLiteral("studio2");
    return o;
}
// 16 tracks with long names, 64 notes each; the second half of each track is a run of adjacent 1/16 notes.
Composition denseSong() {
    Composition c;
    c.title = "Dense scaling fixture";
    for (int t = 0; t < 16; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = "Track " + std::to_string(t + 1) + " with a long descriptive name for scaling";
        tr.channel = t % 16;
        for (int i = 0; i < 32; ++i) tr.notes.push_back({c.allocateId(), Tick(i) * 480, 240, 48 + (t * 3 + i) % 36, 90});
        for (int i = 0; i < 32; ++i) tr.notes.push_back({c.allocateId(), 32 * 480 + Tick(i) * 120, 120, 50 + (t + i) % 30, 80});
        c.tracks.push_back(tr);
    }
    return c;
}
// MG-534's song: three tracks, twelve bars.
Composition sparseSong() {
    Composition c;
    c.title = "DPI fixture";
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
QStringList render(const QList<ClipFinding>& fs) {
    QStringList out;
    for (const auto& f : fs)
        out << QStringLiteral("%1: %2x%3 < %4x%5 (%6)").arg(f.path).arg(f.actual.width()).arg(f.actual.height()).arg(f.needed.width()).arg(f.needed.height()).arg(f.reason);
    return out;
}
// The clip scan of a window and each of its shown docks raised in turn (MG-534's procedure).
QList<ClipFinding> scanWithDocks(MainWindow& w, int* scanned) {
    QList<ClipFinding> all = clipFindings(&w);
    *scanned = clipScannedCount(&w);
    for (auto* dock : w.findChildren<QDockWidget*>()) {
        if (!dock->isVisible() && w.tabifiedDockWidgets(dock).isEmpty()) continue;
        if (w.tabifiedDockWidgets(dock).isEmpty()) continue;
        dock->raise();
        settle();
        all += clipFindings(dock);
        *scanned += clipScannedCount(dock);
    }
    return all;
}

// name.elided: a spoken name ending in an ellipsis whose stem starts a longer caption or tooltip of the control.
QStringList elidedNames(QWidget* root) {
    QStringList out;
    for (QWidget* c : root->findChildren<QWidget*>()) {
        if (!c->isVisible()) continue;
        const QString name = spokenName(c);
        QString stem = name;
        if (stem.endsWith(QChar(0x2026))) stem.chop(1);
        else if (stem.endsWith(QStringLiteral("..."))) stem.chop(3);
        else continue;
        stem = stem.trimmed();
        if (stem.isEmpty()) continue;
        QStringList captions{c->toolTip()};
        if (auto* b = qobject_cast<QAbstractButton*>(c)) captions << b->text().remove('&');
        if (auto* l = qobject_cast<QLabel*>(c)) captions << l->text();
        for (const QString& cap : captions)
            if (cap.size() > name.size() && cap.startsWith(stem)) {
                out << QStringLiteral("name.elided %1 '%2' (caption '%3')").arg(c->objectName().isEmpty() ? QString::fromLatin1(c->metaObject()->className()) : c->objectName(), name, cap.left(60));
                break;
            }
    }
    return out;
}
QStringList renderNaming(const QList<NamingDefect>& ds) {
    QStringList out;
    for (const auto& d : ds) out << QStringLiteral("%1 %2 '%3' %4").arg(d.rule, d.path, d.name, d.detail);
    return out;
}

// A press and a release at an exact (possibly fractional) logical position, as the platform delivers a pointer at a
// fractional display scale.
void clickAt(QWidget* w, QPointF p) {
    const QPointF g = w->mapToGlobal(p);
    QMouseEvent press(QEvent::MouseButtonPress, p, g, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(w, &press);
    QMouseEvent release(QEvent::MouseButtonRelease, p, g, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(w, &release);
    settle();
}
// Probe positions around a logical boundary x: the centres of the 3 device pixels before it, the exact point and the
// centres of the 2 device pixels after it.
QList<double> probes(double boundary, double scale) {
    const int d0 = int(std::floor(boundary * scale));
    QList<double> xs;
    for (int d = d0 - 3; d < d0; ++d) xs << (d + 0.5) / scale;
    xs << boundary;
    for (int d = d0 + 1; d <= d0 + 2; ++d) xs << (d + 0.5) / scale;
    return xs;
}
Composition pair(StableId* a, StableId* b) {
    Composition c;
    c.title = "Boundary";
    Track tr;
    tr.id = c.allocateId();
    tr.name = "Lead";
    *a = c.allocateId();
    *b = c.allocateId();
    tr.notes.push_back({*a, 960, 120, 64, 90});   // A [960, 1080)
    tr.notes.push_back({*b, 1080, 120, 64, 90});  // B [1080, 1200)
    c.tracks.push_back(tr);
    return c;
}
// The legacy rule MG-534 passed with (QRectF::contains: both edges inclusive, the first note in song order wins).
StableId inclusiveHit(const Composition& c, double pxPerTick, double x) {
    for (const auto& n : c.tracks[0].notes)
        if (x >= double(n.start) * pxPerTick && x <= double(n.start + n.duration) * pxPerTick) return n.id;
    return 0;
}
// The tie rule's expected note for a legacy-roll position (positions used as they are).
StableId expectedLegacy(double x, double boundary, StableId a, StableId b) { return x < boundary ? a : b; }
}  // namespace

class TestDpiScalingExt : public QObject {
    Q_OBJECT
private slots:
    void denseRollScreen();
    void denseRollScreenPlanted();
    void namesAtScale();
    void namesAtScalePlanted();
    void boundaryClick();
    void boundaryClickPlanted();
};

void TestDpiScalingExt::denseRollScreen() {
    QVERIFY2(scaleApplied(), "display scale not applied");
    const QFont original = QApplication::font();
    for (const double fontFactor : {1.0, 1.5}) {
        QFont f = original;
        f.setPointSizeF(original.pointSizeF() * fontFactor);
        QApplication::setFont(f);
        QTemporaryDir d;
        MainWindow w(opts(d, true));
        w.resize(1280, 800);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w, 5000));
        w.document()->setComposition(denseSong(), "dense");
        QVERIFY(w.studioShell()->switchTo(shell::Workspace::Edit, shell::CommandSource::Script));
        settle();
        int scanned = 0;
        const QList<ClipFinding> all = scanWithDocks(w, &scanned);
        const QStringList lines = render(all);
        for (const auto& l : lines) qWarning().noquote() << label() << "clipped:" << l;
        qInfo().noquote() << label() << QStringLiteral("dense piano roll screen, font x%1: %2 controls judged, %3 clipped").arg(fontFactor).arg(scanned).arg(all.size());
        QVERIFY(scanned > 20);
        LayeredRollWidget* roll = w.studioShell()->layeredRoll();
        QVERIFY(roll && roll->isVisible() && roll->scene());
        QCOMPARE(int(roll->scene()->tracks().size()), 16);  // the dense song is on the roll screen
        QVERIFY2(all.isEmpty(), qPrintable(lines.join('\n')));
    }
    QApplication::setFont(original);
}

void TestDpiScalingExt::denseRollScreenPlanted() {
    QVERIFY2(scaleApplied(), "display scale not applied");
    QTemporaryDir d;
    MainWindow w(opts(d, true));
    w.resize(1280, 800);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w, 5000));
    w.document()->setComposition(denseSong(), "dense");
    QVERIFY(w.studioShell()->switchTo(shell::Workspace::Edit, shell::CommandSource::Script));
    settle();
    QWidget* page = w.studioShell()->page(shell::Workspace::Edit);
    QVERIFY(page);
    auto* planted = new QPushButton(QStringLiteral("Planted roll control caption"), page);
    planted->setObjectName(QStringLiteral("plantedRollControl"));
    planted->setGeometry(2, 2, 20, 10);
    planted->show();
    settle();
    int scanned = 0;
    bool caught = false;
    for (const auto& f : scanWithDocks(w, &scanned)) caught = caught || f.path.contains(QStringLiteral("plantedRollControl"));
    QVERIFY2(caught, "the planted clipped control on the piano roll screen was not reported");
    // MG-534's passed scan: the legacy window's default layout with the three-track song never shows this screen.
    QTemporaryDir d2;
    MainWindow legacy(opts(d2, false));
    legacy.resize(1280, 800);
    legacy.show();
    QVERIFY(QTest::qWaitForWindowExposed(&legacy, 5000));
    legacy.document()->setComposition(sparseSong(), "dpi");
    settle();
    int scannedLegacy = 0;
    const auto legacyFindings = scanWithDocks(legacy, &scannedLegacy);
    QVERIFY2(legacyFindings.isEmpty(), qPrintable(render(legacyFindings).join('\n')));
    qInfo().noquote() << label() << "planted clip caught on the dense piano roll screen; MG-534's legacy scan:" << scannedLegacy << "judged, 0 clipped";
}

void TestDpiScalingExt::namesAtScale() {
    QVERIFY2(scaleApplied(), "display scale not applied");
    QTemporaryDir d;
    MainWindow w(opts(d, true));
    w.resize(1280, 800);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w, 5000));
    w.document()->setComposition(sparseSong(), "names");
    QStringList findings;
    int pages = 0;
    for (auto ws : shell::kWorkspaces) {
        (void)w.studioShell()->switchTo(ws, shell::CommandSource::Script);
        settle();
        ++pages;
        QList<NamingDefect> ds = namingDefects(&w);
        QStringList elided = elidedNames(&w);
        for (auto* dock : w.findChildren<QDockWidget*>()) {
            if (!dock->isVisible()) continue;
            dock->raise();
            settle();
            ds += namingDefects(dock);
            elided += elidedNames(dock);
        }
        for (const QString& l : renderNaming(ds) + elided) {
            const QString line = QStringLiteral("page %1: %2").arg(int(ws)).arg(l);
            if (!findings.contains(line)) findings << line;
        }
    }
    for (const auto& f : findings) qWarning().noquote() << label() << f;
    qInfo().noquote() << label() << QStringLiteral("names on %1 pages: %2 findings").arg(pages).arg(findings.size());
    QVERIFY2(findings.isEmpty(), qPrintable(findings.join('\n')));
}

void TestDpiScalingExt::namesAtScalePlanted() {
    QVERIFY2(scaleApplied(), "display scale not applied");
    QWidget root;
    auto* lay = new QVBoxLayout(&root);
    auto* b = new QPushButton(QStringLiteral("Export the arrangement to a MIDI file"), &root);
    b->setObjectName(QStringLiteral("plantedElided"));
    b->setAccessibleName(b->fontMetrics().elidedText(b->text(), Qt::ElideRight, 90));  // planted: the cut caption
    lay->addWidget(b);
    root.show();
    QVERIFY(QTest::qWaitForWindowExposed(&root, 5000));
    const QStringList elided = elidedNames(&root);
    qInfo().noquote() << label() << "spoken name" << spokenName(b) << "->" << elided.join("; ");
    QVERIFY2(!elided.isEmpty(), "a name cut to fit was not reported");
    QVERIFY2(namingDefects(&root).isEmpty(), qPrintable(renderNaming(namingDefects(&root)).join('\n')));
}

void TestDpiScalingExt::boundaryClick() {
    QVERIFY2(scaleApplied(), "display scale not applied");
    const double scale = requestedScale();
    StableId a = 0, b = 0;
    const Composition song = pair(&a, &b);
    QStringList failures;
    int clicks = 0;
    // Layered roll (Studio 2.0), fed by the document through its editor as in the studio.
    {
        StudioDocument doc;
        doc.setComposition(song, QStringLiteral("boundary"));
        LayeredRollWidget view;
        view.resize(500, 240);
        view.show();
        LayeredRollEditor editor(&doc, &view);
        QVERIFY(QTest::qWaitForWindowExposed(&view, 5000));
        roll::Viewport vp = view.viewport();
        vp.rowHeight = 8;
        vp.zoom = {1, 4};  // 4 ticks per pixel: a 1/16 note is 30 px wide
        vp.scrollX = 0;
        vp.scrollY = std::int64_t(127 - 70) * vp.rowHeight;
        view.setViewport(vp);
        settle();
        const StableId da = doc.comp().tracks[0].notes[0].id, db = doc.comp().tracks[0].notes[1].id;
        const roll::NoteItem* nb = view.scene()->findNote(db);
        QVERIFY(nb);
        const roll::PixelRect rb = view.viewport().noteRect(*nb);
        const double boundary = double(rb.x);
        const double y = double(rb.y) + rb.h / 2.0;
        QVERIFY2(y > 0 && y < view.height(), "pitch row outside the layered roll");
        for (double x : probes(boundary, scale)) {
            view.adoptSelection({});
            clickAt(&view, QPointF(x, y));
            const auto ids = view.gesture().selectedIds();
            const StableId got = ids.size() == 1 ? ids.front() : 0;
            const StableId want = std::floor(x) < boundary ? da : db;  // floored to the logical pixel
            ++clicks;
            const QString row = QStringLiteral("layered x %1 (boundary %2): want %3 got %4").arg(x, 0, 'f', 3).arg(boundary).arg(want == da ? "A" : "B").arg(got == da ? "A" : got == db ? "B" : "none");
            qInfo().noquote() << label() << row;
            if (got != want) failures << row;
        }
    }
    // Legacy roll.
    {
        StudioDocument doc;
        doc.setComposition(song, "boundary");
        PianoRollWidget roll(&doc);
        roll.resize(500, 420);
        roll.setTrack(doc.comp().tracks[0].id);
        roll.show();
        QVERIFY(QTest::qWaitForWindowExposed(&roll, 5000));
        const QPointF tl = roll.notePos(1080, 64);
        const double boundary = tl.x();
        const double y = tl.y() + roll.noteHeight() / 2.0;
        QVERIFY2(y > 0 && y < roll.height(), "pitch row outside the legacy roll");
        const StableId da = doc.comp().tracks[0].notes[0].id, db = doc.comp().tracks[0].notes[1].id;
        for (double x : probes(boundary, scale)) {
            clickAt(&roll, QPointF(x, y));
            const StableId got = roll.selected();
            const StableId want = expectedLegacy(x, boundary, da, db);
            ++clicks;
            const QString row = QStringLiteral("legacy x %1 (boundary %2): want %3 got %4").arg(x, 0, 'f', 3).arg(boundary).arg(want == da ? "A" : "B").arg(got == da ? "A" : got == db ? "B" : "none");
            qInfo().noquote() << label() << row;
            if (got != want) failures << row;
        }
    }
    qInfo().noquote() << label() << QStringLiteral("%1 boundary clicks, %2 off the tie rule").arg(clicks).arg(failures.size());
    QCOMPARE(clicks, 12);
    QVERIFY2(failures.isEmpty(), qPrintable(failures.join('\n')));
}

void TestDpiScalingExt::boundaryClickPlanted() {
    QVERIFY2(scaleApplied(), "display scale not applied");
    const double scale = requestedScale();
    StableId a = 0, b = 0;
    const Composition song = pair(&a, &b);
    const double px = 0.1;  // the legacy roll's default pixels per tick
    const double boundary = 1080 * px;
    int off = 0;
    for (double x : probes(boundary, scale))
        if (inclusiveHit(song, px, x) != expectedLegacy(x, boundary, a, b)) ++off;
    QVERIFY2(off > 0, "the inclusive-edge rule passed the tie-rule oracle");
    // MG-534's passed check (note centres) cannot tell the two rules apart.
    QCOMPARE(inclusiveHit(song, px, (960 + 60) * px), a);
    QCOMPARE(inclusiveHit(song, px, (1080 + 60) * px), b);
    qInfo().noquote() << label() << "inclusive rule: " << off << "probe(s) off the tie rule; centre clicks pass";
}

// Text needs real glyphs on the offscreen platform (MG-534): the Windows font folder when present.
MG_TEST_MAIN_ARGS(test_dpi_scaling_ext, int argc, char** argv) {
    if (qEnvironmentVariableIsEmpty("QT_QPA_FONTDIR")) {
        const QString fonts = qEnvironmentVariable("SystemRoot") + QStringLiteral("/Fonts");
        if (QDir(fonts).exists()) qputenv("QT_QPA_FONTDIR", fonts.toUtf8());
    }
    QApplication app(argc, argv);
    TestDpiScalingExt test;
    QTEST_SET_MAIN_SOURCE_PATH
    return QTest::qExec(&test, argc, argv);
}
#include "test_dpi_scaling_ext.moc"
