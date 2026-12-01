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
// No two words share a symbol, so a symbol alone never names two statuses.
constexpr std::array<CueRow, 28> kCues = {{
    // MG-467 role catalog
    {"available", "\xE2\x97\x8B", "statusOffline", ""},           // U+25CB white circle
    {"assigned", "\xE2\x97\x86", "statusSaving", "task"},         // U+25C6 black diamond
    {"skipped", "\xE2\x8A\x98", "statusLocked", ""},              // U+2298 circled slash
    {"completed", "\xE2\x9C\x93", "statusAccepted", "accepted"},  // U+2713 check mark
    {"contract only", "\xE2\x97\x87", "textDisabled", ""},        // U+25C7 white diamond
    // MG-468 task states (MG-357 names)
    {"queued", "\xE2\x97\x8C", "statusOffline", ""},                   // U+25CC dotted circle
    {"ready", "\xE2\x96\xB7", "statusSaving", ""},                     // U+25B7 white right triangle
    {"running", "\xE2\x96\xB6", "statusSaving", "task"},               // U+25B6 black right triangle
    {"waiting_approval", "\xE2\x97\x90", "statusProposal", "proposal"},  // U+25D0 circle, left half black
    {"succeeded", "\xE2\x9C\x94", "statusAccepted", "accepted"},       // U+2714 heavy check mark
    {"failed", "\xE2\x9C\x97", "statusFailed", "save-failed"},         // U+2717 ballot x
    {"cancelled", "\xE2\x88\x85", "statusLocked", ""},                 // U+2205 empty set
    {"interrupted", "\xE2\x80\x96", "statusNotSaved", ""},             // U+2016 double vertical line
    {"uncertain", "\xE2\x81\x87", "statusUncertain", "uncertain"},     // U+2047 double question mark
    // MG-469 progress map (queued and running reuse the task-state cues)
    {"not started", "\xE2\x97\xAF", "textDisabled", ""},     // U+25EF large circle
    {"draft", "\xE2\x9C\x8E", "statusDraft", "draft"},       // U+270E pencil
    {"approved", "\xE2\x98\x85", "statusAccepted", "accepted"},  // U+2605 black star
    {"blocked", "\xE2\x8A\x97", "statusFailed", ""},          // U+2297 circled times
    // MG-471 authorship (provenance badges)
    {"person", "\xE2\x99\xA6", "statusAccepted", ""},               // U+2666 black diamond suit
    {"Claude", "\xE2\x9D\x96", "statusProposal", "proposal"},       // U+2756 black diamond minus white x
    {"Qwen", "\xE2\x9D\x8B", "statusProposal", "proposal"},         // U+274B heavy eight teardrop-spoked asterisk
    {"local model", "\xE2\x9C\xBD", "statusProposal", "proposal"},  // U+273D heavy teardrop-spoked asterisk
    {"algorithmic", "\xE2\x9A\x99", "statusSaving", ""},            // U+2699 gear
    {"mock", "\xE2\x93\x9C", "statusUncertain", "uncertain"},       // U+24DC circled latin small m
    {"replay", "\xE2\x86\xBA", "statusUncertain", "uncertain"},     // U+21BA anticlockwise open circle arrow
    {"unknown provider", "\xE2\x9D\x94", "statusOffline", ""},      // U+2754 white question mark ornament
    {"system", "\xE2\x96\xA3", "statusLocked", ""},                 // U+25A3 white square containing black small square
    {"unknown", "?", "statusUncertain", "uncertain"},
}};
}  // namespace

VizCue vizCue(std::string_view word) {
    for (const auto& r : kCues)
        if (r.word == word) return {r.word, r.symbol, r.token, r.icon};
    const auto& u = kCues.back();
    return {u.word, u.symbol, u.token, u.icon};
}

std::vector<std::string_view> vizCueWords() {
    std::vector<std::string_view> v;
    for (const auto& r : kCues) v.push_back(r.word);
    return v;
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
