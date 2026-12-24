// MG-3045: see include/midigenesis/analysis/density_report.h.
#include "midigenesis/analysis/density_report.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace mg::analysis {

namespace {

using Span = std::pair<Tick, Tick>;

// The total length of the spans, overlapping or touching ones counted once.
Tick unionLength(std::vector<Span> spans) {
    std::sort(spans.begin(), spans.end());
    Tick total = 0, from = 0, to = -1;
    for (const auto& [a, b] : spans) {
        if (to < 0 || a > to) {
            if (to >= 0) total += to - from;
            from = a;
            to = b;
        } else {
            to = std::max(to, b);
        }
    }
    if (to >= 0) total += to - from;
    return total;
}

// The sounding spans of the notes cut to [from, to); notes of length zero sound nowhere.
void addSpans(const Track& t, Tick from, Tick to, std::vector<Span>& spans) {
    for (const auto& n : t.notes) {
        if (n.duration <= 0) continue;
        const Tick a = std::max(n.start, from), b = std::min(n.end(), to);
        if (b > a) spans.push_back({a, b});
    }
}

Json num4(double x) { return Json(std::round(x * 1e4) / 1e4); }

}  // namespace

DensityReport densityReport(const Composition& song) {
    DensityReport r;
    if (song.tracks.empty()) return r;
    r.songBars = song.totalBars();
    const Tick songEnd = song.timeMap.barToTick(r.songBars);
    const double ppq = song.timeMap.ppq();
    r.songBeats = static_cast<double>(songEnd) / ppq;
    for (const auto& t : song.tracks) {
        PartDensity p;
        p.part = t.name.empty() ? roleName(t.role) : t.name;
        p.role = roleName(t.role);
        p.notes = static_cast<int>(std::count_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start < songEnd; }));
        p.notesPerBar = r.songBars > 0 ? static_cast<double>(p.notes) / r.songBars : 0;
        std::vector<Span> spans;
        addSpans(t, 0, songEnd, spans);
        p.soundingBeats = static_cast<double>(unionLength(spans)) / ppq;
        p.soundingShare = r.songBeats > 0 ? p.soundingBeats / r.songBeats : 0;
        r.parts.push_back(p);
    }
    for (const auto& s : song.sections) {
        SectionDensity d;
        d.section = s.label;
        d.startBar = s.startBar;
        d.bars = s.bars;
        const Tick from = song.timeMap.barToTick(s.startBar);
        const Tick to = std::min(song.timeMap.barToTick(s.startBar + s.bars), songEnd);
        std::vector<Span> spans;
        for (const auto& t : song.tracks) {
            d.notes += static_cast<int>(std::count_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start >= from && n.start < to; }));
            addSpans(t, from, to, spans);
        }
        d.notesPerBar = d.bars > 0 ? static_cast<double>(d.notes) / d.bars : 0;
        d.soundingBeats = static_cast<double>(unionLength(spans)) / ppq;
        const double rangeBeats = to > from ? static_cast<double>(to - from) / ppq : 0;
        d.soundingShare = rangeBeats > 0 ? d.soundingBeats / rangeBeats : 0;
        r.sections.push_back(d);
    }
    return r;
}

Json densityReportToJson(const DensityReport& report) {
    Json j = Json::object();
    j["schema"] = Json("mg.density_report/1");
    j["about"] = Json("numbers only: how many notes start and how long notes sound (quarter-note beats); not one of the song's density metrics");
    j["song_bars"] = Json(report.songBars);
    j["song_beats"] = num4(report.songBeats);
    Json parts = Json::array();
    for (const auto& p : report.parts) {
        Json o = Json::object();
        o["part"] = Json(p.part);
        o["role"] = Json(p.role);
        o["notes"] = Json(p.notes);
        o["notes_per_bar"] = num4(p.notesPerBar);
        o["sounding_beats"] = num4(p.soundingBeats);
        o["sounding_share"] = num4(p.soundingShare);
        parts.push(o);
    }
    j["parts"] = parts;
    Json sections = Json::array();
    for (const auto& s : report.sections) {
        Json o = Json::object();
        o["section"] = Json(s.section);
        o["start_bar"] = Json(s.startBar);
        o["bars"] = Json(s.bars);
        o["notes"] = Json(s.notes);
        o["notes_per_bar"] = num4(s.notesPerBar);
        o["sounding_beats"] = num4(s.soundingBeats);
        o["sounding_share"] = num4(s.soundingShare);
        sections.push(o);
    }
    j["sections"] = sections;
    return j;
}

}  // namespace mg::analysis
