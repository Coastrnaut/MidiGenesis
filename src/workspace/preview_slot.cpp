// MG-1608 preview slot. See midigenesis/workspace/preview_slot.h.
#include "midigenesis/workspace/preview_slot.h"

#include <utility>

namespace mg::ws {

void PreviewSlot::hold(gen::StrategyPreview preview, std::string baseToken, BranchId origin) {
    held_ = Held{std::move(preview), std::move(baseToken), std::move(origin)};
}

Result<CommitResult> PreviewSlot::apply(DocumentBridge& bridge, StableId target, std::string label) {
    if (!held_) return Error{"ws.preview.none", "there is no preview to apply (it was dismissed or never made)"};
    Composition song = bridge.score();
    auto written = gen::applyPreviewExact(song, held_->preview, target);
    if (!written) return written.error();
    auto committed = bridge.approve(std::move(song), held_->baseToken, std::move(label), held_->origin);
    if (!committed) return committed.error();
    held_.reset();
    return committed;
}

}  // namespace mg::ws
