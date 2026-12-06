// MG-671 (R6-012) core.r6_campaign_guards: seeded plain (MG-129) and staged (MG-282) campaigns whose plan declares a
// recurrence ceiling between the lowest and highest exact recurrence of the job's seed population. Guarded: the
// selected result is at or below the ceiling, at least one evaluation is flagged and rejected, and the guard block
// names state, version, ceiling and its source; a second run gives the same result. Guard off: state off, nothing
// rejected (flagged entries are `recorded`). Ceiling 0 with the guard on: the plain job fails with campaign.job_failed
// ("no candidate passed the guards") and the staged job ends failed with guard_rejected. Usage:
// r6_campaign_guards_check <work dir>.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/evolution/campaign.h"
#include "midigenesis/evolution/campaign_guards.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/evolution/staged_campaign.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;
using namespace mg::evo;
namespace fs = std::filesystem;

gen::ComposeRequest request() {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:4,verse:4,outro:4";
    r.seed = 3;
    return r;
}

// Midpoint between the lowest and highest known exact recurrence of the seed population of evolution seed `seed`.
double midCeiling(std::uint64_t seed, int population) {
    BatchConfig bc;
    bc.count = population;
    bc.baseSeed = seed;
    auto batch = generateBatch(request(), bc, [](const Composition&) { return 0.0; });
    double lo = 2, hi = -1;
    for (const auto& cand : batch.candidates) {
        auto r = exactRecurrence(cand.comp);
        if (!r.known) continue;
        lo = std::min(lo, r.value);
        hi = std::max(hi, r.value);
    }
    std::printf("seed population exact recurrence: %.6f .. %.6f\n", lo, hi);
    return hi > lo ? (lo + hi) / 2 : -1;
}

Json readJson(const fs::path& p) {
    auto t = readText(pathToUtf8(p));
    if (!t) return Json();
    auto j = Json::parse(t.value());
    return j ? j.value() : Json();
}

CampaignConfig plainConfig(bool guard, double ceiling) {
    CampaignConfig cfg;
    cfg.name = "r6 guard";
    cfg.evolution.population = 6;
    cfg.evolution.generations = 3;
    cfg.evolution.selection = SelectionConfig{3, 1, 0.3};
    cfg.evolution.stagnationLimit = 3;
    cfg.guard = guard;
    cfg.recurrenceCeiling = ceiling;
    CampaignJob j;
    j.id = "job";
    j.request = request();
    j.evolutionSeed = 11;
    cfg.jobs.push_back(j);
    return cfg;
}

StagedCampaignConfig stagedConfig(bool guard, double jobCeiling) {
    StagedCampaignConfig cfg;
    cfg.name = "r6 staged guard";
    cfg.evolution.population = 6;
    cfg.evolution.generations = 3;
    cfg.evolution.selection = SelectionConfig{3, 1, 0.3};
    cfg.evolution.stagnationLimit = 3;
    cfg.finalists = 1;
    cfg.guard = guard;
    StagedJob j;
    j.id = "job";
    j.request = request();
    j.seed = 11;
    j.budget.refineProposals = 6;
    j.recurrenceCeiling = jobCeiling;  // job theme (no campaign ceiling): source "job"
    cfg.jobs.push_back(j);
    return cfg;
}

int checkBlock(const Json& g, const char* state, double ceiling, const char* source) {
    CHECK(g.isObject());
    CHECK(g["state"].asString() == state);
    CHECK(g["version"].asString() == kCampaignGuardsVersion);
    CHECK(g["melodyGuards"].asString() == "mg.melody_guards.v1");
    CHECK(g["ceiling"].isNumber() && std::fabs(g["ceiling"].asDouble() - ceiling) < 1e-9);
    CHECK(g["ceilingSource"].asString() == source);
    CHECK(g["flagged"].isArray() && g["flaggedTotal"].isNumber());
    CHECK(g["flagged"].asArray().size() <= kMaxFlaggedListed);
    return 0;
}

int plain(const fs::path& work, double ceiling) {
    // Guarded.
    auto on = runCampaign(plainConfig(true, ceiling), pathToUtf8(work / "plain-on"));
    CHECK(on.ok());
    CHECK(on.value().jobs.size() == 1 && on.value().jobs[0].guard == "on");
    const Json g = readJson(work / "plain-on" / "jobs" / "job" / "result.json")["guard"];
    if (int rc = checkBlock(g, "on", ceiling, "campaign")) return rc;
    std::printf("plain on: flaggedTotal=%lld selected=%.6f\n", static_cast<long long>(g["flaggedTotal"].asInt()),
                g["selected"]["exactRecurrence"].asDouble());
    CHECK(g["flaggedTotal"].asInt() >= 1);
    CHECK(on.value().jobs[0].flagged == static_cast<int>(g["flaggedTotal"].asInt()));
    CHECK(!g["selected"]["overCeiling"].asBool(true));
    CHECK(!g["selected"]["recurrenceKnown"].asBool() || g["selected"]["exactRecurrence"].asDouble() <= ceiling);
    for (const auto& f : g["flagged"].asArray()) {
        CHECK(f["action"].asString() == "rejected");
        CHECK(f["codes"].isArray() && !f["codes"].asArray().empty());
    }
    // Deterministic.
    auto again = runCampaign(plainConfig(true, ceiling), pathToUtf8(work / "plain-on-2"));
    CHECK(again.ok() && again.value().jobs[0].bestMidiSha256 == on.value().jobs[0].bestMidiSha256);

    // Unguarded arm: nothing rejected, the guard state is reported.
    auto off = runCampaign(plainConfig(false, ceiling), pathToUtf8(work / "plain-off"));
    CHECK(off.ok() && off.value().jobs[0].guard == "off");
    const Json go = readJson(work / "plain-off" / "jobs" / "job" / "result.json")["guard"];
    if (int rc = checkBlock(go, "off", ceiling, "campaign")) return rc;
    for (const auto& f : go["flagged"].asArray()) CHECK(f["action"].asString() == "recorded");
    std::printf("plain off: flaggedTotal=%lld selected=%.6f\n", static_cast<long long>(go["flaggedTotal"].asInt()),
                go["selected"]["exactRecurrence"].asDouble());

    // Every candidate over a ceiling of 0: no fallback selection.
    auto none = runCampaign(plainConfig(true, 0.0), pathToUtf8(work / "plain-zero"));
    CHECK(!none.ok() && none.error().code == "campaign.job_failed");
    CHECK(none.error().message.find("no candidate passed the guards") != std::string::npos);
    return 0;
}

int staged(const fs::path& work, double ceiling) {
    auto on = runStagedCampaign(stagedConfig(true, ceiling), pathToUtf8(work / "staged-on"));
    CHECK(on.ok() && on.value().jobs.size() == 1);
    CHECK(on.value().jobs[0].status == "complete");
    const fs::path jd = work / "staged-on" / "jobs" / "job";
    const Json ge = readJson(jd / "evolve.json")["guard"];
    if (int rc = checkBlock(ge, "on", ceiling, "job")) return rc;
    CHECK(ge["flaggedTotal"].asInt() >= 1);
    if (int rc = checkBlock(readJson(jd / "refine.json")["guard"], "on", ceiling, "job")) return rc;
    const Json gr = readJson(jd / "result.json")["guard"];
    if (int rc = checkBlock(gr, "on", ceiling, "job")) return rc;
    CHECK(!gr["selected"]["overCeiling"].asBool(true));
    std::printf("staged on: evolve flaggedTotal=%lld final=%.6f\n", static_cast<long long>(ge["flaggedTotal"].asInt()),
                gr["selected"]["exactRecurrence"].asDouble());

    auto off = runStagedCampaign(stagedConfig(false, ceiling), pathToUtf8(work / "staged-off"));
    CHECK(off.ok() && off.value().jobs[0].status == "complete");
    const Json goff = readJson(work / "staged-off" / "jobs" / "job" / "evolve.json")["guard"];
    if (int rc = checkBlock(goff, "off", ceiling, "job")) return rc;
    for (const auto& f : goff["flagged"].asArray()) CHECK(f["action"].asString() == "recorded");

    auto zero = runStagedCampaign(stagedConfig(true, 0.0), pathToUtf8(work / "staged-zero"));
    CHECK(zero.ok() && zero.value().jobs.size() == 1);
    CHECK(zero.value().jobs[0].status == "failed" && zero.value().jobs[0].failure == "guard_rejected");
    CHECK(zero.value().finalists.finalists.empty());
    const Json gz = readJson(work / "staged-zero" / "jobs" / "job" / "result.json")["guard"];
    CHECK(gz.isObject() && gz["selected"]["overCeiling"].asBool());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_campaign_guards_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_campaign_guards_check <work dir>\n");
        return 2;
    }
    const fs::path work(argv[1]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    const double ceiling = midCeiling(11, 6);
    CHECK(ceiling > 0);
    if (int rc = plain(work, ceiling)) return rc;
    if (int rc = staged(work, ceiling)) return rc;
    std::printf("r6_campaign_guards_check: OK\n");
    return 0;
}
