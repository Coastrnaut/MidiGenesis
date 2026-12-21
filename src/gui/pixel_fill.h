// MG-3081: fills many small rectangles in a picture without one QPainter call for each. The pixels are those of
// QPainter::fillRect on the software engine: the colour of each pixel of the brush comes from QPainter itself (makeInk), and
// a see-through pixel is laid over the picture with the same rounding (PixelTarget::fill).
#pragma once
#include <QBrush>
#include <QImage>
#include <QRect>
#include <algorithm>
#include <array>
#include <vector>

class QPainter;

namespace mg::gui {

// One 8x8 cell of a brush, premultiplied. Solid colours and the small built-in patterns repeat within 8 pixels.
struct Ink {
    std::array<QRgb, 64> cell{};
    bool uniform = true;  // every pixel of the cell is the same
};
Ink makeInk(const QBrush& brush);
// `ink` over `under`: each channel is ink + under * (255 - alpha of ink) / 255, rounded as Qt's software engine does.
inline QRgb over(QRgb ink, QRgb under) {
    const quint32 left = 255u - qAlpha(ink);
    quint32 rb = (under & 0xff00ffu) * left;
    rb = ((rb + ((rb >> 8) & 0xff00ffu) + 0x800080u) >> 8) & 0xff00ffu;
    quint32 ag = ((under >> 8) & 0xff00ffu) * left;
    ag = (ag + ((ag >> 8) & 0xff00ffu) + 0x800080u) & 0xff00ff00u;
    return ink + (rb | ag);
}

class PixelTarget {
public:
    // `image` is Format_RGB32 and must stay alive, unshared and unresized while the target is used.
    explicit PixelTarget(QImage& image);
    // Clipped to the picture. In the header because it is called several times for each note.
    void fill(const QRect& r, const Ink& ink) {
        const int x0 = std::max(r.left(), 0), x1 = std::min(r.right(), bounds_.right()) + 1;
        const int y0 = std::max(r.top(), 0), y1 = std::min(r.bottom(), bounds_.bottom()) + 1;
        QRgb* line = bits_ + y0 * stride_;
        for (int y = y0; y < y1; ++y, line += stride_) {
            if (ink.uniform) {
                const QRgb c = ink.cell[0];
                if (qAlpha(c) == 255)
                    for (int x = x0; x < x1; ++x) line[x] = c;
                else
                    for (int x = x0; x < x1; ++x) line[x] = over(c, line[x]);
            } else {
                const QRgb* row = &ink.cell[std::size_t((y & 7) * 8)];
                for (int x = x0; x < x1; ++x)
                    if (const QRgb c = row[x & 7]) line[x] = over(c, line[x]);
            }
        }
    }

    // Bars that all stand on the bottom edge and have one ink, in any number: the pixels are those of filling them one after
    // the other. addBar collects a bar (its bottom is ignored); drawBars fills what was collected.
    void addBar(const QRect& r);
    void drawBars(const Ink& ink);

private:
    std::vector<int> tops_;  // for each pixel, how many collected bars have their top there
    bool collected_ = false;
    QRgb* bits_;
    qsizetype stride_;
    QRect bounds_;
};

// True when a picture made this way can replace drawing on `p` directly: software engine, one picture pixel for one
// device pixel, nothing scaled.
bool canUseFrame(const QPainter& p);
// A picture of `size` for the next frame, reusing the memory of the last one. Its pixels are undefined.
QImage& frameOf(QImage& kept, QSize size);

}  // namespace mg::gui
