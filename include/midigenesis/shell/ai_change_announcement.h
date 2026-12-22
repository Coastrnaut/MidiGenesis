#pragma once
// MG-2430 (specs/2430-mg-2430-extends-mg-308-accessibility-research) Qt-free wording of the screen reader announcement
// for a change an AI role made that the person approved: what changed, who made it, the version, and that Undo reverts
// it; and the "not applied" wording for a refused approval. The text holds only these facts: never prompt or response
// text, keys, tokens or paths. Contract: specs/2430-.../contracts/ai-change-announcement.md.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::shell {

struct AiChangeFacts {
    std::string role;                 // the AI role that made the change ("bass", "melody", ...)
    std::vector<std::string> tracks;  // changed tracks, in song order
    int firstBar = 0, lastBar = 0;    // 1-based bar range of the changed notes; 0 when no note changed
    std::string author;               // "<provider> <model>", "<provider> <model> (mock)" or "offline engines"
    std::uint64_t version = 0;        // the new version; 0 = unknown (the version part is left out)
};

// The tracks and bars whose notes differ between `before` and `after` (added, removed or changed notes; tracks matched
// by id). A track without a name is called "Track N" (1-based position).
AiChangeFacts aiChangeFacts(const Composition& before, const Composition& after, std::string role, std::string author,
                            std::uint64_t version);
// "AI change applied: <role> changed <tracks>, bars A-B, by <author>; version N. Undo reverts it."
// At most three track names, then "and N more"; "bar A" for one bar; "song settings" when no note changed.
std::string aiChangeAppliedText(const AiChangeFacts& f);
// "AI change not applied: <role>; <code> <reason>."
std::string aiChangeRefusedText(const std::string& role, const std::string& code, const std::string& reason);
// The author label of a proposal: offline engines, or provider and model (model "unreported" when empty), with
// " (mock)" for a scripted mock provider.
std::string aiChangeAuthorLabel(bool offlineEngine, const std::string& provider, const std::string& model, bool mock);

}  // namespace mg::shell
