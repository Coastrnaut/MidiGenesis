// MG-3081: see pixel_fill.h.
#include "pixel_fill.h"

#include <QPaintDevice>
#include <QPaintEngine>
#include <QPainter>
#include <algorithm>
#include <cmath>

namespace mg::gui {

namespace {
// `ink` over `under`: each channel is ink + under * (255 - alpha of ink) / 255, rounded as Qt's software engine does.
inline QRgb over(QRgb ink, QRgb under) {
    const quint32 left = 255u - qAlpha(ink);
    quint32 rb = (under & 0xff00ffu) * left;
    rb = ((rb + ((rb >> 8) & 0xff00ffu) + 0x800080u) >> 8) & 0xff00ffu;
    quint32 ag = ((under >> 8) & 0xff00ffu) * left;
    ag = (ag + ((ag >> 8) & 0xff00ffu) + 0x800080u) & 0xff00ff00u;
    return ink + (rb | ag);
}
}  // namespace

Ink makeInk(const QBrush& brush) {
    QImage cell(8, 8, QImage::Format_ARGB32_Premultiplied);
    cell.fill(Qt::transparent);
    {
        QPainter p(&cell);
        p.fillRect(QRect(0, 0, 8, 8), brush);
    }
    Ink ink;
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x) ink.cell[std::size_t(y * 8 + x)] = reinterpret_cast<const QRgb*>(cell.constScanLine(y))[x];
    ink.uniform = std::all_of(ink.cell.begin(), ink.cell.end(), [&](QRgb c) { return c == ink.cell[0]; });
    return ink;
}

PixelTarget::PixelTarget(QImage& image)
    : bits_(reinterpret_cast<QRgb*>(image.bits())), stride_(image.bytesPerLine() / qsizetype(sizeof(QRgb))), bounds_(image.rect()) {
    Q_ASSERT(image.format() == QImage::Format_RGB32);
}

void PixelTarget::fill(QRect r, const Ink& ink) {
    r &= bounds_;
    if (r.isEmpty()) return;
    const int x0 = r.left(), x1 = r.right() + 1;
    for (int y = r.top(); y <= r.bottom(); ++y) {
        QRgb* line = bits_ + y * stride_;
        if (ink.uniform) {
            const QRgb c = ink.cell[0];
            if (qAlpha(c) == 255) std::fill(line + x0, line + x1, c);
            else
                for (int x = x0; x < x1; ++x) line[x] = over(c, line[x]);
        } else {
            const QRgb* row = &ink.cell[std::size_t((y & 7) * 8)];
            for (int x = x0; x < x1; ++x)
                if (const QRgb c = row[x & 7]) line[x] = over(c, line[x]);
        }
    }
}

void PixelTarget::addBar(const QRect& r) {
    const QRect in = r & bounds_;
    if (in.isEmpty()) return;
    if (tops_.empty()) tops_.resize(std::size_t(bounds_.width()) * std::size_t(bounds_.height()), 0);
    int* row = tops_.data() + std::size_t(in.top()) * std::size_t(bounds_.width());
    for (int x = in.left(); x <= in.right(); ++x) ++row[x];
    collected_ = true;
}

void PixelTarget::drawBars(const Ink& ink) {
    if (!collected_) return;
    collected_ = false;
    const int w = bounds_.width();
    std::vector<int> layers(std::size_t(w), 0);  // for each column, how many bars cover the row being drawn
    for (int y = 0; y < bounds_.height(); ++y) {
        int* tops = tops_.data() + std::size_t(y) * std::size_t(w);
        QRgb* line = bits_ + y * stride_;
        const QRgb* cell = &ink.cell[std::size_t((y & 7) * 8)];
        for (int x = 0; x < w; ++x) {
            const int n = layers[std::size_t(x)] += tops[x];
            tops[x] = 0;
            const QRgb c = cell[x & 7];
            if (n == 0 || c == 0) continue;
            if (qAlpha(c) == 255) {
                line[x] = c;
                continue;
            }
            for (int i = 0; i < n; ++i) {
                const QRgb next = over(c, line[x]);
                if (next == line[x]) break;  // more layers change nothing
                line[x] = next;
            }
        }
    }
}

bool canUseFrame(const QPainter& p) {
    const QTransform& t = p.deviceTransform();
    return p.device() && p.paintEngine() && p.paintEngine()->type() == QPaintEngine::Raster && t.type() <= QTransform::TxTranslate &&
           t.dx() == std::floor(t.dx()) && t.dy() == std::floor(t.dy()) && p.device()->devicePixelRatioF() == 1.0;
}

QImage& frameOf(QImage& kept, QSize size) {
    if (kept.size() != size || kept.format() != QImage::Format_RGB32) kept = QImage(size, QImage::Format_RGB32);
    return kept;
}

}  // namespace mg::gui
