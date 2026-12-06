// MG-757 (R6-218) oracle for the studio theory CLI tests: prints, for one song file, the product library's own results
// as canonical JSON, read through the same legacy reader the studio CLI uses (readLegacy, seed 1). The cmake tests
// compare the CLI's `result` with these. Calls mg_core only; never the Python reference (independence rule B5).
//   r6_theory_cli_oracle check <song> <rules>   -> the families object {voice?, metric?, cadence?} for the rules
//                                                  (all | comma-separated ids)
//   r6_theory_cli_oracle voices <song>          -> [{name, range}] of the product adapter (voicedPassageFromComposition)
//                                                  in its voice order (MG-757 red-team B1)
//   r6_theory_cli_oracle key <song>             -> {"<mode>/<profile>": <key module JSON>} for shipped|notes_only x
//                                                  kk|temperley (default bass weight)
// Offline, Qt-free.
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/key_estimate.h"
#include "midigenesis/theory/checkers.h"
#include "midigenesis/theory/checkers_harmony.h"
#include "midigenesis/workspace/legacy_import.h"

namespace {

using mg::Json;

Json refusal(const mg::Error& e) {
    Json err = Json::object();
    err["code"] = e.code;
    err["message"] = e.message;
    Json j = Json::object();
    j["error"] = err;
    return j;
}

Json families(const mg::Composition& c, const std::string& rules) {
    std::set<std::string> chosen;
    const bool all = rules == "all";
    std::stringstream ss(rules);
    for (std::string id; std::getline(ss, id, ',');) chosen.insert(id);
    auto pick = [&](const std::string& id) { return all || chosen.count(id) > 0; };

    Json f = Json::object();
    std::vector<std::string> vl;
    for (const auto& id : mg::theory::voiceRuleIds())
        if (pick(id)) vl.push_back(id);
    if (!vl.empty()) {
        auto p = mg::theory::voicedPassageFromComposition(c);
        if (!p.ok()) {
            f["voice"] = refusal(p.error());
        } else {
            mg::theory::VoiceCheckOptions o;
            o.rules = vl;
            auto r = mg::theory::checkVoiceLeading(p.value(), o);
            f["voice"] = r.ok() ? mg::theory::reportToJson(r.value()) : refusal(r.error());
        }
    }
    std::set<std::string> metric;
    for (const auto& id : mg::theory::metricVoiceRuleIds())
        if (pick(id)) metric.insert(id);
    if (!metric.empty()) {
        mg::theory::MetricReport r = mg::theory::checkVoiceLeadingMetric(c);
        std::vector<mg::theory::MetricFinding> kept;
        for (const auto& x : r.findings)
            if (metric.count(x.ruleId)) kept.push_back(x);
        r.findings = kept;
        f["metric"] = mg::theory::reportToJson(r);
    }
    if (pick("cad.type")) {
        auto r = mg::theory::checkCadences(c);
        f["cadence"] = r.ok() ? mg::theory::toJson(r.value()) : refusal(r.error());
    }
    return f;
}

Json keys(const mg::Composition& c) {
    Json out = Json::object();
    for (auto mode : {mg::analysis::KeyMode::Shipped, mg::analysis::KeyMode::NotesOnly})
        for (auto prof : {mg::analysis::KeyProfile::Kk, mg::analysis::KeyProfile::Temperley}) {
            mg::analysis::KeyOptions o;
            o.mode = mode;
            o.profile = prof;
            auto r = mg::analysis::estimateKeyWith(c, o);
            out[mg::analysis::keyModeName(mode) + "/" + mg::analysis::keyProfileName(prof)] =
                r.ok() ? mg::analysis::toJson(r.value()) : refusal(r.error());
        }
    return out;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_theory_cli_oracle, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: r6_theory_cli_oracle check <song> <rules> | key <song>\n");
        return 2;
    }
    const std::string mode = argv[1];
    const std::string path = argv[2];
    auto fmt = mg::ws::legacyFormatForPath(path);
    if (!fmt) {
        std::fprintf(stderr, "unsupported song file\n");
        return 2;
    }
    auto read = mg::ws::readLegacy(path, *fmt, 1);
    if (!read.ok()) {
        std::fprintf(stderr, "%s: %s\n", read.error().code.c_str(), read.error().message.c_str());
        return 3;
    }
    const mg::Composition& c = read->envelope.score;
    if (mode == "check" && argc >= 4) {
        std::printf("%s\n", families(c, argv[3]).dump().c_str());
        return 0;
    }
    if (mode == "voices") {
        Json out = Json::array();
        auto p = mg::theory::voicedPassageFromComposition(c);
        if (p.ok())
            for (const auto& v : p->voices) {
                Json e = Json::object();
                e["name"] = v.name;
                Json r = Json::array();
                r.push(Json(static_cast<std::int64_t>(v.low)));
                r.push(Json(static_cast<std::int64_t>(v.high)));
                e["range"] = r;
                out.push(e);
            }
        std::printf("%s\n", out.dump().c_str());
        return 0;
    }
    if (mode == "key") {
        std::printf("%s\n", keys(c).dump().c_str());
        return 0;
    }
    std::fprintf(stderr, "unknown mode\n");
    return 2;
}
