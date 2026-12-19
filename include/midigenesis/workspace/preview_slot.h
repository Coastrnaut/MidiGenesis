#pragma once
// MG-1608 preview slot (contract: specs/1608-mg-1608-song-workspace-musician-create-part-1-of-2/contracts/
// preview-apply.md). Holds the one strategy preview a person is looking at, with the revision token and branch it was
// made against. apply() writes exactly the previewed notes (gen::applyPreviewExact) as ONE version by the person through
// the document bridge, prepared against that token, so a song that changed since the preview is refused as stale and a
// preview made for another branch is refused (MG-382); a refused apply keeps the preview. dismiss() only forgets the
// preview: it writes nothing (no version, decision, event or checkpoint). Session state only. Part of mg_core: no Qt.
#include <optional>
#include <string>

#include "midigenesis/core/result.h"
#include "midigenesis/generators/preview_apply.h"
#include "midigenesis/workspace/document_bridge.h"

namespace mg::ws {

class PreviewSlot {
public:
    // Keeps `preview` (replacing an earlier one), made against `baseToken` on branch `origin`. Writes nothing.
    void hold(gen::StrategyPreview preview, std::string baseToken, BranchId origin);
    // Forgets the preview. Writes nothing.
    void dismiss() { held_.reset(); }
    bool held() const { return held_.has_value(); }
    const gen::StrategyPreview* preview() const { return held_ ? &held_->preview : nullptr; }

    // Errors: ws.preview.none (nothing held), preview.differs, pipeline.*, ws.bridge.branch, ws.bridge.token,
    // ws.bridge.noop, ws.service.* (stale, locked, read_only, ...). Success empties the slot; any error keeps the preview.
    Result<CommitResult> apply(DocumentBridge& bridge, StableId target, std::string label);

private:
    struct Held {
        gen::StrategyPreview preview;
        std::string baseToken;
        BranchId origin;
    };
    std::optional<Held> held_;
};

}  // namespace mg::ws
