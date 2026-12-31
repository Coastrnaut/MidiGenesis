// MG-532 noncolour cues (see include/midigenesis/timeline/cues.h). Qt-free; reads only.
#include "midigenesis/timeline/cues.h"

#include <algorithm>
#include <map>
#include <utility>

#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/lanes.h"
#include "midigenesis/timeline/status_words.h"

namespace mg::tl {

using roll::FillPattern;
using roll::Outline;

std::string_view cueCategoryName(CueCategory c) {
    switch (c) {
        case CueCategory::Lock: return "lock";
        case CueCategory::Proposal: return "proposal";
        case CueCategory::Layer: return "layer";
    }
    return "lock";
}

Outline clipOutline(bool locked) { return locked ? Outline::Dashed : Outline::None; }  // MG-532: locked clips are dashed
Outline markerOutline(bool locked) { return locked ? Outline::Dashed : Outline::Thin; }

std::vector<CueState> cueCatalog(const roll::TrackPalette& p, roll::Theme t) {
    std::vector<CueState> out;
    const roll::TrackStyle track = roll::trackStyle(p, 1, t);
    auto note = [&](CueCategory cat, const char* surface, const char* state, std::uint32_t flags) {
        const roll::NoteCues c = roll::cuesFor(flags, track.label);
        out.push_back({cat, surface, state, c.outline, c.overlay ? *c.overlay : track.pattern, c.text});
    };
    using namespace roll;
    // Locks on notes (piano roll, MG-410 cues; read only).
    note(CueCategory::Lock, "roll.note", "unlocked", 0);
    note(CueCategory::Lock, "roll.note", "locked", kLocked);
    note(CueCategory::Lock, "roll.note", "locked_selected", kLocked | kSelected);
    // Proposal status on notes.
    note(CueCategory::Proposal, "roll.note", "not_proposed", 0);
    note(CueCategory::Proposal, "roll.note", "proposed_add", kProposedAdd);
    note(CueCategory::Proposal, "roll.note", "proposed_remove", kProposedRemove);
    // Layers in the roll: the active track, context (ghost) tracks and selected notes.
    note(CueCategory::Layer, "roll.layer", "active", 0);
    note(CueCategory::Layer, "roll.layer", "context", kContext);
    note(CueCategory::Layer, "roll.layer", "selected", kSelected);
    note(CueCategory::Layer, "roll.layer", "context_locked", kContext | kLocked);
    // Timeline lane header badges (MG-434 laneCues).
    auto header = [&](CueCategory cat, const char* state, bool muted, bool solo, bool locked) {
        TrackLane lane;
        lane.trackId = 1;
        lane.name = "Bass";
        lane.muted = muted;
        lane.solo = solo;
        lane.locked = locked;
        const LaneCues c = laneCues(lane, solo);
        out.push_back({cat, "timeline.lane_header", state, Outline::None, FillPattern::Solid, c.badges.empty() ? lane.name : lane.name + "  " + c.badges});
    };
    header(CueCategory::Lock, "unlocked", false, false, false);
    header(CueCategory::Lock, "locked", false, false, true);
    header(CueCategory::Layer, "audible", false, false, false);
    header(CueCategory::Layer, "muted", true, false, false);
    header(CueCategory::Layer, "solo", false, true, false);
    // Timeline clips and section markers.
    out.push_back({CueCategory::Lock, "timeline.clip", "unlocked", clipOutline(false), track.pattern, ""});
    out.push_back({CueCategory::Lock, "timeline.clip", "locked", clipOutline(true), track.pattern, ""});
    out.push_back({CueCategory::Lock, "timeline.marker", "unlocked", markerOutline(false), FillPattern::Solid, "verse"});
    out.push_back({CueCategory::Lock, "timeline.marker", "locked", markerOutline(true), FillPattern::Solid, "verse"});
    // Timeline lane selection (MG-434): none, selected (Thin), active (Thick).
    out.push_back({CueCategory::Layer, "timeline.lane_selection", "unselected", Outline::None, FillPattern::Solid, ""});
    out.push_back({CueCategory::Layer, "timeline.lane_selection", "selected", Outline::Thin, FillPattern::Solid, ""});
    out.push_back({CueCategory::Layer, "timeline.lane_selection", "active", Outline::Thick, FillPattern::Solid, ""});
    // MG-444 overlay statuses (the stored words themselves) and, since MG-5345, the approvals list.
    auto words = [&](const char* surface, std::string state, std::string text) {
        out.push_back({CueCategory::Proposal, surface, std::move(state), Outline::None, FillPattern::Solid, std::move(text)});
    };
    for (const std::string_view w : kOverlayStatusWords) words("overlay.status", std::string(w), std::string(w));
    words("overlay.status", "stale", "staged" + std::string(kOlderVersionWords));  // last in its row: the longest text
    words("approvals.status", "waiting", std::string(kApprovalWaitingWords));
    words("approvals.status", "stale", std::string(kApprovalStaleWords));
    return out;
}

std::vector<CueDefect> cueDefects(const std::vector<CueState>& s) {
    std::vector<CueDefect> out;
    for (std::size_t i = 0; i < s.size(); ++i)
        for (std::size_t j = i + 1; j < s.size(); ++j) {
            if (s[i].category != s[j].category || s[i].surface != s[j].surface) continue;
            if (s[i].outline == s[j].outline && s[i].pattern == s[j].pattern && s[i].text == s[j].text)
                out.push_back({s[i].surface, s[i].state, s[j].state, "same outline, pattern and text (colour would be the only cue)"});
        }
    return out;
}

CueBoard cueBoard(const std::vector<CueState>& states, const roll::TrackPalette& p, roll::Theme t) {
    CueBoard b;
    std::vector<std::string> rows;
    for (const auto& s : states)
        if (std::find(rows.begin(), rows.end(), s.surface) == rows.end()) rows.push_back(s.surface);
    std::map<std::string, int> perRow;
    for (const auto& s : states) ++perRow[s.surface];
    int maxPerRow = 0;
    for (const auto& [k, n] : perRow) maxPerRow = std::max(maxPerRow, n);
    constexpr int gap = 8;
    b.list.width = gap + maxPerRow * (kCueTileWidth + gap);
    b.list.height = gap + int(rows.size()) * (kCueTileHeight + gap);
    auto style = [&](const roll::DrawStyle& s) {
        for (std::size_t i = 0; i < b.list.styles.size(); ++i)
            if (b.list.styles[i] == s) return std::uint32_t(i);
        b.list.styles.push_back(s);
        return std::uint32_t(b.list.styles.size() - 1);
    };
    auto add = [&](roll::DrawLayer layer, roll::CmdKind kind, const roll::DrawStyle& s) -> roll::DrawBatch& {
        roll::DrawBatch batch;
        batch.layer = layer;
        batch.kind = kind;
        batch.style = style(s);
        b.list.batches.push_back(std::move(batch));
        return b.list.batches.back();
    };
    roll::DrawStyle bg;
    bg.fill = p.themeColor(t, "canvas");
    add(roll::DrawLayer::Background, roll::CmdKind::Rects, bg).rects.push_back({0, 0, b.list.width, b.list.height, 0});
    const roll::Rgba color = roll::trackStyle(p, 1, t).color;
    const roll::Rgba ink = roll::labelInk(color);
    std::map<std::string, int> col;
    for (std::size_t i = 0; i < states.size(); ++i) {
        const auto& s = states[i];
        const int row = int(std::find(rows.begin(), rows.end(), s.surface) - rows.begin());
        const int c = col[s.surface]++;
        const roll::PixelRect r{gap + c * (kCueTileWidth + gap), gap + row * (kCueTileHeight + gap), kCueTileWidth, kCueTileHeight};
        roll::DrawStyle st;
        st.fill = color;
        st.stroke = ink;
        st.pattern = s.pattern;
        st.outline = s.outline;
        add(roll::DrawLayer::Active, roll::CmdKind::Rects, st).rects.push_back({std::int32_t(r.x), std::int32_t(r.y), std::int32_t(r.w), std::int32_t(r.h), 0});
        if (!s.text.empty()) {
            roll::DrawStyle ts;
            ts.stroke = ink;
            add(roll::DrawLayer::Label, roll::CmdKind::Texts, ts).texts.push_back({std::int32_t(r.x + 5), std::int32_t(r.y + 7), s.text});
        }
        b.tiles.push_back({i, r});
    }
    return b;
}

}  // namespace mg::tl
