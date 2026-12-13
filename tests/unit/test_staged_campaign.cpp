// MG-282 staged campaigns (written before the implementation). Acceptance: a campaign interrupted after any stage
// (stage limit or cancellation) and resumed produces exactly the deterministic uninterrupted baseline: same
// lineage chain, same stage artifacts, same best MIDI hashes and the same finalist manifest. Also per-job budgets,
// lineage tamper detection, artifact verification and finalist export.
#include "mg_test_main.h"
#include <QtTest>

#include <filesystem>
#include <map>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/mutation_catalog.h"
#include "midigenesis/evolution/staged_campaign.h"

using namespace mg;
using namespace mg::evo;

namespace {
std::string freshDir(const std::string& name) {
    auto p = std::filesystem::path(MG_ARTIFACT_DIR) / "staged_campaign" / name;
    std::error_code ec;
    std::filesystem::remove_all(p, ec);
    std::filesystem::create_directories(p, ec);
    return pathToUtf8(p);
}

StagedCampaignConfig smallCampaign() {
    StagedCampaignConfig cfg;
    cfg.name = "unit staged";
    cfg.evolution.population = 4;
    cfg.evolution.generations = 2;
    cfg.evolution.selection = SelectionConfig{2, 1, 0.3};
    cfg.evolution.stagnationLimit = 2;
    cfg.finalists = 2;
    const char* presets[] = {"synthwave", "techno", "synthwave"};
    for (int i = 0; i < 3; ++i) {
        StagedJob j;
        j.id = std::string(presets[i]) + "-" + std::to_string(i);
        j.request.preset = presets[i];
        j.request.form = "intro:4,verse:4,outro:4";
        j.request.seed = static_cast<std::uint64_t>(i + 1);
        j.seed = 100 + static_cast<std::uint64_t>(i);
        j.budget.refineProposals = i == 2 ? 0 : 12;
        cfg.jobs.push_back(j);
    }
    return cfg;
}

std::string readFile(const std::string& path) { auto t = readText(path); return t ? t.value() : std::string(); }

std::vector<std::string> lineageKeys(const std::vector<LineageEntry>& l) {
    std::vector<std::string> v;
    for (auto& e : l) v.push_back(std::to_string(e.seq) + "|" + e.job + "|" + e.stage + "|" + e.artifact + "|" + e.artifactSha256 + "|" + e.entrySha256);
    return v;
}

// Integrity hash over the checkpoint without its integrity field (mirrors the documented format).
void rewriteIntegrity(const std::string& path, const std::function<void(Json&)>& edit) {
    Json j = Json::parse(readFile(path)).value();
    edit(j);
    Json body = Json::object();
    for (const auto& [k, v] : j.asObject()) if (k != "integritySha256") body[k] = v;
    j["integritySha256"] = sha256Hex(body.dump());
    QVERIFY(writeTextAtomic(path, j.dump(1), false).ok());
}

struct Baseline { StagedReport rep; std::string finalists; std::string dir; };
Baseline& baseline() {
    static Baseline b = [] {
        Baseline x;
        x.dir = freshDir("baseline");
        x.rep = runStagedCampaign(smallCampaign(), x.dir).value();
        x.finalists = readFile(x.dir + "/finalists/finalists.json");
        return x;
    }();
    return b;
}
}  // namespace

class TestStagedCampaign : public QObject {
    Q_OBJECT
private slots:
    void uninterruptedBaseline() {
        const auto& b = baseline();
        QCOMPARE(b.rep.status, std::string("complete"));
        QCOMPARE(b.rep.lineage.size(), std::size_t(12));  // 3 jobs x 4 stages
        QCOMPARE(b.rep.jobs.size(), std::size_t(3));
        for (auto& j : b.rep.jobs) { QCOMPARE(j.status, std::string("complete")); QCOMPARE(j.bestMidiSha256.size(), std::size_t(64)); }
        QCOMPARE(b.rep.jobs[2].refineAccepted, 0);  // refine budget 0 = skipped
        QVERIFY(b.rep.jobs[0].refineAccepted + b.rep.jobs[1].refineAccepted > 0);  // the critique-driven stage did act
        for (auto& j : b.rep.jobs) QVERIFY(j.critiqueFindings >= 0 && j.finalScore >= j.evolveScore);
        QCOMPARE(b.rep.finalists.finalists.size(), std::size_t(2));
        QVERIFY(b.rep.finalists.finalists[0].score >= b.rep.finalists.finalists[1].score);
        QVERIFY(b.rep.finalists.note.find("not a measure of musical quality") != std::string::npos);
        QVERIFY(std::filesystem::exists(pathFromUtf8(b.dir + "/" + b.rep.finalists.finalists[0].midi)));
        auto cp = loadStagedCheckpoint(b.dir);
        QVERIFY(cp.ok());
        QCOMPARE(cp->lineage.front().parentSha256, std::string());
        for (std::size_t i = 1; i < cp->lineage.size(); ++i) QCOMPARE(cp->lineage[i].parentSha256, cp->lineage[i - 1].entrySha256);
    }
    void interruptedAndResumedMatchBaseline() {
        const auto& b = baseline();
        const std::string dir = freshDir("stepwise");
        StagedOptions one; one.maxStages = 1;
        auto r = runStagedCampaign(smallCampaign(), dir, one);
        QVERIFY(r.ok());
        QCOMPARE(r->status, std::string("interrupted"));
        QCOMPARE(r->stopReason, std::string("max_stages"));
        int sessions = 1;
        while (r->status != "complete") {
            StagedOptions three; three.maxStages = 3;
            r = resumeStagedCampaign(dir, three);
            QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
            QVERIFY(r->resumed);
            QVERIFY(++sessions < 20);
        }
        QVERIFY(lineageKeys(r->lineage) == lineageKeys(b.rep.lineage));
        QCOMPARE(readFile(dir + "/finalists/finalists.json"), b.finalists);
        for (std::size_t i = 0; i < b.rep.jobs.size(); ++i) {
            QCOMPARE(r->jobs[i].bestMidiSha256, b.rep.jobs[i].bestMidiSha256);
            QCOMPARE(r->jobs[i].finalScore, b.rep.jobs[i].finalScore);
        }
        QCOMPARE(loadStagedCheckpoint(dir)->sessions, sessions);
    }
    void cancelledAndResumedMatchBaseline() {
        const auto& b = baseline();
        const std::string dir = freshDir("cancelled");
        std::atomic<bool> stop{false};
        StagedOptions opt; opt.cancel = &stop;
        opt.onStage = [&](const LineageEntry& e) { if (e.seq == 5) stop = true; };
        auto r = runStagedCampaign(smallCampaign(), dir, opt);
        QVERIFY(r.ok());
        QCOMPARE(r->stopReason, std::string("cancelled"));
        QCOMPARE(r->lineage.size(), std::size_t(5));
        auto done = resumeStagedCampaign(dir);
        QVERIFY(done.ok());
        QCOMPARE(done->status, std::string("complete"));
        QVERIFY(lineageKeys(done->lineage) == lineageKeys(b.rep.lineage));
        QCOMPARE(readFile(dir + "/finalists/finalists.json"), b.finalists);
    }
    void perJobBudgets() {
        auto cfg = smallCampaign();
        cfg.jobs[0].budget.generations = 1;
        cfg.jobs[0].budget.population = 2;
        cfg.jobs[1].budget.maxNotes = 1;  // any real piece exceeds this cap
        const std::string dir = freshDir("budgets");
        auto r = runStagedCampaign(cfg, dir);
        QVERIFY(r.ok());
        QCOMPARE(r->status, std::string("complete"));
        QVERIFY(r->jobs[0].generationsRun <= 1);
        QCOMPARE(r->jobs[1].status, std::string("failed"));
        QCOMPARE(r->jobs[1].failure, std::string("job_over_budget"));
        QCOMPARE(r->lineage.size(), std::size_t(4 + 1 + 4));
        for (auto& f : r->finalists.finalists) QVERIFY(f.job != cfg.jobs[1].id);
        Json rec = Json::parse(readFile(dir + "/jobs/" + cfg.jobs[0].id + "/evolve.json")).value();
        QCOMPARE(rec["population"].asInt(), std::int64_t(2));
        QCOMPARE(rec["generations"].asInt(), std::int64_t(1));
    }
    void tamperDetection() {
        const std::string dir = freshDir("tamper");
        StagedOptions two; two.maxStages = 2;
        QVERIFY(runStagedCampaign(smallCampaign(), dir, two).ok());
        const std::string cpPath = dir + "/checkpoint.json";
        const std::string saved = readFile(cpPath);
        // edited without fixing the integrity hash
        QVERIFY(writeTextAtomic(cpPath, saved.substr(0, saved.size() / 2), false).ok());
        QCOMPARE(resumeStagedCampaign(dir).error().code, std::string("campaign.checkpoint_corrupt"));
        // integrity recomputed, but the chain is broken
        QVERIFY(writeTextAtomic(cpPath, saved, false).ok());
        rewriteIntegrity(cpPath, [](Json& j) { j["lineage"].mutArray()[1]["parentSha256"] = std::string(64, '0'); });
        QCOMPARE(loadStagedCheckpoint(dir).error().code, std::string("campaign.lineage_broken"));
        // stage artifact changed on disk
        QVERIFY(writeTextAtomic(cpPath, saved, false).ok());
        QVERIFY(writeTextAtomic(dir + "/jobs/synthwave-0/evolve.json", "{}", false).ok());
        QCOMPARE(resumeStagedCampaign(dir).error().code, std::string("campaign.artifact_mismatch"));
    }
    void anotherOperatorSetIsNotContinued() {
        // MG-1507: the variation operators changed, so a campaign of the first set cannot go on; its songs stay usable.
        const std::string dir = freshDir("operators");
        StagedOptions five; five.maxStages = 5;  // the first job is finished, the second is not
        QVERIFY(runStagedCampaign(smallCampaign(), dir, five).ok());
        const std::string path = dir + "/checkpoint.json";
        const std::string saved = readFile(path);
        QCOMPARE(Json::parse(saved).value()["operatorsVersion"].asString(), std::string(kMutationCatalogVersion));
        for (const bool named : {true, false}) {
            QVERIFY(writeTextAtomic(path, saved, false).ok());
            rewriteIntegrity(path, [named](Json& j) {
                if (named) {
                    j["operatorsVersion"] = "mg.mutations.v1";
                    return;
                }
                Json without = Json::object();
                for (const auto& [key, value] : j.asObject()) if (key != "operatorsVersion") without[key] = value;
                j = without;
            });
            const std::string planted = readFile(path);
            for (const auto& refused : {resumeStagedCampaign(dir), runStagedCampaign(smallCampaign(), dir)}) {
                QVERIFY(!refused.ok());
                QCOMPARE(refused.error().code, std::string("campaign.operators_version"));
                QVERIFY(refused.error().message.find("start the campaign again") != std::string::npos);
                QVERIFY(refused.error().message.find("songs made so far stay valid") != std::string::npos);
            }
            QCOMPARE(readFile(path), planted);  // refused before anything ran
            const auto songs = exportFinalists(dir, 1);
            QVERIFY2(songs.ok(), songs.ok() ? "" : songs.error().message.c_str());
            QCOMPARE(songs->finalists.size(), std::size_t(1));
        }
    }
    void configErrors() {
        auto code = [](const auto& r) { return r.ok() ? std::string("ok") : r.error().code; };
        auto cfg = smallCampaign();
        { auto c = cfg; c.jobs[1].id = c.jobs[0].id; QCOMPARE(code(runStagedCampaign(c, freshDir("e1"))), std::string("campaign.config_invalid")); }
        { auto c = cfg; c.jobs[0].id = "../x"; QCOMPARE(code(runStagedCampaign(c, freshDir("e2"))), std::string("campaign.config_invalid")); }
        { auto c = cfg; c.jobs[0].budget.generations = 1001; QCOMPARE(code(runStagedCampaign(c, freshDir("e3"))), std::string("campaign.config_invalid")); }
        { auto c = cfg; c.jobs[0].budget.refineProposals = -1; QCOMPARE(code(runStagedCampaign(c, freshDir("e4"))), std::string("campaign.config_invalid")); }
        { auto c = cfg; c.finalists = 0; QCOMPARE(code(runStagedCampaign(c, freshDir("e5"))), std::string("campaign.config_invalid")); }
        { auto c = cfg; c.jobs.clear(); QCOMPARE(code(runStagedCampaign(c, freshDir("e6"))), std::string("campaign.config_invalid")); }
        const std::string dir = freshDir("mismatch");
        StagedOptions one; one.maxStages = 1;
        QVERIFY(runStagedCampaign(cfg, dir, one).ok());
        auto other = cfg; other.name = "different";
        QCOMPARE(code(runStagedCampaign(other, dir)), std::string("campaign.config_mismatch"));
        QCOMPARE(code(resumeStagedCampaign(freshDir("empty"))), std::string("campaign.no_campaign"));
        QCOMPARE(code(exportFinalists(baseline().dir, 0)), std::string("campaign.bad_config"));
        QCOMPARE(code(exportFinalists(dir, 1)), std::string("campaign.no_finalists"));
        auto round = stagedCampaignFromJson(stagedCampaignToJson(cfg));
        QVERIFY(round.ok());
        QCOMPARE(stagedCampaignSha256(round.value()), stagedCampaignSha256(cfg));
    }
};

MG_QTEST_GUILESS_MAIN(test_staged_campaign, TestStagedCampaign)
#include "test_staged_campaign.moc"
