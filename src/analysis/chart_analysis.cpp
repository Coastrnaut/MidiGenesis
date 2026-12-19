#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/analysis/chart_headroom.h"

#include <algorithm>
#include <iterator>
#include <cmath>
#include <map>
#include <optional>
#include <set>
#include <string>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/range_profile.h"
#include "midigenesis/analysis/lead_map.h"
#include "midigenesis/analysis/section_trajectory.h"
#include "midigenesis/core/project.h"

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
        for (const auto& m : analysis::computeMetricsLegacyV1(solo)) {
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

// ---------------- MG-3637: CHART v2 beside v1 ----------------
namespace {
struct LaneStats {
    const Track* track = nullptr;  // null when the lane is absent, unpitched or silent
    int notes = 0, median = 0, p5 = 0, p95 = 0;
};

LaneStats laneStats(const Composition& s, std::size_t i) {
    LaneStats l;
    if (i >= s.tracks.size() || !pitched(s.tracks[i]) || s.tracks[i].notes.empty()) return l;
    const Track& t = s.tracks[i];
    std::vector<int> p, v;
    for (const Note& n : t.notes) { p.push_back(n.pitch); v.push_back(n.velocity); }
    std::stable_sort(p.begin(), p.end());
    std::stable_sort(v.begin(), v.end());
    l.track = &t;
    l.notes = static_cast<int>(t.notes.size());
    l.median = p[p.size() / 2];  // v1's median: nth_element at n/2
    l.p5 = v[v.size() * 5 / 100];
    l.p95 = v[std::min(v.size() - 1, v.size() * 95 / 100)];
    return l;
}

// Share of jointly sounding time with no pitch-class interval of 1 or 11 between the two lanes; nullopt without joint time.
std::optional<double> clashFreeShare(const Track& a, const Track& b) {
    struct Ev { Tick at; int delta; int pc; int side; };
    std::vector<Ev> evs;
    for (int side = 0; side < 2; ++side)
        for (const Note& n : (side ? b : a).notes) {
            if (n.duration <= 0) continue;
            evs.push_back({n.start, +1, n.pitch % 12, side});
            evs.push_back({n.end(), -1, n.pitch % 12, side});
        }
    std::stable_sort(evs.begin(), evs.end(), [](const Ev& x, const Ev& y) { return x.at < y.at; });
    int count[2][12] = {};
    int active[2] = {0, 0};
    double joint = 0, clash = 0;
    for (std::size_t i = 0; i < evs.size();) {
        const Tick at = evs[i].at;
        for (; i < evs.size() && evs[i].at == at; ++i) {
            count[evs[i].side][evs[i].pc] += evs[i].delta;
            active[evs[i].side] += evs[i].delta;
        }
        if (i == evs.size() || !active[0] || !active[1]) continue;
        const double len = double(evs[i].at - at);
        joint += len;
        bool hit = false;
        for (int x = 0; x < 12 && !hit; ++x)
            if (count[0][x]) hit = count[1][(x + 1) % 12] || count[1][(x + 11) % 12];
        if (hit) clash += len;
    }
    if (joint <= 0) return std::nullopt;
    return (joint - clash) / joint;
}

Json numberOr(std::optional<double> v) { return v ? Json(*v) : Json("unknown"); }
}  // namespace

const std::string& chartV2Definition() {
    static const std::string text = R"mgdef(mg.chart.v2/1
Frozen definition of CHART v2 (MG-3637, owner decisions 150 and 158). v1 is unchanged and stays official.
Inputs: candidate chart C and original chart O, same dialect, same weight profile. Lanes are matched by dialect lane code.
Pitched lanes: as v1 after the weight profile's analysis-only lane class; drum, percussion and unpitched-sound lanes are excluded.
Median: the v1 median, the element at index floor(n/2) of the lane's sorted pitches.
P5/P95: the v1 rule, sorted velocities at floor(0.05n) and min(n-1, floor(0.95n)).
role_v2: pairs = all unordered pairs of O's sounding pitched lanes, equal weight 1.
  pair credit = min(|med_C(a)-med_C(b)|, |med_O(a)-med_O(b)|); 0 when C does not sound a or b (missing).
  value = clip01(sum(credit) / (number of pairs) / 24). unknown when O has fewer than 2 sounding pitched lanes.
  C lanes O does not sound are extra and are not scored.
velocity_v2: band(l) = [P5_O(l), P95_O(l)]. eligible(l) when O has at least 4 notes in l and P95_O(l) > P5_O(l).
  lane credit = max(0, min(P95_C(l), P95_O(l)) - max(P5_C(l), P5_O(l))) / 127; 0 when C has fewer than 4 notes in l.
  value = sum(lane credit) / (number of eligible lanes). unknown when no lane is eligible. Band margin 0.
  Lanes sparse (fewer than 4 notes) or zero-span in O or in C are reported separately; no weight is redistributed.
composite_v2: the v1 composite with the same profile, every term from the v1 report, except
  arrangement.role_separation = role_v2 and expression.velocity_range = velocity_v2.
harmonic_overlap (diagnostic, never scored): per O pair with jointly sounding time T > 0,
  share of T with no pitch-class interval in {1, 11} between a sounding note of a and one of b. No exemptions.
)mgdef";
    return text;
}

std::string chartV2DefinitionSha256() { return sha256Hex(chartV2Definition()); }

Json chartV2(const Composition& candidate, const Composition& original, const std::vector<std::string>& codes,
             const std::vector<analysis::MetricResult>& v1, const analysis::WeightProfile& profile) {
    const std::size_t lanes = std::max({candidate.tracks.size(), original.tracks.size(), codes.size()});
    const auto code = [&](std::size_t i) { return i < codes.size() ? codes[i] : "track" + std::to_string(i + 1); };
    std::vector<LaneStats> o, c;
    for (std::size_t i = 0; i < lanes; ++i) { o.push_back(laneStats(original, i)); c.push_back(laneStats(candidate, i)); }

    // role: O's pair set, equal weights, each pair capped at O's distance; missing lanes credit 0 and keep their weight
    Json role = Json::object(), pairs = Json::array(), missing = Json::array(), extra = Json::array();
    Json overlapPairs = Json::array();
    double credit = 0, overlapO = 0, overlapC = 0;
    int pairCount = 0, knownO = 0, knownC = 0;
    for (std::size_t i = 0; i < lanes; ++i) {
        if (o[i].track && !c[i].track) missing.push(code(i));
        if (!o[i].track && c[i].track) extra.push(code(i));
        for (std::size_t j = i + 1; j < lanes; ++j) {
            if (!o[i].track || !o[j].track) continue;
            ++pairCount;
            const int od = std::abs(o[i].median - o[j].median);
            Json row = JsonObject{{"a", code(i)}, {"b", code(j)}, {"o_distance", od}};
            const bool both = c[i].track && c[j].track;
            const int cd = both ? std::abs(c[i].median - c[j].median) : 0;
            row["c_distance"] = both ? Json(cd) : Json("missing");
            row["credit"] = both ? std::min(cd, od) : 0;
            credit += both ? std::min(cd, od) : 0;
            pairs.push(std::move(row));
            // diagnostic only: never enters a score
            const auto so = clashFreeShare(*o[i].track, *o[j].track);
            const auto sc = both ? clashFreeShare(*c[i].track, *c[j].track) : std::nullopt;
            if (so) { overlapO += *so; ++knownO; }
            if (sc) { overlapC += *sc; ++knownC; }
            overlapPairs.push(JsonObject{{"a", code(i)}, {"b", code(j)}, {"original", numberOr(so)}, {"candidate", numberOr(sc)}});
        }
    }
    std::optional<double> roleValue;
    if (pairCount) roleValue = std::clamp(credit / pairCount / 24.0, 0.0, 1.0);
    role["value"] = numberOr(roleValue);
    role["pairs"] = std::move(pairs);
    role["missing_lanes"] = std::move(missing);
    role["extra_lanes"] = std::move(extra);

    // velocity: per-lane O band, eligibility frozen from O, credit = overlap with the band / 127, no redistribution
    Json velocity = Json::object(), laneRows = Json::array(), separate = Json::array();
    double vsum = 0;
    int eligible = 0;
    for (std::size_t i = 0; i < lanes; ++i) {
        if (!o[i].track) continue;  // candidate-only lanes are extra (role) and never scored
        const bool oSparse = o[i].notes < 4, oZero = !oSparse && o[i].p95 == o[i].p5;
        if (oSparse || oZero) {
            separate.push(JsonObject{{"lane", code(i)}, {"side", "original"}, {"reason", oSparse ? "sparse" : "zero_span"}, {"notes", o[i].notes}});
            continue;
        }
        ++eligible;
        Json row = JsonObject{{"lane", code(i)}, {"o_p5", o[i].p5}, {"o_p95", o[i].p95}, {"c_notes", c[i].notes}};
        int pinned = 0, below = 0, above = 0;
        if (c[i].track)
            for (const Note& n : c[i].track->notes) {
                if (n.velocity >= 127) ++pinned;
                if (n.velocity < o[i].p5) ++below;
                if (n.velocity > o[i].p95) ++above;
            }
        double laneCredit = 0;
        if (c[i].notes < 4) {
            row["c_p5"] = "unknown";
            row["c_p95"] = "unknown";
            separate.push(JsonObject{{"lane", code(i)}, {"side", "candidate"}, {"reason", c[i].notes ? "sparse" : "missing"}, {"notes", c[i].notes}});
        } else {
            row["c_p5"] = c[i].p5;
            row["c_p95"] = c[i].p95;
            laneCredit = std::max(0, std::min(c[i].p95, o[i].p95) - std::max(c[i].p5, o[i].p5)) / 127.0;
            if (c[i].p95 == c[i].p5)
                separate.push(JsonObject{{"lane", code(i)}, {"side", "candidate"}, {"reason", "zero_span"}, {"notes", c[i].notes}});
        }
        row["credit"] = laneCredit;
        row["pinned_127"] = pinned;
        row["below_band"] = below;
        row["above_band"] = above;
        vsum += laneCredit;
        laneRows.push(std::move(row));
    }
    std::optional<double> velocityValue;
    if (eligible) velocityValue = vsum / eligible;
    velocity["value"] = numberOr(velocityValue);
    velocity["eligible"] = eligible;
    velocity["lanes"] = std::move(laneRows);
    velocity["separate"] = std::move(separate);

    // composite: the v1 metric list with the two terms replaced, same profile and unknown rules
    auto metrics = v1;
    const auto v1Value = [&](const std::string& id) -> std::optional<double> {
        for (const auto& m : v1) if (m.id == id && !m.unknown) return m.value;
        return std::nullopt;
    };
    for (auto& m : metrics) {
        const std::optional<double>* v = m.id == "arrangement.role_separation" ? &roleValue
                                       : m.id == "expression.velocity_range" ? &velocityValue : nullptr;
        if (!v) continue;
        m.unknown = !v->has_value();
        if (*v) m.value = **v;
    }
    const auto composite = analysis::compositeScore(metrics, profile);
    const auto v1Composite = analysis::compositeScore(v1, profile);
    Json excluded = Json::array();
    for (const auto& id : composite.excluded) excluded.push(id);
    std::optional<double> v2c, v1c;
    if (composite.coverage > 0) v2c = composite.score;
    if (v1Composite.coverage > 0) v1c = v1Composite.score;
    const auto versus = [](std::optional<double> a, std::optional<double> b) {
        return Json(JsonObject{{"v1", numberOr(a)}, {"v2", numberOr(b)}, {"delta", a && b ? Json(*b - *a) : Json("unknown")}});
    };
    Json out = Json::object();
    out["version"] = "mg.chart.v2/1";
    out["definition_sha256"] = chartV2DefinitionSha256();
    out["status"] = "candidate";
    out["interpretation"] = "CHART v1 stays official. v2 is computed beside it from the original (O); the owner picks later.";
    out["role"] = std::move(role);
    out["velocity"] = std::move(velocity);
    out["harmonic_overlap"] = JsonObject{{"diagnostic", true}, {"scored", false}, {"pairs", std::move(overlapPairs)},
        {"original", knownO ? Json(overlapO / knownO) : Json("unknown")}, {"candidate", knownC ? Json(overlapC / knownC) : Json("unknown")}};
    out["composite"] = JsonObject{{"name", "C_W v2"}, {"weights", profile.name}, {"coverage", composite.coverage},
        {"excluded", excluded}, {"value", numberOr(v2c)}};
    out["versus_v1"] = JsonObject{{"arrangement.role_separation", versus(v1Value("arrangement.role_separation"), roleValue)},
        {"expression.velocity_range", versus(v1Value("expression.velocity_range"), velocityValue)},
        {"composite", versus(v1c, v2c)}};
    return out;
}

// ---------------- MG-3642: the analyze pipeline's metric part, shared with the headroom report ----------------
void laneClasses(Composition& score, const std::string& weights) {
    for (auto& t : score.tracks)  // MG-3636: analysis-only lane class; the chart and its MIDI are unchanged
        if (analysis::unpitchedSoundLane(weights, t.name)) t.role = TrackRole::Percussion;
}

Result<Composition> chartScore(std::string_view text, Dialect dialect, const std::string& weights) {
    ChartDocument doc;
    auto built = scratch(text, dialect, doc);
    if (!built.ok()) return built.error();
    auto score = std::move(built).take();
    laneClasses(score, weights);
    return score;
}

ChartTerms chartTerms(Composition& score, Dialect dialect, const std::string& leadLane, const Json* inheritedKey) {
    ChartTerms out;
    out.keyEstimate = JsonObject{{"status", "unknown"}};
    if (inheritedKey) {
        out.keyEstimate = *inheritedKey;  // a slice of a song: the whole song's key, already in score.key
    } else {
        std::set<int> pcs;
        for (const auto& t : score.tracks)
            if (pitched(t)) for (const auto& n : t.notes) pcs.insert(n.pitch % 12);
        if (score.keyDeclared) {
            out.keyEstimate = JsonObject{{"status", "declared"}, {"tonic_pc", score.key.tonic}, {"scale", score.key.scale}};
        } else if (pcs.size() >= 3) {
            const auto key = analysis::estimateKey(score, analysis::KeyEvidence::NotesOnly);
            if (std::isfinite(key.correlation) && key.correlation > 0) {
                score.key = key.key;
                out.keyEstimate = JsonObject{{"status", "estimated"}, {"tonic_pc", key.key.tonic}, {"scale", key.key.scale}, {"correlation", key.correlation}};
            }
        }
    }
    out.metrics = analysis::computeMetricsLegacyV1(score);
    out.leads = leadRows(score, dialect, out.metrics, leadLane);
    const auto missing = unsupportedMetrics(score);
    const bool keyUnknown = out.keyEstimate["status"].asString() == "unknown";
    for (auto& m : out.metrics)
        if (missing.count(m.id) || !std::isfinite(m.value) ||
            (keyUnknown && (m.id == "harmony.scale_alignment" || m.id == "harmony.chromaticism"))) m.unknown = true;
    return out;
}

static Result<Json> analyzeChartWith(std::string_view source, Dialect dialect, const Json& options, bool reportingOnly);

Result<Json> analyzeChart(std::string_view source, Dialect dialect, const Json& options) {
    return analyzeChartWith(source, dialect, options, false);
}

Result<Json> analyzeChartReport(std::string_view source, Dialect dialect, const Json& options) {
    const std::string profileName = options["profile"].asString();
    if (!options.contains("profile")) return analyzeChartWith(source, dialect, options, true);
    // MG-3706 FR-024: --profile range-<genre>-v<N> adds the range report (every term, the terms out of bounds, the
    // owner-suspect labels) beside the unchanged analysis; report only, never a target.
    if (!analysis::rangeProfileName(profileName))
        return Report::fail("chart.analysis.profile", "--profile names a range profile (range-<genre>)");
    auto range = analysis::rangeReportProfile(profileName);
    if (!range) return range.error();
    JsonObject opts;
    if (options.isObject())
        for (const auto& [k, v] : options.asObject())
            if (k != "profile" && k != "industrial_reference_text") opts[k] = v;
    if (!opts.count("weights") || !opts["weights"].isString() || opts["weights"].asString().empty())
        opts["weights"] = dialect == Dialect::Funk ? "funk" : "industrial";  // the dialect's own report beside the range report
    auto report = analyzeChartWith(source, dialect, Json(std::move(opts)), true);
    if (!report) return report;
    Json out = report.value();
    const Json diagnostics = analysis::rangeProfileDiagnostics(range.value());
    out["range_report"] = analysis::rangeTermReport(out["metrics"], range.value(), analysis::rangeGateState(range.value()), diagnostics);
    if (options.contains("industrial_reference_text")) {  // amendment 16: shown only when asked for (hidden by default)
        auto ir = analysis::rangeIndustrialReference(out["metrics"], options["industrial_reference_text"].asString(), diagnostics);
        if (!ir) return ir.error();
        if (!ir.value().isNull()) out["range_report"]["industrial_reference"] = ir.value();
    }
    return out;
}

// MG-3706: reportingOnly resolves a built range profile even without a gate record (scoring is reported, never a
// target); every other caller resolves through weightProfileFor, which refuses an ungated range profile.
static Result<Json> analyzeChartWith(std::string_view source, Dialect dialect, const Json& options, bool reportingOnly) {
    const auto weights = options["weights"].asString();
    if (weights.empty()) return Report::fail("chart.analysis.weights", "name a weight profile explicitly");
    auto profile = reportingOnly ? analysis::scoringProfileFor(weights) : analysis::weightProfileFor(weights);
    if (!profile.ok()) return profile.error();
    // MG-3683 amendment 002 (FR-020): a banded profile never scores the auto-selected lead lanes.
    if (analysis::bandedProfile(profile.value()) && !options.contains("lead_title") && !options.contains("lead_lane"))
        return Report::fail("chart.analysis.lead_required", "pass --lead-title or --lead-lane with --weights " + weights);
    // MG-3683 amendment 003 (FR-025): a banded profile scores an edit against its original, never on its own.
    if (analysis::bandedProfile(profile.value()) && !options.contains("original"))
        return Report::fail("chart.analysis.original_required",
                            "pass --original with --weights " + weights + ": industrial-v2 scores an edit against its original");
    const auto loop = options["loop_bars"].asInt();
    if (options.contains("loop_bars") && (!options["loop_bars"].isInt() || loop < 1 || loop > 4096))
        return Report::fail("chart.analysis.loop", "loop_bars must be an integer from 1 to 4096");

    ChartDocument doc;
    auto built = scratch(source, dialect, doc);
    if (!built.ok()) return built.error();
    auto score = std::move(built).take();
    laneClasses(score, weights);
    auto leadLane = options["lead_lane"].asString();
    // MG-3684: a title instead of a lane takes the lane from the pinned industrial lead-lane map; an unknown or absent
    // title scores no lead (an impossible lane code), never a guessed one.
    Json leadMap;
    if (options.contains("lead_title")) {
        const auto title = options["lead_title"].asString();
        if (options.contains("lead_lane"))
            return Report::fail("chart.analysis.lead_title", "give lead_title or lead_lane, not both");
        if (dialect != Dialect::Industrial)
            return Report::fail("chart.analysis.lead_title", "lead_title needs the industrial dialect (the map covers the industrial titles)");
        if (!options["lead_title"].isString() || title.size() != 3 ||
            !std::all_of(title.begin(), title.end(), [](char c) { return c >= '0' && c <= '9'; }))
            return Report::fail("chart.analysis.lead_title", "lead_title must be three digits, e.g. 001");
        auto map = analysis::industrialLeadMap();
        if (!map.ok()) return map.error();
        const auto* entry = analysis::findLead(map.value(), title);
        const auto sourceSha = sha256Hex(std::string(source));
        leadMap = JsonObject{{"title", title},
            {"lane", entry && entry->known() ? Json(entry->lane) : Json()},
            {"state", !entry ? "absent" : entry->known() ? "mapped" : "unknown"},
            {"source_sha256", entry ? Json(entry->sourceSha256) : Json()},
            {"map_sha256", map.value().sha256},
            {"source_matches", entry && entry->known() && entry->sourceSha256 == sourceSha},
            // MG-3684 amendment 001: one exact wording per state for every per-title output
            {"label", !entry ? std::string("lead absent (title not in the map)")
                             : entry->known() ? "lead " + entry->lane : std::string("lead unknown (no SOUND LEAD)")}};
        leadLane = entry && entry->known() ? entry->lane : std::string("-");
    }
    if (options.contains("lead_lane") || (leadMap.isObject() && leadMap["state"].asString() == "mapped")) {
        const auto& lanes = dialectInfo(dialect).lanes;
        std::size_t i = 0;
        while (i < lanes.size() && lanes[i].code != leadLane) ++i;
        if (leadLane.empty() || i == lanes.size() || i >= score.tracks.size() ||
            !pitched(score.tracks[i]) || score.tracks[i].notes.empty())
            return Report::fail("chart.analysis.lead", "lead_lane must name a sounding pitched lane in this chart");
    }
    std::optional<Composition> original;  // MG-3637: the O input for CHART v2; absent keeps the report byte for byte
    if (options.contains("original")) {
        if (!options["original"].isString() || options["original"].asString().empty())
            return Report::fail("chart.analysis.original", "original must be MG Chart text in the same dialect");
        ChartDocument originalDoc;
        auto read = scratch(options["original"].asString(), dialect, originalDoc);
        if (!read.ok()) return read.error();
        original = std::move(read).take();
        laneClasses(*original, weights);
    }
    auto comparison = likeness(score, options["references"]);
    if (!comparison.ok()) return comparison.error();

    Json out = Json::object();
    out["schema"] = "mg.chart.analysis/1";
    out["dialect"] = dialectName(dialect);
    out["interpretation"] = "Observations only. Melody and loop flags are hypotheses. Likeness is limited to the selected references.";
    out["diagnostics"] = static_cast<std::int64_t>(doc.problems.size());
    out["likeness"] = std::move(comparison).take();
    auto terms = chartTerms(score, dialect, leadLane);  // MG-3642: shared with the headroom report
    auto& metrics = terms.metrics;
    out["key_estimate"] = std::move(terms.keyEstimate);
    out["leads"] = std::move(terms.leads);
    out["metrics"] = Json::object();
    for (const auto& m : metrics) out["metrics"][m.id] = m.unknown ? Json("unknown") : Json(m.value);
    const bool banded = analysis::bandedProfile(profile.value());
    std::optional<analysis::AnchoredComposite> anchored;  // MG-3683 amendment 003 (FR-024): banded profiles only
    if (banded) {
        auto originalCopy = *original;  // chartTerms reads a working copy; chart_v2 below sees O untouched
        anchored = analysis::anchoredComposite(metrics, chartTerms(originalCopy, dialect, leadLane).metrics, profile.value());
    }
    const auto composite = anchored ? anchored->candidate : analysis::compositeScore(metrics, profile.value());
    Json excluded = Json::array();
    for (const auto& id : composite.excluded) excluded.push(id);
    out["composite"] = JsonObject{{"name", "C_W"}, {"weights", weights}, {"basis", profile.value().basis},
        {"coverage", composite.coverage}, {"excluded", excluded},
        {"value", composite.coverage > 0 ? Json(composite.score) : Json("unknown")},
        {"profile_version", analysis::profileVersion(profile.value())}};  // MG-3683: every CHART result names it
    if (!profile.value().sha256.empty()) out["composite"]["profile_sha256"] = profile.value().sha256;
    if (anchored) {  // MG-3683 amendment 002 (FR-021), with amendment 003's lost terms counted as missing (FR-026)
        std::vector<std::string> missingIds;  // both lists are sorted and disjoint: merge keeps the order
        std::merge(composite.excluded.begin(), composite.excluded.end(), anchored->lost.begin(), anchored->lost.end(),
                   std::back_inserter(missingIds));
        Json missing = Json::array(), capped = Json::array(), lost = Json::array();
        for (const auto& id : missingIds) missing.push(id);
        for (const auto& id : anchored->capped) capped.push(id);
        for (const auto& id : anchored->lost) lost.push(id);
        out["composite"]["complete"] = composite.coverage > 0 && composite.excluded.empty() && anchored->lost.empty();
        out["composite"]["missing_terms"] = std::move(missing);
        const auto& o = anchored->original;
        out["composite"]["anchor"] = JsonObject{{"rule", "mg.v2.anchor/1"},
            {"original_sha256", sha256Hex(options["original"].asString())},
            {"original_value", o.coverage > 0 ? Json(o.score) : Json("unknown")},
            {"capped", std::move(capped)}, {"lost", std::move(lost)}};
    }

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
    if (original) {
        std::vector<std::string> codes;
        for (const auto& lane : dialectInfo(dialect).lanes) codes.push_back(lane.code);
        out["chart_v2"] = chartV2(score, *original, codes, metrics, profile.value());
    }
    // MG-3599: a version-2 chart's chord metrics read its declared chords (never inferred); version 1 has no such field.
    if (doc.version >= 2) out["chords"] = JsonObject{{"source", "declared"}, {"count", static_cast<std::int64_t>(score.chords.size())}};
    if (leadMap.isObject()) out["lead_map"] = std::move(leadMap);
    return out;
}

Json analysisOutputSchema() {
    return Json::parse(R"js({"type":"object","additionalProperties":false,
      "required":["schema","dialect","interpretation","diagnostics","likeness","key_estimate","leads","metrics","composite","sections","loop_bars","patterns"],
      "properties":{"schema":{"type":"string","enum":["mg.chart.analysis/1"]},"dialect":{"type":"string","enum":["industrial","funk"]},
      "interpretation":{"type":"string"},"diagnostics":{"type":"integer"},"likeness":{"type":"object","properties":{"references":{"type":"array","items":{"type":"object","properties":{"id":{"type":"string"}}}}}},
      "key_estimate":{"type":"object","properties":{"scale":{"type":"string"}}},
      "leads":{"type":"array","items":{"type":"object","properties":{"lane":{"type":"string"}}}},"metrics":{"type":"object"},"composite":{"type":"object","properties":{"name":{"type":"string","enum":["C_W"]},"weights":{"type":"string"},"basis":{"type":"string"},"excluded":{"type":"array","items":{"type":"string"}},"profile_version":{"type":"string","description":"MG-3683: <name>-v1 for a built-in profile, industrial-v2 for the calibrated profile"},"profile_sha256":{"type":"string","description":"MG-3683: sha256 of the profile resource; present only for a resource profile"},"complete":{"type":"boolean","description":"MG-3683 amendment 002: banded profiles only; false when a term is unknown (partial, never compared with a pass mark)"},"missing_terms":{"type":"array","items":{"type":"string"},"description":"MG-3683 amendment 002: banded profiles only; the unknown terms (amendment 003: and the lost terms)"},"anchor":{"type":"object","description":"MG-3683 amendment 003: banded profiles only; the composite is anchored to the original O (each term credits at most O's fit)","properties":{"rule":{"type":"string","enum":["mg.v2.anchor/1"]},"original_sha256":{"type":"string"},"capped":{"type":"array","items":{"type":"string"}},"lost":{"type":"array","items":{"type":"string"}}}}}},
      "sections":{"type":"array","items":{"type":"object","properties":{"section":{"type":"string"}}}},"loop_bars":{"type":"object"},
      "patterns":{"type":"array","items":{"type":"object","properties":{"pattern":{"type":"string"}}}},
      "chart_v2":{"type":"object","description":"MG-3637: present only with original; the CHART v2 candidate beside the official v1","properties":{"version":{"type":"string","enum":["mg.chart.v2/1"]},"definition_sha256":{"type":"string"},"status":{"type":"string","enum":["candidate"]}}},
      "chords":{"type":"object","description":"version 2 only: the declared chord list the chord metrics read","properties":{"source":{"type":"string","enum":["declared"]},"count":{"type":"integer"}}},
      "lead_map":{"type":"object","description":"MG-3684: present only with lead_title; the industrial lead-lane map entry used; also lane (a string, or null when the title is unknown or absent) and source_sha256 (a string, or null when the title is absent)","properties":{"title":{"type":"string"},"state":{"type":"string","enum":["mapped","unknown","absent"]},"map_sha256":{"type":"string"},"source_matches":{"type":"boolean"},"label":{"type":"string","description":"lead LEAD, lead unknown (no SOUND LEAD) or lead absent (title not in the map)"}}}}})js").value();
}
}  // namespace mg::chart
