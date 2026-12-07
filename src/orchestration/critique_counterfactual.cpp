// MG-748 (R6-161): counterfactual planted-fault critique harness. See
// include/midigenesis/orchestration/critique_counterfactual.h and
// specs/748-mg-748-counterfactual-planted-fault-critique-harness/plan.md D3-D9.
#include "midigenesis/orchestration/critique_counterfactual.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <set>
#include <type_traits>

#include "midigenesis/analysis/critique_faults.h"
#include "midigenesis/analysis/localization.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/critique_check.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

namespace {

// The frozen table: the exact LF bytes of tests/r6/critique/counterfactual/mapping.json (fault list version 1).
// Changing it needs a new MG id, a new fault list version and a new hash; core.r6_critique_counterfactual compares the
// two byte for byte.
const char* const kMappingText = R"MAP({
  "schema": "midigenesis.r6.critique_fault_mapping.v1",
  "fault_list_version": 1,
  "classes": [
    {"class": "register_collision", "metrics": ["arrangement.register_collisions", "texture.register_occupancy", "harmony.dissonance_rate"], "guard_facts": ["register_overlap"]},
    {"class": "off_key_notes", "metrics": ["harmony.scale_alignment", "harmony.chord_tone_ratio", "harmony.dissonance_rate", "harmony.chromaticism"], "guard_facts": ["strong_beat_chord_tones"]},
    {"class": "leap_insertion", "metrics": ["melody.stepwise_ratio", "melody.leap_recovery", "interval.gap_fill", "interval.leap_ratio", "interval.mean_abs"], "guard_facts": ["stepwise_share"]},
    {"class": "density_spike", "metrics": ["rhythm.density_consistency", "texture.density_arc", "rhythm.ioi_median", "rhythm.accent_alignment"], "guard_facts": []},
    {"class": "flattened_velocity", "metrics": ["expression.velocity_range", "expression.velocity_arc", "expression.dynamic_arc_fit", "rhythm.accent_alignment"], "guard_facts": []},
    {"class": "bass_non_chord_tones", "metrics": ["harmony.chord_tone_ratio", "harmony.dissonance_rate", "harmony.chord_tone_duration"], "guard_facts": ["strong_beat_chord_tones"]}
  ],
  "guard_bands": [
    {"fact": "stepwise_share", "min": 0.30, "max": 0.90},
    {"fact": "strong_beat_chord_tones", "min": 0.5},
    {"fact": "register_overlap", "max": 0.5}
  ]
}
)MAP";
constexpr const char* kMappingSha256 = "fa00a4e39484b63074d96ecf38a8ffee705990789ac4f40747c15fe0a47ea247";

double round6(double v) { return std::round(v * 1e6) / 1e6; }

bool pitched(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel && !t.notes.empty();
}

bool counted(const CfFinding& f, const CfPlace& place, const std::vector<std::string>& family) {
    return std::find(family.begin(), family.end(), f.metric) != family.end() && (f.trackIndex == -1 || f.trackIndex == place.trackIndex);
}

bool overlaps(int bar, int bars, const CfPlace& place) {
    return bar <= place.barLast + 1 && bar + bars - 1 >= place.bar - 1;
}

bool mentionedIn(const std::vector<CfFinding>& fs, const CfPlace& place, const std::vector<std::string>& family) {
    for (const auto& f : fs)
        if (counted(f, place, family) && overlaps(f.bar, f.bars, place)) return true;
    return false;
}

std::vector<CfFinding> criticFindings(const Composition& song, double threshold) {
    CriticInput in;
    in.score = song;
    CriticOptions o;
    o.flagThreshold = threshold;
    const CriticReport rp = critique(in, o);  // offline: no provider in the context
    std::vector<CfFinding> out;
    for (const auto& f : rp.findings) out.push_back({f.metric, f.bar, std::max(1, f.bars), f.trackIndex});
    return out;
}

std::string fmt3(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.3f", v);
    return b;
}

// The mock arm (plan D4): the critic's findings at 0.15 rendered one sentence each and read back with the MG-723
// splitter. A pipeline check labelled `mock`, never a model result; nothing is contacted.
std::vector<CfFinding> mockFindings(const Composition& song) {
    CriticInput in;
    in.score = song;
    const CriticReport rp = critique(in, CriticOptions{});
    std::string text;
    for (const auto& f : rp.findings) {
        const int last = f.bar + std::max(1, f.bars) - 1;
        text += f.metric + " is " + fmt3(f.value) + " in " + (last == f.bar ? "bar " + std::to_string(f.bar) : "bars " + std::to_string(f.bar) + "-" + std::to_string(last));
        if (f.trackIndex >= 0) text += " on track " + f.track;
        text += ". ";
    }
    std::vector<CfFinding> out;
    for (const auto& st : splitCritique(text)) {
        if (st.metric.empty() || !st.locator.bars) continue;  // text without a locator never counts
        int ti = -1;
        if (!st.locator.track.empty())
            for (std::size_t i = 0; i < song.tracks.size(); ++i)
                if (song.tracks[i].name == st.locator.track) {
                    ti = static_cast<int>(i);
                    break;
                }
        out.push_back({st.metric, st.locator.bars->first, st.locator.bars->second - st.locator.bars->first + 1, ti});
    }
    return out;
}

std::vector<CfFinding> guardFindings(const Composition& song, const CritiqueMapping& m, const std::vector<std::string>& facts) {
    std::vector<CfFinding> out;
    if (facts.empty()) return out;
    struct Win {
        int bar0, bars;
    };
    std::vector<Win> wins;
    for (const auto& s : song.sections)
        if (s.bars > 0) wins.push_back({s.startBar, s.bars});
    if (wins.empty()) wins.push_back({0, std::max(1, analysis::critiqueSongBars(song))});
    for (const auto& w : wins) {
        const Tick a = song.timeMap.barToTick(w.bar0), e = song.timeMap.barToTick(w.bar0 + w.bars);
        Snapshot snap;
        snap.project.score = song;
        for (auto& t : snap.project.score.tracks) {
            std::vector<Note> keep;
            for (const auto& n : t.notes)
                if (n.start >= a && n.start < e) keep.push_back(n);
            t.notes = std::move(keep);
        }
        for (std::size_t i = 0; i < song.tracks.size(); ++i) {
            if (!pitched(song.tracks[i])) continue;
            SpecialistAssignment as;
            as.track = song.tracks[i].name;
            as.fromBar = w.bar0 + 1;
            as.toBar = w.bar0 + w.bars;
            const Json gf = specialistGuardFacts(snap, as);
            for (const auto& fact : facts)
                for (const auto& b : m.bands) {
                    if (b.fact != fact || !gf[fact].isNumber()) continue;
                    const double v = gf[fact].asDouble();
                    if ((b.hasMin && v < b.min) || (b.hasMax && v > b.max)) out.push_back({fact, w.bar0 + 1, w.bars, static_cast<int>(i)});
                }
        }
    }
    return out;
}

std::vector<CfFinding> diagnoseFindings(const Composition& song, const std::vector<std::string>& metrics) {
    std::vector<CfFinding> out;
    for (const auto& id : metrics) {
        analysis::LocalizationOptions o;  // all slice kinds, threshold 0.15 (the evaluate.diagnose default)
        auto loc = analysis::localizeMetric(song, id, o);
        if (!loc.ok()) continue;
        for (const auto& fl : loc->flagged) {
            const auto& s = loc->slices[fl.slice];
            out.push_back({id, s.startBar + 1, std::max(1, s.endBar - s.startBar), s.kind == analysis::SliceKind::Track ? s.track : -1});
        }
    }
    return out;
}

Json num(double v) { return Json(round6(v)); }

}  // namespace

const std::string& frozenCritiqueMappingText() {
    static const std::string t = [] {  // LF bytes whatever the checkout's line endings
        std::string s;
        for (const char* c = kMappingText; *c; ++c)
            if (*c != '\r') s += *c;
        return s;
    }();
    return t;
}

const char* frozenCritiqueMappingSha256() { return kMappingSha256; }

Result<CritiqueMapping> loadCritiqueMapping(const std::string& text) {
    using R = Result<CritiqueMapping>;
    const std::string h = sha256Hex(text);
    if (h != kMappingSha256)
        return R::fail("counterfactual.mapping_changed", "the mapping table differs from the frozen table (sha256 " + h + ", frozen " +
                                                             std::string(kMappingSha256) + "); nothing is scored");
    auto j = Json::parse(text);
    if (!j.ok() || !j.value()["classes"].isArray() || !j.value()["guard_bands"].isArray())
        return R::fail("counterfactual.mapping_invalid", "the mapping table must hold 'classes' and 'guard_bands'");
    CritiqueMapping m;
    m.sha256 = h;
    for (const auto& c : j.value()["classes"].asArray()) {
        const std::string cls = c["class"].asString();
        auto& ms = m.metrics[cls];
        for (const auto& x : c["metrics"].asArray()) {
            if (!analysis::findMetricSpec(x.asString()))
                return R::fail("counterfactual.mapping_invalid", "metric '" + x.asString() + "' is not registered");
            ms.push_back(x.asString());
        }
        auto& gs = m.guardFacts[cls];
        for (const auto& x : c["guard_facts"].asArray()) gs.push_back(x.asString());
    }
    for (const auto& cls : analysis::critiqueFaultClasses())
        if (!m.metrics.count(cls) || m.metrics[cls].empty())
            return R::fail("counterfactual.mapping_invalid", "the mapping table has no metrics for class '" + cls + "'");
    for (const auto& b : j.value()["guard_bands"].asArray()) {
        GuardBand g;
        g.fact = b["fact"].asString();
        g.hasMin = b["min"].isNumber();
        g.hasMax = b["max"].isNumber();
        g.min = g.hasMin ? b["min"].asDouble() : 0.0;
        g.max = g.hasMax ? b["max"].asDouble() : 0.0;
        m.bands.push_back(g);
    }
    return m;
}

CfScore scorePair(int songBars, const CfPlace& place, const std::vector<std::string>& family, const std::vector<CfFinding>& faulted,
                  const std::vector<CfFinding>& original) {
    CfScore s;
    s.mentioned = mentionedIn(faulted, place, family);
    s.persisted = mentionedIn(original, place, family);
    double miss = 1.0;
    for (const auto& f : faulted) {
        if (!counted(f, place, family)) continue;
        ++s.findingsCounted;
        const int n = std::max(1, songBars);
        const int w = std::min(std::max(1, f.bars), n);
        const int starts = n - w + 1;
        const int lo = std::max(1, place.bar - 1 - w + 1), hi = std::min(starts, place.barLast + 1);
        const int hits = std::max(0, hi - lo + 1);
        miss *= 1.0 - static_cast<double>(hits) / static_cast<double>(starts);
    }
    s.baseline = s.findingsCounted ? round6(1.0 - miss) : 0.0;
    s.pointsAway = s.findingsCounted > 0 && !s.mentioned;
    return s;
}

const std::vector<std::string>& counterfactualArms() {
    static const std::vector<std::string> v = {"critic@0.10", "critic@0.15", "critic@0.25", "guard", "diagnose", "mock"};
    return v;
}

std::vector<CfFinding> armFindings(const std::string& arm, const Composition& song, const CritiqueMapping& m, const std::string& cls) {
    if (arm == "critic@0.10") return criticFindings(song, 0.10);
    if (arm == "critic@0.15") return criticFindings(song, 0.15);
    if (arm == "critic@0.25") return criticFindings(song, 0.25);
    if (arm == "guard") return guardFindings(song, m, m.guardFacts.count(cls) ? m.guardFacts.at(cls) : std::vector<std::string>{});
    if (arm == "diagnose") return diagnoseFindings(song, m.metrics.count(cls) ? m.metrics.at(cls) : std::vector<std::string>{});
    if (arm == "mock") return mockFindings(song);
    return {};
}

Result<Json> runCounterfactual(const Composition& song, const std::string& mappingText, const CounterfactualOptions& options) {
    using R = Result<Json>;
    std::vector<std::string> classes = options.classes, arms = options.arms;
    std::vector<int> sizes = options.sizes;
    const auto& allClasses = analysis::critiqueFaultClasses();
    const auto& allSizes = analysis::critiqueFaultSizes();
    const auto& allArms = counterfactualArms();
    for (const auto& c : classes)
        if (std::find(allClasses.begin(), allClasses.end(), c) == allClasses.end())
            return R::fail("counterfactual.unknown_class", "unknown fault class '" + c + "'");
    for (int s : sizes)
        if (std::find(allSizes.begin(), allSizes.end(), s) == allSizes.end())
            return R::fail("counterfactual.unknown_size", "fault sizes are 2 and 8 bars");
    for (const auto& a : arms)
        if (std::find(allArms.begin(), allArms.end(), a) == allArms.end()) return R::fail("counterfactual.unknown_arm", "unknown arm '" + a + "'");
    // frozen order, no duplicates
    auto order = [](const auto& all, const auto& given) {
        std::decay_t<decltype(all)> out;
        for (const auto& x : all)
            if (given.empty() || std::find(given.begin(), given.end(), x) != given.end()) out.push_back(x);
        return out;
    };
    classes = order(allClasses, classes);
    sizes = order(allSizes, sizes);
    arms = order(allArms, arms);

    auto mapping = loadCritiqueMapping(mappingText);  // refused before any arm runs
    if (!mapping.ok()) return R(mapping.error());
    const CritiqueMapping& m = mapping.value();
    const int bars = analysis::critiqueSongBars(song);

    struct Tally {
        int pairs = 0, mentioned = 0, persisted = 0, away = 0, agree = 0, both = 0;
        double baseline = 0.0;
    };
    std::map<std::string, Tally> tally;
    std::map<std::string, std::vector<CfFinding>> originalCache;  // arm|class
    Json pairs = Json::array();
    bool complete = true;
    for (const auto& cls : classes)
        for (int size : sizes) {
            Json p = Json::object();
            p["class"] = cls;
            p["size"] = size;
            auto f = analysis::plantCritiqueFault(song, {options.songId, cls, size, options.seed});
            if (!f.ok()) {
                complete = false;
                const std::string& code = f.error().code;
                p["status"] = "skipped";
                p["reason"] = code.substr(code.rfind('.') + 1);
                p["label"] = Json();
                p["arms"] = Json::object();
                pairs.push(p);
                continue;
            }
            const Json& L = f->label;
            const CfPlace place{static_cast<int>(L["track_index"].asInt()), static_cast<int>(L["bar"].asInt()), static_cast<int>(L["bar_last"].asInt())};
            p["status"] = "scored";
            p["reason"] = Json();
            p["label"] = L;
            Json armsJ = Json::object();
            std::map<std::string, bool> mentioned;
            for (const auto& arm : arms) {
                Json a = Json::object();
                const bool guard = arm == "guard";
                const auto& family = guard ? m.guardFacts.at(cls) : m.metrics.at(cls);
                a["label"] = arm == "mock" ? "mock" : "offline";
                a["cost_usd"] = 0.0;
                if (guard && family.empty()) {
                    a["status"] = "not_applicable";
                    armsJ[arm] = a;
                    continue;
                }
                const std::string key = arm + "|" + cls;
                if (!originalCache.count(key)) originalCache[key] = armFindings(arm, song, m, cls);
                const CfScore s = scorePair(bars, place, family, armFindings(arm, f->output, m, cls), originalCache[key]);
                a["status"] = "scored";
                a["mentioned"] = s.mentioned;
                a["persisted"] = s.persisted;
                a["baseline"] = s.baseline;
                a["findings_counted"] = s.findingsCounted;
                a["points_away"] = s.pointsAway;
                armsJ[arm] = a;
                mentioned[arm] = s.mentioned;
                Tally& t = tally[arm];
                ++t.pairs;
                t.mentioned += s.mentioned ? 1 : 0;
                t.persisted += s.mentioned && s.persisted ? 1 : 0;
                t.away += s.pointsAway ? 1 : 0;
                t.baseline += s.baseline;
            }
            if (mentioned.count("mock") && mentioned.count("critic@0.15")) {
                ++tally["mock"].both;
                tally["mock"].agree += mentioned["mock"] == mentioned["critic@0.15"] ? 1 : 0;
            }
            p["arms"] = armsJ;
            pairs.push(p);
        }

    Json summaries = Json::array();
    for (const auto& arm : arms) {
        const Tally t = tally.count(arm) ? tally[arm] : Tally{};
        Json s = Json::object();
        s["arm"] = arm;
        s["label"] = arm == "mock" ? "mock" : "offline";
        s["pairs"] = t.pairs;
        s["mentioned"] = t.mentioned;
        s["recall"] = t.pairs ? num(static_cast<double>(t.mentioned) / t.pairs) : Json();
        s["persisted"] = t.persisted;
        s["persistence_rate"] = t.mentioned ? num(static_cast<double>(t.persisted) / t.mentioned) : Json();
        s["mean_baseline"] = t.pairs ? num(t.baseline / t.pairs) : Json();
        s["points_away"] = t.away;
        if (arm == "mock") s["carry_through"] = t.both ? num(static_cast<double>(t.agree) / t.both) : Json();
        summaries.push(s);
    }
    Json out = Json::object();
    out["schema"] = kCounterfactualSchema;
    out["outcome"] = complete ? "scored" : "incomplete";
    out["song"] = options.songId;
    out["seed"] = static_cast<std::int64_t>(options.seed);
    out["song_bars"] = bars;
    out["fault_list_version"] = analysis::kCritiqueFaultListVersion;
    out["mapping_sha256"] = m.sha256;
    Json cj = Json::array(), sj = Json::array(), aj = Json::array();
    for (const auto& c : classes) cj.push(Json(c));
    for (int s : sizes) sj.push(Json(s));
    for (const auto& a : arms) aj.push(Json(a));
    out["classes"] = cj;
    out["sizes"] = sj;
    out["arms"] = aj;
    out["pairs"] = pairs;
    out["summaries"] = summaries;
    out["cost_usd"] = 0.0;
    out["basis"] = "support and sensitivity of located findings to planted faults; not musical judgement";
    return out;
}

}  // namespace mg::orch
