// Arrangement timeline range scopes (MG-435). See include/midigenesis/timeline/range.h.
#include "midigenesis/timeline/range.h"

#include <algorithm>
#include <climits>

#include "midigenesis/timeline/markers.h"

namespace mg::tl {

namespace {

bool validNote(const Note& n) {
    return n.duration > 0 && n.pitch >= roll::kMinPitch && n.pitch <= roll::kMaxPitch && n.start >= 0 &&
           n.start <= roll::kMaxTick - n.duration;
}

Result<RangeScope> fail(const char* code, std::string msg) { return Result<RangeScope>::fail(code, std::move(msg)); }

Result<RangeScope> build(const Timeline& tl, const Composition& song, Tick begin, Tick end, std::vector<StableId> tracks,
                         bool checkSnapshot) {
    if (begin < 0 || end > roll::kMaxTick) return fail("timeline.range_bounds", "the range is outside the supported tick range");
    if (end <= begin) return fail("timeline.range_empty", "the range is empty");
    if (checkSnapshot && !tl.isCurrentFor(song))
        return fail("timeline.timeline_stale", "the timeline was not built from this song snapshot");
    if (tracks.empty())
        for (const auto& l : tl.lanes()) tracks.push_back(l.trackId);
    std::sort(tracks.begin(), tracks.end());
    tracks.erase(std::unique(tracks.begin(), tracks.end()), tracks.end());
    for (StableId id : tracks)
        if (!tl.lane(id)) return fail("timeline.unknown_track", "track " + std::to_string(id) + " is not in the song");
    const TimeMap& tm = tl.timeMap();
    RangeScope s;
    s.begin = begin;
    s.end = end;
    const BarPosition pb = tm.tickToBar(begin);
    const BarPosition pe = tm.tickToBar(end);
    s.firstBar = pb.bar;
    s.endBar = tm.tickToBar(end - 1).bar + 1;
    s.barAligned = pb.tickInBar == 0 && pe.tickInBar == 0;
    s.tracks = tracks;
    for (const auto& t : song.tracks) {
        if (!std::binary_search(tracks.begin(), tracks.end(), t.id)) continue;
        for (const auto& n : t.notes) {
            if (!validNote(n)) continue;
            if (n.start >= begin && n.start < end) {
                s.notes.push_back(n.id);
                if (n.locked || t.locked) ++s.locked;
            } else if (n.start < begin && n.end() > begin) {
                ++s.heldOver;
            }
        }
    }
    std::sort(s.notes.begin(), s.notes.end());
    for (const auto& e : tl.sections())
        if (e.begin < end && begin < e.end) s.sections.push_back(e.key);
    s.fingerprint = tl.fingerprint();
    return s;
}

std::string plural(std::size_t n, const char* one, const char* many) {
    return std::to_string(n) + " " + (n == 1 ? one : many);
}

}  // namespace

BarRange extendBars(int anchorBar, int focusBar) {
    return {std::min(anchorBar, focusBar), std::max(anchorBar, focusBar) + 1};
}

int barAtColumn(const Timeline& tl, const roll::Viewport& vp, std::int64_t x) {
    const Tick t = std::max<Tick>(0, vp.firstTickAtX(std::max<std::int64_t>(x, 0)));
    return tl.timeMap().tickToBar(std::min(t, roll::kMaxTick)).bar;
}

Result<RangeScope> selectTicks(const Timeline& tl, const Composition& song, Tick begin, Tick end, std::vector<StableId> tracks) {
    return build(tl, song, begin, end, std::move(tracks), true);
}

Result<RangeScope> selectBars(const Timeline& tl, const Composition& song, int firstBar, int endBar, std::vector<StableId> tracks) {
    if (firstBar < 0 || endBar < 0) return fail("timeline.range_bounds", "bar numbers must not be negative");
    if (endBar <= firstBar) return fail("timeline.range_empty", "the bar range is empty");
    const Tick b = tl.timeMap().barToTick(firstBar);
    const Tick e = tl.timeMap().barToTick(endBar);  // bar ticks stay far below 2^63 for any int bar
    if (e > roll::kMaxTick) return fail("timeline.range_bounds", "the bar range ends beyond the supported tick range");
    return build(tl, song, b, e, std::move(tracks), true);
}

Result<RangeScope> selectSectionRange(const Timeline& tl, const Composition& song, std::size_t section, std::vector<StableId> tracks) {
    if (section >= tl.sections().size()) return fail("timeline.unknown_section", "there is no section " + std::to_string(section));
    return build(tl, song, tl.sections()[section].begin, tl.sections()[section].end, std::move(tracks), true);
}

Status validateScope(const RangeScope& s, const Composition& song) {
    if (songFingerprint(song) != s.fingerprint)
        return Status::fail("timeline.selection_stale", "the song changed after this range was selected; select it again or remap it");
    return okStatus();
}

Result<RangeScope> remapScope(const RangeScope& s, const Timeline& tl, const Composition& song) {
    std::vector<StableId> surviving;
    for (StableId id : s.tracks)
        if (tl.lane(id)) surviving.push_back(id);
    if (surviving.empty()) return fail("timeline.unknown_track", "none of the selected tracks is in the song any more");
    return build(tl, song, s.begin, s.end, std::move(surviving), true);
}

std::vector<StableId> tracksStartingIn(const Composition& song, const std::vector<StableId>& tracks, int firstBar, int endBar) {
    const Tick from = song.timeMap.barToTick(firstBar), to = song.timeMap.barToTick(endBar);
    std::vector<StableId> out;
    for (const auto& t : song.tracks) {
        if (std::find(tracks.begin(), tracks.end(), t.id) == tracks.end()) continue;
        const bool plays = std::any_of(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start >= from && n.start < to; });
        if (plays) out.push_back(t.id);
    }
    return out;
}

std::string scopeText(const RangeScope& s, const Timeline& tl) {
    std::string t = s.barAligned ? "Bars " + std::to_string(s.firstBar + 1) + "-" + std::to_string(s.endBar)
                                 : "Ticks " + std::to_string(s.begin) + "-" + std::to_string(s.end) + " (bars " +
                                       std::to_string(s.firstBar + 1) + "-" + std::to_string(s.endBar) + ")";
    std::string secs;
    for (const auto& key : s.sections)
        for (const auto& e : tl.sections())
            if (e.key == key) {
                if (!secs.empty()) secs += ", ";
                secs += std::string(sectionKindName(sectionKindOf(e.type))) + " '" + e.label + "'";
            }
    if (!secs.empty()) t += " (" + secs + ")";
    t += ", " + plural(s.tracks.size(), "track", "tracks") + ", " + plural(s.notes.size(), "note", "notes");
    if (s.locked > 0) t += " (" + std::to_string(s.locked) + " locked)";
    if (s.heldOver > 0) t += ", " + std::to_string(s.heldOver) + " held over";
    return t;
}

Json scopeJson(const RangeScope& s) {
    Json j = Json::object();
    j["kind"] = kScopeKind;
    j["version"] = kScopeVersion;
    j["fingerprint"] = s.fingerprint;
    Json ticks = Json::object();
    ticks["begin"] = std::int64_t(s.begin);
    ticks["end"] = std::int64_t(s.end);
    j["ticks"] = ticks;
    Json bars = Json::object();
    bars["first"] = s.firstBar + 1;
    bars["last"] = s.endBar;
    j["bars"] = bars;
    j["barAligned"] = s.barAligned;
    Json tr = Json::array();
    for (StableId id : s.tracks) tr.push(Json(std::uint64_t(id)));
    j["tracks"] = tr;
    Json notes = Json::array();
    for (StableId id : s.notes) notes.push(Json(std::uint64_t(id)));
    j["notes"] = notes;
    Json secs = Json::array();
    for (const auto& k : s.sections) secs.push(Json(k));
    j["sections"] = secs;
    j["heldOver"] = std::uint64_t(s.heldOver);
    j["locked"] = std::uint64_t(s.locked);
    return j;
}

roll::PixelRect rangeBand(const RangeScope& s, const roll::Viewport& vp) {
    const std::int64_t x0 = vp.xOfTick(s.begin);
    return {x0, 0, std::max<std::int64_t>(1, vp.xOfTick(s.end) - x0), 0};
}

}  // namespace mg::tl
