// MG-2787 AC-1: text contrast on the piano roll canvas from its draw list (see canvas_contrast.h).
#include "midigenesis/pianoroll/canvas_contrast.h"

#include "midigenesis/pianoroll/palette.h"

namespace mg::roll {

namespace {
bool covers(const RectCmd& r, int x, int y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }
}  // namespace

std::vector<CanvasTextRow> canvasTextContrast(const DrawList& list) {
    std::vector<CanvasTextRow> rows;
    for (std::size_t bi = 0; bi < list.batches.size(); ++bi) {
        const DrawBatch& tb = list.batches[bi];
        if (tb.kind != CmdKind::Texts) continue;
        const Rgba ink = list.styles[tb.style].fill;
        for (const TextCmd& t : tb.texts) {
            const int px = t.x + 1, py = t.y + 1;
            Rgba under{255, 255, 255, 255};
            for (std::size_t b = 0; b < bi; ++b) {  // everything painted before this text batch
                const DrawBatch& rb = list.batches[b];
                if (rb.kind != CmdKind::Rects) continue;
                const Rgba fill = list.styles[rb.style].fill;
                if (fill.a == 0) continue;
                for (const RectCmd& r : rb.rects)
                    if (covers(r, px, py)) under = blendOver(fill, under);
            }
            rows.push_back({t.text, t.x, t.y, ink, under, contrastRatio(blendOver(ink, under), under)});
        }
    }
    return rows;
}

}  // namespace mg::roll
