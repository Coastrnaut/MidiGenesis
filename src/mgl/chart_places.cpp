// MG-4576: the place of a note in a built MG Chart song; MG-4575: the warnings on bends and mutes
// (include/midigenesis/mgl/chart_places.h).
#include "midigenesis/mgl/chart_places.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>

#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_text.h"
#include "midigenesis/theory/theory.h"

namespace mg::chart {

ChartBars::ChartBars(const ChartDocument& doc) {
    double t = 0;
    for (const auto& s : doc.sections)
        for (std::size_t i = 0; i < s.metres.size(); ++i) {
            bars_.push_back({t, s.name, static_cast<int>(i) + 1});
            t += static_cast<double>(s.metres[i].num) * 4 * doc.ppq / s.metres[i].den;
        }
    end_ = t;
    least_ = 12.0 * doc.ppq / 480;
}

ChartPlace ChartBars::bar(int songBar) const {
    return songBar < 1 || songBar > static_cast<int>(bars_.size()) ? ChartPlace{} : at(bars_[static_cast<std::size_t>(songBar) - 1].start);
}

std::pair<int, int> ChartBars::touched(double from, double to) const {
    std::vector<double> starts;
    for (const auto& b : bars_) starts.push_back(b.start);
    const auto t = touchedBars(starts, end_, least_, from, to);
    return t.first ? t : std::pair{at(from).songBar, at(from).songBar};
}

std::pair<int, int> touchedBars(const std::vector<double>& starts, double end, double least, double from, double to) {
    int first = 0, last = 0;
    for (std::size_t i = 0; i < starts.size(); ++i) {
        const double stop = i + 1 < starts.size() ? starts[i + 1] : std::max(end, to);
        if (std::min(stop, to) - std::max(starts[i], from) <= least) continue;
        last = static_cast<int>(i) + 1;
        if (!first) first = last;
    }
    return {first, last};
}

ChartPlace ChartBars::at(double tick) const {
    ChartPlace p;
    if (bars_.empty()) return p;
    std::size_t i = 0;
    while (i + 1 < bars_.size() && bars_[i + 1].start <= tick + 1e-6) ++i;  // a triplet step is a sum of thirds
    p.section = bars_[i].section;
    p.bar = bars_[i].bar;
    p.songBar = static_cast<int>(i) + 1;
    return p;
}

Json placeJson(const ChartPlace& p) {
    return JsonObject{{"lane", p.lane},
                      {"section", p.section},
                      {"section_bar", static_cast<std::int64_t>(p.bar)},
                      {"song_bar", static_cast<std::int64_t>(p.songBar)},
                      {"places", static_cast<std::int64_t>(p.places)}};
}

std::string placeText(const ChartPlace& p) {
    return p.lane + ", section \"" + p.section + "\" bar " + std::to_string(p.bar) + " (song bar " + std::to_string(p.songBar) + ")";
}

namespace {

// Steps of a pattern as the chart writes them: counted from 1 in the pattern's own unit, bar by bar.
struct Steps {
    double bar = 16, unit = 1;  // sixteenths of a bar, sixteenths of a step
    int barOf(double pos) const { return static_cast<int>(std::floor(pos / bar + 1e-9)); }  // from 0
    std::string step(double pos, int inBar) const { return py::formatG(std::round(((pos - inBar * bar) / unit + 1) * 1000) / 1000); }
};

std::string placesText(int places) { return places > 1 ? ", " + std::to_string(places) + " places" : ""; }

// The second bend that holds the pitch until just before the note ends: "BEND 13 -2 > -2 3.7". "" when the pattern ends too soon.
std::string heldBend(const BendFall& f, const Pattern& p, int version) {
    const Steps s{static_cast<double>(p.size()), p.unit};
    const double room = p.bars * s.bar - f.from;
    const double want = std::min(room, f.rings - f.from - 0.3);
    if (want <= 0) return {};
    const double length = std::floor(want / s.unit * 100 + 1e-6) / 100;
    if (length <= 0 || f.rings - (f.from + length * s.unit + 0.25) >= 0.5 - 1e-9) return {};  // the pitch falls a quarter of a sixteenth after a ramp
    const int bar = s.barOf(f.from);
    const std::string value = py::formatG(f.value), shape = value + " > " + value + " " + py::formatG(length);
    const std::string step = s.step(f.from, bar);
    if (bar == f.controlBar) return "BEND " + step + " " + shape;
    if (version >= 3) return "BEND " + std::to_string(bar + 1) + ":" + step + " " + shape;
    return "after a line BAR " + std::to_string(bar + 1) + ": BEND " + step + " " + shape;
}

ChartWarning bendWarning(const BendFall& f, const Pattern& p, const ChartBars& bars, int version) {
    const Steps s{static_cast<double>(p.size()), p.unit};
    const int fallBar = s.barOf(f.from);
    // a note that ends on the bar line rings to the step after the last one of its bar, not to step 1 of the next
    const int ringBar = std::max(fallBar, static_cast<int>(std::ceil(f.rings / s.bar - 1e-9)) - 1);
    const auto at = [&](double pos, int bar) {
        return "step " + s.step(pos, bar) + (bar == f.controlBar ? "" : " of the pattern's bar " + std::to_string(bar + 1));
    };
    ChartWarning w;
    w.code = "chart.bend.falls_back";
    w.place = bars.at(f.tick);
    w.place.lane = f.lane;
    w.place.line = f.line;
    const std::string value = py::formatG(f.value), note = theory::midiPitchName(f.pitch), held = heldBend(f, p, version);
    w.message = "the bend to " + value + " falls back to 0 at " + at(f.from, fallBar) + ", but " + note + " rings to " + at(f.rings, ringBar) + ".";
    w.message += held.empty() ? " No bend in this pattern can hold it. End the note with the pattern, or make the pattern longer." : " To hold it, add " + held;
    w.extra["value"] = f.value;
    w.extra["falls_at"] = at(f.from, fallBar);
    w.extra["note"] = note;
    w.extra["rings_to"] = at(f.rings, ringBar);
    if (!held.empty()) w.extra["suggested"] = held;
    return w;
}

}  // namespace

std::vector<ChartWarning> chartWarnings(const BuiltSong& song, const ChartDocument& doc) {
    const ChartBars bars(doc);
    std::vector<ChartWarning> out;
    std::map<std::pair<int, std::string>, std::size_t> bends;  // (line, lane) -> its warning
    for (const auto& f : song.bendFalls) {
        const Pattern* p = doc.pattern(f.pattern);
        if (!p) continue;
        const auto [it, fresh] = bends.emplace(std::pair{f.line, f.lane}, out.size());
        if (fresh) {
            out.push_back(bendWarning(f, *p, bars, doc.version));
            continue;
        }
        auto& w = out[it->second];
        const int places = w.place.places + 1;
        if (bars.at(f.tick).songBar < w.place.songBar) w = bendWarning(f, *p, bars, doc.version);
        w.place.places = places;
    }
    for (auto& w : out) w.where = placeText(w.place) + placesText(w.place.places) + ", line " + std::to_string(w.place.line);

    std::map<int, std::vector<const MuteTook*>> mutes;  // by line; the playings of its section in song order
    for (const auto& t : song.muteTook) mutes[t.line].push_back(&t);
    for (const auto& [line, took] : mutes) {
        ChartWarning w;
        w.code = "chart.mute.more_lanes";
        w.place = bars.at(took.front()->tick);
        w.place.line = line;
        w.place.places = static_cast<int>(took.size());
        std::vector<std::pair<std::string, int>> lanes;
        for (const auto* t : took)
            for (const auto& [lane, notes] : t->lanes) {
                const auto it = std::find_if(lanes.begin(), lanes.end(), [&, code = lane](const auto& x) { return x.first == code; });
                if (it == lanes.end()) lanes.emplace_back(lane, notes);
                else it->second += notes;
            }
        std::string words, groups, names;
        for (const auto& x : took.front()->who) {
            words += " " + x;
            if (x == "KIT" || x == "ANVIL") groups += (groups.empty() ? "" : " and ") + x;
        }
        Json list = Json::array();
        for (const auto& [lane, notes] : lanes) {
            names += (names.empty() ? "" : ", ") + lane + " (" + std::to_string(notes) + (notes == 1 ? " note)" : " notes)");
            list.push(JsonObject{{"lane", lane}, {"notes", static_cast<std::int64_t>(notes)}});
        }
        w.place.lane = lanes.front().first;
        w.where = "section \"" + w.place.section + "\" bar " + std::to_string(w.place.bar) + " (song bar " + std::to_string(w.place.songBar) + ")" +
                  placesText(w.place.places) + ", line " + std::to_string(line);
        w.message = "mute" + words + " also silences " + names + ". To keep " + (lanes.size() == 1 && lanes.front().second == 1 ? "it" : "them") +
                    ", name the drum lanes in place of " + groups;
        w.extra["lanes"] = std::move(list);
        out.push_back(std::move(w));
    }
    std::stable_sort(out.begin(), out.end(), [](const ChartWarning& a, const ChartWarning& b) { return a.place.line < b.place.line; });
    return out;
}

ChartPlace patternPlace(const BuiltSong& song, const ChartDocument& doc, int line) {
    const Pattern* own = nullptr;  // the pattern that has the line; a copy of it plays the line too
    for (const auto& x : doc.patterns)
        if (x.line <= line && (!own || x.line > own->line)) own = &x;
    ChartPlace place;
    place.places = 0;
    if (!own) return place;
    const auto has = [line](const auto& list) { return std::any_of(list.begin(), list.end(), [line](const auto& x) { return x.line == line; }); };
    const Pattern* first = own;
    double tick = 0;
    for (const auto& x : doc.patterns) {
        if (&x != own && !has(x.controls) && !has(x.events)) continue;
        const auto it = song.plays.find(x.name);
        if (it == song.plays.end() || it->second.empty()) continue;
        const double at = *std::min_element(it->second.begin(), it->second.end());
        if (!place.places || at < tick) first = &x, tick = at;
        place.places += static_cast<int>(it->second.size());
    }
    if (const int places = place.places) {
        place = ChartBars(doc).at(tick);
        place.places = places;
    }
    place.lane = first->part;
    place.line = line;
    return place;
}

std::string patternPlaceText(const ChartPlace& p) {
    if (!p.places) return p.lane + ", not used in any section";
    return p.lane + ", pattern used at section \"" + p.section + "\" bar " + std::to_string(p.bar) + " (song bar " + std::to_string(p.songBar) + ")" +
           placesText(p.places);
}

std::string placedLine(const BuiltSong& song, const ChartDocument& doc, const Diagnostic& d) {
    std::string text = diagnosticLine(d);
    const std::string line = d.code + ": line " + std::to_string(d.span.line) + ": ";
    const auto at = text.find(line);
    if (at == std::string::npos) return text;
    return text.insert(at + line.size(), patternPlaceText(patternPlace(song, doc, d.span.line)) + ": ");
}

std::string warningLine(const ChartWarning& w) { return "warning " + w.code + ": " + w.where + ": " + w.message; }

Json warningJson(const ChartWarning& w) {
    Json j = JsonObject{{"code", w.code},
                        {"severity", "warning"},
                        {"line", static_cast<std::int64_t>(w.place.line)},
                        {"place", placeJson(w.place)},
                        {"message", w.message}};
    for (const auto& [key, value] : w.extra.asObject()) j[key] = value;
    return j;
}

}  // namespace mg::chart
