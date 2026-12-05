// prompt-kit-ab (CTest docs.prompt_kit_ab_mg625, docs.prompt_kit_ab_negative): the MG-625 6-brief plan-quality A/B
// protocol is defined before any benefit is claimed. Port of scripts/prompt_kit_ab_check.py (MG-855, R6-279) with the
// same rules, lines and exit codes.
//   mg_repo_check prompt-kit-ab [--root DIR] [--self-test] [--plant DIR]
// Reads specs/625-mg-625-prompt-kit-in-the-product/contracts/ab-protocol.md: exactly 6 briefs B1..B6 (text, no imitation
// wording), the arms plan.system v1 and v2 for Claude and local Qwen, seeds 1-3, at least 8 metrics with definition and
// source, stop rules, the status "defined, not run", the no-claim statement, no benefit wording, no results section, and
// every pinned prompt hash equal to the pin in tests/core_standalone/prompt_kit_check.cpp.
// One "defect: ..." line per defect, then the summary; exit 0 OK, 1 defects or missing protocol.
// --self-test applies 12 mutations to an in-memory copy and requires each to be detected; --plant DIR writes one root per
// mutation (plus the unmutated root) for the parity run.
#include <functional>
#include <iostream>

#include "checks/ab_protocol_text.h"
#include "checks/gov_text.h"

namespace mg::repo_check {
namespace {

namespace ab = abtext;

constexpr const char* kProtocol = "specs/625-mg-625-prompt-kit-in-the-product/contracts/ab-protocol.md";
constexpr const char* kPins = "tests/core_standalone/prompt_kit_check.cpp";

const std::vector<ab::Alternative>& forbiddenClaims() {
    static const std::vector<ab::Alternative> a = {{"improves"},   {"improved"},          {"better plans"},
                                                   {"outperforms"}, {"benefit was shown"}, {"proved"}};
    return a;
}
const std::vector<std::string> kImitation = {"in the style of", "sounds like", "cover of"};

struct Stats {
    std::size_t briefs = 0, arms = 0, providers = 0, seeds = 0, metrics = 0, pins = 0;
};

std::vector<std::string> check(const std::string& text, const std::string& pinsSource, Stats& st) {
    std::vector<std::string> defects;
    if (!ab::lineStartsWith(text, "**Status**: defined, not run")) defects.push_back("status line 'defined, not run' missing");

    std::vector<std::vector<std::string>> briefs;
    static const std::regex briefId("B[1-6]");
    for (auto& r : ab::tableRows(ab::section(text, "Briefs")))
        if (!r.empty() && std::regex_match(r[0], briefId)) briefs.push_back(r);
    std::vector<std::string> ids;
    for (const auto& r : briefs) ids.push_back(r[0]);
    st.briefs = briefs.size();
    if (ids != std::vector<std::string>{"B1", "B2", "B3", "B4", "B5", "B6"})
        defects.push_back("briefs must be B1..B6 in order, found " + pyt::reprList(ids));
    for (const auto& r : briefs) {
        if (r.size() < 2 || py::cpLen(r[1]) < 10) defects.push_back("brief " + r[0] + " has no text");
        else if (ab::icaseContainsAny(r[1], kImitation)) defects.push_back("brief " + r[0] + " asks for imitation");
    }

    const std::string arms = ab::section(text, "Arms");
    for (const char* a : {"plan.system v1", "plan.system v2"})
        if (arms.find(a) != std::string::npos) ++st.arms;
    if (st.arms != 2) defects.push_back("arms must name plan.system v1 and plan.system v2");
    for (const char* p : {"Claude", "local Qwen"})
        if (arms.find(p) != std::string::npos) ++st.providers;
    if (st.providers != 2) defects.push_back("arms must cover Claude and local Qwen");

    const std::string seeds = ab::section(text, "Seeds");
    std::size_t hits = 0;
    for (const char* s : {"1", "2", "3"})
        if (ab::wordSearch(seeds, std::vector<ab::Alternative>{ab::Alternative{s}})) ++hits;
    st.seeds = py::lowerAscii(seeds).find("seed") != std::string::npos ? hits : 0;
    if (st.seeds != 3) defects.push_back("seeds 1, 2 and 3 must be fixed");

    std::vector<std::vector<std::string>> metrics;
    for (auto& r : ab::tableRows(ab::section(text, "Metrics")))
        if (!r.empty() && !r[0].empty()) metrics.push_back(r);
    st.metrics = metrics.size();
    if (metrics.size() < 8) defects.push_back("at least 8 metrics needed, found " + std::to_string(metrics.size()));
    for (const auto& r : metrics)
        if (r.size() < 3 || r[1].empty() || r[2].empty()) defects.push_back("metric " + r[0] + " needs a definition and a source");

    if (py::strip(ab::section(text, "Stop rules")).empty()) defects.push_back("stop rules missing");
    if (ab::section(text, "Claims").find("No benefit is claimed") == std::string::npos)
        defects.push_back("the no-claim statement is missing");
    if (const auto m = ab::wordSearch(text, forbiddenClaims()))
        defects.push_back("the protocol states a benefit: " + text.substr(m->pos, m->len));
    if (ab::lineStartsWith(text, "## Results")) defects.push_back("a protocol defined before the run has no results section");

    const auto pins = ab::pinnedHashes({pinsSource});
    std::vector<std::vector<std::string>> rows;
    for (auto& r : ab::tableRows(ab::section(text, "Pinned prompts")))
        if (r.size() >= 3) rows.push_back(r);
    st.pins = rows.size();
    const std::set<ab::PinKey> needed = {{"plan.system", 1}, {"plan.system", 2}, {"plan.repair", 1}, {"plan.repair", 2}};
    const auto seen = ab::checkPinRows(rows, pins, defects);
    std::set<ab::PinKey> missing;
    for (const auto& k : needed)
        if (!seen.count(k)) missing.insert(k);
    if (!missing.empty()) defects.push_back("pinned prompts missing: " + ab::reprPinKeys(missing));
    return defects;
}

using Mutation = std::pair<std::string, std::function<std::string(const std::string&)>>;

std::vector<Mutation> mutations() {
    using S = std::string;
    return {
        {"drop a brief", [](const S& t) { return ab::dropLines(t, std::regex(R"(\| B6 \|)")); }},
        {"artist imitation", [](const S& t) { return pyt::replaceFirst(t, "| B1 | ", "| B1 | in the style of a famous band, "); }},
        {"drop arm v1", [](const S& t) { return pyt::replaceAll(t, "plan.system v1", "plan.system vX"); }},
        {"drop Qwen", [](const S& t) { return pyt::replaceAll(t, "local Qwen", "local model"); }},
        {"drop seed 3", [](const S& t) { return ab::sectionReplace(t, "Seeds", "Seeds 1 and 2 for every compile.\n"); }},
        {"few metrics",
         [](const S& t) { return ab::sectionReplace(t, "Metrics", "| id | definition | source |\n|---|---|---|\n| m1 | x | y |\n"); }},
        {"no stop rules", [](const S& t) { return ab::sectionReplace(t, "Stop rules", "\n"); }},
        {"no no-claim", [](const S& t) { return pyt::replaceAll(t, "No benefit is claimed", "Benefit pending"); }},
        {"claims benefit", [](const S& t) { return t + "\nThe kit improves plan quality.\n"; }},
        {"results added", [](const S& t) { return t + "\n## Results\n\n| brief | v1 | v2 |\n"; }},
        {"status changed", [](const S& t) { return pyt::replaceAll(t, "defined, not run", "run"); }},
        {"hash drift",
         [](const S& t) {
             static const std::regex re(R"((\| `?plan\.system`? \| 2 \| `?)([0-9a-f]))");
             std::smatch m;
             if (!std::regex_search(t, m, re)) return t;
             const std::string repl = m[1].str() + (m[2].str() != "0" ? "0" : "1");
             return t.substr(0, static_cast<std::size_t>(m.position(0))) + repl +
                    t.substr(static_cast<std::size_t>(m.position(0) + m.length(0)));
         }},
    };
}

std::string slug(const std::string& name) {
    std::string out;
    for (char c : name) out += (c == ' ' ? '_' : c);
    return out;
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) {
        std::vector<gov::Plant> plants;
        const auto base = py::readText(ctx.root / pathFromUtf8(kProtocol)).value_or(std::string());
        const auto addPlant = [&](const std::string& name, const std::string& protocol) {
            plants.push_back({name, [protocol](const fs::path& d, const fs::path& repo) {
                                  gov::writeFile(d, kProtocol, protocol);
                                  gov::copyFile(repo / pathFromUtf8(kPins), d / pathFromUtf8(kPins));
                              }});
        };
        addPlant("unmutated", base);
        for (const auto& [name, mutate] : mutations()) addPlant(slug(name), mutate(base));
        plants.push_back({"missing_protocol", [](const fs::path& d, const fs::path& repo) {
                              gov::copyFile(repo / pathFromUtf8(kPins), d / pathFromUtf8(kPins));
                          }});
        return gov::writePlants(plants, *dir, ctx.root, "prompt-kit-ab");
    }
    const fs::path pp = ctx.root / pathFromUtf8(kProtocol);
    std::error_code ec;
    if (!fs::exists(pp, ec)) {
        std::cout << "prompt kit A/B MG-625: protocol missing (" << kProtocol << ")\n";
        return kExitDefects;
    }
    const std::string text = py::readText(pp).value_or(std::string());
    const std::string pins = py::readText(ctx.root / pathFromUtf8(kPins)).value_or(std::string());
    Stats s;
    const auto defects = check(text, pins, s);
    for (const auto& d : defects) std::cout << "defect: " << d << "\n";
    std::cout << "prompt kit A/B MG-625: " << s.briefs << " briefs, " << s.arms << " arms, " << s.providers << " providers, "
              << s.seeds << " seeds, " << s.metrics << " metrics, " << s.pins << " pinned prompts, " << defects.size()
              << " defects\n";
    return defects.empty() ? kExitOk : kExitDefects;
}

void selfTest(Cases& c, const Context& ctx) {
    const fs::path pp = ctx.root / pathFromUtf8(kProtocol);
    std::error_code ec;
    if (!fs::exists(pp, ec)) {
        std::cout << "prompt kit A/B MG-625: protocol missing (" << kProtocol << ")\n";
        c.expect("protocol present", false);
        return;
    }
    const std::string text = py::readText(pp).value_or(std::string());
    const std::string pins = py::readText(ctx.root / pathFromUtf8(kPins)).value_or(std::string());
    Stats st;
    const auto base = check(text, pins, st);
    if (!base.empty()) {
        std::cout << "self-test: the real protocol has defects: " << pyt::join(base, "; ") << "\n";
        c.expect("real protocol clean", false);
        return;
    }
    const auto ms = mutations();
    std::size_t detected = 0;
    for (const auto& [name, mutate] : ms) {
        const std::string mutated = mutate(text);
        Stats s2;
        const bool ok = mutated != text && !check(mutated, pins, s2).empty();
        if (ok) ++detected;
        else std::cout << "self-test: mutation not detected: " << name << "\n";
        c.expect(name, ok, "mutation not detected");
    }
    std::cout << "self-test: " << detected << "/" << ms.size() << " mutations detected\n";
}

}  // namespace

MG_REPO_CHECK(prompt_kit_ab, "prompt-kit-ab", "MG-625 prompt kit plan-quality A/B protocol defined before any claim", run,
              selfTest);

}  // namespace mg::repo_check
