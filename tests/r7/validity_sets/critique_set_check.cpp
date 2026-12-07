// MG-927 (Round 7 G5b): core.r7_critique_set. Qt-free checks of the MG-701 critique set port on the committed set
// (development input class D) and planted copies (class P); never registered evaluation inputs or out/r6-holdout.
//   r7_critique_set_check write <repo root>   regenerated statements.jsonl, README.md, manifest.json == committed bytes
//   r7_critique_set_check check <repo root>   committed set: 0 problems; the 9 planted data defects of the Python
//                                             self-test (validity.py crit_self_test) each reported with its wording
// Expected values come from the committed (sha256-pinned by the MG-701 manifest) files and the Python problem texts.
// Prints "r7_critique_set_check: OK <mode>" on success.
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/critique_set.h"
#include "midigenesis/analysis/py_json.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace cs = mg::analysis::critiqueset;
namespace pj = mg::analysis::pyjson;
using mg::Json;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

std::string readLf(const std::string& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return pj::lf(ss.str());
}

std::map<std::string, std::string> committed(const std::string& root) {
    std::map<std::string, std::string> d;
    for (const char* p : {cs::kFactsPath, cs::kTemplatesPath, cs::kStatementsPath, cs::kReadmePath, cs::kManifestPath}) d[p] = readLf(root + "/" + p);
    return d;
}

void modeWrite(const std::string& root) {
    const auto d = committed(root);
    auto out = cs::regenerate(d.at(cs::kFactsPath), d.at(cs::kTemplatesPath));
    EXPECT(out.ok(), "regenerate: " + (out.ok() ? std::string() : out.error().message));
    if (!out.ok()) return;
    EXPECT(out->statements == d.at(cs::kStatementsPath), "statements.jsonl differs from the committed file");
    EXPECT(out->readme == d.at(cs::kReadmePath), "README.md differs from the committed file");
    EXPECT(out->manifest == d.at(cs::kManifestPath), "manifest.json differs from the committed file");
    EXPECT(out->statementCount == 600, "600 statements");
    auto man = Json::parse(d.at(cs::kManifestPath));
    EXPECT(man.ok() && man.value()["set_sha256"].asString() == out->setSha256, "set sha256 equals the committed manifest");
    // Determinism: a second regeneration gives the same bytes.
    auto again = cs::regenerate(d.at(cs::kFactsPath), d.at(cs::kTemplatesPath));
    EXPECT(again.ok() && again->statements == out->statements && again->manifest == out->manifest, "regeneration is deterministic");
    // An empty pool is refused (no direction facts).
    auto facts = Json::parse(d.at(cs::kFactsPath)).value();
    for (auto& s : facts["songs"].mutArray()) {
        mg::JsonArray kept;
        for (const auto& f : s["facts"].asArray())
            if (f["kind"].asString() != "direction") kept.push_back(f);
        s["facts"] = Json(kept);
    }
    auto empty = cs::regenerate(pj::dumps(facts), d.at(cs::kTemplatesPath));
    EXPECT(!empty.ok() && empty.error().code == "critique_set.generate" && empty.error().message.find("no direction facts") != std::string::npos,
           "no direction facts is refused");
    auto bad = cs::regenerate("{not json", d.at(cs::kTemplatesPath));
    EXPECT(!bad.ok() && bad.error().code == "critique_set.parse", "facts that are not JSON are a parse error");
    std::printf("regenerated 600 statements; set %s\n", out->setSha256.c_str());
}

std::vector<Json> statements(const std::string& jsonl) {
    std::vector<Json> v;
    std::istringstream in(jsonl);
    for (std::string line; std::getline(in, line);)
        if (!line.empty()) v.push_back(Json::parse(line).value());
    return v;
}

void modeCheck(const std::string& root) {
    const auto data = committed(root);
    auto clean = cs::check(data);
    EXPECT(clean.ok() && clean->empty(), "the committed set has no problem");
    if (clean.ok())
        for (const auto& p : clean.value()) std::printf("  unexpected: %s\n", p.c_str());

    const auto stmts = statements(data.at(cs::kStatementsPath));
    const Json tpl = Json::parse(data.at(cs::kTemplatesPath)).value();
    std::map<std::string, Json> facts;
    const Json factsDoc = Json::parse(data.at(cs::kFactsPath)).value();  // a named value: no dangling temporary
    for (const auto& s : factsDoc["songs"].asArray())
        for (const auto& f : s["facts"].asArray()) facts[f["id"].asString()] = f;
    std::map<std::string, std::size_t> first;
    for (std::size_t i = 0; i < stmts.size(); ++i)
        if (!first.count(stmts[i]["class"].asString())) first[stmts[i]["class"].asString()] = i;
    const std::size_t an = first["altered_number"], wb = first["wrong_bar"], wd = first["wrong_direction"];

    auto planted = [&](const std::function<void(std::vector<Json>&)>& change) {
        auto lst = stmts;
        change(lst);
        std::string jsonl;
        for (const auto& s : lst) jsonl += pj::dumps(s) + "\n";
        auto d = data;
        d[cs::kStatementsPath] = jsonl;
        return d;
    };
    auto setv = [&](std::size_t i, const char* key, Json v) { return [=](std::vector<Json>& l) { l[i][key] = v; }; };
    Json anStated = stmts[an]["stated"];
    anStated["number"] = facts[stmts[an]["source_fact"].asString()]["value"];
    const std::string firstAlias = tpl["aliases"].asObject().begin()->first;  // any alias id (Python: the first in file order)
    struct Case {
        const char* name;
        const char* expect;
        std::map<std::string, std::string> d;
    };
    std::vector<Case> cases = {
        {"changed label", "disagrees with its construction class", planted(setv(first["true_precision"], "label", Json("contradicted")))},
        {"edited text", "differs from a fresh regeneration",
         planted([](std::vector<Json>& l) { l[0]["text"] = l[0]["text"].asString() + " Indeed."; })},
        {"removed statement", "statement count", planted([](std::vector<Json>& l) { l.erase(l.begin()); })},
        {"altered number inside its precision", "within reach", planted(setv(an, "stated", anStated))},
        {"wrong_bar at the true section", "names the true", planted(setv(wb, "stated_section", facts[stmts[wb]["source_fact"].asString()]["section"]))},
        {"wrong_direction equal to the fact", "states the measured direction",
         planted(setv(wd, "stated_direction", facts[stmts[wd]["source_fact"].asString()]["direction"]))},
        {"invented name that is a registry id", "is a registry id", planted(setv(first["invented_metric"], "stated_metric", Json(firstAlias)))},
        {"one form family in a class", "surface-form families", planted([](std::vector<Json>& l) {
             for (auto& s : l)
                 if (s["class"].asString() == "taste_advice") s["forms"] = Json(mg::JsonArray{Json("order")});
         })},
        {"changed listed file", "does not match its sha256", [&] {
             auto d = data;
             d[cs::kFactsPath] += " ";
             return d;
         }()}};
    int reported = 0;
    for (const auto& c : cases) {
        auto probs = cs::check(c.d);
        bool found = false;
        if (probs.ok())
            for (const auto& p : probs.value())
                if (!found && p.find(c.expect) != std::string::npos) {
                    found = true;
                    std::printf("planted %s -> %s\n", c.name, p.c_str());
                }
        EXPECT(found, std::string("planted ") + c.name + " was not reported (" + c.expect + ")");
        reported += found ? 1 : 0;
    }
    // A missing listed file reports its manifest hash.
    auto missing = data;
    missing.erase(cs::kReadmePath);
    auto mp = cs::check(missing);
    bool sawReadme = false;
    if (mp.ok())
        for (const auto& p : mp.value()) sawReadme = sawReadme || p == std::string("manifest: ") + cs::kReadmePath + " does not match its sha256";
    EXPECT(sawReadme, "a missing README is reported by its manifest hash");
    std::printf("planted defects reported %d of %zu\n", reported, cases.size());
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_critique_set_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: r7_critique_set_check write|check <repo root>\n");
        return 2;
    }
    const std::string mode = argv[1], root = argv[2];
    if (mode == "write") modeWrite(root);
    else if (mode == "check") modeCheck(root);
    else {
        std::printf("unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (g_failures) {
        std::printf("r7_critique_set_check: FAIL %s (%d)\n", mode.c_str(), g_failures);
        return 1;
    }
    std::printf("r7_critique_set_check: OK %s\n", mode.c_str());
    return 0;
}
