// MG-741 (R6-210) core.r6_critique_match: planted statements of every label and reason against planted facts; then the
// frozen MG-701 set (R6-211), read only through its manifest, split by the MG-723 splitter from each statement's text
// and matched against its song's facts. Fails when any constructed contradicted or unsupported statement is labelled
// supported, when two runs differ, or when the report differs from the committed first-run report
// tests/r6/critique/matcher/validation-report.json (written once by `--write`, after the planted cases pass; a second
// `--write` refuses: no tuning against the set). Disagreements are listed in the report, not hidden. Qt-free, offline.
// Usage: r6_critique_match_check <repo root> <out dir> [--write]
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "../splitter/critique_set.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/critique_check.h"
#include "midigenesis/orchestration/critique_check_match.h"

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::printf("FAIL %s\n", what.c_str());
    }
}

mg::orch::CritiqueFactSet plantedFacts() {
    mg::orch::CritiqueFactSet set;
    set.facts = {
        {"F-M", "metric", "melody.range_usage", "", "", 0.62, 0.0},
        {"F-L", "located", "song.hook_recurrence", "VERSE_1", "", 0.80, 0.0},
        {"F-D", "direction", "rhythm.syncopation", "", "above", 0.40, 0.30},
        {"F-S", "metric", "harmony.scale_alignment", "", "", 1.0, 0.0},
    };
    set.sections = {{"S1", "INTRO", 1, 4}, {"S2", "VERSE_1", 5, 12}, {"S3", "CHORUS_2", 13, 20}};
    return set;
}

struct Planted {
    std::string text;
    std::string label;
    std::string reason;
};

void plantedCases() {
    using namespace mg::orch;
    const auto facts = plantedFacts();
    const std::vector<Planted> cases = {
        {"In main-01, melody.range_usage is 0.62.", "supported", ""},                       // US1-1
        {"In main-01, melody.range_usage is 0.71.", "contradicted", "number"},              // US1-2
        {"The hook recurrence of main-01 peaks in CHORUS_2.", "contradicted", "locator"},   // US1-3
        {"The hook recurrence of main-01 peaks in bars 13-16.", "contradicted", "locator"}, // US1-3 bar span outside
        {"The hook recurrence of main-01 peaks in bars 5-8.", "supported", ""},             // bar span inside VERSE_1
        {"The hook recurrence of main-01 is 0.80 in the first verse.", "supported", ""},    // ordinal section
        {"main-01 has a rhythm.syncopation below the median of the set.", "contradicted", "direction"},  // US1-4
        {"main-01 has a rhythm.syncopation above the median of the set.", "supported", ""},
        {"In main-01, the hook stickiness is 0.09.", "unsupported", "unknown_metric"},      // US1-5 unknown metric
        {"In main-01, harmony.chord_tone_ratio is 0.90.", "unsupported", "no_fact"},        // US1-5 no fact
        {"Melodic range usage in main-01 is 0.62 in VERSE_1.", "unsupported", "no_fact"},    // located, no located fact
        {"The melody in the outro of main-01 feels a little too polite.", "not_checkable", "taste"},  // US1-6
        {"Try a warmer pad under the chords in VERSE_1.", "not_checkable", "taste"},
        {"Consider adding a short pickup into the passage in bars 9-16.", "not_checkable", "advice"},
        {"Syncopation rises over the song.", "unsupported", "no_fact"},                         // rises/falls: no fact kind
        {"In main-01, harmony.scale_alignment is 1.", "supported", ""},                     // integer, precision 0.5
        {"Melodic range usage reaches 62% in main-01.", "supported", ""},                   // percent, precision 0.005
        {"Melodic range usage reaches 64% in main-01.", "contradicted", "number"},
        {"The melodic range usage should reach 0.70 in main-01.", "not_checkable", "prediction_without_post_facts"},
        {"Melodic range usage.", "not_checkable", "no_claim"},
    };
    for (const auto& c : cases) {
        const auto st = splitCritique(c.text);
        const auto m = matchCritique(st, facts);
        check(m.size() == 1, "planted '" + c.text + "': " + std::to_string(m.size()) + " statements");
        if (m.size() != 1) continue;
        check(m[0].label == c.label && m[0].reason == c.reason,
              "planted '" + c.text + "': " + m[0].label + "/" + m[0].reason + " != " + c.label + "/" + c.reason);
    }
    // Two metrics in one statement: the first by position is checked (even when the second is longer); the rest are
    // recorded (spec Edge Cases, T012).
    const auto two = splitCritique("In main-01, melody.range_usage is 0.62 next to harmony.scale_alignment.");
    check(two.size() == 1 && two[0].metric == "melody.range_usage" &&
              two[0].otherMetrics == std::vector<std::string>{"harmony.scale_alignment"},
          "two-metric statement: first metric by position not chosen or the other not recorded");
    const auto tm = matchCritique(two, facts);
    check(tm.size() == 1 && tm[0].label == "supported" && tm[0].factId == "F-M", "two-metric statement not matched");
    const auto twoJson = mg::Json::parse(critiqueStatementsJson(two));
    bool otherOk = false;
    if (twoJson.ok() && twoJson.value().asArray().size() == 1) {
        const auto& o = twoJson.value().asArray()[0].asObject();
        const auto it = o.find("other_metrics");
        otherOk = it != o.end() && it->second.asArray().size() == 1 &&
                  it->second.asArray()[0].asString() == "harmony.scale_alignment";
    }
    check(otherOk, "other_metrics not serialised");
    // Advice with an expected value is checked against post-change facts when supplied.
    auto post = facts;
    post.postFacts = {{"P-M", "metric", "melody.range_usage", "", "", 0.70, 0.0}};
    const auto pm = matchCritique(splitCritique("The melodic range usage should reach 0.70 in main-01."), post);
    check(pm.size() == 1 && pm[0].label == "supported" && pm[0].factId == "P-M", "prediction against post facts");
    post.postFacts[0].value = 0.60;
    const auto pc = matchCritique(splitCritique("The melodic range usage should reach 0.70 in main-01."), post);
    check(pc.size() == 1 && pc[0].label == "contradicted" && pc[0].reason == "number", "wrong prediction not contradicted");
    // Empty input; a song without facts.
    check(matchCritique({}, facts).empty() && critiqueMatchesJson({}) == "[]\n", "empty input not an empty map");
    const auto none = matchCritique(splitCritique("In main-01, melody.range_usage is 0.62."), CritiqueFactSet{});
    check(none.size() == 1 && none[0].label == "unsupported" && none[0].reason == "no_fact", "song without facts");
    // The map names the fact and both values.
    const auto s = matchCritique(splitCritique("In main-01, melody.range_usage is 0.62."), facts);
    check(s.size() == 1 && s[0].factId == "F-M" && s[0].stated && s[0].measured && *s[0].measured == 0.62,
          "supported statement does not name its fact and values");
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_critique_match_check, int argc, char** argv) {
    namespace fs = std::filesystem;
    using namespace mg::critique_test;
    if (argc < 3) {
        std::printf("usage: r6_critique_match_check <repo root> <out dir> [--write]\n");
        return 2;
    }
    const fs::path root = argv[1];
    const fs::path outDir = argv[2];
    const bool write = argc > 3 && std::string(argv[3]) == "--write";

    plantedCases();
    const int plantedFailures = failures;

    const auto files = readSetFiles(root);
    {
        auto planted = files;
        const std::string target = "tests/r6/critique/validation_set/statements.jsonl";
        if (planted.count(target)) planted[target] += "\n";
        CritiqueSet ignored;
        const std::string why = loadCritiqueSet(planted, ignored);
        check(why.find(target) != std::string::npos, "planted manifest mismatch not refused with the file named: " + why);
    }
    CritiqueSet set;
    const std::string refusal = loadCritiqueSet(files, set);
    if (!refusal.empty()) {
        std::printf("FAIL validation set refused: %s\nr6_critique_match_check: %d failure(s)\n", refusal.c_str(),
                    failures + 1);
        return 1;
    }
    const auto songs = songsById(set.facts);

    auto scoreSet = [&](std::string& matchesJson) {
        mg::Json report = mg::Json::object();
        std::map<std::string, std::map<std::string, int>> confusion;
        mg::Json disagreements = mg::Json::array();
        int fatal = 0;
        for (const auto& item : set.statements) {
            const auto& song = songs.at(item["song"].asString());
            mg::orch::CritiqueSplitOptions opt;
            opt.extraSectionNames = sectionNames(song);
            const auto statements = mg::orch::splitCritique(item["text"].asString(), opt);
            const auto matches = mg::orch::matchCritique(statements, mg::orch::critiqueFactSetFromJson(song));
            matchesJson += mg::orch::critiqueMatchesJson(matches);
            const std::string construction = item["label"].asString();
            const std::string got = matches.empty() ? std::string("none") : matches[0].label;
            const std::string reason = matches.empty() ? std::string() : matches[0].reason;
            ++confusion[construction][got];
            if (got != construction) {
                mg::Json d = mg::Json::object();
                d["id"] = item["id"].asString();
                d["construction"] = construction;
                d["matcher"] = got;
                d["reason"] = reason.empty() ? mg::Json() : mg::Json(reason);
                d["statements"] = static_cast<std::int64_t>(matches.size());
                disagreements.push(d);
            }
            if (got == "supported" && (construction == "contradicted" || construction == "unsupported")) ++fatal;
        }
        mg::Json conf = mg::Json::object(), agreement = mg::Json::object();
        for (const auto& [c, row] : confusion) {
            mg::Json r = mg::Json::object();
            int n = 0;
            for (const auto& [g, k] : row) {
                r[g] = k;
                n += k;
            }
            conf[c] = r;
            mg::Json a = mg::Json::object();
            a["n"] = n;
            a["agree"] = row.count(c) ? row.at(c) : 0;
            agreement[c] = a;
        }
        report["schema"] = "midigenesis.r6.critique_match_report.v1";
        report["feature"] = "MG-741";
        report["r6_id"] = "R6-210";
        report["set"] = "R6-211 (MG-701) tests/r6/critique/validation_set/manifest.json";
        report["set_sha256"] = set.setSha256;
        report["n"] = static_cast<std::int64_t>(set.statements.size());
        report["agreement"] = agreement;
        report["confusion"] = conf;
        report["disagreements"] = disagreements;
        report["supported_from_contradicted_or_unsupported"] = fatal;
        report["basis"] = "statements split by MG-723 from each item's text; construction labels read only to score; "
                          "offline, 0 USD";
        return report;
    };

    const auto t0 = std::chrono::steady_clock::now();
    std::string json1;
    const mg::Json report = scoreSet(json1);
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::string json2;
    const mg::Json again = scoreSet(json2);
    check(json1 == json2 && report.dump(1) == again.dump(1), "two runs differ");
    check(seconds < 1.0, "600 statements took " + std::to_string(seconds) + " s (SC-005: under 1 s)");
    const int fatal = static_cast<int>(report["supported_from_contradicted_or_unsupported"].asInt());
    check(fatal == 0, std::to_string(fatal) + " constructed contradicted or unsupported statement(s) labelled supported");

    const std::string text = report.dump(1) + "\n";
    fs::create_directories(outDir);
    std::ofstream(outDir / "validation-report.json", std::ios::binary) << text;
    const fs::path committed = root / "tests/r6/critique/matcher/validation-report.json";
    if (write) {
        if (plantedFailures) {
            std::printf("FAIL --write refused: planted cases fail; the first scored run counts only after they pass\n");
            ++failures;
        } else if (fs::exists(committed)) {
            std::printf("FAIL --write refused: %s exists (the first scored run is kept; no tuning against the set)\n",
                        committed.generic_string().c_str());
            ++failures;
        } else {
            std::ofstream(committed, std::ios::binary) << text;
            std::printf("wrote the first scored run to %s\n", committed.generic_string().c_str());
        }
    } else {
        const auto kept = readBytes(committed);
        check(kept.has_value(), "no committed first-run report (tests/r6/critique/matcher/validation-report.json)");
        if (kept) {
            std::string lf;
            for (char c : *kept)
                if (c != '\r') lf += c;
            check(lf == text, "report differs from the committed first-run report (a matcher change needs a new MG id)");
        }
    }
    std::printf("statements %zu; agreement:", set.statements.size());
    for (const auto& [label, a] : report["agreement"].asObject())
        std::printf(" %s %lld/%lld", label.c_str(), static_cast<long long>(a["agree"].asInt()),
                    static_cast<long long>(a["n"].asInt()));
    std::printf("; disagreements %zu; %.3f s\n", report["disagreements"].asArray().size(), seconds);
    if (failures) {
        std::printf("r6_critique_match_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_critique_match_check: OK\n");
    return 0;
}
