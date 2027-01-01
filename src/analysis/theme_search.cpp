// MG-1480 theme search. See midigenesis/analysis/theme_search.h.
#include "midigenesis/analysis/theme_search.h"

#include <algorithm>
#include <string>
#include <tuple>

#include "midigenesis/analysis/motif_search.h"

namespace mg::analysis {

std::vector<Note> invertTheme(const std::vector<Note>& theme) {
    std::vector<Note> out = theme;
    if (out.empty()) return out;
    const int p0 = theme.front().pitch;
    int lo = 127, hi = 0;
    for (auto& n : out) {
        n.pitch = 2 * p0 - n.pitch;
        lo = std::min(lo, n.pitch);
        hi = std::max(hi, n.pitch);
    }
    int shift = 0;
    while (lo + shift < 0) shift += 12;
    while (hi + shift > 127 && lo + shift - 12 >= 0) shift -= 12;
    for (auto& n : out) n.pitch = std::clamp(n.pitch + shift, 0, 127);
    return out;
}

namespace {

std::string invertedType(const std::string& t) { return t == "exact" || t == "transposed" ? "inverted" : "inverted_" + t; }

ThemeSearchHit toHit(const Composition& song, const MotifSearchHit& h, bool inverted) {
    const DevelopmentOccurrence& o = h.occurrence;
    ThemeSearchHit e;
    e.trackIndex = h.trackIndex;
    e.track = o.track;
    if (h.trackIndex >= 0 && static_cast<std::size_t>(h.trackIndex) < song.tracks.size()) e.role = roleName(song.tracks[h.trackIndex].role);
    e.voice = h.voice;
    e.voiceOrder = h.voiceOrder;
    e.family = inverted ? "inverted" : "direct";
    e.type = inverted ? invertedType(o.type) : o.type;
    e.source = !inverted && o.source;
    e.bar = o.bar;
    e.beat = o.beat;
    e.barLast = o.barLast;
    e.startTick = o.startTick;
    e.endTick = o.endTick;
    e.semitones = o.semitones;
    e.matchedNotes = o.matchedNotes;
    e.themeNotes = o.motifNotes;
    return e;
}

}  // namespace

Result<ThemeSearchReport> searchTheme(const Composition& song, const std::vector<Note>& theme, const DevelopmentOptions& options) {
    auto direct = searchMotifAllVoices(song, theme, options);
    if (!direct.ok()) return Result<ThemeSearchReport>::fail(direct.error().code, direct.error().message);
    auto inverted = searchMotifAllVoices(song, invertTheme(theme), options);
    if (!inverted.ok()) return Result<ThemeSearchReport>::fail(inverted.error().code, inverted.error().message);
    ThemeSearchReport r;
    r.themeNotes = direct.value().motifNotes;
    r.themeStart = direct.value().motifStart;
    r.themeEnd = direct.value().motifEnd;
    r.onsetToleranceTicks = direct.value().onsetToleranceTicks;
    for (const auto& h : direct.value().hits) r.hits.push_back(toHit(song, h, false));
    const std::size_t directCount = r.hits.size();
    for (const auto& h : inverted.value().hits) {
        bool duplicate = false;  // FR-003: a direct hit at the same track, voice and start wins
        for (std::size_t i = 0; i < directCount && !duplicate; ++i)
            duplicate = r.hits[i].trackIndex == h.trackIndex && r.hits[i].voice == h.voice && r.hits[i].startTick == h.occurrence.startTick;
        if (!duplicate) r.hits.push_back(toHit(song, h, true));
    }
    std::stable_sort(r.hits.begin(), r.hits.end(), [](const ThemeSearchHit& a, const ThemeSearchHit& b) {
        const int fa = a.family == "direct" ? 0 : 1, fb = b.family == "direct" ? 0 : 1;
        return std::tie(a.startTick, a.trackIndex, a.voiceOrder, fa, a.type) < std::tie(b.startTick, b.trackIndex, b.voiceOrder, fb, b.type);
    });
    return r;
}

int themeFragmentMinimumV2(int n, int m) {
    if (n <= 3) return n;  // two notes are a single interval, which any line has
    return std::min(n - 1, std::max({3, (3 * n + 3) / 4, m}));
}

Result<ThemeSearchReport> searchTheme(const Composition& song, const std::vector<Note>& theme, const DevelopmentOptions& options,
                                      int reportVersion) {
    if (reportVersion == 1) return searchTheme(song, theme, options);
    if (reportVersion != 2)
        return Result<ThemeSearchReport>::fail("development.bad_version",
                                               "theme search report version " + std::to_string(reportVersion) + " is unknown (1 or 2)");
    DevelopmentOptions v2 = options;
    v2.minFragmentNotes = themeFragmentMinimumV2(static_cast<int>(theme.size()), options.minFragmentNotes);
    auto r = searchTheme(song, theme, v2);
    if (!r.ok()) return r;
    ThemeSearchReport out = r.value();
    out.version = 2;
    out.minFragmentNotes = v2.minFragmentNotes;
    out.callerMinFragmentNotes = options.minFragmentNotes;
    return out;
}

Json themeSearchReportJson(const ThemeSearchReport& r, const DevelopmentOptions& options) {
    DevelopmentOptions opt = options;
    if (r.version == 2) opt.minFragmentNotes = r.minFragmentNotes;  // the options the version 2 search ran with
    DevelopmentReport dev;
    dev.onsetToleranceTicks = r.onsetToleranceTicks;
    const Json d = developmentReportJson(dev, opt);  // the MG-680 options, serialised as MG-680 does
    Json j = Json::object();
    j["schema"] = kThemeSearchReportSchema;
    Json t = Json::object();
    t["notes"] = r.themeNotes;
    t["start_tick"] = static_cast<std::int64_t>(r.themeStart);
    t["end_tick"] = static_cast<std::int64_t>(r.themeEnd);
    j["theme"] = t;
    j["options"] = d["options"];
    Json hits = Json::array();
    for (const auto& h : r.hits) {
        Json e = Json::object();
        e["track_index"] = h.trackIndex;
        e["track"] = h.track;
        e["role"] = h.role;
        e["voice"] = h.voice;
        e["family"] = h.family;
        e["type"] = h.type;
        e["source"] = h.source;
        e["bar"] = h.bar;
        e["beat"] = h.beat;
        e["bar_last"] = h.barLast;
        e["start_tick"] = static_cast<std::int64_t>(h.startTick);
        e["end_tick"] = static_cast<std::int64_t>(h.endTick);
        e["semitones"] = h.semitones;
        e["matched_notes"] = h.matchedNotes;
        e["theme_notes"] = h.themeNotes;
        hits.push(e);
    }
    j["hits"] = hits;
    if (r.version == 2) {  // MG-3845: named change; the version 1 JSON has none of these keys
        j["schema"] = kThemeSearchReportSchemaV2;
        j["report_version"] = 2;
        j["min_fragment_notes"] = r.minFragmentNotes;
        Json ch = Json::array();
        const std::string notes = std::to_string(r.themeNotes), before = std::to_string(r.callerMinFragmentNotes);
        if (r.minFragmentNotes >= r.themeNotes) ch.push(Json("MG-3845: a theme of " + notes + " notes has no fragments (version 1: from " + before + " notes)"));
        else ch.push(Json("MG-3845: fragments need at least " + std::to_string(r.minFragmentNotes) + " of " + notes + " theme notes (version 1: " + before + ")"));
        j["changes"] = ch;
    }
    return j;
}

std::vector<ThemeSearchHit> themeReturns(const ThemeSearchReport& r) {
    std::vector<ThemeSearchHit> out;
    for (const auto& h : r.hits)
        if (!h.source && h.type != "fragmented" && h.type != "inverted_fragmented") out.push_back(h);
    return out;
}

}  // namespace mg::analysis
