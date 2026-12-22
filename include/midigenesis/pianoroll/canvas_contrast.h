#pragma once
// MG-2787 AC-1 (specs/2787-mg-2787-extends-mg-541-accessibility-gate): text contrast on the custom-drawn piano roll
// canvas, measured from the draw list (no pixels, so no font or platform dependence). Each drawn text is measured
// against the colour under its anchor point (x + 1, y + 1): every rectangle covering that point, in paint order,
// composited source-over from the canvas background (white when no background rectangle covers it). Qt-free.
// Contract: specs/2787-mg-2787-extends-mg-541-accessibility-gate/contracts/a11y-rules.md.
#include <string>
#include <vector>

#include "midigenesis/pianoroll/drawlist.h"

namespace mg::roll {

inline constexpr double kCanvasTextMinContrast = 4.5;  // WCAG 2.2 AA for normal text

struct CanvasTextRow {
    std::string text;
    int x = 0, y = 0;
    Rgba ink{}, under{};
    double ratio = 0;
    bool operator==(const CanvasTextRow&) const = default;
};

// One row per drawn text, in paint order.
std::vector<CanvasTextRow> canvasTextContrast(const DrawList& list);

}  // namespace mg::roll
