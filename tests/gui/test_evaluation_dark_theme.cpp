// MG-2797 (backlog.r8_524.ac01): the evaluation dock's plot follows the studio theme. On the dark and high-contrast
// themes the background is the theme's base colour (no white block), the heatmap runs from that base to a light ink and
// both curves reach at least 3:1 contrast; on the light theme and the default palette the image equals the MG-276 one.
#include "mg_test_main.h"
#include <cmath>

#include <QImage>
#include <QPainter>
#include <QtTest>

#include "evaluation.h"
#include "mainwindow.h"
#include "theme_palette.h"

using namespace mg;
using namespace mg::gui;

namespace {
// The MG-276 fixture: 8 bars AABA-like, lead and bass.
Composition fixture() {
    Composition c;
    c.key = {0, "major"};
    c.timeMap.setTempo(0, 120);
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    Track lead; lead.id = c.allocateId(); lead.role = TrackRole::Lead; lead.name = "Lead";
    Track bass; bass.id = c.allocateId(); bass.role = TrackRole::Bass; bass.name = "Bass"; bass.channel = 1;
    auto add = [&](Track& t, Tick s, Tick d, int p, int v) { Note n; n.id = c.allocateId(); n.start = s; n.duration = d; n.pitch = p; n.velocity = v; t.notes.push_back(n); };
    const int a[] = {60, 62, 64, 65}, b[] = {72, 71, 69, 67};
    for (int bar = 0; bar < 8; ++bar) {
        const bool isB = bar == 2 || bar == 3;
        const int shift = bar >= 6 ? 5 : 0;
        for (int k = 0; k < 4; ++k) add(lead, bar * 1920 + k * 480, 400, (isB ? b[k] : a[k]) + shift, isB ? 110 : 70);
        add(bass, bar * 1920, 1800, 36 + shift, 80);
    }
    c.tracks = {lead, bass};
    return c;
}
double luminance(const QColor& c) {
    auto lin = [](double v) { v /= 255.0; return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * lin(c.red()) + 0.7152 * lin(c.green()) + 0.0722 * lin(c.blue());
}
double contrast(const QColor& a, const QColor& b) {  // WCAG 2
    const double x = luminance(a), y = luminance(b);
    return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
}
bool near(const QImage& img, QPoint p, const QColor& c) {
    for (int dx = -1; dx <= 1; ++dx)
        for (int dy = -1; dy <= 1; ++dy)
            if (img.pixelColor(p + QPoint(dx, dy)) == c) return true;
    return false;
}
// The MG-276 picture, painted with its fixed colours (white, heatColor, grey frame, red/green curves).
QImage mg276Image(const EvaluationPlot& plot, const analysis::EvaluationView& v, QSize s) {
    QImage img(s, QImage::Format_ARGB32);
    QPainter p(&img);
    p.fillRect(QRect(QPoint(0, 0), s), Qt::white);
    const auto& m = v.selfSimilarity;
    const QRect h = plot.heatmapRect(s);
    if (!m.empty() && h.width() > 0) {
        const double cell = static_cast<double>(h.width()) / static_cast<double>(m.size());
        for (std::size_t i = 0; i < m.size(); ++i)
            for (std::size_t j = 0; j < m.size(); ++j)
                p.fillRect(QRectF(h.left() + j * cell, h.top() + i * cell, cell, cell), SimilarityHeatmapModel::heatColor(m[i][j]));
    }
    const QRect cr = plot.curveRect(s);
    p.setPen(QColor(160, 160, 160));
    p.drawRect(cr.adjusted(0, 0, -1, -1));
    auto drawCurve = [&](const std::vector<analysis::CurvePoint>& c, const QColor& col) {
        p.setPen(QPen(col, 2));
        std::optional<QPoint> prev;
        for (const auto& pt : c) {
            if (!pt.value) { prev.reset(); continue; }
            QPoint q = plot.curvePoint(s, pt.bar, *pt.value);
            if (prev) p.drawLine(*prev, q); else p.drawPoint(q);
            prev = q;
        }
    };
    drawCurve(v.energy, EvaluationPlot::energyColor());
    drawCurve(v.tension, EvaluationPlot::tensionColor());
    return img;
}
}  // namespace

class TestEvaluationDarkTheme : public QObject {
    Q_OBJECT
private slots:
    void darkThemes() {
        for (const QString& theme : {QStringLiteral("dark"), QStringLiteral("high-contrast")}) {
            StudioDocument doc;
            doc.setComposition(fixture(), "fixture");
            EvaluationPanel panel(&doc);
            panel.refresh();
            auto* plot = panel.plot();
            plot->setPalette(tokenPalette(theme));
            const QColor base = tokenPalette(theme).color(QPalette::Base);
            const PlotColours col = EvaluationPlot::coloursFor(plot->palette());
            QVERIFY2(col.dark, qPrintable(theme));
            const QSize size(400, 200);
            const QImage img = plot->render(size);
            // background: corners and the gap between heatmap and curves
            const QRect hr = plot->heatmapRect(size), cr = plot->curveRect(size);
            for (const QPoint& pt : {QPoint(0, 0), QPoint(size.width() - 1, size.height() - 1), QPoint(hr.right() + 2, hr.top() + 10),
                                     QPoint(1, size.height() - 1)}) {
                QCOMPARE(img.pixelColor(pt), base);
                QVERIFY(img.pixelColor(pt) != QColor(Qt::white));
            }
            // heatmap: similarity 0 is the background, more similar is lighter
            QCOMPARE(col.heat(0.0), base);
            QVERIFY(col.heat(1.0).lightness() > col.heat(0.5).lightness());
            QVERIFY(col.heat(0.5).lightness() > col.heat(0.0).lightness());
            const double cell = double(hr.width()) / 8;
            auto cellCenter = [&](int i, int j) { return QPoint(int(hr.left() + (j + 0.5) * cell), int(hr.top() + (i + 0.5) * cell)); };
            const double s02 = panel.view().selfSimilarity[0][2];
            QCOMPARE(img.pixelColor(cellCenter(0, 0)), col.heat(1.0));
            QCOMPARE(img.pixelColor(cellCenter(0, 2)), col.heat(s02));
            QVERIFY(img.pixelColor(cellCenter(0, 0)).lightness() > img.pixelColor(cellCenter(0, 2)).lightness());
            // curves: drawn in the theme colours, each at least 3:1 against the background, different hue and lightness
            QVERIFY(near(img, plot->curvePoint(size, 2, *panel.view().energy[2].value), col.energy));
            bool tensionFound = false;
            for (const auto& p : panel.view().tension)
                if (p.value) tensionFound |= near(img, plot->curvePoint(size, p.bar, *p.value), col.tension);
            QVERIFY(tensionFound);
            const double ct = contrast(col.tension, base), ce = contrast(col.energy, base);
            qInfo("%s: tension %.2f:1, energy %.2f:1, frame %s", qPrintable(theme), ct, ce, qPrintable(col.frame.name()));
            QVERIFY(ct >= 3.0);
            QVERIFY(ce >= 3.0);
            QVERIFY(col.tension.hue() != col.energy.hue());
            QVERIFY(col.tension.lightness() != col.energy.lightness());
            QCOMPARE(img.pixelColor(cr.left(), cr.top() + cr.height() / 2), col.frame);
            // an empty song is the background everywhere
            StudioDocument empty;
            EvaluationPanel ep(&empty);
            ep.refresh();
            ep.plot()->setPalette(tokenPalette(theme));
            const QImage blank = ep.plot()->render(size);
            QCOMPARE(blank.pixelColor(10, 10), base);
            QCOMPARE(blank.pixelColor(size.width() - 3, size.height() - 3), base);
        }
    }
    void lightThemeUnchanged() {
        for (const bool token : {true, false}) {
            StudioDocument doc;
            doc.setComposition(fixture(), "fixture");
            EvaluationPanel panel(&doc);
            panel.refresh();
            auto* plot = panel.plot();
            if (token) plot->setPalette(tokenPalette("light"));
            else {  // a plain light palette with a white base (as the default palette)
                QPalette pal;
                pal.setColor(QPalette::Base, Qt::white);
                plot->setPalette(pal);
            }
            QVERIFY(!EvaluationPlot::coloursFor(plot->palette()).dark);
            const QSize size(400, 200);
            const QImage got = plot->render(size).convertToFormat(QImage::Format_ARGB32);
            const QImage want = mg276Image(*plot, panel.view(), size).convertToFormat(QImage::Format_ARGB32);
            int diff = 0;
            for (int y = 0; y < size.height(); ++y)
                for (int x = 0; x < size.width(); ++x) diff += got.pixel(x, y) != want.pixel(x, y);
            qInfo("light (%s): %d differing pixels", token ? "token palette" : "white-base palette", diff);
            QCOMPARE(diff, 0);
        }
    }
};

MG_QTEST_MAIN(test_evaluation_dark_theme, TestEvaluationDarkTheme)
#include "test_evaluation_dark_theme.moc"
