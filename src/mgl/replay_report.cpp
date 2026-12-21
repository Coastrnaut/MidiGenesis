// MG-3832: seed scope, seed distribution and plan comparison of a replay (see include/midigenesis/mgl/replay_report.h).
#include "midigenesis/mgl/replay_report.h"

#include <algorithm>
#include <map>
#include <set>

namespace mg::mgl {

namespace {

Json seedList(const std::vector<std::uint64_t>& seeds) {
    Json a = Json::array();
    for (std::uint64_t s : seeds) a.push(Json(s));
    return a;
}

Json count(std::size_t n) { return Json(static_cast<std::uint64_t>(n)); }

}  // namespace

Replay replayPlan(std::string_view source, const ReplaySettings& s) {
    return replayPlan(source, s.seed, s.engineMode, s.engineFamily, s.followChords, s.drumFeelPercent, s.songTheme, s.guard);
}

const std::vector<std::string>& seedGoverns() {
    static const std::vector<std::string> texts = {"the notes that the engines draw for the stored plan",
                                                   "the small moves in time and loudness of a stored drum feel"};
    return texts;
}

const std::vector<std::string>& seedDoesNotGovern() {
    static const std::vector<std::string> texts = {"the text of the plan", "the answer of a model that wrote the plan",
                                                   "notes that are written in the plan", "the result of another build of the program"};
    return texts;
}

Json textList(const std::vector<std::string>& texts) {
    Json a = Json::array();
    for (const auto& t : texts) a.push(Json(t));
    return a;
}

SeedDistribution seedDistribution(std::string_view source, ReplaySettings settings, int wanted) {
    SeedDistribution d;
    std::set<std::string> results;
    std::map<std::size_t, std::set<std::string>> contents;
    std::map<std::size_t, std::string> names;
    const int n = std::clamp(wanted, 1, kMaxSeedCount);
    for (int seed = 1; seed <= n; ++seed) {
        settings.seed = static_cast<std::uint64_t>(seed);
        const Replay r = replayPlan(source, settings);
        d.planSha256 = r.planSha256;
        d.seeds.push_back(settings.seed);
        if (!r.ok()) {
            d.failed.push_back(settings.seed);
            continue;
        }
        const std::size_t notes = r.trace.notes;
        d.notesMin = results.empty() ? notes : std::min(d.notesMin, notes);
        d.notesMax = std::max(d.notesMax, notes);
        results.insert(r.smfSha256);
        for (const auto& t : r.tracks) {
            contents[t.index].insert(t.sha256);
            names.emplace(t.index, t.name);
        }
    }
    d.distinctResults = results.size();
    for (const auto& [index, hashes] : contents) d.tracks.emplace_back(names[index], hashes.size());
    return d;
}

Json seedDistributionJson(const SeedDistribution& d) {
    Json j = Json::object();
    j["conditioned_on_plan_sha256"] = d.planSha256;
    j["seeds"] = seedList(d.seeds);
    j["failed"] = seedList(d.failed);
    j["distinct_results"] = count(d.distinctResults);
    j["notes_min"] = count(d.notesMin);
    j["notes_max"] = count(d.notesMax);
    Json tracks = Json::array();
    for (const auto& [name, distinct] : d.tracks) {
        Json t = Json::object();
        t["name"] = name;
        t["distinct_results"] = count(distinct);
        tracks.push(t);
    }
    j["tracks"] = tracks;
    j["sampling_spread"] = "not estimated";
    j["note"] = kSamplingSpreadNote;
    return j;
}

ComparedPlan comparedPlan(std::string source, const Replay& r) {
    ComparedPlan p;
    p.source = std::move(source);
    p.planSha256 = r.planSha256;
    p.smfSha256 = r.smfSha256;
    if (r.ok()) return p;
    p.reason = "the plan does not compile";
    for (const auto& d : r.diagnostics)
        if (d.severity == Severity::Error) {
            p.reason += ": " + d.code;
            break;
        }
    return p;
}

Json recordedPlanReproductionJson(const std::string& outputState) {
    Json j = Json::object();
    j["label"] = kReproductionLabel;
    j["held_equal"] = textList({"plan", "seed", "settings"});
    j["varies"] = textList({"the run of the program"});
    j["output"] = outputState;
    return j;
}

Json hostedVariabilityJson(const std::vector<ComparedPlan>& plans) {
    Json rows = Json::array();
    std::set<std::string> texts, results;
    std::size_t others = 0;
    for (std::size_t i = 0; i < plans.size(); ++i) {
        const ComparedPlan& p = plans[i];
        Json row = Json::object();
        row["source"] = p.source;
        row["plan_sha256"] = p.planSha256;
        row["comparable"] = p.reason.empty();
        if (p.reason.empty()) {
            row["smf_sha256"] = p.smfSha256;
            texts.insert(p.planSha256);
            results.insert(p.smfSha256);
            if (i > 0) ++others;
        } else {
            row["reason"] = p.reason;
        }
        rows.push(row);
    }
    Json j = Json::object();
    j["label"] = kVariabilityLabel;
    j["state"] = others > 0 ? "measured" : "not_measured";
    j["held_equal"] = textList({"seed", "settings", "build"});
    j["varies"] = textList({"the plan that was recorded"});
    j["plans"] = rows;
    j["distinct_plans"] = others > 0 ? count(texts.size()) : Json();
    j["distinct_results"] = others > 0 ? count(results.size()) : Json();
    j["note"] = others > 0 ? "The report cannot check that these plans answer the same request; that is what the person who gives them says."
                           : "No other recorded plan could be compared.";
    return j;
}

}  // namespace mg::mgl
