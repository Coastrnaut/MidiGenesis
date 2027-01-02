#pragma once
// MG-5379: the MG-3025 promotion preview in a person's words, for the question how to promote. Contract:
// specs/5379-mg-5379-promote-window-shows-changes-and-conflicts/contracts/promotion-words.md.
// The changed notes and the conflicts are those of the preview (staging's own); nothing is worked out again here. Qt-free.
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/promotion_view.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

// One line for each changed note in the order of the song, then one for each conflict with `targetName`. Reads the versions that
// the preview names (for the parts and the metre) and stores nothing. Errors: ws.service.revision, ws.blob.*, ws.envelope.*, ws.store.*.
Result<std::string> promotionWords(WorkspaceService& service, const PromotionPreview& preview, std::string_view targetName);

}  // namespace mg::ws
