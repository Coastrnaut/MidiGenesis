// MG-3683: the industrial weight profile v2 beside v1 (analysis/profile_calibration.h): the band rule and the unchanged
// v1 rules, type-7 quantiles, the seeded split, the profile document reader and its refusals, the calibration on planted
// charts (deterministic), the v1 migration pins (funk and industrial fixtures, values captured before MG-3683) and the
// committed industrial-v2 resource scored against a hand computation.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/analysis/profile_calibration.h"
#include "midigenesis/core/project.h"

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
    auto r = mg::chart::analyzeChart(text, mg::chart::Dialect::Industrial, JsonObject{{"weights", "industrial-v2"}, {"lead_title", "035"}});
    PC_CHECK(r.ok());
    const Json& c = r.value()["composite"];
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
    auto unknown = mg::chart::analyzeChart(text, Dialect::Industrial, JsonObject{{"weights", "industrial-v2"}, {"lead_title", "009"}});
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
    auto mapped = mg::chart::analyzeChart(text, Dialect::Industrial, JsonObject{{"weights", "industrial-v2"}, {"lead_title", "035"}});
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
    return 0;
}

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
    if (failed == 0) std::printf("profile_calibration_check %s: OK\n", wanted.c_str());
    return failed;
}
