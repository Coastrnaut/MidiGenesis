// MG-2706 (extends MG-748, R8-433): counterfactual checks report. See
// include/midigenesis/orchestration/critique_counterfactual_checks.h and
// specs/2706-mg-2706-extends-mg-748-counterfactual-planted-fault-critique-harness/plan.md D1-D8.
#include "midigenesis/orchestration/critique_counterfactual_checks.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/critique_faults.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/critique_counterfactual.h"

namespace mg::orch {

namespace {

// The frozen expectation table, version 1 (plan D1): one row per (class, mapped metric) of the frozen MG-748 mapping;
// direction +1 / -1 on the normalized 0..1 value, 0 where the planting has no fixed sign; min_change 0.01 everywhere.
// Changing it needs a new MG id, a new version and a new hash.
const char* const kExpectationText = R"EXP({
  "schema": "midigenesis.critique_fault_expectations.v1",
  "version": 1,
  "rows": [
    {"class": "register_collision", "metric": "arrangement.register_collisions", "direction": 1, "min_change": 0.01},
    {"class": "register_collision", "metric": "texture.register_occupancy", "direction": 0, "min_change": 0.01},
    {"class": "register_collision", "metric": "harmony.dissonance_rate", "direction": 0, "min_change": 0.01},
    {"class": "off_key_notes", "metric": "harmony.scale_alignment", "direction": -1, "min_change": 0.01},
    {"class": "off_key_notes", "metric": "harmony.chord_tone_ratio", "direction": -1, "min_change": 0.01},
    {"class": "off_key_notes", "metric": "harmony.dissonance_rate", "direction": 0, "min_change": 0.01},
    {"class": "off_key_notes", "metric": "harmony.chromaticism", "direction": 0, "min_change": 0.01},
    {"class": "leap_insertion", "metric": "melody.stepwise_ratio", "direction": -1, "min_change": 0.01},
    {"class": "leap_insertion", "metric": "melody.leap_recovery", "direction": 0, "min_change": 0.01},
    {"class": "leap_insertion", "metric": "interval.gap_fill", "direction": 0, "min_change": 0.01},
    {"class": "leap_insertion", "metric": "interval.leap_ratio", "direction": 0, "min_change": 0.01},
    {"class": "leap_insertion", "metric": "interval.mean_abs", "direction": 0, "min_change": 0.01},
    {"class": "density_spike", "metric": "rhythm.density_consistency", "direction": 0, "min_change": 0.01},
    {"class": "density_spike", "metric": "texture.density_arc", "direction": 0, "min_change": 0.01},
    {"class": "density_spike", "metric": "rhythm.ioi_median", "direction": 0, "min_change": 0.01},
    {"class": "density_spike", "metric": "rhythm.accent_alignment", "direction": 0, "min_change": 0.01},
    {"class": "flattened_velocity", "metric": "expression.velocity_range", "direction": -1, "min_change": 0.01},
    {"class": "flattened_velocity", "metric": "expression.velocity_arc", "direction": 0, "min_change": 0.01},
    {"class": "flattened_velocity", "metric": "expression.dynamic_arc_fit", "direction": 0, "min_change": 0.01},
    {"class": "flattened_velocity", "metric": "rhythm.accent_alignment", "direction": 0, "min_change": 0.01},
    {"class": "bass_non_chord_tones", "metric": "harmony.chord_tone_ratio", "direction": -1, "min_change": 0.01},
    {"class": "bass_non_chord_tones", "metric": "harmony.dissonance_rate", "direction": 0, "min_change": 0.01},
    {"class": "bass_non_chord_tones", "metric": "harmony.chord_tone_duration", "direction": -1, "min_change": 0.01}
  ]
}
)EXP";
constexpr const char* kExpectationSha256 = "93bab25b1b8c124fc92a024774654ecc2d2425833ce859e9e7c4151780c75a67";

double round6(double v) { return std::round(v * 1e6) / 1e6; }

struct Expectation {
    int direction = 0;
    double minChange = 0.01;
};
using ExpTable = std::map<std::string, std::map<std::string, Expectation>>;  // class -> metric -> row

bool pitchedTrack(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel && !t.notes.empty();
}

std::map<std::string, std::optional<double>> metricValues(const Composition& c) {
    std::map<std::string, std::optional<double>> out;
    for (const auto& v : analysis::computeAllMetrics(c)) {
        if (out.count(v.id)) continue;
        out[v.id] = v.unknown ? std::nullopt : std::optional<double>(v.value);
    }
    return out;
}

std::optional<double> changeOf(const std::map<std::string, std::optional<double>>& a, const std::map<std::string, std::optional<double>>& b,
                               const std::string& id) {
    auto ia = a.find(id), ib = b.find(id);
    if (ia == a.end() || ib == b.end() || !ia->second || !ib->second) return std::nullopt;
    return round6(*ib->second - *ia->second);
}

Json optNum(const std::optional<double>& v) { return v ? Json(round6(*v)) : Json(); }

bool sharesMetric(const std::vector<std::string>& a, const std::vector<std::string>& b) {
    for (const auto& x : a)
        if (std::find(b.begin(), b.end(), x) != b.end()) return true;
    return false;
}

Result<ExpTable> loadExpectations(const std::string& text, const CritiqueMapping& m) {
    using R = Result<ExpTable>;
    const std::string h = sha256Hex(text);
    if (h != kExpectationSha256)
        return R::fail("counterfactual_checks.expectation_changed",
                       "the expectation table differs from the frozen table (sha256 " + h + "); nothing is scored");
    auto j = Json::parse(text);
    if (!j.ok() || !j.value()["rows"].isArray()) return R::fail("counterfactual_checks.expectation_invalid", "the table must hold 'rows'");
    ExpTable t;
    for (const auto& r : j.value()["rows"].asArray()) {
        const std::string cls = r["class"].asString(), id = r["metric"].asString();
        const auto it = m.metrics.find(cls);
        if (it == m.metrics.end() || std::find(it->second.begin(), it->second.end(), id) == it->second.end())
            return R::fail("counterfactual_checks.expectation_invalid", "row " + cls + "/" + id + " is not in the mapping table");
        t[cls][id] = {static_cast<int>(r["direction"].asInt()), r["min_change"].asDouble()};
    }
    for (const auto& [cls, ids] : m.metrics)
        for (const auto& id : ids)
            if (!t[cls].count(id)) return R::fail("counterfactual_checks.expectation_invalid", "mapped metric " + cls + "/" + id + " has no row");
    return t;
}

// The findings an arm counted for a place (the MG-748 rule: metric in the family, track matches, bars overlap +/-1).
std::vector<CfFinding> countedAt(const std::vector<CfFinding>& fs, const CfPlace& place, const std::vector<std::string>& family) {
    std::vector<CfFinding> out;
    for (const auto& f : fs) {
        const bool inFamily = std::find(family.begin(), family.end(), f.metric) != family.end();
        const bool track = f.trackIndex == -1 || f.trackIndex == place.trackIndex;
        const bool near = f.bar <= place.barLast + 1 && f.bar + f.bars - 1 >= place.bar - 1;
        if (inFamily && track && near) out.push_back(f);
    }
    return out;
}

std::uint32_t tempoShift(const TempoChange& t, double add) { return TempoChange::microsFromBpm(t.bpm() + add); }

}  // namespace

const std::string& frozenCounterfactualExpectationText() {
    static const std::string t = [] {
        std::string s;
        for (const char* c = kExpectationText; *c; ++c)
            if (*c != '\r') s += *c;
        return s;
    }();
    return t;
}

const char* frozenCounterfactualExpectationSha256() { return kExpectationSha256; }

Json briefCheckerMutations(const Composition& song, const BriefChecker& given) {
    const BriefChecker checker = given ? given : BriefChecker([](const ai::ConstraintSet& q, const Composition& c) { return analysis::promptAdherence(q, c); });
    ai::ConstraintSet brief;
    const double bpm = song.timeMap.tempos().empty() ? 120.0 : song.timeMap.tempos().front().bpm();
    brief.tempo = std::round(bpm * 1000.0) / 1000.0;
    brief.key = analysis::estimateKey(song, analysis::KeyEvidence::NotesOnly).key;
    const MeterChange m0 = song.timeMap.meterAtBar(0);
    brief.meter = std::make_pair(m0.numerator, m0.denominator);

    auto verdicts = [&](const Composition& c) {
        std::map<std::string, bool> v;
        for (const auto& it : checker(brief, c).items) v[it.constraint] = it.satisfied;
        return v;
    };
    Json out = Json::object();
    Json bj = Json::object();
    bj["tempo"] = *brief.tempo;
    bj["key"] = ai::describeKey(*brief.key);
    bj["meter"] = std::to_string(m0.numerator) + "/" + std::to_string(m0.denominator);
    out["brief"] = bj;
    const auto base = verdicts(song);
    Json baseJ = Json::array();
    bool allMet = true;
    for (const auto& [name, ok] : base) {
        Json b = Json::object();
        b["item"] = name;
        b["satisfied"] = ok;
        baseJ.push(b);
        allMet = allMet && ok;
    }
    out["baseline"] = baseJ;
    Json rows = Json::array();
    if (!allMet || base.size() < 3) {
        out["status"] = "baseline_not_met";
        out["rows"] = rows;
        return out;
    }
    struct Mutation {
        std::string property;
        std::function<void(Composition&)> apply;
    };
    const std::vector<Mutation> mutations = {
        {"tempo",
         [](Composition& c) {
             std::vector<TempoChange> ts = c.timeMap.tempos();
             if (ts.empty()) ts.push_back(TempoChange{});
             for (auto& t : ts) t.microsPerQuarter = tempoShift(t, 20.0);
             c.timeMap.setTempos(ts);
         }},
        {"key",
         [](Composition& c) {
             for (auto& t : c.tracks) {
                 if (!pitchedTrack(t)) continue;
                 for (auto& n : t.notes) n.pitch = std::clamp(n.pitch + 6, 0, 127);
             }
         }},
        {"meter",
         [](Composition& c) {
             const MeterChange m = c.timeMap.meterAtBar(0);
             const bool four = m.numerator == 4 && m.denominator == 4;
             c.timeMap.setMeter(0, four ? 3 : 4, 4);
         }},
    };
    for (const auto& mu : mutations) {
        Composition copy = song;
        mu.apply(copy);
        const auto after = verdicts(copy);
        Json flipped = Json::array();
        bool own = false;
        int others = 0;
        for (const auto& [name, ok] : base) {
            const auto it = after.find(name);
            const bool now = it != after.end() && it->second;
            if (now == ok) continue;
            flipped.push(Json(name));
            if (name == mu.property) own = true;
            else ++others;
        }
        Json r = Json::object();
        r["property"] = mu.property;
        r["flipped"] = flipped;
        r["single_property"] = own && others == 0;
        rows.push(r);
    }
    out["status"] = "scored";
    out["rows"] = rows;
    return out;
}

Json melodyAudibility(const Composition& song) {
    Json out = Json::object();
    out["gap"] = kMelodyRegisterGap;
    Json findings = Json::array();
    std::vector<std::size_t> melodies;
    for (std::size_t i = 0; i < song.tracks.size(); ++i)
        if (song.tracks[i].role == TrackRole::Lead && pitchedTrack(song.tracks[i])) melodies.push_back(i);
    if (melodies.empty()) {
        out["status"] = "not_applicable";
        out["reason"] = "no_melody";
        out["findings"] = findings;
        return out;
    }
    const int bars = std::max(1, analysis::critiqueSongBars(song));
    auto rangeIn = [](const Track& t, Tick a, Tick e) {
        std::optional<std::pair<int, int>> r;
        for (const auto& n : t.notes) {
            if (n.start >= e || n.start + n.duration <= a) continue;
            if (!r) r = std::make_pair(n.pitch, n.pitch);
            else r = std::make_pair(std::min(r->first, n.pitch), std::max(r->second, n.pitch));
        }
        return r;
    };
    for (int bar = 0; bar < bars; ++bar) {
        const Tick a = song.timeMap.barToTick(bar), e = song.timeMap.barToTick(bar + 1);
        for (std::size_t mi : melodies) {
            const Track& mt = song.tracks[mi];
            const auto mr = rangeIn(mt, a, e);
            if (!mr) continue;
            for (std::size_t pi = 0; pi < song.tracks.size(); ++pi) {
                const Track& pt = song.tracks[pi];
                if (pi == mi || pt.role == TrackRole::Lead || !pitchedTrack(pt) || pt.program != mt.program) continue;
                const auto pr = rangeIn(pt, a, e);
                if (!pr) continue;
                const int gap = std::max(mr->first - pr->second, pr->first - mr->second);
                if (gap >= kMelodyRegisterGap) continue;
                Json f = Json::object();
                f["bar"] = bar + 1;
                f["melody_track"] = mt.name;
                f["masking_track"] = pt.name;
                f["melody_low"] = mr->first;
                f["melody_high"] = mr->second;
                f["part_low"] = pr->first;
                f["part_high"] = pr->second;
                f["gap"] = gap;
                findings.push(f);
            }
        }
    }
    out["status"] = "scored";
    out["reason"] = Json();
    out["findings"] = findings;
    return out;
}

Result<Json> runCounterfactualChecks(const Composition& song, const CounterfactualChecksOptions& o) {
    using R = Result<Json>;
    auto mapping = loadCritiqueMapping(frozenCritiqueMappingText());
    if (!mapping.ok()) return R(mapping.error());
    const CritiqueMapping& m = mapping.value();
    auto expect = loadExpectations(o.expectationText.empty() ? frozenCounterfactualExpectationText() : o.expectationText, m);
    if (!expect.ok()) return R(expect.error());
    const ExpTable& ex = expect.value();
    const auto& classes = analysis::critiqueFaultClasses();
    const auto& sizes = analysis::critiqueFaultSizes();
    const auto& arms = counterfactualArms();
    const int bars = analysis::critiqueSongBars(song);

    // overlaps (plan D3)
    Json overlaps = Json::array();
    std::map<std::string, std::set<std::string>> sharedWith;  // metric -> classes using it
    for (const auto& c : classes)
        for (const auto& id : m.metrics.at(c)) sharedWith[id].insert(c);
    for (std::size_t i = 0; i < classes.size(); ++i)
        for (std::size_t k = i + 1; k < classes.size(); ++k) {
            Json shared = Json::array();
            for (const auto& id : m.metrics.at(classes[i]))
                if (sharedWith[id].count(classes[k])) shared.push(Json(id));
            if (shared.asArray().empty()) continue;
            Json ov = Json::object();
            ov["a"] = classes[i];
            ov["b"] = classes[k];
            ov["metrics"] = shared;
            overlaps.push(ov);
        }

    const auto origValues = metricValues(song);
    std::map<std::string, std::vector<CfFinding>> origFindings;  // arm|class
    std::map<std::string, std::map<std::string, std::optional<double>>> size8Change;  // class -> metric -> change
    std::set<std::string> scored8;
    Json pairs = Json::array();
    for (const auto& cls : classes)
        for (int size : sizes) {
            Json p = Json::object();
            p["class"] = cls;
            p["size"] = size;
            auto f = analysis::plantCritiqueFault(song, {o.songId, cls, size, o.seed});
            if (!f.ok()) {
                const std::string& code = f.error().code;
                p["status"] = "skipped";
                p["reason"] = code.substr(code.rfind('.') + 1);
                pairs.push(p);
                continue;
            }
            p["status"] = "scored";
            p["reason"] = Json();
            const Json& L = f->label;
            const CfPlace place{static_cast<int>(L["track_index"].asInt()), static_cast<int>(L["bar"].asInt()), static_cast<int>(L["bar_last"].asInt())};
            const auto faultValues = metricValues(f->output);
            Json mag = Json::array();
            for (const auto& id : m.metrics.at(cls)) {
                const Expectation& e = ex.at(cls).at(id);
                const auto ch = changeOf(origValues, faultValues, id);
                const bool met = ch && std::abs(*ch) >= e.minChange && (e.direction == 0 || (*ch > 0 ? 1 : -1) == e.direction);
                Json r = Json::object();
                r["metric"] = id;
                r["direction"] = e.direction;
                r["min_change"] = e.minChange;
                r["original"] = optNum(origValues.count(id) ? origValues.at(id) : std::nullopt);
                r["faulted"] = optNum(faultValues.count(id) ? faultValues.at(id) : std::nullopt);
                r["observed_change"] = optNum(ch);
                r["met"] = met;
                mag.push(r);
            }
            p["magnitude"] = mag;
            if (size == 8) {
                scored8.insert(cls);
                for (const auto& [id, unused] : sharedWith) size8Change[cls][id] = changeOf(origValues, faultValues, id);
            }
            Json armsJ = Json::object();
            for (const auto& arm : arms) {
                const bool guard = arm == "guard";
                const auto& family = guard ? m.guardFacts.at(cls) : m.metrics.at(cls);
                Json a = Json::object();
                if (guard && family.empty()) {
                    a["status"] = "not_applicable";
                    armsJ[arm] = a;
                    continue;
                }
                const std::string key = arm + "|" + cls;
                if (!origFindings.count(key)) origFindings[key] = armFindings(arm, song, m, cls);
                const auto faulted = armFindings(arm, f->output, m, cls);
                const CfScore s = scorePair(bars, place, family, faulted, origFindings[key]);
                const CfScore control = scorePair(bars, place, family, origFindings[key], origFindings[key]);
                std::set<std::string> amb;
                if (s.mentioned && !guard)
                    for (const auto& cf : countedAt(faulted, place, family))
                        for (const auto& other : sharedWith[cf.metric])
                            if (other != cls) amb.insert(other);
                Json ambJ = Json::array();
                for (const auto& c : classes)
                    if (amb.count(c)) ambJ.push(Json(c));
                a["status"] = "scored";
                a["mentioned"] = s.mentioned;
                a["ambiguous"] = !amb.empty();
                a["ambiguous_with"] = ambJ;
                a["control_mentioned"] = control.mentioned;
                armsJ[arm] = a;
            }
            p["arms"] = armsJ;
            pairs.push(p);
        }

    // matrix and preservation (plan D6), size 8 only
    Json matrix = Json::array(), preservation = Json::array();
    for (const auto& cls : classes) {
        if (!scored8.count(cls)) continue;
        for (const auto& id : m.metrics.at(cls)) {
            const Expectation& e = ex.at(cls).at(id);
            const auto own = size8Change[cls][id];
            Json also = Json::array();
            for (const auto& other : classes) {
                if (other == cls || !scored8.count(other)) continue;
                const auto ch = size8Change[other][id];
                if (ch && std::abs(*ch) >= e.minChange) also.push(Json(other));
            }
            Json r = Json::object();
            r["class"] = cls;
            r["metric"] = id;
            r["own_change"] = optNum(own);
            r["moves_under_own"] = own && std::abs(*own) >= e.minChange;
            r["also_moves_under"] = also;
            matrix.push(r);
        }
        std::set<std::string> ids;
        for (const auto& other : classes)
            if (other != cls && !sharesMetric(m.metrics.at(cls), m.metrics.at(other)))
                for (const auto& id : m.metrics.at(other))
                    if (std::find(m.metrics.at(cls).begin(), m.metrics.at(cls).end(), id) == m.metrics.at(cls).end()) ids.insert(id);
        for (const auto& id : ids) {
            const auto ch = size8Change[cls][id];
            Json r = Json::object();
            r["class"] = cls;
            r["metric"] = id;
            r["change"] = optNum(ch);
            r["preserved"] = !ch || std::abs(*ch) <= kCounterfactualPreserveTolerance;
            preservation.push(r);
        }
    }

    Json out = Json::object();
    out["schema"] = kCounterfactualChecksSchema;
    out["song"] = o.songId;
    out["seed"] = static_cast<std::int64_t>(o.seed);
    out["song_bars"] = bars;
    out["fault_list_version"] = analysis::kCritiqueFaultListVersion;
    out["mapping_sha256"] = m.sha256;
    out["expectation_version"] = kCounterfactualExpectationVersion;
    out["expectation_sha256"] = kExpectationSha256;
    out["overlaps"] = overlaps;
    out["pairs"] = pairs;
    out["matrix"] = matrix;
    out["tolerance"] = kCounterfactualPreserveTolerance;
    out["preservation"] = preservation;
    out["mutations"] = briefCheckerMutations(song, o.checker);
    out["audibility"] = melodyAudibility(song);
    out["cost_usd"] = 0.0;
    out["basis"] = "sensitivity and specificity of checks to planted edits; not musical judgement";
    return out;
}

}  // namespace mg::orch
