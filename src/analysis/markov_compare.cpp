// MG-2288: motif typicality under the baseline and the project Markov model (header markov_compare.h).
#include "midigenesis/analysis/markov_compare.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {
namespace {

double round6(double v) { return std::round(v * 1e6) / 1e6; }

// Notes in time order, the highest pitch kept when notes start together.
std::vector<Note> line(std::vector<Note> notes) {
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch > b.pitch; });
    std::vector<Note> out;
    for (const auto& n : notes)
        if (out.empty() || out.back().start != n.start) out.push_back(n);
    return out;
}

std::vector<int> intervalsOf(const std::vector<int>& pitches) {
    std::vector<int> iv;
    for (std::size_t i = 1; i < pitches.size(); ++i) iv.push_back(pitches[i] - pitches[i - 1]);
    return iv;
}

void addKnown(const gen::MarkovModel& m, std::set<int>& vocabulary) {
    for (const auto& [ctx, nexts] : m.counts) {
        for (int iv : ctx) vocabulary.insert(iv);
        for (const auto& [iv, n] : nexts) vocabulary.insert(iv);
    }
}

MarkovSideScore side(const gen::MarkovModel& m, const std::vector<int>& intervals, const std::set<int>& vocabulary) {
    const auto s = gen::markovIntervalScore(m, intervals, vocabulary);
    return {s.meanLog2, s.seenShare};
}

std::string closer(const MarkovSideScore& baseline, const MarkovSideScore& project) {
    if (std::abs(baseline.meanLog2 - project.meanLog2) < kMarkovTieBits) return "tie";
    return baseline.meanLog2 > project.meanLog2 ? "baseline" : "project";
}

// The motif's first occurrence: pitches and whether they came from notes.
std::pair<std::vector<int>, bool> motifPitches(const Composition& c, const MotifDef& def) {
    for (const auto& t : c.tracks) {
        const auto notes = line(t.notes);
        auto first = std::find_if(notes.begin(), notes.end(), [&](const Note& n) { return n.motifId == def.id; });
        if (first == notes.end()) continue;
        std::vector<int> pitches;
        for (auto it = first; it != notes.end() && it->motifId == def.id; ++it) pitches.push_back(it->pitch);
        return {pitches, true};
    }
    std::vector<int> pitches;
    const auto scale = theory::findScale(c.key.scale);
    if (!scale.ok()) return {pitches, false};
    for (int d : def.degrees) pitches.push_back(theory::degreeToPitch(d, 60 + c.key.tonic, scale.value()));
    return {pitches, false};
}

}  // namespace

MarkovMotifComparison markovMotifComparison(const Composition& c, const Track* melodyTrack) {
    MarkovMotifComparison out;
    const auto& corpus = gen::markovBaselineCorpus();
    out.baselineSequences = corpus.size();
    for (const auto& s : corpus) out.baselineIntervals += s.pitches.size() > 1 ? s.pitches.size() - 1 : 0;
    const auto baselineModel = gen::trainMarkov(corpus, 1);  // named: GCC 15 -Wfree-nonheap-object on the temporary
    const auto& baseline = baselineModel.value();
    const std::vector<Note> melody = melodyTrack ? line(melodyTrack->notes) : melodyNotes(c);

    if (c.motifs.empty()) {
        MarkovMotifRow r;
        r.id = "melody";
        r.source = "melody";
        std::vector<int> pitches;
        for (const auto& n : melody) pitches.push_back(n.pitch);
        r.intervals = intervalsOf(pitches);
        r.projectReason = "no_motif";
        if (r.intervals.empty()) {
            r.reason = "no_intervals";
        } else {
            std::set<int> vocabulary(r.intervals.begin(), r.intervals.end());
            addKnown(baseline, vocabulary);
            r.baseline = side(baseline, r.intervals, vocabulary);
        }
        out.rows.push_back(std::move(r));
        return out;
    }

    for (const auto& def : c.motifs) {
        MarkovMotifRow r;
        r.id = def.id;
        const auto [pitches, fromNotes] = motifPitches(c, def);
        r.source = fromNotes ? "notes" : "degrees";
        r.intervals = intervalsOf(pitches);
        // The project model: the melody line without this motif's notes, in runs split at each left-out note.
        std::vector<gen::TrainingSequence> runs(1);
        for (const auto& n : melody) {
            if (n.motifId == def.id) {
                if (!runs.back().pitches.empty()) runs.emplace_back();
                continue;
            }
            runs.back().pitches.push_back(n.pitch);
        }
        std::size_t projectIntervals = 0;
        for (auto& run : runs) {
            run.provenance = "original";
            projectIntervals += run.pitches.size() > 1 ? run.pitches.size() - 1 : 0;
        }
        const auto projectModel = gen::trainMarkov(runs, 1);  // named, as baseline above
        const auto& project = projectModel.value();
        if (projectIntervals < 2) r.projectReason = "project_too_short";
        if (r.intervals.empty()) {
            r.reason = "no_intervals";
            out.rows.push_back(std::move(r));
            continue;
        }
        std::set<int> vocabulary(r.intervals.begin(), r.intervals.end());
        addKnown(baseline, vocabulary);
        addKnown(project, vocabulary);
        r.baseline = side(baseline, r.intervals, vocabulary);
        if (r.projectReason.empty()) {
            r.project = side(project, r.intervals, vocabulary);
            r.closerTo = closer(*r.baseline, *r.project);
        }
        out.rows.push_back(std::move(r));
    }
    return out;
}

Json toJson(const MarkovMotifComparison& m) {
    Json j = Json::object();
    j["order"] = Json(m.order);
    Json base = Json::object();
    base["sequences"] = Json(static_cast<std::int64_t>(m.baselineSequences));
    base["intervals"] = Json(static_cast<std::int64_t>(m.baselineIntervals));
    j["baseline"] = base;
    auto sideJson = [](const std::optional<MarkovSideScore>& s) {
        if (!s) return Json();
        Json x = Json::object();
        x["mean_log2"] = Json(round6(s->meanLog2));
        x["seen_share"] = Json(round6(s->seenShare));
        return x;
    };
    auto text = [](const std::string& s) { return s.empty() ? Json() : Json(s); };
    Json rows = Json::array();
    for (const auto& r : m.rows) {
        Json x = Json::object();
        x["id"] = r.id;
        x["source"] = r.source;
        Json iv = Json::array();
        for (int i : r.intervals) iv.push(Json(i));
        x["intervals"] = iv;
        x["reason"] = text(r.reason);
        x["baseline"] = sideJson(r.baseline);
        x["project"] = sideJson(r.project);
        x["project_reason"] = text(r.projectReason);
        x["closer_to"] = text(r.closerTo);
        rows.push(x);
    }
    j["rows"] = rows;
    return j;
}

}  // namespace mg::analysis
