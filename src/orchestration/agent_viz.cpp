// MG-467..MG-471 shared visualization cues: word + symbol + MG-312 token colour for every status the agent views show.
#include "midigenesis/orchestration/agent_viz.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/pianoroll/palette.h"

namespace mg::orch {

namespace {
struct CueRow {
    std::string_view word, symbol, token, icon;
};
// UTF-8 symbols: each status word of one view has its own symbol; the word is always shown beside it.
constexpr std::array<CueRow, 6> kCues = {{
    // MG-467 role catalog
    {"available", "\xE2\x97\x8B", "statusOffline", ""},           // U+25CB white circle
    {"assigned", "\xE2\x96\xB6", "statusSaving", "task"},         // U+25B6 play triangle
    {"skipped", "\xE2\x8A\x98", "statusLocked", ""},              // U+2298 circled slash
    {"completed", "\xE2\x9C\x93", "statusAccepted", "accepted"},  // U+2713 check mark
    {"contract only", "\xE2\x97\x87", "textDisabled", ""},        // U+25C7 white diamond
    {"unknown", "?", "statusUncertain", "uncertain"},
}};
}  // namespace

VizCue vizCue(std::string_view word) {
    for (const auto& r : kCues)
        if (r.word == word) return {r.word, r.symbol, r.token, r.icon};
    const auto& u = kCues.back();
    return {u.word, u.symbol, u.token, u.icon};
}

std::optional<std::string> vizThemeColor(std::string_view theme, std::string_view token) {
    static const Json tokens = [] {
        auto j = Json::parse(roll::TrackPalette::embeddedTokens());
        return j.ok() ? j.value() : Json();
    }();
    const Json& colors = tokens["themes"][theme]["colors"];
    if (!colors.isObject() || !colors.contains(token) || !colors[token].isString()) return std::nullopt;
    return colors[token].asString();
}

bool containsPercentOrEstimate(std::string_view text) {
    if (text.find('%') != std::string_view::npos) return true;
    std::string lower(text);
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    // Whole words only, so "beta" or "metadata" never match "eta".
    auto wordAt = [&](std::size_t pos, std::size_t len) {
        const bool before = pos == 0 || !std::isalpha(static_cast<unsigned char>(lower[pos - 1]));
        const bool after = pos + len >= lower.size() || !std::isalpha(static_cast<unsigned char>(lower[pos + len]));
        return before && after;
    };
    for (std::string_view w : {"eta", "remaining", "estimated time", "almost done", "percent", "time left"})
        for (auto pos = lower.find(w); pos != std::string::npos; pos = lower.find(w, pos + 1))
            if (wordAt(pos, w.size())) return true;
    return false;
}

}  // namespace mg::orch
