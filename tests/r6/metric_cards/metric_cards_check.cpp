// MG-733 (R6-147) core.r6_metric_cards: every registered metric has one complete card (definition fields, validity
// record, nine relation declarations, result fields); without result files every result field reads `untested` and
// cites nothing; no card states a quality reading (a planted one is reported, the registry's negation is allowed);
// two renderings are byte-identical (JSON and Markdown); a planted result file is cited on its metric only and the
// refusals of parseCardResults name the problem; the committed pages under
// tests/resources/generated/engineering/rounds/round6/metric-cards/ equal a fresh rendering with the card-results files that the MG-807
// validity fold index (results/validity/index.json) lists, none before any result of record.
// `--write <repo root>` regenerates the pages. Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_cards.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

std::string readAll(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream o;
    o << f.rdbuf();
    std::string out;
    for (char c : o.str())
        if (c != '\r') out += c;
    return out;
}

bool pathExists(const std::filesystem::path& p) {
    std::error_code ec;
    return std::filesystem::exists(p, ec);
}

const std::string kHash(64, 'a');
constexpr const char* kValidityIndex = "docs/lab/engineering/rounds/round6/results/validity/index.json";

std::string readRaw(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream o;
    o << f.rdbuf();
    return o.str();
}

// MG-807: the card-results files the validity fold index lists (raw bytes, so citations hash what is committed);
// no index means no results. A listed file that is missing or refused is a failure.
mg::analysis::CardResults foldedResults(const std::filesystem::path& root) {
    std::vector<mg::analysis::CardResultInput> in;
    if (pathExists(root / kValidityIndex)) {
        auto idx = mg::Json::parse(readRaw(root / kValidityIndex));
        check(idx.ok() && idx.value()["files"].isArray(), std::string(kValidityIndex) + " is JSON with a files array");
        if (idx.ok() && idx.value()["files"].isArray())
            for (const auto& f : idx.value()["files"].asArray()) {
                const std::string rel = f["file"].asString();
                check(!rel.empty() && pathExists(root / rel), "validity index file exists: " + rel);
                in.push_back({rel, readRaw(root / rel)});
            }
    }
    auto r = mg::analysis::parseCardResults(in);
    check(r.ok(), "validity fold files accepted" + (r.ok() ? std::string() : ": " + r.error().message));
    return r.ok() ? r.value() : mg::analysis::CardResults{};
}

std::string resultFile(const std::string& metrics, const std::string& hash = kHash) {
    return R"({"schema": "midigenesis.r6.metric_card_results.v1", "entry": "E41", "entry_hash": ")" + hash + R"(", "metrics": [)" + metrics + "]}";
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_metric_cards_check, int argc, char** argv) {
    using namespace mg::analysis;
    namespace fs = std::filesystem;
    const CardResults none;
    if (argc == 3 && std::string(argv[1]) == "--write") {
        const fs::path dir = fs::path(argv[2]) / kMetricCardsPagesFolder;
        const CardResults folded = foldedResults(fs::path(argv[2]));
        if (failures) return 1;
        fs::create_directories(dir);
        for (const auto& m : metricRegistry()) {
            std::ofstream f(dir / metricCardPageName(m.id), std::ios::binary);
            f << metricCardMarkdown(m, folded);
        }
        std::ofstream f(dir / "index.md", std::ios::binary);
        f << metricCardsIndexMarkdown(folded);
        std::printf("wrote %s (%zu pages and index.md)\n", kMetricCardsPagesFolder, metricRegistry().size());
        return f ? 0 : 2;
    }
    if (argc != 2) {
        std::printf("usage: r6_metric_cards_check <repo root> | --write <repo root>\n");
        return 2;
    }
    const auto& reg = metricRegistry();
    const auto& keys = metricRelationKeys();

    // US1-1, US1-2, US1-3: one complete card per metric, untested without results, no quality reading.
    std::size_t cards = 0;
    for (const auto& m : reg) {
        const mg::Json j = metricCardFullJson(m, none);
        ++cards;
        check(j["schema"].asString() == "midigenesis.r6.metric_card.v1" && j["id"].asString() == m.id, m.id + " schema and id");
        for (const char* k : {"formula", "units", "scope", "direction", "unknown_when", "source"})
            check(j["definition"][k].isString() && !j["definition"][k].asString().empty(), m.id + " definition." + k);
        for (const char* k : {"construct", "evidence_status", "reference", "known_failure_modes", "interpretation", "text"})
            check(j["card"][k].isString() && !j["card"][k].asString().empty(), m.id + " card." + k);
        check(j["card"]["interpretation"].asString() == "diagnostic, not quality", m.id + " says diagnostic, not quality");
        check(j["relations"].size() == keys.size(), m.id + " nine relation declarations");
        const mg::Json& res = j["results"];
        check(res["relations"].size() == keys.size(), m.id + " nine relation verdicts");
        for (const auto& key : keys)
            check(res["relations"][key]["verdict"].asString() == "untested" && res["relations"][key].size() == 1, m.id + "/" + key + " untested, no citation");
        for (const char* k : {"known_groups", "monotonicity", "redundancy"})
            check(res[k]["verdict"].asString() == "untested" && res[k].size() == 1, m.id + " " + k + " untested, no citation");
        const auto q1 = qualityReadings(j.dump());
        const auto q2 = qualityReadings(metricCardMarkdown(m, none));
        check(q1.empty() && q2.empty(), m.id + " states no quality reading" + (q1.empty() ? std::string() : " (" + q1[0] + ")") +
                                            (q2.empty() ? std::string() : " (page: " + q2[0] + ")"));
        check(j.dump() == metricCardFullJson(m, none).dump() && metricCardMarkdown(m, none) == metricCardMarkdown(m, none),
              m.id + " byte-identical renderings");
    }
    check(cards == reg.size() && cards == metricCount(), "one card per registered metric (" + std::to_string(cards) + ")");
    check(qualityReadings(metricCardsIndexMarkdown(none)).empty(), "index states no quality reading");
    // Self-test of the scan: planted readings found, the registry negations allowed.
    check(qualityReadings("a higher value is Better").size() == 1, "scan reports a planted 'better'");
    check(qualityReadings("a quality score of the song").size() == 1, "scan reports 'quality score'");
    check(qualityReadings("a descriptor, not a quality score; diagnostic, not quality").empty(), "scan allows the negations");
    check(qualityReadings("goodness badge").empty(), "scan matches whole words only");

    // US2-1: a planted result is cited on its metric only.
    const std::string id = reg.front().id, other = reg.back().id;
    const std::string bytes = resultFile(R"({"metric": ")" + id + R"(", "relations": {"transpose": "holds", "tempo_scale": "fails"},
        "known_groups": {"verdict": "supported", "estimate": 0.8, "interval": [0.7, 0.9]}, "monotonicity": {"verdict": "undetermined"},
        "redundancy": {"cluster": "c1", "partners": [{"metric": ")" + other + R"(", "rho": 0.91}]}})");
    auto parsed = parseCardResults({{"tests/r6/metric_cards/results/planted.json", bytes}});
    check(parsed.ok(), "planted result file accepted" + (parsed.ok() ? std::string() : ": " + parsed.error().message));
    if (parsed.ok()) {
        const mg::Json j = metricCardFullJson(*findMetricSpec(id), parsed.value());
        const mg::Json& c = j["results"]["relations"]["transpose"]["citation"];
        check(j["results"]["relations"]["transpose"]["verdict"].asString() == "holds" && c["file"].asString() == "tests/r6/metric_cards/results/planted.json" &&
                  c["sha256"].asString() == mg::sha256Hex(bytes) && c["entry_hash"].asString() == kHash,
              "relation verdict cites file, sha256 and entry hash");
        check(j["results"]["relations"]["time_shift:bars"]["verdict"].asString() == "untested", "other relations stay untested");
        check(j["results"]["known_groups"]["estimate"].asDouble() == 0.8 && j["results"]["known_groups"]["interval"].size() == 2 &&
                  j["results"]["known_groups"]["citation"]["entry_hash"].asString() == kHash,
              "known groups with estimate, interval and citation");
        check(j["results"]["redundancy"]["partners"].size() == 1 && j["results"]["redundancy"]["citation"].isObject(), "redundancy cited");
        check(metricCardFullJson(*findMetricSpec(other), parsed.value())["results"]["known_groups"]["verdict"].asString() == "untested",
              "an uncited metric stays untested");
        check(qualityReadings(metricCardMarkdown(*findMetricSpec(id), parsed.value())).empty(), "cited page states no quality reading");
        // SC-002: no field other than untested lacks a citation, across all cards.
        int uncited = 0;
        for (const auto& m : reg) {
            const mg::Json r = metricCardFullJson(m, parsed.value())["results"];
            for (const auto& [k, v] : r["relations"].asObject())
                uncited += v["verdict"].asString() != "untested" && !v["citation"].isObject();
            for (const char* k : {"known_groups", "monotonicity", "redundancy"})
                uncited += r[k]["verdict"].asString() != "untested" && !r[k]["citation"].isObject();
        }
        check(uncited == 0, "0 non-untested fields without a citation");
    }

    // US2-2, US2-3, edge cases: refusals name the problem.
    auto refused = [&](const std::vector<std::string>& files, const std::string& needle, const std::string& what) {
        std::vector<CardResultInput> in;
        for (std::size_t i = 0; i < files.size(); ++i) in.push_back({"r" + std::to_string(i) + ".json", files[i]});
        auto r = parseCardResults(in);
        check(!r.ok() && r.error().message.find(needle) != std::string::npos,
              "refused " + what + (r.ok() ? std::string(" (accepted)") : " (" + r.error().message + ")"));
    };
    const std::string row = R"({"metric": ")" + id + R"(", "monotonicity": {"verdict": "supported"}})";
    refused({R"({"schema": "midigenesis.r6.metric_card_results.v1", "entry": "E41", "metrics": []})"}, "missing entry_hash", "no entry hash");
    refused({resultFile(row, "ABC")}, "64 lowercase hex", "malformed entry hash");
    refused({"{not json"}, "not JSON", "not JSON");
    refused({resultFile(R"({"metric": ")" + id + R"(", "relations": {"transpose": "untested"}})")}, "is not holds or fails", "untested in a file");
    refused({resultFile(R"({"metric": ")" + id + R"(", "known_groups": {"verdict": "great"}})")}, "is not supported", "unknown verdict word");
    refused({resultFile(R"({"metric": "no.such_metric"})")}, "is not registered", "unregistered metric");
    refused({resultFile(row + "," + row)}, "more than once", "repeated metric");
    refused({resultFile(row), resultFile(row)}, "second source", "second source for one field");
    refused({resultFile(R"({"metric": ")" + id + R"(", "monotonicity": {"verdict": "supported", "interval": [0.9, 0.1]}})")}, "reversed", "reversed interval");
    refused({resultFile(R"({"metric": ")" + id + R"(", "monotonicity": {"verdict": "supported", "interval": ["a", 1]}})")}, "two numbers", "interval not numbers");
    refused({resultFile(R"({"metric": ")" + id + R"(", "redundancy": {"cluster": "c", "partners": [{"metric": ")" + id + R"(", "rho": 1}]}})")},
            "not another registered metric", "partner is the metric itself");
    refused({resultFile(R"({"metric": ")" + id + R"(", "redundancy": {"cluster": "c", "partners": [{"metric": ")" + other + R"(", "rho": 1.5}]}})")},
            "in [-1, 1]", "rho outside [-1, 1]");
    refused({resultFile(R"({"metric": ")" + id + R"(", "relations": {"rotate": "holds"}})")}, "unknown relation", "unknown relation");
    refused({R"({"schema": "other", "entry": "E", "entry_hash": ")" + kHash + R"(", "metrics": []})"}, "schema is not", "wrong schema");

    // US3-2 / FR-008: committed pages current (MG-807: rendered with the validity fold's card-results files).
    const fs::path dir = fs::path(argv[1]) / kMetricCardsPagesFolder;
    const CardResults folded = foldedResults(fs::path(argv[1]));
    int stale = 0;
    for (const auto& m : reg)
        if (readAll(dir / metricCardPageName(m.id)) != metricCardMarkdown(m, folded)) {
            if (stale++ < 3) std::printf("  stale page: %s\n", metricCardPageName(m.id).c_str());
        }
    check(stale == 0 && readAll(dir / "index.md") == metricCardsIndexMarkdown(folded),
          std::string(kMetricCardsPagesFolder) + " is current (regenerate: mg_core_tests r6_metric_cards_check --write <repo root>)");
    std::size_t files = 0;
    for (const auto& e : fs::directory_iterator(dir)) files += e.path().extension() == ".md";
    check(files == reg.size() + 1 && pathExists(dir / "index.md"), "one page per metric plus index.md and nothing else");

    if (failures) {
        std::printf("r6_metric_cards_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_metric_cards_check: OK (%zu cards, all untested without results, 0 quality readings)\n", cards);
    return 0;
}
