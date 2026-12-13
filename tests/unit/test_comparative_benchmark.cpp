// MG-286 comparative benchmark (written before the implementation). Prompt-set tests use small original prompt
// texts written here; the only repository prompt file read is the tuning set. The sealed holdout file is never read.
// Results are metric differences between offline arms; no provider is called and no quality claim is tested.
#include "mg_test_main.h"
#include <QtTest>

#include <filesystem>
#include <set>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/comparative_benchmark.h"
#include "midigenesis/evolution/mutation_catalog.h"

using namespace mg;
using namespace mg::bench;

namespace {
std::string docsPath(const std::string& rel) { return pathToUtf8(std::filesystem::path(MG_FIXTURE_DIR) / ".." / ".." / "docs" / "lab" / "engineering" / rel); }

std::string promptJson(const std::string& set) {
    return "{\"schema\": \"midigenesis.prompts\", \"set\": \"" + set + "\", \"prompts\": ["
           "{\"id\": \"Q001\", \"text\": \"A calm test piece in C major for piano\", \"hints\": {\"genre\": \"ambient\", \"tempo\": 70}},\n"
           "{\"id\": \"Q002\", \"text\": \"A lively test groove in A minor with bass and drums\", \"hints\": {\"tempo\": 118}}]}\n";
}

PromptSet testSet() { return loadPromptSet(promptJson("tuning"), "", PromptMode::Development).value(); }

BenchConfig smallConfig() {
    BenchConfig c;
    c.seeds = {7};
    c.critiqueBudget = 4;
    c.resamples = 200;
    return c;
}
}  // namespace

class TestComparativeBenchmark : public QObject {
    Q_OBJECT
private slots:
    void promptLoading() {
        const auto tuning = promptJson("tuning");
        const auto hold = promptJson("holdout");
        const auto h = promptSetSha256(hold);
        QCOMPARE(h.size(), std::size_t(64));
        // CRLF and LF give the same hash (as `mg_repo_check protocol`)
        std::string crlf;
        for (char ch : hold) { if (ch == '\n') crlf += '\r'; crlf += ch; }
        QCOMPARE(promptSetSha256(crlf), h);
        // development mode
        auto ok = loadPromptSet(tuning, "", PromptMode::Development);
        QVERIFY(ok.ok());
        QCOMPARE(ok.value().prompts.size(), std::size_t(2));
        QCOMPARE(ok.value().prompts[0].genreHint.value(), std::string("ambient"));
        QCOMPARE(ok.value().prompts[1].tempoHint.value(), 118.0);
        QCOMPARE(loadPromptSet(hold, "", PromptMode::Development).error().code, std::string("bench.sealed"));
        QCOMPARE(loadPromptSet(hold, h, PromptMode::Development).error().code, std::string("bench.sealed"));
        QCOMPARE(loadPromptSet(tuning, std::string(64, 'a'), PromptMode::Development).error().code, std::string("bench.hash_mismatch"));
        // the hash is checked before parsing: a broken file with a wrong hash reports the hash
        QCOMPARE(loadPromptSet("{not json", std::string(64, 'a'), PromptMode::Development).error().code, std::string("bench.hash_mismatch"));
        QCOMPARE(loadPromptSet("{not json", "", PromptMode::Development).error().code, std::string("bench.bad_prompts"));
        // final evaluation needs the expected hash and a holdout set
        QCOMPARE(loadPromptSet(hold, "", PromptMode::FinalEvaluation).error().code, std::string("bench.sealed"));
        QCOMPARE(loadPromptSet(tuning, promptSetSha256(tuning), PromptMode::FinalEvaluation).error().code, std::string("bench.sealed"));
        QCOMPARE(loadPromptSet(hold, std::string(64, 'b'), PromptMode::FinalEvaluation).error().code, std::string("bench.hash_mismatch"));
        QVERIFY(loadPromptSet(hold, h, PromptMode::FinalEvaluation).ok());
    }
    void tuningSetLoads() {
        auto text = readText(docsPath("protocol/prompts/tuning.json"));
        QVERIFY(text.ok());
        auto s = loadPromptSet(text.value(), "", PromptMode::Development);
        QVERIFY(s.ok());
        QCOMPARE(s.value().set, std::string("tuning"));
        QCOMPARE(s.value().prompts.size(), std::size_t(30));
    }
    void definitions() {
        QCOMPARE(outcomes().size(), std::size_t(5));
        QCOMPARE(outcomes()[0].metric, std::string("harmony.cadence_coverage"));
        QVERIFY(outcomes()[0].primary && outcomes()[2].primary && !outcomes()[1].primary);
        QCOMPARE(offlineArms().size(), std::size_t(4));
        // the critique fitness never contains a primary outcome metric
        for (const auto& m : fitnessMetrics()) { QVERIFY(m != "harmony.cadence_coverage"); QVERIFY(m != "longform.energy_arc_fit"); }
        QCOMPARE(blockedArms().size(), std::size_t(4));
        std::set<std::string> ids;
        for (const auto& b : blockedArms()) { ids.insert(b.id); QCOMPARE(b.status, std::string("blocked")); QVERIFY(!b.reason.empty()); }
        QVERIFY(ids.count("A4") && ids.count("local-llm") && ids.count("claude-direct-mgl") && ids.count("claude-tools"));
        BenchConfig bad;
        bad.critiqueBudget = 0;
        QCOMPARE(validateConfig(bad).error().code, std::string("bench.bad_config"));
        bad = BenchConfig{};
        bad.seeds.clear();
        QCOMPARE(validateConfig(bad).error().code, std::string("bench.bad_config"));
    }
    void armsAndBudgets() {
        const auto set = testSet();
        const auto cfg = smallConfig();
        std::map<std::string, Cell> cells;
        for (const auto& arm : offlineArms()) {
            Cell c;
            auto comp = generateArm(arm, set.prompts[0], 7, cfg, &c);
            QVERIFY2(comp.ok(), (arm + ": " + (comp.ok() ? "" : comp.error().message)).c_str());
            QCOMPARE(c.status, std::string("ok"));
            QCOMPARE(c.midiSha256.size(), std::size_t(64));
            QCOMPARE(c.outcomes.size(), std::size_t(5));
            cells[arm] = c;
        }
        QCOMPARE(cells["A0"].evaluations, 1);
        QCOMPARE(cells["A2"].evaluations, 1);
        QCOMPARE(cells["A0"].proposals, 0);
        // matched budgets: both critique arms are given exactly the same proposal budget
        QVERIFY(cells["A1"].proposals == cfg.critiqueBudget || !cells["A1"].note.empty());
        QVERIFY(cells["A3"].proposals == cfg.critiqueBudget || !cells["A3"].note.empty());
        QVERIFY(cells["A1"].fitnessEnd >= cells["A1"].fitnessStart);
        QVERIFY(cells["A3"].fitnessEnd >= cells["A3"].fitnessStart);
        // A1 starts from the A2 piece: with no accepted proposal the pieces are identical
        if (cells["A1"].accepted == 0) QCOMPARE(cells["A1"].midiSha256, cells["A2"].midiSha256);
        QCOMPARE(generateArm("A4", set.prompts[0], 7, cfg).error().code, std::string("bench.unknown_arm"));
        QCOMPARE(generateArm("Z9", set.prompts[0], 7, cfg).error().code, std::string("bench.unknown_arm"));
    }
    void reducedRunIsDeterministic() {
        const auto set = testSet();
        auto a = runBenchmark(set, smallConfig());
        QVERIFY(a.ok());
        const auto& r = a.value();
        QCOMPARE(r.cells.size(), std::size_t(8));
        QCOMPARE(r.family.size(), std::size_t(12));
        QCOMPARE(r.comparisons.size(), std::size_t(20));   // 4 comparisons x 5 outcomes
        int notRunA4 = 0, primaryNotRun = 0;
        for (const auto& c : r.comparisons) {
            if (c.comparison == "A4 vs A1") { QVERIFY(!c.run); ++notRunA4; }
            else if (!c.run) QVERIFY2(c.note.rfind("no complete pair", 0) == 0 && c.excluded > 0, c.note.c_str());   // unknown outcome: excluded, counted
            else QCOMPARE(c.pairs + c.excluded, 2);
            if (c.outcome == "O3" && c.comparison != "A4 vs A1") QVERIFY(c.run);
            if (c.primary && !c.run) ++primaryNotRun;
        }
        QCOMPARE(notRunA4, 5);
        int familyNotRun = 0;
        for (const auto& f : r.family) familyNotRun += f.run ? 0 : 1;
        QCOMPARE(familyNotRun, primaryNotRun + 4);   // O6 human cells (4, owner-blocked) + primary metric cells not run
        Json j = reportToJson(r);
        QCOMPARE(j["schema"].asString(), std::string(kReportSchema));
        QCOMPARE(j["catalog_version"].asString(), std::string(evo::kMutationCatalogVersion));
        QCOMPARE(reportFromJson(j).value().catalogVersion, std::string(evo::kMutationCatalogVersion));
        Json older = Json::object();
        for (const auto& [key, value] : j.asObject())
            if (key != "catalog_version") older[key] = value;
        QVERIFY(reportFromJson(older).value().catalogVersion.empty());  // an older report is not given today's set
        QCOMPARE(j["cost"]["usd"].asDouble(), 0.0);
        QCOMPARE(j["cost"]["network_calls"].asInt(), std::int64_t(0));
        QCOMPARE(j["disclaimer"].asString(), std::string(kDisclaimer));
        QCOMPARE(j["blocked_arms"].asArray().size(), std::size_t(4));
        QVERIFY(j["fitness"]["overlap_with_outcomes"].asArray().size() >= 1);
        QVERIFY(j.dump().find("millis") == std::string::npos);
        auto b = runBenchmark(set, smallConfig());
        QCOMPARE(reportToJson(b.value()).dump(), j.dump());
        QVERIFY(timingToJson(r)["arms"].isObject());
        // the committed-report check: rebuild from JSON and recompute everything
        auto back = reportFromJson(j);
        QVERIFY2(back.ok(), back.ok() ? "" : back.error().message.c_str());
        QCOMPARE(reportToJson(back.value()).dump(), j.dump());
        Json broken = j;
        broken["schema"] = "other";
        QCOMPARE(reportFromJson(broken).error().code, std::string("bench.bad_report"));
    }
    void unknownValuesExcludedPairwise() {
        BenchReport r;
        r.config = smallConfig();
        for (int p = 0; p < 6; ++p)
            for (const auto& arm : offlineArms()) {
                Cell c;
                c.arm = arm;
                c.promptId = "Q" + std::to_string(p);
                c.seed = 7;
                c.status = "ok";
                for (const auto& o : outcomes()) c.outcomes[o.id] = (arm == "A1" ? 0.8 : 0.5) + 0.01 * p;
                if (arm == "A0" && p == 0) c.outcomes["O1"] = std::nullopt;
                r.cells.push_back(c);
            }
        computeComparisons(r);
        for (const auto& c : r.comparisons) {
            if (c.comparison == "A1 vs A0" && c.outcome == "O1") { QCOMPARE(c.pairs, 5); QCOMPARE(c.excluded, 1); QVERIFY(c.r == 1.0); }
            if (c.comparison == "A1 vs A0" && c.outcome == "O2") { QCOMPARE(c.pairs, 6); QCOMPARE(c.excluded, 0); }
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_comparative_benchmark, TestComparativeBenchmark)
#include "test_comparative_benchmark.moc"
