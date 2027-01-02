// MG-4674 (specs/4674-mg-4674-cli-json-limits-and-lint): where a campaign stops. Usage: campaign_stop_check <temporary folder>
// Asked to stop after a chosen song, in the first set and in a generation; a late stop; a stop between jobs and the resume.
// `campaign_stop_check --child` is the program that cli.campaign_stop sends two signals to.
#include "mg_test_main.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string>
#include <thread>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/stop_request.h"
#include "midigenesis/evolution/campaign.h"
#include "midigenesis/evolution/evolution.h"

using namespace mg;
using namespace mg::evo;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

// Songs that were judged until the stop took effect, and the report.
struct Stopped { int judged = 0; EvolutionReport report; };
Stopped stopAfter(int songs, int population, int generations) {
    std::atomic<bool> stop{false};
    Stopped out;
    gen::ComposeRequest req;
    req.preset = "synthwave";
    req.form = "intro:4,outro:4";
    EvolutionConfig cfg;
    cfg.population = population;
    cfg.generations = generations;
    cfg.selection = SelectionConfig{2, 1, 0.3};
    cfg.stagnationLimit = 100;
    out.report = evolve(req, cfg, [&](const Composition&) {
        if (++out.judged == songs) stop = true;
        return static_cast<double>(out.judged);
    }, &stop);
    return out;
}

CampaignConfig threeJobs() {
    CampaignConfig cfg;
    cfg.name = "stop check";
    cfg.evolution.population = 4;
    cfg.evolution.generations = 0;
    cfg.evolution.selection = SelectionConfig{2, 1, 0.3};
    for (int i = 0; i < 3; ++i) {
        CampaignJob j;
        j.id = "job" + std::to_string(i + 1);
        j.request.preset = "synthwave";
        j.request.form = "intro:4,outro:4";
        j.evolutionSeed = 11 + static_cast<std::uint64_t>(i);
        cfg.jobs.push_back(j);
    }
    return cfg;
}

int child() {
    const std::atomic<bool>& stop = platform::stopOnCtrlC();
    std::printf("ready\n");
    std::fflush(stdout);
    for (int i = 0; i < 1200 && !stop; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(50));
    std::printf(stop ? "asked\n" : "never asked\n");
    std::fflush(stdout);
    std::this_thread::sleep_for(std::chrono::seconds(60));
    return 0;  // only when the second signal didn't end the program
}
}  // namespace

MG_TEST_MAIN_ARGS(campaign_stop_check, int argc, char** argv) {
    if (argc < 2) return 2;
    if (std::string(argv[1]) == "--child") return child();
    const std::string folder = argv[1];
    // A folder of an earlier run would be resumed: each run starts without one.
    std::error_code gone;
    std::filesystem::remove_all(mg::pathFromUtf8(folder), gone);

    for (int generations : {0, 2}) {  // US1-3
        const auto s = stopAfter(1, 8, generations);
        check(s.judged == 1 && s.report.stopReason == "cancelled",
              "stopped after 1 of 8 songs, " + std::to_string(generations) + " generations: '" + s.report.stopReason + "' after " + std::to_string(s.judged));
    }
    const auto whole = stopAfter(8, 8, 0);
    check(whole.judged == 8 && whole.report.stopReason == "generations", "the stop after the last song leaves the finished job: " + whole.report.stopReason);
    const auto inside = stopAfter(9, 8, 3);  // the first song of the first generation
    check(inside.judged == 9 && inside.report.stopReason == "cancelled" && inside.report.generationsRun == 0,
          "stopped inside a generation: '" + inside.report.stopReason + "' after " + std::to_string(inside.judged));

    std::atomic<bool> stop{false};
    CampaignOptions opt;
    opt.cancel = &stop;
    opt.onJobDone = [&](const JobResult&, int done, int total) { if (done == total) stop = true; };
    const auto late = runCampaign(threeJobs(), folder + "/late", opt);  // US1-4
    check(late && late->status == "complete" && late->stopReason == "complete" && late->jobsCompleted == 3, "a stop after the last job: complete");

    stop = false;
    opt.onJobDone = [&](const JobResult&, int done, int) { if (done == 1) stop = true; };
    const auto first = runCampaign(threeJobs(), folder + "/stopped", opt);
    check(first && first->stopReason == "cancelled" && first->jobsCompleted == 1, "a stop after the first job keeps one job: " + (first ? first->stopReason + ", " + std::to_string(first->jobsCompleted) + " jobs" : first.error().code + " " + first.error().message));
    const auto rest = resumeCampaign(folder + "/stopped", {});
    check(rest && rest->status == "complete" && late && rest->jobs.size() == 3 && late->jobs.size() == 3, "resumed to the end");
    if (rest && late && rest->jobs.size() == late->jobs.size())
        for (std::size_t i = 0; i < rest->jobs.size(); ++i)
            check(rest->jobs[i].bestMidiSha256 == late->jobs[i].bestMidiSha256, "the same song: " + rest->jobs[i].id);

    if (failures) return 1;
    std::printf("campaign_stop_check: OK\n");
    return 0;
}
