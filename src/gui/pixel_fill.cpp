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
    if (!ink.uniform && r.width() <= 8) {  // a narrow bar of a pattern: go straight to the few pixels that have ink
        for (int x = x0; x < x1; ++x)
            for (int k = 0; k < 8; ++k)
                if (const QRgb c = ink.cell[std::size_t(k * 8 + (x & 7))])
                    for (int y = r.top() + ((k - r.top()) & 7); y <= r.bottom(); y += 8) bits_[y * stride_ + x] = over(c, bits_[y * stride_ + x]);
        return;
    }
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
