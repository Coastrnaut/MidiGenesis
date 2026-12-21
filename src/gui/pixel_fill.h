// MG-3081: fills many small rectangles in a picture without one QPainter call for each. The pixels are those of
// QPainter::fillRect on the software engine: the colour of each pixel of the brush comes from QPainter itself (makeInk), and
// a see-through pixel is laid over the picture with the same rounding (PixelTarget::fill).
#pragma once
#include <QBrush>
#include <QImage>
#include <QRect>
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

class PixelTarget {
public:
    // `image` is Format_RGB32 and must stay alive, unshared and unresized while the target is used.
    explicit PixelTarget(QImage& image);
    void fill(QRect r, const Ink& ink);  // clipped to the picture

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
