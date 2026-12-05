// songwriter-guide-ab (CTest docs.songwriter_guide_ab_mg628, docs.songwriter_guide_ab_negative): the MG-628
// plan-quality A/B of the songwriter guide prompt is defined before any benefit is claimed. Port of
// scripts/songwriter_guide_ab_check.py (MG-855, R6-279) with the same rules, lines and exit codes.
//   mg_repo_check songwriter-guide-ab [--root DIR] [--self-test] [--plant DIR]
// Reads specs/628-mg-628-songwriter-guide-in-role-prompts/contracts/ab-protocol.md: the status "defined, not run";
// exactly 6 briefs B1..B6 (text, no imitation wording); the arms plan.system v2 (control) and v3 (guide) for Claude and
// local Qwen; seeds 1-3; at least 12 metrics with definition and source including the guide guards; stop rules; the
// no-claim statement; no results section and no benefit wording; an "Owner-capped real runs" section whose every row
// names a provider, a request count, a cap need and the status "not approved" (at least one Claude row needing a cap);
// and every pinned prompt hash equal to the pin in tests/core_standalone/prompt_kit_check.cpp or
// tests/core_standalone/songwriter_guide_check.cpp. One "defect: ..." line per defect, then the summary; exit 0 OK,
// 1 defects. --self-test applies 16 mutations to an in-memory copy; --plant DIR writes one root per mutation.
#include <functional>
#include <iostream>

#include "checks/ab_protocol_text.h"
#include "checks/gov_text.h"

namespace mg::repo_check {
namespace {

namespace ab = abtext;

constexpr const char* kProtocol = "specs/628-mg-628-songwriter-guide-in-role-prompts/contracts/ab-protocol.md";
const char* const kPinFiles[] = {"tests/core_standalone/prompt_kit_check.cpp",
                                 "tests/core_standalone/songwriter_guide_check.cpp"};

const std::vector<ab::Alternative>& forbiddenClaims() {
    static const std::vector<ab::Alternative> a = {{"improves"},   {"improved"},          {"better plans"},
                                                   {"outperforms"}, {"benefit was shown"}, {"proved"}};
    return a;
}
const std::vector<std::string> kImitation = {"in the style of", "sounds like", "cover of"};
const std::set<std::string> kGuideMetrics = {"theme_loop_match", "avoided_engines",          "bass_floor",
                                             "step_share",       "strong_beat_chord_tones", "chorus_peak"};
const std::set<ab::PinKey> kNeededPins = {{"plan.system", 2},           {"plan.system", 3},
                                          {"plan.repair", 2},           {"songwriter.guide", 1},
                                          {"mgl.reference.songwriting", 1}, {"composed.plan.system", 2},
                                          {"composed.plan.system", 3}};

struct Stats {
    std::size_t briefs = 0, arms = 0, providers = 0, seeds = 0, metrics = 0, pins = 0, capped = 0;
};

std::vector<std::string> check(const std::string& text, const std::vector<std::string>& pinSources, Stats& st) {
    std::vector<std::string> defects;
    if (!ab::lineStartsWith(text, "**Status**: defined, not run")) defects.push_back("status line 'defined, not run' missing");

    std::vector<std::vector<std::string>> briefs;
    static const std::regex briefId("B[1-6]");
    for (auto& r : ab::tableRows(ab::section(text, "Briefs")))
        if (!r.empty() && std::regex_match(r[0], briefId)) briefs.push_back(r);
    st.briefs = briefs.size();
    std::vector<std::string> ids;
    for (const auto& r : briefs) ids.push_back(r[0]);
    if (ids != std::vector<std::string>{"B1", "B2", "B3", "B4", "B5", "B6"})
        defects.push_back("briefs must be B1..B6 in order, found " + pyt::reprList(ids));
    for (const auto& r : briefs) {
        if (r.size() < 2 || py::cpLen(r[1]) < 10) defects.push_back("brief " + r[0] + " has no text");
        else if (ab::icaseContainsAny(r[1], kImitation)) defects.push_back("brief " + r[0] + " asks for imitation");
    }

    const std::string arms = ab::section(text, "Arms");
    for (const char* a : {"plan.system v2", "plan.system v3"})
        if (arms.find(a) != std::string::npos) ++st.arms;
    if (st.arms != 2) defects.push_back("arms must name plan.system v2 (control) and plan.system v3 (guide)");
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
    if (metrics.size() < 12) defects.push_back("at least 12 metrics needed, found " + std::to_string(metrics.size()));
    for (const auto& r : metrics)
        if (r.size() < 3 || r[1].empty() || r[2].empty()) defects.push_back("metric " + r[0] + " needs a definition and a source");
    std::set<std::string> names;
    for (const auto& r : metrics) names.insert(r[0]);
    std::vector<std::string> missingGuards;
    for (const auto& g : kGuideMetrics)
        if (!names.count(g)) missingGuards.push_back(g);
    if (!missingGuards.empty()) defects.push_back("guide guard metrics missing: " + pyt::reprList(missingGuards));

    if (py::strip(ab::section(text, "Stop rules")).empty()) defects.push_back("stop rules missing");
    if (ab::section(text, "Claims").find("No benefit is claimed") == std::string::npos)
        defects.push_back("the no-claim statement is missing");
    if (const auto m = ab::wordSearch(text, forbiddenClaims()))
        defects.push_back("the protocol states a benefit: " + text.substr(m->pos, m->len));
    if (ab::lineStartsWith(text, "## Results")) defects.push_back("a protocol defined before the run has no results section");

    std::vector<std::vector<std::string>> capped;
    static const std::regex runId(R"(R\d+)");
    for (auto& r : ab::tableRows(ab::section(text, "Owner-capped real runs")))
        if (!r.empty() && std::regex_match(r[0], runId)) capped.push_back(r);
    st.capped = capped.size();
    if (capped.empty()) defects.push_back("owner-capped real runs must be listed in their own section");
    bool claudeCapped = false;
    for (const auto& r : capped) {
        if (r.size() < 7) {
            defects.push_back("capped run " + r[0] + " needs provider, requests, token bounds, cap and status");
            continue;
        }
        if (py::lowerAscii(r[6]) != "not approved")
            defects.push_back("capped run " + r[0] + " must stay 'not approved' until the owner approves a cap");
        if (r[1] == "Claude" && pyt::startsWith(py::lowerAscii(r[5]), "yes")) claudeCapped = true;
    }
    if (!capped.empty() && !claudeCapped) defects.push_back("the Claude arm must be listed as needing an owner cap");

    const auto pins = ab::pinnedHashes(pinSources);
    std::vector<std::vector<std::string>> rows;
    for (auto& r : ab::tableRows(ab::section(text, "Pinned prompts")))
        if (r.size() >= 3) rows.push_back(r);
    st.pins = rows.size();
    const auto seen = ab::checkPinRows(rows, pins, defects);
    std::set<ab::PinKey> missing;
    for (const auto& k : kNeededPins)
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
        {"drop arm B", [](const S& t) { return pyt::replaceAll(t, "plan.system v3", "plan.system v9"); }},
        {"drop Qwen", [](const S& t) { return pyt::replaceAll(t, "local Qwen", "a local model"); }},
        {"drop seed 3", [](const S& t) { return pyt::replaceAll(t, "Seeds 1, 2 and 3", "Seeds 1 and 2"); }},
        {"drop a guide metric", [](const S& t) { return ab::dropLines(t, std::regex(R"(\| theme_loop_match \|)")); }},
        {"status run", [](const S& t) { return pyt::replaceAll(t, "**Status**: defined, not run", "**Status**: run"); }},
        {"benefit claim", [](const S& t) { return pyt::replaceFirst(t, "## Analysis", "## Analysis\n\nThe guide improves plans."); }},
        {"results section", [](const S& t) { return t + "\n## Results\n\n| B1 | 1 |\n"; }},
        {"no-claim removed", [](const S& t) { return pyt::replaceAll(t, "No benefit is claimed", "Benefit is expected"); }},
        {"capped section removed", [](const S& t) { return pyt::replaceAll(t, "## Owner-capped real runs", "## Later runs"); }},
        {"capped run approved", [](const S& t) { return pyt::replaceFirst(t, "| not approved |", "| approved |"); }},
        {"Claude cap need removed",
         [](const S& t) {
             static const std::regex re(R"((\| R\d+ \| Claude \|(?:[^|]*\|){3}) yes[^|]*\|)");
             return std::regex_replace(t, re, "$1 no |");
         }},
        {"pin changed",
         [](const S& t) {
             static const std::regex re("`[0-9a-f]{64}`");
             return ab::regexReplaceFirst(t, re, "`" + std::string(64, '0') + "`");
         }},
        {"pin row removed", [](const S& t) { return ab::dropLines(t, std::regex(R"(\| songwriter.guide \| 1 \|)")); }},
        {"stop rules removed", [](const S& t) { return ab::emptyStopRules(t); }},
    };
}

std::string slug(const std::string& name) {
    std::string out;
    for (char c : name) out += (c == ' ' ? '_' : c);
    return out;
}

std::vector<std::string> pinSources(const fs::path& root) {
    std::vector<std::string> out;
    for (const char* f : kPinFiles) out.push_back(py::readText(root / pathFromUtf8(f)).value_or(std::string()));
    return out;
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) {
        std::vector<gov::Plant> plants;
        const auto base = py::readText(ctx.root / pathFromUtf8(kProtocol)).value_or(std::string());
        const auto addPlant = [&](const std::string& name, const std::string& protocol) {
            plants.push_back({name, [protocol](const fs::path& d, const fs::path& repo) {
                                  gov::writeFile(d, kProtocol, protocol);
                                  for (const char* f : kPinFiles) gov::copyFile(repo / pathFromUtf8(f), d / pathFromUtf8(f));
                              }});
        };
        addPlant("unmutated", base);
        for (const auto& [name, mutate] : mutations()) addPlant(slug(name), mutate(base));
        return gov::writePlants(plants, *dir, ctx.root, "songwriter-guide-ab");
    }
    const auto text = py::readText(ctx.root / pathFromUtf8(kProtocol));
    if (!text) {
        // the Python script raised FileNotFoundError here (traceback); the port reports the missing input instead
        std::cout << "songwriter guide A/B MG-628: protocol missing (" << kProtocol << ")\n";
        return kExitDefects;
    }
    Stats s;
    const auto defects = check(*text, pinSources(ctx.root), s);
    for (const auto& d : defects) std::cout << "defect: " << d << "\n";
    std::cout << "songwriter guide A/B MG-628: " << s.briefs << " briefs, " << s.arms << " arms, " << s.providers
              << " providers, " << s.seeds << " seeds, " << s.metrics << " metrics, " << s.pins << " pinned prompts, "
              << s.capped << " capped runs, " << defects.size() << " defects\n";
    return defects.empty() ? kExitOk : kExitDefects;
}

void selfTest(Cases& c, const Context& ctx) {
    const auto text = py::readText(ctx.root / pathFromUtf8(kProtocol));
    if (!text) {
        std::cout << "songwriter guide A/B MG-628: protocol missing (" << kProtocol << ")\n";
        c.expect("protocol present", false);
        return;
    }
    const auto pins = pinSources(ctx.root);
    Stats st;
    const auto base = check(*text, pins, st);
    if (!base.empty()) {
        std::cout << "self-test: the protocol itself has defects: " << pyt::join(base, "; ") << "\n";
        c.expect("protocol clean", false);
        return;
    }
    const auto ms = mutations();
    std::size_t detected = 0;
    for (const auto& [name, mutate] : ms) {
        const std::string mutated = mutate(*text);
        Stats s2;
        const bool ok = mutated != *text && !check(mutated, pins, s2).empty();
        if (ok) ++detected;
        else std::cout << "self-test: mutation not detected: " << name << "\n";
        c.expect(name, ok, "mutation not detected");
    }
    std::cout << "self-test: " << detected << "/" << ms.size() << " mutations detected\n";
}

}  // namespace

MG_REPO_CHECK(songwriter_guide_ab, "songwriter-guide-ab",
              "MG-628 songwriter guide plan-quality A/B protocol defined before any claim", run, selfTest);

}  // namespace mg::repo_check
