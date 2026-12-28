// MG-3027: see include/midigenesis/analysis/phrase_boundaries.h.
#include "midigenesis/analysis/phrase_boundaries.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "metric_families.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/boundary_cadence.h"

namespace mg::analysis {

namespace {

// "bar:beat", 1-based, beats in the bar's own beat; a part of a beat as up to 3 decimals.
std::string barBeat(const Composition& c, Tick t) {
    const auto p = c.timeMap.tickToBar(t);
    const double beat = 1.0 + static_cast<double>(p.tickInBar) / static_cast<double>(c.timeMap.ticksPerBeat(p.bar));
    char text[64];
    if (std::fabs(beat - std::round(beat)) < 1e-9) std::snprintf(text, sizeof text, "%d:%d", p.bar + 1, static_cast<int>(std::lround(beat)));
    else std::snprintf(text, sizeof text, "%d:%.3g", p.bar + 1, beat);
    return text;
}

bool closesOrOpens(const std::string& kind) { return kind == "PAC" || kind == "IAC" || kind == "HC" || kind == "PC" || kind == "DC"; }

}  // namespace

PhraseBoundaryReport phraseBoundaryReport(const Composition& song) {
    PhraseBoundaryReport r;
    const auto phrases = detail::melodyPhrases(song);
    r.source = phrases.empty() ? "none" : melodySourceKindName(melodySource(song).kind);
    if (phrases.empty()) r.note = "no melody";
    const double ppq = song.timeMap.ppq();
    Tick previousEnd = 0;
    for (std::size_t i = 0; i < phrases.size(); ++i) {
        PhraseRow row;
        row.index = static_cast<int>(i) + 1;
        row.start = phrases[i].front().start;
        for (const auto& n : phrases[i]) row.end = std::max(row.end, n.end());
        row.startText = barBeat(song, row.start);
        row.endText = barBeat(song, row.end);
        row.quarters = static_cast<double>(row.end - row.start) / ppq;  // as phraseLengths reads it
        if (i > 0) row.restBefore = static_cast<double>(row.start - previousEnd) / ppq;
        row.notes = static_cast<int>(phrases[i].size());
        previousEnd = row.end;
        r.phrases.push_back(row);
    }
    for (const auto& l : boundaryCadenceLabels(song).labels) {
        PhraseBoundaryRow b;
        b.section = l.section;
        b.bar = l.bar;
        b.kind = l.subtype;
        b.label = l.label;
        b.reason = l.reason;
        b.cadence = closesOrOpens(l.subtype);
        if (l.songEnd) {
            b.join = "song_end";
        } else if (r.phrases.empty()) {
            b.join = "none";
        } else {
            const Tick at = song.timeMap.barToTick(l.bar - 1);
            b.join = "rest";  // no melody onset after the boundary: the melody has ended
            for (std::size_t i = 0; i < phrases.size(); ++i) {
                const auto first = std::find_if(phrases[i].begin(), phrases[i].end(), [&](const Note& n) { return n.start >= at; });
                if (first == phrases[i].end()) continue;
                if (first != phrases[i].begin()) {
                    b.join = "no_rest";
                    b.phrase = static_cast<int>(i) + 1;
                }
                break;
            }
        }
        r.boundaries.push_back(b);
    }
    return r;
}

Json phraseBoundaryJson(const PhraseBoundaryReport& report) {
    Json j = Json::object();
    j["schema"] = Json("mg.phrase_boundaries/1");
    j["source"] = Json(report.source);
    if (!report.note.empty()) j["note"] = Json(report.note);
    Json phrases = Json::array();
    for (const auto& p : report.phrases) {
        Json o = Json::object();
        o["index"] = Json(p.index);
        o["start"] = Json(p.startText);
        o["end"] = Json(p.endText);
        o["quarters"] = Json(p.quarters);
        if (p.restBefore) o["rest_before"] = Json(*p.restBefore);
        o["notes"] = Json(p.notes);
        phrases.push(o);
    }
    j["phrases"] = phrases;
    Json boundaries = Json::array();
    for (const auto& b : report.boundaries) {
        Json o = Json::object();
        o["section"] = Json(b.section);
        o["bar"] = Json(b.bar);
        o["kind"] = Json(b.kind);
        o["label"] = Json(b.label);
        o["reason"] = Json(b.reason);
        o["cadence"] = Json(b.cadence);
        o["join"] = Json(b.join);
        if (b.join == "no_rest") o["phrase"] = Json(b.phrase);
        boundaries.push(o);
    }
    j["boundaries"] = boundaries;
    return j;
}

}  // namespace mg::analysis
