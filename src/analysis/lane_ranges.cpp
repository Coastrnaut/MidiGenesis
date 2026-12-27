// MG-4576: the lanes' playable ranges and the range check (include/midigenesis/analysis/lane_ranges.h).
#include "midigenesis/analysis/lane_ranges.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <set>

#include "midigenesis/theory/theory.h"

namespace mg::analysis::ranges {

namespace {

constexpr std::size_t kListed = 6;  // notes and bars named in one line

// Collects the notes of one finding; the place is that of the note written first.
struct Group {
    int count = 0;
    std::set<int> pitches, bars;
    double first = 0;
    chart::ChartPlace place;
    void add(const chart::BuiltNote& n, const chart::ChartBars& bars_) {
        chart::ChartPlace p = bars_.at(n.hit.written);
        p.line = n.hit.line;
        if (count++ == 0 || n.hit.written < first) {
            first = n.hit.written;
            place = p;
        }
        pitches.insert(n.pitch);
        bars.insert(p.songBar);
    }
};

RangeFinding finding(const char* code, const std::string& lane, const Group& g) {
    RangeFinding f;
    f.code = code;
    f.lane = lane;
    f.pitches.assign(g.pitches.begin(), g.pitches.end());
    f.place = g.place;
    f.place.lane = lane;
    f.place.places = static_cast<int>(g.bars.size());  // the bars of the song with such a note
    f.count = g.count;
    f.songBars.assign(g.bars.begin(), g.bars.end());
    return f;
}

// "A, B" or "A, B, C, D, E, F and 2 more"
template <typename T, typename Name>
std::string listed(const std::vector<T>& v, Name name) {
    std::string out;
    for (std::size_t i = 0; i < v.size() && i < kListed; ++i) out += (i ? ", " : "") + name(v[i]);
    if (v.size() > kListed) out += " and " + std::to_string(v.size() - kListed) + " more";
    return out;
}
std::string laneList(const std::vector<std::string>& v) {
    std::string out;
    for (const auto& x : v) out += (out.empty() ? "" : ", ") + x;
    return out;
}

std::string lowerCase(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// The SHA-256 of the kit that the map was measured on; "" when the map does not say.
std::string measuredKit(const sound::Keymap& km) {
    if (!km.sources.isObject() || !km.sources["kit_file"].isObject() || !km.sources["kit_file"]["sha256"].isString()) return {};
    return lowerCase(km.sources["kit_file"]["sha256"].asString());
}

chart::Dialect otherOf(chart::Dialect d) { return d == chart::Dialect::Funk ? chart::Dialect::Industrial : chart::Dialect::Funk; }

int namesOf(const sound::Keymap& km, chart::Dialect d) {
    int n = 0;
    for (const auto& l : km.lanes)
        for (const auto& info : chart::dialectInfo(d).lanes) n += l.name == info.trackName ? 1 : 0;
    return n;
}

bool isDrumLane(const chart::DialectInfo& info, const std::string& code) {
    return std::find(info.drumLanes.begin(), info.drumLanes.end(), code) != info.drumLanes.end();
}

std::string textOf(const RangeFinding& f, const RangeReport& r) {
    const bool one = f.pitches.size() == 1;
    std::string t = chart::placeText(f.place) + ": " + listed(f.pitches, theory::midiPitchName);
    if (f.code == "chart.range.instrument")
        t += std::string(one ? " is " : " are ") + (f.side == "low" ? "below " : "above ") + theory::midiPitchName(f.limit) + ", the " +
             (f.side == "low" ? "lowest" : "highest") + " note of the instrument";
    else if (f.code == "chart.range.kit_silent")
        t += one ? " makes no sound in this kit" : " make no sound in this kit";
    else
        t += one ? " was not tested in this kit" : " were not tested in this kit";
    t += " (" + std::to_string(f.count) + (f.count == 1 ? " note, song bar" : " notes, song bar") + (f.songBars.size() == 1 ? " " : "s ") +
         listed(f.songBars, [](int b) { return std::to_string(b); });
    if (!f.keymapLane.empty()) t += "; key map " + r.keymapName.value_or("") + ", lane " + f.keymapLane;
    return t + ")";
}

}  // namespace

const std::map<std::string, std::pair<int, int>>& laneRanges(chart::Dialect d) {
    static const std::map<std::string, std::pair<int, int>> funk = {
        {"BASS", {23, 67}}, {"SYNB", {21, 67}}, {"GTL", {40, 86}}, {"GTR", {40, 88}}, {"GTS", {40, 90}}, {"CLAV", {29, 88}},
        {"EP", {28, 100}}, {"ORGAN", {24, 96}}, {"PIANO", {21, 108}}, {"TPT", {52, 84}}, {"SAX", {49, 81}}, {"BONE", {40, 74}},
        {"SOLO", {44, 77}}, {"STRINGS", {28, 100}}, {"LEAD", {36, 96}}, {"SYNPAD", {28, 96}}, {"VOX", {40, 81}}, {"TALK", {40, 84}},
        {"VIBES", {53, 89}}, {"FX", {0, 127}}};
    static const std::map<std::string, std::pair<int, int>> none;
    return d == chart::Dialect::Funk ? funk : none;
}

KitKey kitKey(const sound::LaneSpec& lane, int written) {
    const int key = written + lane.shift;
    const auto within = [key](const std::vector<sound::Span>& spans) {
        return std::any_of(spans.begin(), spans.end(), [key](const sound::Span& s) { return s.lo <= key && key <= s.hi; });
    };
    if (within(lane.ranges) || std::find(lane.keys.begin(), lane.keys.end(), key) != lane.keys.end()) return KitKey::Sounds;
    return lane.probed && within(*lane.probed) ? KitKey::Silent : KitKey::Untested;
}

RangeReport checkRanges(const chart::BuiltSong& song, const chart::ChartDocument& doc, const KitInput& kit) {
    RangeReport r;
    r.dialect = doc.dialect;
    if (kit.keymap) {
        r.keymapName = kit.name;
        r.keymapSha256 = kit.keymap->sha256;
        const std::string measured = measuredKit(*kit.keymap);
        r.kit = !kit.kitSha256 || measured.empty() ? "not_compared" : lowerCase(*kit.kitSha256) == measured ? "same" : "other";
        r.otherDialect = namesOf(*kit.keymap, otherOf(doc.dialect)) > namesOf(*kit.keymap, doc.dialect);
        r.keymapUsed = r.kit != "other" && !r.otherDialect;
    }
    const auto& info = chart::dialectInfo(doc.dialect);
    const auto& known = laneRanges(doc.dialect);
    const chart::ChartBars bars(doc);
    for (const auto& lane : song.lanes) {
        const auto notes = chart::soundingNotes(lane);
        if (notes.empty()) continue;
        const std::string& code = lane.info.code;
        const auto range = known.find(code);
        if (range == known.end() && !isDrumLane(info, code)) r.noRange.push_back(code);
        const sound::LaneSpec* mapped = nullptr;
        if (r.keymapUsed) {
            const auto* own = info.lane(code);  // the dialect's name: a LANE line may have renamed the track
            mapped = sound::keymapLaneFor(*kit.keymap, code, own ? own->trackName : lane.info.trackName);
            if (!mapped) r.notInMap.push_back(code);
        }
        Group low, high, silent, untested;
        for (const auto* n : notes) {
            if (range != known.end() && n->pitch < range->second.first) low.add(*n, bars);
            else if (range != known.end() && n->pitch > range->second.second) high.add(*n, bars);
            else if (mapped) {  // a note the instrument cannot play is not named again for the kit
                const KitKey k = kitKey(*mapped, n->pitch);
                if (k == KitKey::Silent) silent.add(*n, bars);
                else if (k == KitKey::Untested) untested.add(*n, bars);
            }
        }
        if (low.count) {
            r.findings.push_back(finding("chart.range.instrument", code, low));
            r.findings.back().side = "low";
            r.findings.back().limit = range->second.first;
        }
        if (high.count) {
            r.findings.push_back(finding("chart.range.instrument", code, high));
            r.findings.back().side = "high";
            r.findings.back().limit = range->second.second;
        }
        if (silent.count) {
            r.findings.push_back(finding("chart.range.kit_silent", code, silent));
            r.findings.back().keymapLane = mapped->name;
        }
        if (untested.count) {
            r.findings.push_back(finding("chart.range.kit_untested", code, untested));
            r.findings.back().keymapLane = mapped->name;
        }
    }
    return r;
}

std::vector<std::string> rangeLines(const RangeReport& r) {
    std::vector<std::string> out;
    for (const auto& f : r.findings) out.push_back("warning " + f.code + ": " + textOf(f, r));
    if (!r.noRange.empty()) out.push_back("note: Not checked, no range known: " + laneList(r.noRange));
    if (!r.notInMap.empty()) out.push_back("note: Not checked, not in the key map: " + laneList(r.notInMap));
    if (!r.keymapName) {
        out.push_back("note: No kit was checked. Give its key map to check for silent keys.");
        return out;
    }
    const std::string map = "The key map " + *r.keymapName;
    if (r.kit == "other") out.push_back("note: " + map + " was measured on another kit. No key was checked against it.");
    if (r.otherDialect)
        out.push_back("note: " + map + " is for the " + chart::dialectName(otherOf(r.dialect)) + " lanes, and this chart is " +
                      chart::dialectName(r.dialect) + ". No key was checked against it.");
    if (r.kit == "not_compared")
        out.push_back("note: The kit was not compared with the key map " + *r.keymapName + ". Give the kit file to compare them.");
    return out;
}

Json rangeJson(const RangeReport& r) {
    Json warnings = Json::array();
    for (const auto& f : r.findings) {
        Json notes = Json::array(), bars = Json::array();
        for (std::size_t i = 0; i < f.pitches.size() && i < kListed; ++i) notes.push(theory::midiPitchName(f.pitches[i]));
        for (std::size_t i = 0; i < f.songBars.size() && i < kListed; ++i) bars.push(static_cast<std::int64_t>(f.songBars[i]));
        const auto more = [](std::size_t n) { return static_cast<std::int64_t>(n > kListed ? n - kListed : 0); };
        Json w = JsonObject{{"code", f.code},
                            {"severity", "warning"},
                            {"lane", f.lane},
                            {"line", static_cast<std::int64_t>(f.place.line)},
                            {"notes", std::move(notes)},
                            {"more_notes", more(f.pitches.size())},
                            {"count", static_cast<std::int64_t>(f.count)},
                            {"song_bars", std::move(bars)},
                            {"more_bars", more(f.songBars.size())},
                            {"place", chart::placeJson(f.place)},
                            {"message", textOf(f, r)}};
        if (!f.side.empty()) {
            w["side"] = f.side;
            w["limit"] = theory::midiPitchName(f.limit);
        } else {
            w["keymap_lane"] = f.keymapLane;
        }
        warnings.push(std::move(w));
    }
    Json noRange = Json::array(), notInMap = Json::array();
    for (const auto& c : r.noRange) noRange.push(c);
    for (const auto& c : r.notInMap) notInMap.push(c);
    Json out = JsonObject{{"warnings", std::move(warnings)},
                          {"not_checked", JsonObject{{"range", std::move(noRange)}, {"kit", std::move(notInMap)}}}};
    if (r.keymapName) {
        out["keymap"] = JsonObject{{"file", *r.keymapName}, {"sha256", *r.keymapSha256}, {"kit", r.kit}, {"used", r.keymapUsed}};
        if (r.otherDialect) out["keymap"]["dialect"] = chart::dialectName(otherOf(r.dialect));
    }
    return out;
}

}  // namespace mg::analysis::ranges
