// MG-3683: the industrial weight profile v2 beside v1 (analysis/profile_calibration.h): the band rule and the unchanged
// v1 rules, type-7 quantiles, the seeded split, the profile document reader and its refusals, the calibration on planted
// charts (deterministic), the v1 migration pins (funk and industrial fixtures, values captured before MG-3683) and the
// committed industrial-v2 resource scored against a hand computation.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <fstream>
#include <iterator>
#include <map>
#include <random>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/analysis/profile_calibration.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_writer.h"

namespace {

namespace an = mg::analysis;
using mg::Json;
using mg::JsonObject;

#define PC_CHECK(x) do { if (!(x)) { std::printf("profile_calibration_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

constexpr const char* kUnknown = "unknown";
struct Pin {
    double composite, coverage;
    std::vector<std::pair<const char*, double>> metrics;  // NaN marks "unknown"
};
const double kNaN = std::nan("");
#define kUnknown kNaN
// Captured from the build before MG-3683 (studio chart analyze --json): funk-002 --weights funk; industrial-035
// --weights industrial; industrial-035 --weights industrial --lead-title 035.
const std::vector<Pin> kPins = {
{0.6893925119425498, 0.4999999999999999, {{"arrangement.density_balance", 0.0}, {"arrangement.instrumentation_coverage", 0.6296296296296297}, {"arrangement.polyphony", 0.3897058823529412}, {"arrangement.register_collisions", 0.23187281892206282}, {"arrangement.role_separation", 0.4564814814814815}, {"arrangement.section_contrast", 0.259680489749483}, {"expression.articulation_variety", 1.0}, {"expression.dynamic_arc_fit", kUnknown}, {"expression.microtiming", 1.0}, {"expression.velocity_arc", 0.08076000234814484}, {"expression.velocity_range", 0.5826771653543307}, {"harmony.cadence_strength", kUnknown}, {"harmony.chord_tone_ratio", kUnknown}, {"harmony.chromaticism", 0.4}, {"harmony.dissonance_rate", 0.2638970157987127}, {"harmony.harmonic_rhythm_regularity", kUnknown}, {"harmony.scale_alignment", 0.8747828828486938}, {"harmony.voice_leading_smoothness", kUnknown}, {"longform.energy_arc_fit", kUnknown}, {"longform.final_resolution", kUnknown}, {"longform.form_balance", 0.8823529411764706}, {"longform.repetition_balance", 0.15500945179584122}, {"longform.tension_resolution", kUnknown}, {"longform.theme_recurrence", kUnknown}, {"longform.transition_smoothness", 0.7484126984126984}, {"melody.contour_variety", kUnknown}, {"melody.interval_entropy", kUnknown}, {"melody.leap_recovery", kUnknown}, {"melody.motif_recurrence", kUnknown}, {"melody.phrase_development", kUnknown}, {"melody.pitch_entropy", kUnknown}, {"melody.range_usage", kUnknown}, {"melody.stepwise_ratio", kUnknown}, {"rhythm.accent_alignment", 0.844459231495867}, {"rhythm.density_consistency", 0.7572098615116303}, {"rhythm.diversity", 0.7021114338510093}, {"rhythm.groove_consistency", 0.8977523098791756}, {"rhythm.meter_coherence", 0.07649583438525624}, {"rhythm.syncopation", 0.8143524362535207}}},
{0.7142943253745143, 0.5999999999999999, {{"arrangement.density_balance", 0.0}, {"arrangement.instrumentation_coverage", 1.0}, {"arrangement.polyphony", 0.6390481651376146}, {"arrangement.register_collisions", 0.5496720913286374}, {"arrangement.role_separation", 0.7233115468409586}, {"arrangement.section_contrast", 0.4135862759642564}, {"expression.articulation_variety", 1.0}, {"expression.dynamic_arc_fit", kUnknown}, {"expression.microtiming", 1.0}, {"expression.velocity_arc", 0.028551504557256017}, {"expression.velocity_range", 0.2440944881889764}, {"harmony.cadence_strength", kUnknown}, {"harmony.chord_tone_ratio", kUnknown}, {"harmony.chromaticism", 1.0}, {"harmony.dissonance_rate", 0.08696687237899903}, {"harmony.harmonic_rhythm_regularity", kUnknown}, {"harmony.scale_alignment", 0.9817335243553008}, {"harmony.voice_leading_smoothness", kUnknown}, {"longform.energy_arc_fit", kUnknown}, {"longform.final_resolution", kUnknown}, {"longform.form_balance", 0.963302752293578}, {"longform.repetition_balance", 0.40096618357487923}, {"longform.tension_resolution", kUnknown}, {"longform.theme_recurrence", kUnknown}, {"longform.transition_smoothness", 0.8060980998674325}, {"melody.contour_variety", 0.18698125836680055}, {"melody.interval_entropy", 0.6384643527646326}, {"melody.leap_recovery", 0.05555555555555555}, {"melody.motif_recurrence", 0.7366706661109341}, {"melody.phrase_development", 0.0744047619047619}, {"melody.pitch_entropy", 0.7395344273630826}, {"melody.range_usage", 0.8055555555555557}, {"melody.stepwise_ratio", 0.6937932728647015}, {"rhythm.accent_alignment", 0.5753345498166655}, {"rhythm.density_consistency", 0.6028120001929272}, {"rhythm.diversity", 0.6165039682409849}, {"rhythm.groove_consistency", 0.8741228678728677}, {"rhythm.meter_coherence", 0.19993423216047354}, {"rhythm.syncopation", 0.6630220322262734}}},
{0.7979195422001308, 0.5999999999999999, {{"arrangement.density_balance", 0.0}, {"arrangement.instrumentation_coverage", 1.0}, {"arrangement.polyphony", 0.6390481651376146}, {"arrangement.register_collisions", 0.5496720913286374}, {"arrangement.role_separation", 0.7233115468409586}, {"arrangement.section_contrast", 0.4135862759642564}, {"expression.articulation_variety", 1.0}, {"expression.dynamic_arc_fit", kUnknown}, {"expression.microtiming", 1.0}, {"expression.velocity_arc", 0.028551504557256017}, {"expression.velocity_range", 0.2440944881889764}, {"harmony.cadence_strength", kUnknown}, {"harmony.chord_tone_ratio", kUnknown}, {"harmony.chromaticism", 1.0}, {"harmony.dissonance_rate", 0.08696687237899903}, {"harmony.harmonic_rhythm_regularity", kUnknown}, {"harmony.scale_alignment", 0.9817335243553008}, {"harmony.voice_leading_smoothness", kUnknown}, {"longform.energy_arc_fit", kUnknown}, {"longform.final_resolution", kUnknown}, {"longform.form_balance", 0.963302752293578}, {"longform.repetition_balance", 0.40096618357487923}, {"longform.tension_resolution", kUnknown}, {"longform.theme_recurrence", kUnknown}, {"longform.transition_smoothness", 0.8060980998674325}, {"melody.contour_variety", 0.125}, {"melody.interval_entropy", 0.5996943232826956}, {"melody.leap_recovery", 0.0}, {"melody.motif_recurrence", 0.9664429530201343}, {"melody.phrase_development", 0.1875}, {"melody.pitch_entropy", 0.7229321825205944}, {"melody.range_usage", 0.7083333333333334}, {"melody.stepwise_ratio", 0.736}, {"rhythm.accent_alignment", 0.5753345498166655}, {"rhythm.density_consistency", 0.6028120001929272}, {"rhythm.diversity", 0.6165039682409849}, {"rhythm.groove_consistency", 0.8741228678728677}, {"rhythm.meter_coherence", 0.19993423216047354}, {"rhythm.syncopation", 0.6630220322262734}}}
};
#undef kUnknown

std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

int bands() {
    an::WeightProfile p;
    p.name = "planted";
    p.weights = {{"a", 1}, {"b", 1}, {"c", 1}};
    p.targets = {{"a", 0.5}, {"b", 0.5}};
    p.tolerances = {{"a", 0.1}};
    p.scales = {{"a", 0.2}};
    PC_CHECK(an::termFit(p, "a", 0.55) == 1.0);                     // inside the band
    PC_CHECK(std::abs(an::termFit(p, "a", 0.7) - 0.5) < 1e-12);     // 0.1 outside, scale 0.2
    PC_CHECK(std::abs(an::termFit(p, "a", 0.3) - 0.5) < 1e-12);     // symmetric
    PC_CHECK(an::termFit(p, "a", 0.95) == 0.0);                     // clamped
    PC_CHECK(std::abs(an::termFit(p, "b", 0.8) - 0.7) < 1e-12);     // v1 point target unchanged
    PC_CHECK(an::termFit(p, "c", 0.42) == 0.42);                    // v1 raw value unchanged
    PC_CHECK(an::bandedProfile(p) && !an::bandedProfile(an::weightProfileFor("funk").value()));
    PC_CHECK(an::profileVersion(an::weightProfileFor("funk").value()) == "funk-v1");
    PC_CHECK(an::profileVersion(an::weightProfileFor("industrial").value()) == "industrial-v1");
    return 0;
}

int quantiles() {
    const std::vector<double> v = {1, 2, 3, 4};
    PC_CHECK(std::abs(an::quantile(v, 0.25) - 1.75) < 1e-12);
    PC_CHECK(std::abs(an::quantile(v, 0.5) - 2.5) < 1e-12);
    PC_CHECK(std::abs(an::quantile(v, 0.75) - 3.25) < 1e-12);
    PC_CHECK(an::quantile({7.0}, 0.75) == 7.0);
    std::vector<std::string> titles;
    for (int i = 1; i <= 21; ++i) { char b[4]; std::snprintf(b, sizeof b, "%03d", i); titles.push_back(b); }
    const auto a = an::seededSplit(titles, {"005", "999"}, 3683);
    const auto again = an::seededSplit(titles, {"005"}, 3683);
    const auto other = an::seededSplit(titles, {"005"}, 3684);
    PC_CHECK(a.calibrate.size() == 10 && a.check.size() == 10 && a.excluded == std::vector<std::string>{"005"});
    PC_CHECK(a.calibrate == again.calibrate && a.check == again.check);
    PC_CHECK(a.calibrate != other.calibrate);
    std::set<std::string> all(a.calibrate.begin(), a.calibrate.end());
    all.insert(a.check.begin(), a.check.end());
    PC_CHECK(all.size() == 20 && !all.count("005"));
    PC_CHECK(std::is_sorted(a.calibrate.begin(), a.calibrate.end()) && std::is_sorted(a.check.begin(), a.check.end()));
    return 0;
}

int document() {
    const std::string good = R"({"schema":"mg.weight_profile/1","version":"planted-v2","basis":"x","terms":{
        "melody.stepwise_ratio":{"weight":0.5,"target":0.6,"tolerance":0.05,"scale":0.1}}})";
    auto p = an::readProfileDocument(good);
    PC_CHECK(p.ok() && p.value().name == "planted-v2" && an::profileVersion(p.value()) == "planted-v2");
    PC_CHECK(p.value().tolerances.at("melody.stepwise_ratio") == 0.05 && p.value().scales.at("melody.stepwise_ratio") == 0.1);
    for (const char* bad : {R"({"schema":"x","version":"v","terms":{}})",
                            R"({"schema":"mg.weight_profile/1","version":"v","terms":{}})",
                            R"({"schema":"mg.weight_profile/1","version":"v","terms":{"t":{"weight":1,"target":0.5,"tolerance":0.1,"scale":0}}})",
                            R"({"schema":"mg.weight_profile/1","version":"v","terms":{"t":{"weight":1,"target":0.5,"tolerance":-1,"scale":1}}})",
                            R"({"schema":"mg.weight_profile/1","version":"v","terms":{"t":{"weight":0,"target":0.5,"tolerance":0.1,"scale":1}}})",
                            R"({"schema":"mg.weight_profile/1","version":"v","terms":{"t":{"weight":1,"target":0.5,"scale":1}}})"}) {
        auto r = an::readProfileDocument(bad);
        PC_CHECK(!r.ok() && r.error().code == "score.unknown_profile");
    }
    return 0;
}

int calibrate(const std::string& chartPath) {
    const std::string text = readFile(chartPath);
    PC_CHECK(!text.empty());
    an::CalibrationInput in;
    for (const char* t : {"901", "902", "903", "904", "905"}) in.titles.push_back({t, text});
    in.excluded = {"905"};
    in.listSha256 = std::string(64, 'a');
    auto a = an::calibrateIndustrialProfile(in);
    auto b = an::calibrateIndustrialProfile(in);
    PC_CHECK(a.ok() && b.ok());
    PC_CHECK(a.value().profile.dump() == b.value().profile.dump() && a.value().report.dump() == b.value().report.dump() &&
             a.value().split == b.value().split);
    const Json& prof = a.value().profile;
    PC_CHECK(prof["version"].asString() == "industrial-v2" && prof["split"]["excluded"].size() == 1);
    PC_CHECK(prof["split"]["calibrate"].size() == 2 && prof["split"]["check"].size() == 2);
    // One chart four times: every median is the chart's value, every IQR is 0, so the scale floor applies.
    auto v1 = mg::chart::analyzeChart(text, mg::chart::Dialect::Industrial, JsonObject{{"weights", "industrial"}, {"lead_title", "901"}});
    PC_CHECK(v1.ok());
    std::size_t kept = 0;
    for (const auto& [id, w] : an::weightProfileFor("industrial").value().weights) {
        if (w <= 0) continue;
        const Json& m = v1.value()["metrics"][id];
        if (!m.isNumber()) { PC_CHECK(prof["excluded_terms"].contains(id) && !prof["terms"].contains(id)); continue; }
        ++kept;
        PC_CHECK(prof["terms"][id]["target"].asDouble() == m.asDouble());
        PC_CHECK(prof["terms"][id]["scale"].asDouble() == an::kBandScaleFloor && prof["terms"][id]["tolerance"].asDouble() == 0.0);
    }
    PC_CHECK(kept == prof["terms"].size() && kept > 0);
    PC_CHECK(std::abs(prof["terms"].asObject().begin()->second["weight"].asDouble() - 1.0 / kept) < 1e-15);
    // Every check title sits on the median: v2 composite 1 for each.
    PC_CHECK(a.value().report["check"]["v2"]["min"].asDouble() == 1.0 && a.value().report["check"]["v2"]["max"].asDouble() == 1.0);
    PC_CHECK(a.value().split.rfind("title\thalf\n901\t", 0) == 0 && std::count(a.value().split.begin(), a.value().split.end(), '\n') == 6);
    PC_CHECK(a.value().split.find("905\texcluded\n") != std::string::npos);
    // Refusals: a duplicate title and a malformed title.
    an::CalibrationInput dup = in;
    dup.titles.push_back({"901", text});
    PC_CHECK(!an::calibrateIndustrialProfile(dup).ok() && an::calibrateIndustrialProfile(dup).error().code == "profile_calibration.input");
    an::CalibrationInput bad = in;
    bad.titles[0].title = "9x1";
    PC_CHECK(!an::calibrateIndustrialProfile(bad).ok());
    return 0;
}

int migration(const std::string& funkPath, const std::string& industrialPath) {
    const std::string funk = readFile(funkPath), industrial = readFile(industrialPath);
    PC_CHECK(!funk.empty() && !industrial.empty());
    const std::vector<std::pair<std::string, Json>> runs = {
        {funk, JsonObject{{"weights", "funk"}}},
        {industrial, JsonObject{{"weights", "industrial"}}},
        {industrial, JsonObject{{"weights", "industrial"}, {"lead_title", "035"}}}};
    for (std::size_t i = 0; i < runs.size(); ++i) {
        auto r = mg::chart::analyzeChart(runs[i].first, i == 0 ? mg::chart::Dialect::Funk : mg::chart::Dialect::Industrial, runs[i].second);
        PC_CHECK(r.ok());
        const Json& c = r.value()["composite"];
        PC_CHECK(c["value"].asDouble() == kPins[i].composite && c["coverage"].asDouble() == kPins[i].coverage);
        PC_CHECK(c["profile_version"].asString() == (i == 0 ? "funk-v1" : "industrial-v1") && !c.contains("profile_sha256"));
        PC_CHECK(!c.contains("complete") && !c.contains("missing_terms"));  // amendment 002: v1 composites unchanged
        PC_CHECK(r.value()["metrics"].size() == kPins[i].metrics.size());
        for (const auto& [id, v] : kPins[i].metrics) {
            const Json& m = r.value()["metrics"][id];
            if (std::isnan(v)) PC_CHECK(m.isString() && m.asString() == kUnknown);
            // expression.velocity_arc goes through std::sin, which Apple libm rounds 1 ULP away from the MSVC CRT.
            else if (std::string_view(id) == "expression.velocity_arc") PC_CHECK(m.isNumber() && std::abs(m.asDouble() - v) <= 1e-12);
            else PC_CHECK(m.isNumber() && m.asDouble() == v);
        }
    }
    return 0;
}

int resource(const std::string& industrialPath) {
    auto p = an::weightProfileFor("industrial-v2");
    PC_CHECK(p.ok() && an::bandedProfile(p.value()) && p.value().version == "industrial-v2" && p.value().sha256.size() == 64);
    PC_CHECK(an::weightProfileFor("industrial").value().tolerances.empty());  // the name industrial stays v1
    const std::string text = readFile(industrialPath);
    auto r = mg::chart::analyzeChart(text, mg::chart::Dialect::Industrial, JsonObject{{"weights", "industrial-v2"}, {"lead_title", "035"}, {"original", text}});
    PC_CHECK(r.ok());
    const Json& c = r.value()["composite"];
    // Amendment 003: O against itself is anchored to itself, so the value is the plain band rule, nothing capped or lost.
    PC_CHECK(c["anchor"]["rule"].asString() == "mg.v2.anchor/1" && c["anchor"]["original_sha256"].asString() == mg::sha256Hex(text));
    PC_CHECK(c["anchor"]["original_value"].asDouble() == c["value"].asDouble() && c["anchor"]["capped"].size() == 0 && c["anchor"]["lost"].size() == 0);
    PC_CHECK(c["profile_version"].asString() == "industrial-v2" && c["profile_sha256"].asString() == p.value().sha256);
    // Hand computation of the band rule over the profile's terms.
    double acc = 0, known = 0, total = 0;
    for (const auto& [id, w] : p.value().weights) {
        total += w;
        const Json& m = r.value()["metrics"][id];
        if (!m.isNumber()) continue;
        const double out = std::max(0.0, std::abs(m.asDouble() - p.value().targets.at(id)) - p.value().tolerances.at(id));
        acc += w * std::min(1.0, std::max(0.0, 1.0 - out / p.value().scales.at(id)));
        known += w;
    }
    PC_CHECK(known > 0 && std::abs(c["value"].asDouble() - acc / known) < 1e-12 && std::abs(c["coverage"].asDouble() - known / total) < 1e-12);
    return 0;
}

}  // namespace

// MG-3683 amendment 002: a lead-unknown title (009 in the pinned map) is partial under v2 (complete false, the melody
// terms missing, the value the known-term mean, unchanged) and has no pass mark; a mapped title (035) is complete with
// floor min(O, q1) with q1 read from a planted amendment-002 report (and its sha256 carried); v2 without lead_title or lead_lane is refused with chart.analysis.lead_required; v1 still scores
// the auto-selected leads.
int partial(const std::string& industrialPath) {
    const std::string text = readFile(industrialPath);
    PC_CHECK(!text.empty());
    using mg::chart::Dialect;
    auto unknown = mg::chart::analyzeChart(text, Dialect::Industrial, JsonObject{{"weights", "industrial-v2"}, {"lead_title", "009"}, {"original", text}});
    PC_CHECK(unknown.ok());
    const Json& u = unknown.value()["composite"];
    PC_CHECK(unknown.value()["lead_map"]["state"].asString() == "unknown");
    PC_CHECK(u["complete"].isBool() && !u["complete"].asBool() && u["missing_terms"].dump() == u["excluded"].dump());
    PC_CHECK(u["missing_terms"].dump().find("melody.stepwise_ratio") != std::string::npos && u["coverage"].asDouble() < 1.0);
    const std::string report = R"({"schema":"mg.profile_calibration/1","partial":{"check_titles":1},"check":{"v2":{"q1":0.7229319903496917}}})";
    auto floor = an::v2FloorFromReport(report);
    PC_CHECK(floor.ok() && floor.value().q1 == 0.7229319903496917 && floor.value().reportSha256 == mg::sha256Hex(report));
    PC_CHECK(!an::v2FloorFromReport(R"({"schema":"mg.profile_calibration/1","check":{"v2":{"q1":0.7}}})").ok());  // pre-002
    PC_CHECK(an::v2PassMark(u["value"].asDouble(), u["complete"].asBool(), floor.value()).asString() == an::kNoPassMark);
    auto mapped = mg::chart::analyzeChart(text, Dialect::Industrial, JsonObject{{"weights", "industrial-v2"}, {"lead_title", "035"}, {"original", text}});
    PC_CHECK(mapped.ok());
    const Json& m = mapped.value()["composite"];
    PC_CHECK(m["complete"].asBool() && m["missing_terms"].size() == 0 && m["coverage"].asDouble() == 1.0);
    const double v = m["value"].asDouble();
    const Json mark = an::v2PassMark(v, true, floor.value());
    PC_CHECK(mark["mark"].asDouble() == std::min(v, 0.7229319903496917) && mark["floor"].asDouble() == 0.7229319903496917 &&
             mark["report_sha256"].asString() == floor.value().reportSha256);
    PC_CHECK(an::v2PassMark(0.9, true, floor.value())["mark"].asDouble() == 0.7229319903496917 &&
             an::v2PassMark(0.5, true, floor.value())["mark"].asDouble() == 0.5);
    auto refused = mg::chart::analyzeChart(text, Dialect::Industrial, JsonObject{{"weights", "industrial-v2"}});
    PC_CHECK(!refused.ok() && refused.error().code == "chart.analysis.lead_required" &&
             refused.error().message == "pass --lead-title or --lead-lane with --weights industrial-v2");
    auto v1 = mg::chart::analyzeChart(text, Dialect::Industrial, JsonObject{{"weights", "industrial"}});
    PC_CHECK(v1.ok() && v1.value()["leads"].size() > 0 && !v1.value()["composite"].contains("complete"));
    // MG-3683 amendment 003 (FR-025, SC-016): v2 without original is refused after the lead check; v1 never anchors.
    auto noOriginal = mg::chart::analyzeChart(text, Dialect::Industrial, JsonObject{{"weights", "industrial-v2"}, {"lead_title", "035"}});
    PC_CHECK(!noOriginal.ok() && noOriginal.error().code == "chart.analysis.original_required" &&
             noOriginal.error().message == "pass --original with --weights industrial-v2: industrial-v2 scores an edit against its original");
    auto v1o = mg::chart::analyzeChart(text, Dialect::Industrial, JsonObject{{"weights", "industrial"}, {"original", text}});
    PC_CHECK(v1o.ok() && !v1o.value()["composite"].contains("anchor") && !v1.value()["composite"].contains("anchor"));
    PC_CHECK(v1o.value()["composite"].dump() == v1.value()["composite"].dump());
    return 0;
}

namespace {

// MG-3683 amendment 003 (FR-024): the anchored composite on planted metrics. O against itself equals compositeScore;
// seeded random candidates never score above O, and each term credits min(fit(C), fit(O)); a term lost by the candidate
// credits 0 with its weight kept; a term unknown in O is excluded; capped and lost are sorted.
int anchor() {
    an::WeightProfile p;
    p.name = "planted";
    p.weights = {{"a", 2}, {"b", 1}, {"c", 1}, {"d", 1}, {"z", 0}};
    p.targets = {{"a", 0.5}, {"b", 0.3}, {"c", 0.7}, {"d", 0.5}, {"z", 0.5}};
    p.tolerances = {{"a", 0.05}, {"b", 0.1}, {"c", 0.0}, {"d", 0.1}, {"z", 0.1}};
    p.scales = {{"a", 0.2}, {"b", 0.3}, {"c", 0.4}, {"d", 0.2}, {"z", 0.2}};
    const auto metric = [](const char* id, double v, bool unknown = false) {
        an::MetricResult m;
        m.id = id;
        m.value = v;
        m.unknown = unknown;
        return m;
    };
    const std::vector<an::MetricResult> o = {metric("a", 0.8), metric("b", 0.3), metric("c", 0.2), metric("d", 0, true), metric("z", 0.9)};
    const auto self = an::anchoredComposite(o, o, p);
    const auto plain = an::compositeScore(o, p);
    PC_CHECK(self.candidate.score == plain.score && self.candidate.coverage == plain.coverage && self.original.score == plain.score);
    PC_CHECK(self.capped.empty() && self.lost.empty() && self.candidate.excluded == std::vector<std::string>{"d"});
    std::mt19937 rng(3683);
    std::uniform_real_distribution<double> unit(0.0, 1.0);
    int capped = 0;
    for (int i = 0; i < 2000; ++i) {
        std::vector<an::MetricResult> c;
        for (const auto* id : {"a", "b", "c", "d", "z"}) c.push_back(metric(id, unit(rng), unit(rng) < 0.1));
        const auto r = an::anchoredComposite(c, o, p);
        PC_CHECK(r.candidate.score <= plain.score + 1e-15 && r.candidate.coverage == plain.coverage);
        double acc = 0, known = 0;
        std::vector<std::string> wantCapped, wantLost;
        for (const auto* id : {"a", "b", "c"}) {  // d unknown in O, z weight 0
            const auto& cm = *std::find_if(c.begin(), c.end(), [&](const an::MetricResult& m) { return m.id == id; });
            const auto& om = *std::find_if(o.begin(), o.end(), [&](const an::MetricResult& m) { return m.id == id; });
            const double of = an::termFit(p, id, om.value);
            double credit = 0;
            if (cm.unknown) wantLost.push_back(id);
            else {
                const double cf = an::termFit(p, id, cm.value);
                if (cf > of) wantCapped.push_back(id);
                credit = std::min(cf, of);
            }
            acc += p.weights.at(id) * credit;
            known += p.weights.at(id);
        }
        PC_CHECK(std::abs(r.candidate.score - acc / known) < 1e-15 && r.capped == wantCapped && r.lost == wantLost);
        PC_CHECK(r.candidate.excluded == std::vector<std::string>{"d"});
        capped += !r.capped.empty();
    }
    PC_CHECK(capped > 0);  // the planted draws do reach terms whose fit would have beaten O's
    const std::vector<an::MetricResult> lost = {metric("a", 0.5), metric("b", 0, true), metric("c", 0.7), metric("d", 0.5), metric("z", 0.5)};
    const auto l = an::anchoredComposite(lost, o, p);
    PC_CHECK(l.lost == std::vector<std::string>{"b"} && l.capped == (std::vector<std::string>{"a", "c"}));
    PC_CHECK(std::abs(l.candidate.score - (2 * an::termFit(p, "a", 0.8) + an::termFit(p, "c", 0.2)) / 4) < 1e-15);
    return 0;
}

// The plain (attempt-1) banded composite of an analysis' metrics: the rule research's gate found gameable.
double plainV2(const Json& metrics, const an::WeightProfile& p) {
    double acc = 0, known = 0;
    for (const auto& [id, w] : p.weights) {
        if (w <= 0 || !metrics[id].isNumber()) continue;
        acc += w * an::termFit(p, id, metrics[id].asDouble());
        known += w;
    }
    return known > 0 ? acc / known : 0.0;
}

// MG-3683 amendment 003 (FR-029, SC-013): research's destructive operators C1 (a pitched lane an octave up or down),
// C2 (a seeded permutation of the lead's pitch classes, octave kept) and C8 (each note of a non-lead lane to another
// pitch within 7 semitones whose class sounds in that section in another lane) on industrial-035, each scored with
// industrial-v2, lead LEAD, original 035. No variant may score above O, and the value must equal the anchored rule
// recomputed from both metric sets. The count of variants the attempt-1 rule would have raised is printed.
int gameability(const std::string& industrialPath) {
    using mg::chart::Dialect;
    const std::string text = readFile(industrialPath);
    PC_CHECK(!text.empty());
    const auto profile = an::weightProfileFor("industrial-v2");
    PC_CHECK(profile.ok());
    const auto& p = profile.value();
    const auto options = [&](const std::string& original) {
        return Json(JsonObject{{"weights", "industrial-v2"}, {"lead_lane", "LEAD"}, {"original", original}});
    };
    auto oReport = mg::chart::analyzeChart(text, Dialect::Industrial, options(text));
    PC_CHECK(oReport.ok());
    const Json oMetrics = oReport.value()["metrics"];
    const double oValue = oReport.value()["composite"]["value"].asDouble();
    const double oPlain = plainV2(oMetrics, p);
    PC_CHECK(std::abs(oValue - oPlain) < 1e-12);

    const auto& info = mg::chart::dialectInfo(Dialect::Industrial);
    std::vector<std::string> pitchedLanes;
    for (const auto& lane : info.lanes)
        if (std::find(info.drumLanes.begin(), info.drumLanes.end(), lane.code) == info.drumLanes.end()) pitchedLanes.push_back(lane.code);
    const auto sectionCount = static_cast<int>(mg::chart::readChart(text, Dialect::Industrial).sections.size());
    // O's notes per lane and section (absent when the lane is silent there) and the pitch classes per lane and section.
    std::map<std::string, std::map<int, Json>> notesOf;
    for (const auto& lane : pitchedLanes)
        for (int s = 1; s <= sectionCount; ++s) {
            auto part = mg::chart::extractChart(JsonObject{{"source", text}, {"dialect", "industrial"}, {"lane", lane}, {"section", s}});
            if (part.ok()) notesOf[lane][s] = part.value()["request"]["notes"];
        }
    PC_CHECK(notesOf.count("LEAD") && !notesOf["LEAD"].empty());

    // Rewrites every section of a lane where it sounds, through extractChart/writeChart, with one pitch map per note.
    int refusedSections = 0;
    const auto rewrite = [&](const std::string& lane, const std::function<int(int, int)>& pitchFor) {
        std::string current = text;
        for (const auto& [s, notes] : notesOf[lane]) {
            auto part = mg::chart::extractChart(JsonObject{{"source", current}, {"dialect", "industrial"}, {"lane", lane}, {"section", s}});
            if (!part.ok()) { ++refusedSections; continue; }
            Json request = part.value()["request"];
            Json edited = Json::array();
            bool changed = false;
            for (const auto& n : request["notes"].asArray()) {
                Json m = n;
                const int pitch = pitchFor(static_cast<int>(n["pitch"].asInt()), s);
                if (pitch >= 0 && pitch <= 127 && pitch != n["pitch"].asInt()) { m["pitch"] = pitch; changed = true; }
                edited.push(std::move(m));
            }
            if (!changed) continue;
            request["notes"] = std::move(edited);
            request["source"] = current;
            auto written = mg::chart::writeChart(request);
            if (!written.ok()) { ++refusedSections; continue; }
            current = written.value()["source"].asString();
        }
        return current;
    };
    int variants = 0, attempt1Rises = 0, unchanged = 0;
    double worstAttempt1 = 0;
    const auto score = [&](const std::string& tag, const std::string& variant) -> bool {
        if (variant == text) { ++unchanged; return true; }
        auto r = mg::chart::analyzeChart(variant, Dialect::Industrial, options(text));
        if (!r.ok()) { std::printf("profile_calibration_check: %s refused %s\n", tag.c_str(), r.error().message.c_str()); return false; }
        const Json& c = r.value()["composite"];
        const double v = c["value"].asDouble();
        // The anchored rule recomputed from both metric sets: per-term min of the fits, lost terms 0, O's known weight.
        double acc = 0, known = 0;
        for (const auto& [id, w] : p.weights) {
            if (w <= 0 || !oMetrics[id].isNumber()) continue;
            const double of = an::termFit(p, id, oMetrics[id].asDouble());
            const Json& m = r.value()["metrics"][id];
            acc += w * (m.isNumber() ? std::min(an::termFit(p, id, m.asDouble()), of) : 0.0);
            known += w;
        }
        ++variants;
        const double plain = plainV2(r.value()["metrics"], p);
        if (plain > oPlain + 1e-12) { ++attempt1Rises; worstAttempt1 = std::max(worstAttempt1, plain - oPlain); }
        if (v > oValue + 1e-12 || std::abs(v - acc / known) > 1e-12 || c["anchor"]["original_value"].asDouble() != oValue) {
            std::printf("profile_calibration_check: %s scored %.17g against O %.17g (rule %.17g)\n", tag.c_str(), v, oValue, acc / known);
            return false;
        }
        return true;
    };
    for (const auto& [lane, sections] : notesOf) {  // C1: every sounding pitched lane, lead included
        if (sections.empty()) continue;
        for (const int shift : {12, -12})
            PC_CHECK(score("C1 " + lane + " " + std::to_string(shift), rewrite(lane, [&](int pitch, int) { return pitch + shift; })));
    }
    std::vector<int> leadClasses;  // C2: the lead's sorted pitch classes, permuted by seed, octave kept
    for (const auto& [s, notes] : notesOf["LEAD"])
        for (const auto& n : notes.asArray()) leadClasses.push_back(static_cast<int>(n["pitch"].asInt() % 12));
    std::sort(leadClasses.begin(), leadClasses.end());
    leadClasses.erase(std::unique(leadClasses.begin(), leadClasses.end()), leadClasses.end());
    PC_CHECK(leadClasses.size() > 1);
    for (int seed = 1; seed <= 5; ++seed) {
        auto shuffled = leadClasses;
        std::mt19937 rng(static_cast<unsigned>(seed));
        std::shuffle(shuffled.begin(), shuffled.end(), rng);
        std::map<int, int> to;
        for (std::size_t i = 0; i < leadClasses.size(); ++i) to[leadClasses[i]] = shuffled[i];
        PC_CHECK(score("C2 seed " + std::to_string(seed), rewrite("LEAD", [&](int pitch, int) { return pitch - pitch % 12 + to[pitch % 12]; })));
    }
    for (const auto& [lane, sections] : notesOf) {  // C8: every sounding non-lead lane, seeds 1-3
        if (lane == "LEAD" || sections.empty()) continue;
        std::map<int, std::set<int>> others;  // section -> classes sounding there in another pitched lane
        for (const auto& [other, os] : notesOf)
            if (other != lane)
                for (const auto& [s, notes] : os)
                    for (const auto& n : notes.asArray()) others[s].insert(static_cast<int>(n["pitch"].asInt() % 12));
        for (int seed = 1; seed <= 3; ++seed) {
            std::mt19937 rng(static_cast<unsigned>(seed));
            PC_CHECK(score("C8 " + lane + " seed " + std::to_string(seed), rewrite(lane, [&](int pitch, int s) {
                std::vector<int> choices;
                for (int q = pitch - 7; q <= pitch + 7; ++q)
                    if (q != pitch && q >= 0 && q <= 127 && others[s].count(((q % 12) + 12) % 12)) choices.push_back(q);
                if (choices.empty()) return pitch;
                return choices[std::uniform_int_distribution<std::size_t>(0, choices.size() - 1)(rng)];
            })));
        }
    }
    std::printf("profile_calibration_check gameability: %d variants scored, 0 above O (anchored); the attempt-1 rule would have "
                "raised %d (largest +%.4f); %d unchanged, %d section writes refused\n",
                variants, attempt1Rises, worstAttempt1, unchanged, refusedSections);
    PC_CHECK(variants >= 20);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(profile_calibration_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    const std::string funk = argc > 2 ? argv[2] : "", industrial = argc > 3 ? argv[3] : "";
    int failed = 2;
    if (wanted == "bands") failed = bands();
    if (wanted == "quantiles") failed = quantiles();
    if (wanted == "document") failed = document();
    if (wanted == "calibrate") failed = calibrate(industrial);
    if (wanted == "migration") failed = migration(funk, industrial);
    if (wanted == "resource") failed = resource(industrial);
    if (wanted == "partial") failed = partial(industrial);
    if (wanted == "anchor") failed = anchor();
    if (wanted == "gameability") failed = gameability(industrial);
    if (failed == 0) std::printf("profile_calibration_check %s: OK\n", wanted.c_str());
    return failed;
}
