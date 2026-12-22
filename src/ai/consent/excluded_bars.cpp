// MG-2531: excluded-bar listing for the payload preview (see include/midigenesis/ai/excluded_bars.h).
#include "midigenesis/ai/excluded_bars.h"

#include <algorithm>
#include <set>
#include <utility>

namespace mg::ai {
namespace {

std::string barSpan(int first, int last) {
    return first == last ? "bar " + std::to_string(first) : "bars " + std::to_string(first) + "-" + std::to_string(last);
}
std::string numSpan(int first, int last) { return first == last ? std::to_string(first) : std::to_string(first) + "-" + std::to_string(last); }

// Merge 0-based half-open ranges that overlap or touch.
std::vector<std::pair<int, int>> merged(std::vector<std::pair<int, int>> r) {
    std::sort(r.begin(), r.end());
    std::vector<std::pair<int, int>> out;
    for (const auto& x : r) {
        if (x.first >= x.second) continue;
        if (!out.empty() && x.first <= out.back().second) out.back().second = std::max(out.back().second, x.second);
        else out.push_back(x);
    }
    return out;
}

}  // namespace

Result<ExcludedBarListing> excludedBars(const Composition& c, const ContextScope& scope, const PrivacyPolicy& policy) {
    // The same scope validation as the context itself (its error codes), so a listing exists only for a buildable context.
    if (auto ctx = buildScopedContext(c, scope, policy); !ctx.ok()) return ctx.error();
    const int total = contextSongBars(c);
    const int start = std::min(scope.startBar, total);
    const int end = scope.bars > 0 ? std::min(scope.startBar + scope.bars, total) : total;
    const auto refs = contextTrackRefs(c, policy);
    const std::set<StableId> selected(scope.tracks.begin(), scope.tracks.end());
    const std::set<StableId> priv(scope.privateTracks.begin(), scope.privateTracks.end());

    ExcludedBarListing out;
    if (start > 0) out.rows.push_back({"outside_selection", "", 1, start});
    if (end < total) out.rows.push_back({"outside_selection", "", end + 1, total});
    if (end > start) {
        for (const auto& t : c.tracks)
            if (selected.count(t.id) && priv.count(t.id)) out.rows.push_back({"private_track", refs.at(t.id), start + 1, end});
        for (const auto& t : c.tracks) {
            if (!selected.count(t.id) || priv.count(t.id)) continue;
            std::vector<std::pair<int, int>> ranges;
            for (const auto& reg : scope.privateRegions) {
                if (reg.track != 0 && reg.track != t.id) continue;
                const int regEnd = reg.bars > 0 ? reg.startBar + reg.bars : total;
                ranges.emplace_back(std::max(reg.startBar, start), std::min(regEnd, end));
            }
            for (const auto& [a, b] : merged(std::move(ranges))) out.rows.push_back({"private_region", refs.at(t.id), a + 1, b});
        }
    }
    out.text = excludedBarsText(out.rows, start + 1, end);
    return out;
}

std::string excludedBarsText(const std::vector<ExcludedBarRow>& rows, int firstSentBar, int lastSentBar) {
    if (rows.empty()) {
        if (lastSentBar < firstSentBar) return "No bar of the selected tracks is sent.";
        return "Every bar of the selected tracks in " + barSpan(firstSentBar, lastSentBar) + " is sent.";
    }
    std::string outside, parts;
    for (const auto& r : rows) {
        if (r.reason == "outside_selection") outside += (outside.empty() ? "" : ", ") + numSpan(r.firstBar, r.lastBar);
    }
    std::string text = "Not sent: ";
    if (!outside.empty()) parts = (outside.find_first_of("-,") == std::string::npos ? "bar " : "bars ") + outside + " (outside the selection)";
    for (const auto& r : rows) {
        std::string p;
        if (r.reason == "private_track") p = r.track + " (private track, " + barSpan(r.firstBar, r.lastBar) + ")";
        else if (r.reason == "private_region") p = r.track + " " + barSpan(r.firstBar, r.lastBar) + " (private)";
        else continue;
        parts += (parts.empty() ? "" : "; ") + p;
    }
    return text + parts + ".";
}

Status checkExcludedBars(const ExcludedBarListing& l, const Json& ctx, int songBars) {
    const int start = static_cast<int>(ctx["scope"]["startBar"].asInt(-1));
    const int bars = static_cast<int>(ctx["scope"]["bars"].asInt(-1));
    if (start < 0 || bars < 0 || songBars < 1) return Status::fail("excluded.row", "the context has no readable bar range");
    // Bars (0-based) that hold a sent note, per track reference and overall.
    std::set<std::pair<std::string, int>> sentByTrack;
    std::set<int> sentAny;
    if (ctx["tracks"].isArray())
        for (const auto& t : ctx["tracks"].asArray()) {
            const std::string ref = t["ref"].asString();
            if (!t["notes"].isArray()) continue;
            for (const auto& n : t["notes"].asArray()) {
                if (!n.isArray() || n.asArray().empty()) continue;
                const int bar = static_cast<int>(n.asArray()[0].asInt(-1));
                sentByTrack.insert({ref, bar});
                sentAny.insert(bar);
            }
        }
    std::set<int> outsideListed;
    for (const auto& r : l.rows) {
        const bool known = r.reason == "outside_selection" || r.reason == "private_track" || r.reason == "private_region";
        if (!known || r.firstBar < 1 || r.lastBar < r.firstBar || r.lastBar > songBars)
            return Status::fail("excluded.row", "a row is out of the song's bars or has an unknown reason");
        for (int b = r.firstBar - 1; b < r.lastBar; ++b) {
            if (r.reason == "outside_selection") {
                if (sentAny.count(b)) return Status::fail("excluded.sent_bar", "bar " + std::to_string(b + 1) + " is listed as not sent but carries notes");
                outsideListed.insert(b);
            } else if (sentByTrack.count({r.track, b})) {
                return Status::fail("excluded.sent_bar", r.track + " bar " + std::to_string(b + 1) + " is listed as private but its notes are sent");
            }
        }
    }
    std::set<int> outsideExpected;
    for (int b = 0; b < songBars; ++b)
        if (b < start || b >= start + bars) outsideExpected.insert(b);
    if (outsideListed != outsideExpected) return Status::fail("excluded.range", "the bars outside the selection are not listed exactly");
    return okStatus();
}

}  // namespace mg::ai
