#pragma once
// MG-2557 (specs/2557-mg-2557-extends-mg-533-contrast-validation): contrast measured on what a widget actually drew, over
// a grid of opaque pixels (the GUI renders the widget and passes its pixels). Complements MG-533's palette audit and
// MG-2787's draw-list measure. Ratios are unrounded WCAG 2.2 ratios (contrastRatio); the targets are design targets.
// Qt-free. Contract: specs/2557-mg-2557-extends-mg-533-contrast-validation/contracts/drawn-contrast.md.
#include <vector>

#include "midigenesis/pianoroll/drawlist.h"

namespace mg::roll {

struct PixelGrid {
    int width = 0, height = 0;
    std::vector<Rgba> px;  // row-major, width * height
    Rgba at(int x, int y) const { return px[std::size_t(y) * std::size_t(width) + std::size_t(x)]; }
};

// The most frequent colour of the grid inside an inset frame.
Rgba dominantColour(const PixelGrid& g, int inset = 0);

// A drawn label: the face is the most frequent colour inside the inset, the text the colour with the highest contrast
// against that face (glyph stems reach the full text colour). Pass the pixels of the text's own area (for example a check
// box's label rectangle, not its indicator): any darker mark in the grid is taken for the text. measured is false when the grid is under 2 * inset + 2
// pixels in either direction.
struct DrawnLabel {
    Rgba face{}, text{};
    double ratio = 1.0;
    bool measured = false;
};
DrawnLabel drawnLabelContrast(const PixelGrid& g, int inset = 4);

// A state indicator (focus or selection): the pixels that differ between the two renders, each compared with its own
// colour in `before`. pass when at least min(width, height) changed pixels reach the target (a line along one short
// side at least). Grids of different size give pass false.
struct IndicatorMeasure {
    int changed = 0, atTarget = 0;
    double medianRatio = 1.0;  // over the changed pixels that reach the target (1 when none)
    bool pass = false;
};
IndicatorMeasure indicatorContrast(const PixelGrid& before, const PixelGrid& after, double target = 3.0);

// The current tab's mark: its face against the unselected face, and the longest contiguous run of pixels at the target
// against the unselected face in any pixel row, as a share of the tab width (glyph rows break between letters). marked when faceRatio >= target or rowCoverage >= 0.6.
struct TabMarkMeasure {
    double faceRatio = 1.0, rowCoverage = 0.0;
    bool marked = false;
};
TabMarkMeasure currentTabMark(const PixelGrid& currentTab, Rgba unselectedFace, double target = 3.0);

}  // namespace mg::roll
