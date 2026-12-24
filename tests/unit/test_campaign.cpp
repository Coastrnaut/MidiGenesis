// MG-129 overnight composition campaign: checkpointed, resumable, measured (written before implementation).
#include "mg_test_main.h"
#include <QtTest>

#include <filesystem>
#include <fstream>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/campaign.h"

using namespace mg;
using namespace mg::evo;

namespace {
std::string artifactDir(const std::string& name) {
    auto p = std::filesystem::path(MG_ARTIFACT_DIR) / "campaign" / name;
    std::error_code ec;
    std::filesystem::remove_all(p, ec);
    std::filesystem::create_directories(p, ec);
    return pathToUtf8(p);
}

// 4 jobs: two presets x two seeds, tiny forms and evolution so the whole campaign runs in seconds.
CampaignConfig smallCampaign() {
    CampaignConfig cfg;
    cfg.name = "unit small";
    cfg.evolution.population = 4;
    cfg.evolution.generations = 2;
    cfg.evolution.selection = SelectionConfig{2, 1, 0.3};
    cfg.evolution.stagnationLimit = 2;
    const char* presets[] = {"synthwave", "techno"};
    int n = 0;
    for (const char* p : presets) {
        for (std::uint64_t seed : {1u, 2u}) {
            CampaignJob j;
            j.id = std::string(p) + "-s" + std::to_string(seed);
            j.request.preset = p;
            j.request.form = "intro:4,verse:4,outro:4";
            j.request.seed = seed;
            j.evolutionSeed = 100 + static_cast<std::uint64_t>(n++);
            cfg.jobs.push_back(j);
        }
    }
    return cfg;
}

std::map<std::string, std::string> bestHashes(const CampaignReport& r) {
    std::map<std::string, std::string> m;
    for (const auto& j : r.jobs) m[j.id] = j.bestMidiSha256;
    return m;
}

Json readJson(const std::string& path) {
    auto t = readText(path);
    if (!t) return Json();
    auto j = Json::parse(t.value());
    return j ? j.value() : Json();
}
}  // namespace

class TestCampaign : public QObject {
    Q_OBJECT
private slots:
    void configRoundTripAndValidation() {
        auto cfg = smallCampaign();
        auto back = campaignFromJson(campaignToJson(cfg));
        QVERIFY2(back.ok(), back.ok() ? "" : back.error().message.c_str());
        QCOMPARE(campaignConfigSha256(back.value()), campaignConfigSha256(cfg));
        QCOMPARE(back.value().jobs.size(), std::size_t(4));
        auto dup = cfg; dup.jobs[1].id = dup.jobs[0].id;
        QCOMPARE(validateCampaign(dup).error().code, std::string("campaign.duplicate_job"));
        auto unsafe = cfg; unsafe.jobs[0].id = "../escape";
        QCOMPARE(validateCampaign(unsafe).error().code, std::string("campaign.bad_job_id"));
        auto badPreset = cfg; badPreset.jobs[0].request.preset = "nope";
        QVERIFY(!validateCampaign(badPreset).ok());
        auto empty = cfg; empty.jobs.clear();
        QCOMPARE(validateCampaign(empty).error().code, std::string("campaign.no_jobs"));
        QVERIFY(!campaignFromJson(Json::parse(R"({"schema":"other"})").value()).ok());
    }

    void fullRunWritesPerJobResultsAndCheckpoint() {
        auto dir = artifactDir("full");
        // Windows counts CPU time in steps of about 15.6 ms: enough generations that the run takes many of them.
        CampaignConfig cfg = smallCampaign();
        cfg.evolution.generations = 60;
        cfg.evolution.stagnationLimit = 60;
        auto rep = runCampaign(cfg, dir);
        QVERIFY2(rep.ok(), rep.ok() ? "" : rep.error().message.c_str());
        QCOMPARE(rep.value().status, std::string("complete"));
        QCOMPARE(rep.value().jobsCompleted, 4);
        QCOMPARE(rep.value().jobsTotal, 4);
        QCOMPARE(rep.value().jobsRunThisSession, 4);
        QVERIFY(!rep.value().resumed);
        for (const auto& j : rep.value().jobs) {
            auto jobDir = std::filesystem::path(pathFromUtf8(dir)) / "jobs" / j.id;
            QVERIFY2(std::filesystem::exists(jobDir / "best.mid"), j.id.c_str());
            QVERIFY(std::filesystem::exists(jobDir / "result.json"));
            auto bytes = readText(pathToUtf8(jobDir / "best.mid"));
            QVERIFY(bytes.ok());
            QCOMPARE(sha256Hex(bytes.value()), j.bestMidiSha256);  // recorded hash matches the exported file
            QVERIFY(j.bestScore > 0.0 && j.bestScore <= 1.0);
            QVERIFY(j.generationsRun >= 1);
        }
        auto cp = loadCheckpoint(dir);
        QVERIFY(cp.ok());
        QCOMPARE(cp.value().completed.size(), std::size_t(4));
        QCOMPARE(cp.value().configSha256, campaignConfigSha256(cfg));
        auto cpj = readJson(pathToUtf8(std::filesystem::path(pathFromUtf8(dir)) / "checkpoint.json"));
        QCOMPARE(cpj["schema"].asString(), std::string("midigenesis.campaign-checkpoint"));
        QCOMPARE(cpj["version"].asInt(), std::int64_t(1));
        // No temp files left behind by the atomic writes.
        for (const auto& e : std::filesystem::recursive_directory_iterator(pathFromUtf8(dir)))
            QVERIFY2(e.path().extension() != ".tmp", pathToUtf8(e.path()).c_str());
        // Report: measured wall and process CPU time.
        auto rj = readJson(pathToUtf8(std::filesystem::path(pathFromUtf8(dir)) / "campaign_report.json"));
        QCOMPARE(rj["schema"].asString(), std::string("midigenesis.campaign-report"));
        QVERIFY(rj["session"]["wallSeconds"].asDouble() > 0.0);
        QVERIFY(rj["session"].contains("cpuUserSeconds"));
        QVERIFY(rj["session"].contains("cpuKernelSeconds"));
        QVERIFY(rj["session"]["cpuUserSeconds"].asDouble() + rj["session"]["cpuKernelSeconds"].asDouble() > 0.0);
        QVERIFY(!rj["session"]["cpuTimeSource"].asString().empty());
        QCOMPARE(rj["jobsCompleted"].asInt(), std::int64_t(4));
        QVERIFY(rep.value().session.wallSeconds > 0.0);
    }

    void interruptThenResumeMatchesUninterrupted() {
        auto full = runCampaign(smallCampaign(), artifactDir("reference"));
        QVERIFY(full.ok());
        auto dir = artifactDir("interrupted");
        CampaignOptions two; two.maxJobs = 2;
        auto part = runCampaign(smallCampaign(), dir, two);
        QVERIFY(part.ok());
        QCOMPARE(part.value().status, std::string("interrupted"));
        QCOMPARE(part.value().stopReason, std::string("max_jobs"));
        QCOMPARE(part.value().jobsCompleted, 2);
        auto cp = loadCheckpoint(dir);
        QVERIFY(cp.ok());
        QCOMPARE(cp.value().completed.size(), std::size_t(2));   // valid checkpoint, exactly two jobs done
        auto res = resumeCampaign(dir);
        QVERIFY2(res.ok(), res.ok() ? "" : res.error().message.c_str());
        QVERIFY(res.value().resumed);
        QCOMPARE(res.value().jobsRunThisSession, 2);              // only the remaining jobs ran
        QCOMPARE(res.value().jobsCompleted, 4);
        QCOMPARE(res.value().status, std::string("complete"));
        QCOMPARE(bestHashes(res.value()), bestHashes(full.value()));  // deterministic across interruption
        QVERIFY(res.value().sessions.size() >= 2);                   // per-session measurements kept
        // Resuming a completed campaign does no work.
        auto again = resumeCampaign(dir);
        QVERIFY(again.ok());
        QCOMPARE(again.value().jobsRunThisSession, 0);
    }

    void cancelFlagStopsBetweenJobs() {
        auto dir = artifactDir("cancelled");
        std::atomic<bool> cancel{true};
        CampaignOptions o; o.cancel = &cancel;
        auto r = runCampaign(smallCampaign(), dir, o);
        QVERIFY(r.ok());
        QCOMPARE(r.value().status, std::string("interrupted"));
        QCOMPARE(r.value().stopReason, std::string("cancelled"));
        QCOMPARE(r.value().jobsCompleted, 0);
        auto cp = loadCheckpoint(dir);
        QVERIFY(cp.ok());
        QCOMPARE(cp.value().completed.size(), std::size_t(0));
        cancel = false;
        auto res = resumeCampaign(dir);
        QVERIFY(res.ok());
        QCOMPARE(res.value().jobsCompleted, 4);
    }

    void changedConfigIsRefused() {
        auto dir = artifactDir("mismatch");
        CampaignOptions one; one.maxJobs = 1;
        QVERIFY(runCampaign(smallCampaign(), dir, one).ok());
        auto changed = smallCampaign();
        changed.jobs[3].request.seed = 77;
        auto r = runCampaign(changed, dir);
        QVERIFY(!r.ok());
        QCOMPARE(r.error().code, std::string("campaign.config_mismatch"));
        // Tamper with the stored campaign.json and try to resume.
        auto cfgPath = pathToUtf8(std::filesystem::path(pathFromUtf8(dir)) / "campaign.json");
        QVERIFY(writeTextAtomic(cfgPath, campaignToJson(changed).dump(1), false).ok());
        auto res = resumeCampaign(dir);
        QVERIFY(!res.ok());
        QCOMPARE(res.error().code, std::string("campaign.config_mismatch"));
        QCOMPARE(loadCheckpoint(dir).value().completed.size(), std::size_t(1));  // refusal leaves progress intact
    }

    void corruptCheckpointIsRefused() {
        auto dir = artifactDir("corrupt");
        CampaignOptions one; one.maxJobs = 1;
        QVERIFY(runCampaign(smallCampaign(), dir, one).ok());
        auto cpPath = pathToUtf8(std::filesystem::path(pathFromUtf8(dir)) / "checkpoint.json");
        auto text = readText(cpPath).value();
        // Truncated.
        QVERIFY(writeTextAtomic(cpPath, text.substr(0, text.size() / 2), false).ok());
        auto t = resumeCampaign(dir);
        QVERIFY(!t.ok());
        QCOMPARE(t.error().code, std::string("campaign.checkpoint_corrupt"));
        QCOMPARE(loadCheckpoint(dir).error().code, std::string("campaign.checkpoint_corrupt"));
        // Well-formed JSON but edited content (integrity hash no longer matches).
        auto j = Json::parse(text).value();
        j["completed"].mutArray()[0]["bestScore"] = 0.999;
        QVERIFY(writeTextAtomic(cpPath, j.dump(1), false).ok());
        QCOMPARE(resumeCampaign(dir).error().code, std::string("campaign.checkpoint_corrupt"));
        // Wrong schema.
        QVERIFY(writeTextAtomic(cpPath, R"({"schema":"something-else","version":1})", false).ok());
        QCOMPARE(resumeCampaign(dir).error().code, std::string("campaign.checkpoint_corrupt"));
        // Missing campaign directory content.
        QCOMPARE(resumeCampaign(artifactDir("empty")).error().code, std::string("campaign.no_campaign"));
    }

    void timeBudgetStopsBeforeNextJob() {
        auto dir = artifactDir("budget");
        auto cfg = smallCampaign();
        cfg.timeBudgetSeconds = 1e-9;  // exhausted after the first job
        auto r = runCampaign(cfg, dir);
        QVERIFY(r.ok());
        QCOMPARE(r.value().status, std::string("interrupted"));
        QCOMPARE(r.value().stopReason, std::string("budget"));
        QCOMPARE(r.value().jobsCompleted, 1);
    }

    void processTimesAreMeasured() {
        auto a = sampleProcessTimes();
        volatile double sink = 0;
        for (int i = 0; i < 20'000'000; ++i) sink = sink + i * 1e-9;
        auto b = sampleProcessTimes();
        QVERIFY(!a.source.empty());
        QVERIFY(b.userSeconds + b.kernelSeconds >= a.userSeconds + a.kernelSeconds);
        QVERIFY(b.userSeconds + b.kernelSeconds > 0.0);
    }
};

MG_QTEST_GUILESS_MAIN(test_campaign, TestCampaign)
#include "test_campaign.moc"
