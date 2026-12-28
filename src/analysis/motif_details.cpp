// MG-3004: see include/midigenesis/analysis/motif_details.h.
#include "midigenesis/analysis/motif_details.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <set>

#include "midigenesis/analysis/expectancy_explain.h"
#include "midigenesis/core/time.h"

namespace mg::analysis {

namespace {

// The window of `len` notes of the line starting at note i, read for occurrence `kind`.
MotifOccurrence occurrenceAt(const Composition& c, const std::vector<Note>& line, std::size_t i, std::size_t len, const std::string& kind) {
    MotifOccurrence o;
    o.kind = kind;
    o.start = line[i].start;
    for (std::size_t j = i; j < i + len; ++j) {
        o.end = std::max(o.end, line[j].end());
        o.noteIds.push_back(line[j].id);
    }
    const auto first = c.timeMap.tickToBar(o.start);
    o.firstBar = first.bar + 1;
    o.lastBar = c.timeMap.tickToBar(std::max(o.start, o.end - 1)).bar + 1;
    o.loopBars = std::to_string(o.firstBar) + "-" + std::to_string(o.lastBar);
    for (const auto& s : c.sections)
        if (first.bar >= s.startBar && first.bar < s.startBar + s.bars) {
            o.section = s.label;
            break;
        }
    if (first.tickInBar != 0) {  // a pickup: a later note starts at or after the next bar line
        const Tick nextBar = c.timeMap.barToTick(first.bar + 1);
        for (std::size_t j = i + 1; j < i + len; ++j)
            if (line[j].start >= nextBar) {
                o.pickup = true;
                o.downbeatBar = first.bar + 2;
                break;
            }
    }
    return o;
}

bool isFree(const std::vector<bool>& used, std::size_t i, std::size_t len) {
    for (std::size_t j = i; j < i + len; ++j)
        if (used[j]) return false;
    return true;
}

void take(std::vector<bool>& used, std::size_t i, std::size_t len) {
    for (std::size_t j = i; j < i + len; ++j) used[j] = true;
}

// The places (given by their first note) and relatives of the figure at note `at` of the line.
MotifDetail detailOf(const Composition& c, const std::vector<Note>& line, const std::vector<std::size_t>& places, std::size_t at, std::size_t len) {
    MotifDetail d;
    std::vector<bool> used(line.size(), false);
    for (std::size_t i : places) {
        d.places.push_back(occurrenceAt(c, line, i, len, "place"));
        take(used, i, len);
    }
    std::set<int> pitches;
    for (std::size_t j = at; j < at + len; ++j) pitches.insert(line[j].pitch);
    d.staticPitch = pitches.size() == 1;
    auto rhythmEqual = [&](std::size_t i) {
        for (std::size_t k = 0; k < len; ++k)
            if (line[i + k].start - line[i].start != line[at + k].start - line[at].start || line[i + k].duration != line[at + k].duration) return false;
        return true;
    };
    auto intervalsEqual = [&](std::size_t i) {
        for (std::size_t k = 1; k < len; ++k)
            if (line[i + k].pitch - line[i + k - 1].pitch != line[at + k].pitch - line[at + k - 1].pitch) return false;
        return true;
    };
    auto pitchesEqual = [&](std::size_t i) {
        for (std::size_t k = 0; k < len; ++k)
            if (line[i + k].pitch != line[at + k].pitch) return false;
        return true;
    };
    std::vector<MotifOccurrence> found;
    // Transposed returns first (they win over rhythm-changed ones), earlier over later.
    for (std::size_t i = 0; i + len <= line.size(); ++i) {
        if (!isFree(used, i, len) || !rhythmEqual(i) || !intervalsEqual(i) || line[i].pitch == line[at].pitch) continue;
        auto o = occurrenceAt(c, line, i, len, "transposed");
        o.semitones = line[i].pitch - line[at].pitch;
        found.push_back(o);
        take(used, i, len);
    }
    for (std::size_t i = 0; i + len <= line.size(); ++i) {
        if (!isFree(used, i, len) || !pitchesEqual(i) || rhythmEqual(i)) continue;
        auto o = occurrenceAt(c, line, i, len, "rhythm_changed");
        for (std::size_t k = 0; k < len; ++k) {
            if (line[i + k].start - line[i].start != line[at + k].start - line[at].start) ++o.changedOnsets;
            if (line[i + k].duration != line[at + k].duration) ++o.changedLengths;
        }
        found.push_back(o);
        take(used, i, len);
    }
    std::stable_sort(found.begin(), found.end(), [](const MotifOccurrence& a, const MotifOccurrence& b) { return a.start < b.start; });
    if (found.size() > static_cast<std::size_t>(kMotifRelativesCap)) {
        found.resize(static_cast<std::size_t>(kMotifRelativesCap));
        d.relativesTruncated = true;
    }
    d.relatives = std::move(found);
    return d;
}

// "BAR:BEAT" of a tick (from 1; beats in halves where they fall on one), as `start` is written.
std::string barBeatText(const Composition& c, Tick t) {
    const auto at = c.timeMap.tickToBar(t);
    const Tick perBeat = c.timeMap.ticksPerBeat(at.bar);
    const Tick whole = at.tickInBar / perBeat, rest = at.tickInBar % perBeat;
    std::string beat = std::to_string(whole + 1);
    if (rest * 2 == perBeat) beat += ".5";
    else if (rest != 0) beat += "+" + std::to_string(rest) + " ticks";
    return std::to_string(at.bar + 1) + ":" + beat;
}

std::size_t indexOfStart(const std::vector<Note>& line, Tick start) {
    for (std::size_t i = 0; i < line.size(); ++i)
        if (line[i].start == start) return i;
    return line.size();
}

Json occurrenceJson(const Composition& c, const MotifOccurrence& o) {
    Json q = Json::object();
    if (o.kind != "place") {
        q["kind"] = Json(o.kind);
        if (o.kind == "transposed") q["semitones"] = Json(o.semitones);
        else {
            q["changed_onsets"] = Json(o.changedOnsets);
            q["changed_lengths"] = Json(o.changedLengths);
        }
        q["start"] = static_cast<std::int64_t>(o.start);
        q["position"] = formatPosition(c.timeMap.positionAt(o.start));
        q["end"] = static_cast<std::int64_t>(o.end);
        Json ids = Json::array();
        for (StableId id : o.noteIds) ids.push(Json(static_cast<std::uint64_t>(id)));
        q["note_ids"] = ids;
    }
    q["first_bar"] = Json(o.firstBar);
    q["last_bar"] = Json(o.lastBar);
    q["loop_bars"] = Json(o.loopBars);
    q["section"] = o.section.empty() ? Json() : Json(o.section);
    q["pickup"] = Json(o.pickup);
    if (o.pickup) q["downbeat_bar"] = Json(o.downbeatBar);
    return q;
}

void mergeInto(Json& target, const Json& added) {
    for (const auto& [k, v] : added.asObject()) target[k] = v;
}

Json relativesJson(const Composition& c, const MotifDetail& d) {
    Json a = Json::array();
    for (const auto& r : d.relatives) a.push(occurrenceJson(c, r));
    return a;
}

}  // namespace

Result<Tick> parseMotifStart(const Composition& c, const std::string& text) {
    const auto colon = text.find(':');
    auto bad = [&] { return Result<Tick>::fail("studio.usage.params", "start must be BAR:BEAT from 1 with the beat in halves, such as 1:4.5 (got '" + text + "')"); };
    if (colon == std::string::npos || colon == 0 || colon + 1 >= text.size() || text.size() > 16) return bad();
    const std::string barText = text.substr(0, colon), beatText = text.substr(colon + 1);
    if (!std::all_of(barText.begin(), barText.end(), [](unsigned char ch) { return std::isdigit(ch) != 0; })) return bad();
    if (!std::all_of(beatText.begin(), beatText.end(), [](unsigned char ch) { return std::isdigit(ch) != 0 || ch == '.'; })) return bad();
    const int bar = std::stoi(barText);
    double beat = 0;
    try {
        beat = std::stod(beatText);
    } catch (...) {
        return bad();
    }
    if (bar < 1 || beat < 1 || std::fabs(beat * 2 - std::round(beat * 2)) > 1e-9) return bad();
    const Tick perBeat = c.timeMap.ticksPerBeat(bar - 1);
    const Tick offset = static_cast<Tick>(std::llround((beat - 1) * 2)) * perBeat / 2;
    if (offset >= c.timeMap.ticksPerBar(bar - 1)) return bad();
    return c.timeMap.barToTick(bar - 1) + offset;
}

Result<MotifDetails> motifDetails(const Composition& c, const MotifDiscovery& d, const std::optional<ChosenStart>& chosen) {
    MotifDetails out;
    for (const auto& m : d.motifs) {
        const auto line = melodyLine(c.tracks[static_cast<std::size_t>(m.track)]);
        std::vector<std::size_t> places;
        for (const auto& p : m.places) places.push_back(indexOfStart(line, p.start));
        out.motifs.push_back(detailOf(c, line, places, places.front(), m.pitches.size()));
    }
    for (const auto& o : d.ostinatos) {
        OstinatoDetail od;
        od.staticPitch = std::set<int>(o.pitches.begin(), o.pitches.end()).size() == 1;
        od.firstBar = c.timeMap.tickToBar(o.start).bar + 1;
        od.lastBar = c.timeMap.tickToBar(std::max(o.start, o.end - 1)).bar + 1;
        od.loopBars = std::to_string(od.firstBar) + "-" + std::to_string(od.lastBar);
        out.ostinatos.push_back(od);
    }
    if (chosen) {
        const auto line = melodyLine(c.tracks[static_cast<std::size_t>(chosen->track)]);
        const std::size_t at = indexOfStart(line, chosen->start);
        const auto where = barBeatText(c, chosen->start);
        if (chosen->notes < kMotifMinNotes || chosen->notes > kMotifMaxNotes)
            return Result<MotifDetails>::fail("studio.usage.params", "start_notes must be from " + std::to_string(kMotifMinNotes) + " to " + std::to_string(kMotifMaxNotes) +
                                                                        " (got " + std::to_string(chosen->notes) + ")");
        if (at == line.size()) return Result<MotifDetails>::fail("studio.usage.start", "no note of track " + std::to_string(chosen->track) + " starts at " + where);
        const auto len = static_cast<std::size_t>(chosen->notes);
        if (at + len > line.size())
            return Result<MotifDetails>::fail("studio.usage.start", "only " + std::to_string(line.size() - at) + " notes of track " + std::to_string(chosen->track) +
                                                                       " start at or after " + where + "; " + std::to_string(len) + " were asked for");
        // Its literal places: the figure itself and every later non-overlapping literal return.
        std::vector<std::size_t> places{at};
        for (std::size_t i = 0; i + len <= line.size(); ++i) {
            if (i == at || (i < at + len && i + len > at)) continue;
            bool same = true;
            for (std::size_t k = 0; k < len && same; ++k)
                same = line[i + k].pitch == line[at + k].pitch && line[i + k].start - line[i].start == line[at + k].start - line[at].start &&
                       line[i + k].duration == line[at + k].duration;
            bool overlaps = false;
            for (std::size_t p : places) overlaps = overlaps || (i < p + len && i + len > p);
            if (same && !overlaps) places.push_back(i);
        }
        std::sort(places.begin(), places.end());
        ChosenMotif cm;
        cm.track = chosen->track;
        cm.start = chosen->start;
        cm.startText = chosen->text.empty() ? where : chosen->text;
        for (std::size_t k = 0; k < len; ++k) cm.pitches.push_back(line[at + k].pitch);
        cm.detail = detailOf(c, line, places, at, len);
        out.chosen = std::move(cm);
    }
    return out;
}

void addMotifDetailsJson(const Composition& c, const MotifDetails& details, Json& report) {
    auto& motifs = report["motifs"].mutArray();
    for (std::size_t i = 0; i < motifs.size() && i < details.motifs.size(); ++i) {
        const auto& d = details.motifs[i];
        auto& places = motifs[i]["places"].mutArray();
        for (std::size_t p = 0; p < places.size() && p < d.places.size(); ++p) mergeInto(places[p], occurrenceJson(c, d.places[p]));
        motifs[i]["relatives"] = relativesJson(c, d);
        motifs[i]["relatives_truncated"] = Json(d.relativesTruncated);
        motifs[i]["static"] = Json(d.staticPitch);
    }
    auto& ostinatos = report["ostinatos"].mutArray();
    for (std::size_t i = 0; i < ostinatos.size() && i < details.ostinatos.size(); ++i) {
        ostinatos[i]["static"] = Json(details.ostinatos[i].staticPitch);
        ostinatos[i]["first_bar"] = Json(details.ostinatos[i].firstBar);
        ostinatos[i]["last_bar"] = Json(details.ostinatos[i].lastBar);
        ostinatos[i]["loop_bars"] = Json(details.ostinatos[i].loopBars);
    }
    if (details.chosen) {
        const auto& ch = *details.chosen;
        Json o = Json::object();
        o["track"] = Json(ch.track);
        o["start"] = Json(ch.startText);  // BAR:BEAT as given; the ticks are in places
        o["position"] = formatPosition(c.timeMap.positionAt(ch.start));
        o["notes"] = static_cast<std::uint64_t>(ch.pitches.size());
        Json pitches = Json::array();
        for (int p : ch.pitches) pitches.push(Json(p));
        o["pitches"] = pitches;
        o["static"] = Json(ch.detail.staticPitch);
        Json places = Json::array();
        for (const auto& p : ch.detail.places) {
            Json q = occurrenceJson(c, p);
            q["start"] = static_cast<std::int64_t>(p.start);
            q["position"] = formatPosition(c.timeMap.positionAt(p.start));
            q["end"] = static_cast<std::int64_t>(p.end);
            Json ids = Json::array();
            for (StableId id : p.noteIds) ids.push(Json(static_cast<std::uint64_t>(id)));
            q["note_ids"] = ids;
            places.push(q);
        }
        o["places"] = places;
        o["relatives"] = relativesJson(c, ch.detail);
        o["relatives_truncated"] = Json(ch.detail.relativesTruncated);
        report["chosen"] = o;
    }
}

}  // namespace mg::analysis
