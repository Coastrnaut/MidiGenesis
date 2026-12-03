// MG-532 noncolour cues, rendered (offscreen). The Qt-free cue board (one tile per state, every tile of a surface in
// the same track colour) is painted with the studio's raster painter in the light, dark and high-contrast themes. For
// every surface and every pair of its states, the two tiles must still differ after simulated protan, deutan and
// tritan vision (Machado et al. 2009, severity 1.0, via the MG-410 roll::labView) and after greyscale (CIE L*):
// at least 0.5% of the tile's pixels (about 10 pixels) differ by a colour difference of 10 or more. A planted pair of identical tiles
// fails the same measure (negative control). The arrangement timeline draws a locked track's clips dashed.
// Simulation only; not an observation of people with colour-vision deficiencies.
#include "mg_test_main.h"
#include <QImage>
#include <QPainter>
#include <QApplication>
#include <QDir>
#include <QtTest>
#include <cmath>
#include <map>

#include "document.h"
#include "midigenesis/timeline/cues.h"
#include "pianoroll_raster.h"
#include "timeline_view.h"

using namespace mg;
using namespace mg::tl;

namespace {

constexpr double kDelta = 10.0;       // colour difference per pixel
constexpr double kMinShare = 0.005;   // share of tile pixels that must differ (about 10 of 2016 pixels)
const char* kViews[] = {"normal", "protan", "deutan", "tritan", "greyscale"};

QImage paint(const CueBoard& b) {
    QImage img(b.list.width, b.list.height, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::black);
    QPainter p(&img);
    mg::gui::paintDrawList(p, b.list);
    p.end();
    return img;
}

std::array<double, 3> viewLab(QRgb px, int view) {
    const roll::Rgba c{std::uint8_t(qRed(px)), std::uint8_t(qGreen(px)), std::uint8_t(qBlue(px)), 255};
    if (view == 4) {
        auto lab = roll::labView(c, roll::Cvd::Normal);
        return {lab[0], 0.0, 0.0};  // greyscale: lightness only
    }
    return roll::labView(c, static_cast<roll::Cvd>(view));
}

// Share of pixels of tile a and tile b (same size) whose colour differs by at least kDelta in `view`.
double diffShare(const QImage& img, const roll::PixelRect& a, const roll::PixelRect& b, int view) {
    std::map<QRgb, std::array<double, 3>> cache;
    auto lab = [&](QRgb px) {
        auto it = cache.find(px);
        if (it != cache.end()) return it->second;
        return cache[px] = viewLab(px, view);
    };
    int differ = 0;
    const int total = int(a.w * a.h);
    for (int y = 0; y < a.h; ++y)
        for (int x = 0; x < a.w; ++x) {
            const auto p = lab(img.pixel(int(a.x) + x, int(a.y) + y)), q = lab(img.pixel(int(b.x) + x, int(b.y) + y));
            if (roll::deltaE(p, q) >= kDelta) ++differ;
        }
    return total ? double(differ) / total : 0.0;
}

}  // namespace

class TestNoncolorCues : public QObject {
    Q_OBJECT
private slots:
    void statesSurviveSimulatedVision() {
        const auto& pal = roll::TrackPalette::builtin();
        for (roll::Theme th : {roll::Theme::Light, roll::Theme::Dark, roll::Theme::HighContrast}) {
            const auto states = cueCatalog(pal, th);
            const CueBoard board = cueBoard(states, pal, th);
            const QImage img = paint(board);
            double worst[5] = {1, 1, 1, 1, 1};
            int pairs = 0;
            for (std::size_t i = 0; i < board.tiles.size(); ++i)
                for (std::size_t j = i + 1; j < board.tiles.size(); ++j) {
                    const auto& si = states[board.tiles[i].state];
                    const auto& sj = states[board.tiles[j].state];
                    if (si.surface != sj.surface || si.category != sj.category) continue;
                    ++pairs;
                    for (int v = 0; v < 5; ++v) {
                        const double share = diffShare(img, board.tiles[i].rect, board.tiles[j].rect, v);
                        worst[v] = std::min(worst[v], share);
                        QVERIFY2(share >= kMinShare, qPrintable(QString("%1 %2: %3 vs %4 differ in only %5% of pixels (%6 view)")
                                                                    .arg(QString::fromStdString(std::string(roll::themeName(th))),
                                                                         QString::fromStdString(si.surface), QString::fromStdString(si.state),
                                                                         QString::fromStdString(sj.state))
                                                                    .arg(share * 100, 0, 'f', 2)
                                                                    .arg(kViews[v])));
                    }
                }
            qInfo().noquote() << QString("%1: %2 state pairs; smallest differing share normal %3%, protan %4%, deutan %5%, tritan %6%, greyscale %7%")
                                     .arg(QString::fromStdString(std::string(roll::themeName(th))))
                                     .arg(pairs)
                                     .arg(worst[0] * 100, 0, 'f', 2)
                                     .arg(worst[1] * 100, 0, 'f', 2)
                                     .arg(worst[2] * 100, 0, 'f', 2)
                                     .arg(worst[3] * 100, 0, 'f', 2)
                                     .arg(worst[4] * 100, 0, 'f', 2);
            QVERIFY(pairs > 20);
        }
    }

    void plantedIdenticalPairFails() {
        const auto& pal = roll::TrackPalette::builtin();
        auto states = cueCatalog(pal, roll::Theme::Light);
        CueState twin = states.front();
        twin.state = "planted";
        std::vector<CueState> two = {states.front(), twin};
        const CueBoard board = cueBoard(two, pal, roll::Theme::Light);
        const QImage img = paint(board);
        for (int v = 0; v < 5; ++v) QCOMPARE(diffShare(img, board.tiles[0].rect, board.tiles[1].rect, v), 0.0);
    }

    void timelineDrawsLockedClipsDashed() {
        Composition c;
        c.sections = {Section{"verse", "verse", 0, 4, 0.5, 0.5, false}};
        for (int t = 0; t < 2; ++t) {
            Track tr;
            tr.id = c.allocateId();
            tr.name = t ? "Locked" : "Free";
            tr.locked = t == 1;
            for (int bar = 0; bar < 4; ++bar) tr.notes.push_back({c.allocateId(), Tick(bar) * 1920, 480, 60, 80});
            c.tracks.push_back(tr);
        }
        mg::gui::StudioDocument doc;
        doc.setComposition(c, "cues");
        mg::gui::ArrangementTimelineView view(&doc);
        view.resize(700, 200);
        const auto dl = view.currentDrawList();
        int dashed = 0, plain = 0;
        for (const auto& b : dl.batches)
            if (b.layer == roll::DrawLayer::Ghost) (dl.styles[b.style].outline == roll::Outline::Dashed ? dashed : plain) += int(b.rects.size());
        QVERIFY(dashed > 0 && plain > 0);
    }
};

// Text cues and text sizes need real glyphs: the offscreen platform ships no fonts, so the Windows font folder is
// used when present (otherwise text draws nothing and every text badge would look identical).
MG_TEST_MAIN_ARGS(test_noncolor_cues, int argc, char** argv) {
    if (qEnvironmentVariableIsEmpty("QT_QPA_FONTDIR")) {
        const QString fonts = qEnvironmentVariable("SystemRoot") + QStringLiteral("/Fonts");
        if (QDir(fonts).exists()) qputenv("QT_QPA_FONTDIR", fonts.toUtf8());
    }
    QApplication app(argc, argv);
    TestNoncolorCues test;
    QTEST_SET_MAIN_SOURCE_PATH
    return QTest::qExec(&test, argc, argv);
}
#include "test_noncolor_cues.moc"
