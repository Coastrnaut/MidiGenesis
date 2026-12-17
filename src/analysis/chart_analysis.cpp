#include "midigenesis/analysis/chart_analysis.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/section_trajectory.h"

namespace mg::chart {
namespace {
using Report = Result<Json>;
constexpr std::size_t maxBytes = 262144;
constexpr std::size_t maxNotes = 50000;

Result<Composition> scratch(std::string_view text, Dialect dialect, ChartDocument& doc) {
    using R = Result<Composition>;
    if (text.size() > maxBytes) return R::fail("chart.analysis.limit", "chart exceeds 262144 bytes");
    doc = readChart(text, dialect);
    if (!doc.fatal.empty()) return R::fail("chart.analysis.read", "chart could not be read");
    auto expanded = expandChart(doc);
    if (!expanded.ok()) return expanded.error();
    auto score = toComposition(expanded.value(), doc);
    std::size_t count = 0;
    for (const auto& track : score.tracks) count += track.notes.size();
    if (!count) return R::fail("chart.analysis.empty", "no sounding notes");
    if (count > maxNotes || score.sections.size() > 512)
        return R::fail("chart.analysis.limit", "analysis supports 50000 notes and 512 sections");
    return score;
}

std::vector<Note> topLine(const Track& t) {
    std::map<Tick, Note> top;
    for (const Note& n : t.notes) {
        auto [it, added] = top.emplace(n.start, n);
        if (!added && it->second.pitch < n.pitch) it->second = n;
    }
    std::vector<Note> line;
    for (const auto& pair : top) line.push_back(pair.second);
    return line;
}

bool leadCode(const std::string& code) {
    return code == "LEAD" || code == "LEAD2" || code == "SOLO" || code == "GTS";
}

bool triad(const std::set<int>& pcs) {
    if (pcs.size() != 3) return false;
    for (int root : pcs)
        for (auto [third, fifth] : {std::pair{3, 6}, {3, 7}, {4, 7}, {4, 8}})
            if (pcs.count((root + third) % 12) && pcs.count((root + fifth) % 12)) return true;
    return false;
}

Json leadRows(const Composition& score, Dialect dialect, std::vector<analysis::MetricResult>& metrics,
              const std::string& leadLane) {
    Json rows = Json::array();
    const auto& lanes = dialectInfo(dialect).lanes;
    // The legacy melody selector can fall back to another instrument. Isolate each
    // lead, then average each measured melody descriptor with equal lane weight.
    std::map<std::string, std::pair<double, int>> sums;
    for (std::size_t i = 0; i < score.tracks.size(); ++i) {
        const auto& t = score.tracks[i];
        if (leadLane.empty()) {
            if (t.role != TrackRole::Lead && !leadCode(lanes[i].code)) continue;
        } else if (lanes[i].code != leadLane) continue;
        auto line = topLine(t);
        auto row = leadObservation(line);
        const auto moves = row["moves"].asInt();
        row["lane"] = lanes[i].code;
        rows.push(std::move(row));
        if (line.size() < 5) continue;
        const bool hasLeap = std::adjacent_find(line.begin(), line.end(), [](const Note& a, const Note& b) {
            return std::abs(a.pitch - b.pitch) > 4;
        }) != line.end();
        Composition solo = score;
        solo.tracks = {t};
        solo.tracks.front().role = TrackRole::Lead;
        solo.tracks.front().notes = std::move(line);
        for (const auto& m : analysis::computeMetrics(solo)) {
            if (m.category != analysis::MetricCategory::Melody || m.unknown || !std::isfinite(m.value)) continue;
            if (!moves && m.id == "melody.stepwise_ratio") continue;
            if (!hasLeap && m.id == "melody.leap_recovery") continue;
            auto& sum = sums[m.id];
            sum.first += m.value;
            ++sum.second;
        }
    }
    for (auto& m : metrics) {
        if (m.category != analysis::MetricCategory::Melody) continue;
        const auto [sum, count] = sums[m.id];
        m.unknown = !count;
        if (count) m.value = sum / count;
    }
    return rows;
}

bool pitched(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

// Some legacy scalar descriptors use a neutral fallback when the population
// is empty. Exclude those values before weighting, without changing the engine.
std::set<std::string> unsupportedMetrics(const Composition& score) {
    // chart_smf.cpp imports section spans and labels, with no target energy curve.
    std::set<std::string> missing{"longform.energy_arc_fit", "expression.dynamic_arc_fit"};
    std::vector<const Note*> notes;
    int active = 0;
    bool intervals = false, gates = false, on = false, off = false;
    std::set<int> velocities;
    std::set<Tick> phases;
    const Tick beat = score.timeMap.ticksPerBeat(0);
    const Tick phrase = 4 * score.timeMap.ticksPerBar(0);
    for (const auto& t : score.tracks) {
        if (t.notes.empty()) continue;
        if (pitched(t)) ++active;
        for (const auto& n : t.notes) {
            if (score.timeMap.tickToBar(n.start).tickInBar % beat == 0) on = true;
            else off = true;
            if (n.start != t.notes.front().start) {
                intervals = true;
                if (pitched(t)) gates = true;
            }
            if (!pitched(t)) continue;
            notes.push_back(&n);
            velocities.insert(n.velocity);
            const auto phase = n.start % phrase;
            phases.insert(std::min(phase, phrase - phase));
        }
    }
    if (!on || !off) missing.insert("rhythm.accent_alignment");
    if (!intervals) missing.insert("rhythm.diversity");
    if (!gates) missing.insert("expression.articulation_variety");
    if (phases.size() < 2 || velocities.size() < 2) missing.insert("expression.velocity_arc");
    if (active < 2) missing.insert("arrangement.role_separation");

    // Until a distinct pair overlaps, every still-sounding note shares one pitch.
    std::stable_sort(notes.begin(), notes.end(), [](auto a, auto b) { return a->start < b->start; });
    const Note* longest = nullptr;
    for (auto n : notes) {
        if (longest && longest->end() > n->start && longest->pitch != n->pitch) return missing;
        if (!longest || longest->end() < n->end()) longest = n;
    }
    missing.insert("harmony.dissonance_rate");
    return missing;
}

Report likeness(const Composition& score, const Json& refs) {
    Json result = Json::object();
    result["maximum_reference_overlap"] = "unknown";
    result["references"] = Json::array();
    if (refs.isNull()) return result;
    if (!refs.isArray() || refs.size() > 8) return Report::fail("chart.analysis.references", "expected up to eight references");
    const bool measurable = std::any_of(score.tracks.begin(), score.tracks.end(), [](const Track& t) {
        return pitched(t) && topLine(t).size() >= 7;
    });
    std::set<std::string> seen;
    for (const auto& ref : refs.asArray()) {
        auto d = dialectFromName(ref["dialect"].asString());
        const auto id = ref["id"].asString();
        const auto provenance = ref["provenance"].asString();
        if ((provenance != "original" && provenance.rfind("approved:", 0) != 0) || !d || id.empty() || id.size() > 80 || !seen.insert(id).second || provenance == "approved:")
            return Report::fail("chart.analysis.reference", "expected unique id, dialect and provenance");
        ChartDocument doc;
        auto other = scratch(ref["source"].asString(), *d, doc);
        if (!other.ok()) return other.error();
        analysis::ReferenceCorpus corpus;
        for (const auto& t : other.value().tracks) {
            if (!pitched(t)) continue;
            auto added = corpus.add(id, provenance, topLine(t));
            if (!added.ok()) return added.error();
        }
        Json row = Json::object();
        row["id"] = id;
        row["overlap"] = "unknown";
        if (measurable && std::any_of(corpus.items.begin(), corpus.items.end(), [](const auto& f) { return !f.grams.empty(); })) {
            const auto value = analysis::screenOriginality(score, corpus).maxOverlap;
            row["overlap"] = value;
            result["maximum_reference_overlap"] = std::max(result["maximum_reference_overlap"].asDouble(), value);
        }
        result["references"].push(std::move(row));
    }
    return result;
}

}  // namespace

Json leadObservation(const std::vector<Note>& line) {
    int steps = 0, moves = 0;
    std::set<int> pcs;
    for (std::size_t j = 0; j < line.size(); ++j) {
        pcs.insert(line[j].pitch % 12);
        if (!j) continue;
        const int distance = std::abs(line[j].pitch - line[j - 1].pitch);
        if (distance) ++moves;
        if (distance == 1 || distance == 2) ++steps;
    }
    Json row = Json::object();
    row["onsets"] = static_cast<std::int64_t>(line.size());
    row["moves"] = moves;
    row["stepwise_share"] = moves ? Json(double(steps) / moves) : Json("unknown");
    row["possible_arpeggio_only"] = line.size() < 4 || !moves ? Json("unknown") : Json(!steps && triad(pcs));
    return row;
}

Result<Json> analyzeChart(std::string_view source, Dialect dialect, const Json& options) {
    const auto weights = options["weights"].asString();
    if (weights.empty()) return Report::fail("chart.analysis.weights", "name a weight profile explicitly");
    auto profile = analysis::weightProfileFor(weights);
    if (!profile.ok()) return profile.error();
    const auto loop = options["loop_bars"].asInt();
    if (options.contains("loop_bars") && (!options["loop_bars"].isInt() || loop < 1 || loop > 4096))
        return Report::fail("chart.analysis.loop", "loop_bars must be an integer from 1 to 4096");

    ChartDocument doc;
    auto built = scratch(source, dialect, doc);
    if (!built.ok()) return built.error();
    auto score = std::move(built).take();
    for (auto& t : score.tracks)  // MG-3636: analysis-only lane class; the chart and its MIDI are unchanged
        if (analysis::unpitchedSoundLane(weights, t.name)) t.role = TrackRole::Percussion;
    const auto leadLane = options["lead_lane"].asString();
    if (options.contains("lead_lane")) {
        const auto& lanes = dialectInfo(dialect).lanes;
        std::size_t i = 0;
        while (i < lanes.size() && lanes[i].code != leadLane) ++i;
        if (leadLane.empty() || i == lanes.size() || i >= score.tracks.size() ||
            !pitched(score.tracks[i]) || score.tracks[i].notes.empty())
            return Report::fail("chart.analysis.lead", "lead_lane must name a sounding pitched lane in this chart");
    }
    auto comparison = likeness(score, options["references"]);
    if (!comparison.ok()) return comparison.error();

    Json out = Json::object();
    out["schema"] = "mg.chart.analysis/1";
    out["dialect"] = dialectName(dialect);
    out["interpretation"] = "Observations only. Melody and loop flags are hypotheses. Likeness is limited to the selected references.";
    out["diagnostics"] = static_cast<std::int64_t>(doc.problems.size());
    out["likeness"] = std::move(comparison).take();
    out["key_estimate"] = JsonObject{{"status", "unknown"}};
    std::set<int> pcs;
    for (const auto& t : score.tracks)
        if (pitched(t)) for (const auto& n : t.notes) pcs.insert(n.pitch % 12);
    if (score.keyDeclared) {
        out["key_estimate"] = JsonObject{{"status", "declared"}, {"tonic_pc", score.key.tonic}, {"scale", score.key.scale}};
    } else if (pcs.size() >= 3) {
        const auto key = analysis::estimateKey(score, analysis::KeyEvidence::NotesOnly);
        if (std::isfinite(key.correlation) && key.correlation > 0) {
            score.key = key.key;
            out["key_estimate"] = JsonObject{{"status", "estimated"}, {"tonic_pc", key.key.tonic}, {"scale", key.key.scale}, {"correlation", key.correlation}};
        }
    }
    auto metrics = analysis::computeMetrics(score);
    out["leads"] = leadRows(score, dialect, metrics, leadLane);
    out["metrics"] = Json::object();
    const auto missing = unsupportedMetrics(score);
    for (auto& m : metrics) {
        if (missing.count(m.id) || !std::isfinite(m.value) || (out["key_estimate"]["status"].asString() == "unknown" &&
            (m.id == "harmony.scale_alignment" || m.id == "harmony.chromaticism"))) m.unknown = true;
        out["metrics"][m.id] = m.unknown ? Json("unknown") : Json(m.value);
    }
    const auto composite = analysis::compositeScore(metrics, profile.value());
    Json excluded = Json::array();
    for (const auto& id : composite.excluded) excluded.push(id);
    out["composite"] = JsonObject{{"name", "C_W"}, {"weights", weights}, {"basis", profile.value().basis},
        {"coverage", composite.coverage}, {"excluded", excluded},
        {"value", composite.coverage > 0 ? Json(composite.score) : Json("unknown")}};

    out["sections"] = Json::array();
    for (const auto& s : score.sections) {
        const auto cut = analysis::sectionCut(score, s);
        std::size_t count = 0;
        for (const auto& t : cut.tracks) count += t.notes.size();
        out["sections"].push(JsonObject{{"section", s.label}, {"first_bar", s.startBar + 1}, {"bars", s.bars},
            {"onsets", static_cast<std::int64_t>(count)}, {"notes_per_bar", count && s.bars > 0 ? Json(double(count) / s.bars) : Json("unknown")}});
    }
    out["loop_bars"] = loop ? Json(JsonObject{{"status", "declared"}, {"value", loop}}) : Json(JsonObject{{"status", "unknown"}});
    out["patterns"] = Json::array();
    std::set<std::string> used;
    for (const auto& sec : doc.sections) for (const auto& use : sec.uses) used.insert(use.pattern);
    for (const auto& pat : doc.patterns) {
        if (!used.count(pat.name)) continue;
        Json drift = "unknown";
        if (loop && pat.bars > 0) drift = Json(loop % pat.bars != 0 && pat.bars % loop != 0);
        out["patterns"].push(JsonObject{{"pattern", pat.name}, {"bars", pat.bars}, {"loop_drift", drift}});
    }
    // MG-3599: a version-2 chart's chord metrics read its declared chords (never inferred); version 1 has no such field.
    if (doc.version >= 2) out["chords"] = JsonObject{{"source", "declared"}, {"count", static_cast<std::int64_t>(score.chords.size())}};
    return out;
}

Json analysisOutputSchema() {
    return Json::parse(R"js({"type":"object","additionalProperties":false,
      "required":["schema","dialect","interpretation","diagnostics","likeness","key_estimate","leads","metrics","composite","sections","loop_bars","patterns"],
      "properties":{"schema":{"type":"string","enum":["mg.chart.analysis/1"]},"dialect":{"type":"string","enum":["industrial","funk"]},
      "interpretation":{"type":"string"},"diagnostics":{"type":"integer"},"likeness":{"type":"object","properties":{"references":{"type":"array","items":{"type":"object","properties":{"id":{"type":"string"}}}}}},
      "key_estimate":{"type":"object","properties":{"scale":{"type":"string"}}},
      "leads":{"type":"array","items":{"type":"object","properties":{"lane":{"type":"string"}}}},"metrics":{"type":"object"},"composite":{"type":"object","properties":{"name":{"type":"string","enum":["C_W"]},"weights":{"type":"string"},"basis":{"type":"string"},"excluded":{"type":"array","items":{"type":"string"}}}},
      "sections":{"type":"array","items":{"type":"object","properties":{"section":{"type":"string"}}}},"loop_bars":{"type":"object"},
      "patterns":{"type":"array","items":{"type":"object","properties":{"pattern":{"type":"string"}}}},
      "chords":{"type":"object","description":"version 2 only: the declared chord list the chord metrics read","properties":{"source":{"type":"string","enum":["declared"]},"count":{"type":"integer"}}}}})js").value();
}
}  // namespace mg::chart
