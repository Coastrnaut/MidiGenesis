// MG-658 (R6-251): core.judge_mock_label_everywhere, direct test of MG-631 FR-012 ("Mock results MUST carry the mock
// label everywhere they are reported and MUST never be counted as real model results"). Every deterministic mock judge
// kind judges the fixed set (tests/fixtures/judge/fixed-set.json) through the durable judge on an in-memory workspace
// with a fixed clock; the mock label is checked in each core output form: returned decisions and their JSON, every
// stored judge request and result event, the judge history, every flip-statistics row and its JSON, and the flip report
// (provider rows and decisions). Recorded synthetic verdicts (labelled mock) are checked the same way. Aggregates count
// 0 rows as real; a provider row mixing mock and non-mock decisions is non-mock, a pure mock row stays mock. The CLI
// text form is pinned by cli.judge_flip_mock. Qt-free, offline: no provider, no network, 0 USD.
// Usage: r6_judge_mock_label_check <tests/fixtures/judge>
#include "mg_test_main.h"

#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "known_answer_fixture.h"
#include "midigenesis/orchestration/pairwise_judge.h"

using namespace mg;
using namespace mg::orch;

#define JM_CHECK(form, x) do { if (!(x)) { std::printf("r6_judge_mock_label_check: FAIL [%s] %s (line %d)\n", form, #x, __LINE__); return 1; } } while (0)

namespace {

struct StepClock {
    std::int64_t ms = 1700000000000;
    ws::UtcTime operator()() { ms += 1000; return ws::UtcTime{ms}; }
};

// Every judge event of `kind` as parsed JSON payloads.
std::vector<Json> eventPayloads(ws::WorkspaceStore& store, const std::string& kind) {
    std::vector<Json> out;
    auto rd = std::move(store.read()).take();
    for (const auto& e : rd->events(100000).value())
        if (e.kind == kind) {
            auto p = Json::parse(e.payload);
            out.push_back(p.ok() ? p.value() : Json());
        }
    return out;
}

int realRows(const std::vector<FlipStats>& stats) {
    int n = 0;
    for (const auto& s : stats) n += s.mock ? 0 : 1;
    return n;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_judge_mock_label_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: r6_judge_mock_label_check <tests/fixtures/judge>\n");
        return 2;
    }
    const std::string dir = argv[1];
    auto setR = parseJudgeSet(r6ka::readFile(dir + "/fixed-set.json"));
    JM_CHECK("setup", setR.ok());
    const JudgeSet set = setR.value();
    JM_CHECK("setup", !set.pairs.empty());

    // ---- every mock judge kind through the durable judge ----
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "mg658-judge", ids).take();
    PairwiseJudge judge(song, ids, StepClock{});
    std::vector<PairDecision> all;
    for (auto kind : allMockJudgeKinds()) {
        auto mock = makeMockJudge(kind);
        JM_CHECK("provider", mock && mock->isMock());
        auto r = judge.runSet(*mock, set, JudgePolicy{});
        JM_CHECK("run", r.ok());
        for (const auto& d : r.value()) {
            JM_CHECK("decision", d.who.mock);
            const Json j = d.toJson();
            JM_CHECK("decision json", j["who"]["mock"].isBool() && j["who"]["mock"].asBool());
            all.push_back(d);
        }
    }
    const std::size_t kinds = allMockJudgeKinds().size();
    JM_CHECK("run", all.size() == kinds * set.pairs.size());

    // stored events: every request and every result names a mock provider
    const auto requests = eventPayloads(store, kJudgeRequestEvent);
    const auto results = eventPayloads(store, kJudgeResultEvent);
    JM_CHECK("stored request", requests.size() == 2 * all.size());
    JM_CHECK("stored result", results.size() == all.size());
    for (const auto& p : requests) JM_CHECK("stored request", p["who"]["mock"].isBool() && p["who"]["mock"].asBool());
    for (const auto& p : results) {
        const Json& who = p["decision"].isObject() ? p["decision"]["who"] : p["who"];
        JM_CHECK("stored result", who["mock"].isBool() && who["mock"].asBool());
    }

    // history read back from the store
    auto h = judge.history();
    JM_CHECK("history", h.ok() && h.value().size() == all.size());
    for (const auto& a : h.value()) {
        JM_CHECK("history", a.who.mock);
        JM_CHECK("history", a.decision && a.decision->who.mock);
    }

    // statistics rows and the flip report
    const auto stats = flipStatsByProvider(all);
    JM_CHECK("flip stats", stats.size() == kinds);
    JM_CHECK("flip stats", realRows(stats) == 0);
    for (const auto& s : stats) {
        JM_CHECK("flip stats", s.mock);
        const Json j = s.toJson();
        JM_CHECK("flip stats json", j["mock"].asBool() && !j["nondeterministic"].asBool(true));
    }
    const Json rep = flipReportJson(set, stats, all, kDefaultFlipThreshold, JudgePolicy{});
    JM_CHECK("flip report", rep["providers"].size() == kinds && rep["decisions"].size() == all.size());
    for (const auto& p : rep["providers"].asArray()) JM_CHECK("flip report provider", p["mock"].asBool() && !p["nondeterministic"].asBool(true));
    for (const auto& d : rep["decisions"].asArray()) JM_CHECK("flip report decision", d["who"]["mock"].asBool());

    // ---- recorded synthetic verdicts (labelled mock) ----
    auto recs = parseRecordedVerdicts(r6ka::readFile(dir + "/recorded-verdicts.jsonl"));
    JM_CHECK("recorded", recs.ok() && !recs.value().empty());
    for (const auto& v : recs.value()) JM_CHECK("recorded", v.mock);
    auto ds = decisionsFromRecorded(set, recs.value(), JudgePolicy{});
    JM_CHECK("recorded", ds.ok() && !ds.value().empty());
    for (const auto& d : ds.value()) JM_CHECK("recorded decision", d.who.mock && d.toJson()["who"]["mock"].asBool());
    const auto rstats = flipStatsByProvider(ds.value());
    JM_CHECK("recorded stats", !rstats.empty() && realRows(rstats) == 0);
    const Json rrep = flipReportJson(set, rstats, ds.value(), kDefaultFlipThreshold, JudgePolicy{});
    for (const auto& p : rrep["providers"].asArray()) JM_CHECK("recorded report", p["mock"].asBool() && !p["nondeterministic"].asBool(true));

    // ---- aggregation: a mock verdict never makes a row real, a real verdict never hides behind a mock row ----
    PairDecision m1 = all.front(), m2 = all.back(), real = all.front();
    m1.who.provider = m2.who.provider = "mixed";
    real.who.provider = "mixed";
    real.who.mock = false;
    PairDecision pure = all.front();
    pure.who.provider = "pure-mock";
    const auto mixed = flipStatsByProvider({m1, real, m2, pure});
    JM_CHECK("aggregate", mixed.size() == 2);
    JM_CHECK("aggregate", mixed[0].provider == "mixed" && !mixed[0].mock);   // one non-mock decision: the row is non-mock
    JM_CHECK("aggregate", mixed[1].provider == "pure-mock" && mixed[1].mock);
    const auto mixedFirstReal = flipStatsByProvider({real, m1});
    JM_CHECK("aggregate", mixedFirstReal.size() == 1 && !mixedFirstReal[0].mock);  // order does not matter
    JM_CHECK("aggregate", realRows(mixed) == 1);

    std::printf("r6_judge_mock_label_check: OK kinds=%zu decisions=%zu requests=%zu results=%zu history=%zu recorded=%zu real_rows=0 "
                "(MG-631 FR-012; mock judges only, no provider, no network)\n",
                kinds, all.size(), requests.size(), results.size(), h.value().size(), ds.value().size());
    return 0;
}
