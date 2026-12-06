// MG-669 (R6-008): product report over the shipped MG-085 near-literal screen (see originality_screen.h). The engine's
// screenOriginality and ReferenceCorpus are used unchanged; this file keeps the source table (label, provenance,
// identity, lines) beside the corpus so no label is discarded, and maps every engine match back to it.
#include "midigenesis/analysis/originality_screen.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/analysis/analysis.h"

namespace mg::analysis {

namespace {

double round6(double x) { return std::round(x * 1e6) / 1e6; }

bool pitchedTrack(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

std::vector<Note> topLine(const std::vector<Note>& notes) {
    std::map<Tick, Note> top;
    for (const auto& n : notes) {
        auto it = top.find(n.start);
        if (it == top.end() || n.pitch > it->second.pitch) top[n.start] = n;
    }
    std::vector<Note> line;
    line.reserve(top.size());
    for (auto& [k, n] : top) line.push_back(n);
    return line;
}

std::size_t ngramCount(const std::vector<Note>& melody) { return fingerprint(melody, kScreenNgram).grams.size(); }

Json lineJson(const std::string& track, const std::vector<Note>& melody) {
    Json l = Json::object();
    l["track"] = track;
    l["notes"] = static_cast<std::int64_t>(melody.size());
    l["ngrams"] = static_cast<std::int64_t>(ngramCount(melody));
    return l;
}

Json detectorJson() {
    Json d = Json::object();
    d["name"] = kScreenDetectorName;
    d["version"] = kScreenDetectorVersion;
    d["n"] = kScreenNgram;
    d["unit"] = "the top line (highest note per onset) of each pitched track; drum and percussion tracks are not screened";
    d["symbols"] = "pitch interval clamped to +/-12 semitones and duration-ratio class of consecutive notes";
    d["transposition"] = "invariant";
    d["transposition_rule"] =
        "Pitch intervals and duration ratios are compared, never absolute pitches, so a copy transposed by any interval "
        "gives the same overlap and is reported as a hit when the original is.";
    return d;
}

}  // namespace

std::vector<ScreenLine> screenLinesOf(const Composition& c) {
    std::vector<ScreenLine> out;
    for (const auto& t : c.tracks) {
        if (!pitchedTrack(t) || t.notes.empty()) continue;
        out.push_back({t.name, topLine(t.notes)});
    }
    return out;
}

Result<Json> originalityScreenJson(const Composition& candidate, const std::vector<ScreenSource>& sources, double threshold,
                                   bool callerThreshold) {
    if (!(threshold > 0.0 && threshold <= 1.0)) return Result<Json>::fail("screen.threshold", "the threshold must be greater than 0 and at most 1");
    if (sources.size() > kMaxScreenSources)
        return Result<Json>::fail("screen.sources", "at most " + std::to_string(kMaxScreenSources) + " reference sources");
    std::set<std::string> labels;
    for (const auto& s : sources) {
        if (s.label.empty() || s.label.size() > kMaxScreenLabelBytes)
            return Result<Json>::fail("screen.label", "a source label must have 1 to " + std::to_string(kMaxScreenLabelBytes) + " bytes");
        if (!labels.insert(s.label).second) return Result<Json>::fail("screen.label", "duplicate source label '" + s.label + "'");
    }

    // Engine corpus: one entry per source line, keyed "<source index>/<line index>"; the corpus applies the shipped
    // provenance rule (original or approved:...) and keeps fingerprints only, so the table below keeps the labels.
    ReferenceCorpus corpus;
    std::map<std::string, std::pair<std::size_t, std::size_t>> keyOf;
    for (std::size_t i = 0; i < sources.size(); ++i) {
        const auto& s = sources[i];
        if (s.lines.empty()) {
            // An empty source still has its provenance checked.
            ReferenceCorpus probe;
            if (auto st = probe.add("probe", s.provenance, {}); !st.ok())
                return Result<Json>::fail("screen.provenance", "source '" + s.label + "': " + st.error().message);
        }
        for (std::size_t j = 0; j < s.lines.size(); ++j) {
            const std::string key = std::to_string(i) + "/" + std::to_string(j);
            if (auto st = corpus.add(key, s.provenance, s.lines[j].melody); !st.ok())
                return Result<Json>::fail("screen.provenance", "source '" + s.label + "': " + st.error().message);
            keyOf[key] = {i, j};
        }
    }
    const OriginalityReport rep = screenOriginality(candidate, corpus, threshold);

    Json r = Json::object();
    r["schema"] = kScreenSchema;
    r["kind"] = "near_literal_screen";
    r["statement"] = kScreenStatement;
    r["disclaimer"] = rep.disclaimer;
    r["detector"] = detectorJson();
    Json th = Json::object();
    th["value"] = threshold;
    th["status"] = callerThreshold ? "caller_set" : "uncalibrated";
    th["rule"] = "hit when an overlap is at least the threshold; overlap = shared n-grams / n-grams of the reference line";
    th["note"] = "the default 0.35 stays uncalibrated until experiment E04 reports";
    r["threshold"] = std::move(th);

    Json songLines = Json::array();
    for (const auto& l : screenLinesOf(candidate)) songLines.push(lineJson(l.track, l.melody));
    r["song_lines"] = std::move(songLines);

    Json src = Json::array();
    for (const auto& s : sources) {
        Json e = Json::object();
        e["label"] = s.label;
        e["provenance"] = s.provenance;
        if (s.identity.isObject())
            for (const auto& [k, v] : s.identity.asObject()) e[k] = v;
        Json lines = Json::array();
        for (const auto& l : s.lines) lines.push(lineJson(l.track, l.melody));
        e["lines"] = std::move(lines);
        src.push(std::move(e));
    }
    r["sources"] = std::move(src);

    struct Row { double overlap; std::string source, refTrack, track; std::string provenance; };
    std::vector<Row> rows;
    double maxOverlap = 0.0;
    for (const auto& m : rep.matches) {
        auto it = keyOf.find(m.source);
        if (it == keyOf.end()) continue;
        const auto& s = sources[it->second.first];
        const double ov = round6(m.overlap);
        rows.push_back({ov, s.label, s.lines[it->second.second].track, m.track, s.provenance});
        maxOverlap = std::max(maxOverlap, ov);
    }
    std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
        if (a.overlap != b.overlap) return a.overlap > b.overlap;
        return std::tie(a.source, a.refTrack, a.track) < std::tie(b.source, b.refTrack, b.track);
    });
    Json matches = Json::array();
    for (const auto& row : rows) {
        Json m = Json::object();
        m["source"] = row.source;
        m["provenance"] = row.provenance;
        m["reference_track"] = row.refTrack;
        m["track"] = row.track;
        m["overlap"] = row.overlap;
        m["hit"] = row.overlap >= threshold;
        matches.push(std::move(m));
    }
    r["matches"] = std::move(matches);
    r["max_overlap"] = maxOverlap;
    r["outcome"] = sources.empty() ? "not_screened" : (maxOverlap >= threshold ? "hit" : "clear");  // rounded, as each match.hit
    return r;
}

}  // namespace mg::analysis
