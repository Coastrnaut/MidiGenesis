// MG-762 (R6-093) core.r6_auto_decision_log: with a decision log, every MG-758 loop step leaves exactly one
// mg.auto.decision/1 record in the song workspace, in step order, carrying the step's kind, iteration, revisions,
// reason, code, the provider label and the budget used; stage records name the draft revision written. A run without a
// log writes no record and has the same step record; a refused run writes none; a run aborted part way keeps every
// record it wrote, chain intact; a secret planted in mock replies appears in no record.
//   mg_core_tests r6_auto_decision_log_check ROOT [EVIDENCE_JSONL]
// mg_core only (Qt-free), offline, 0 USD.
#include "mg_test_main.h"

#include <stdexcept>

#include "log_common.h"

using namespace autolog;

namespace {

const char* kSecret = "sk-ant-api03-PLANTED-SECRET-0000";

int sameAsSteps(const std::vector<DecisionRecord>& recs, const LoopRun& r) {
    CHECK(recs.size() == r.steps.size());
    for (std::size_t k = 0; k < recs.size(); ++k) {
        const Json& a = recs[k].step;
        const Json b = r.steps[k].toJson();
        for (const char* key : {"index", "iteration", "kind", "revision_in", "revision_out", "action", "seed", "reason", "code", "fault"})
            if (!(a[key] == b[key])) {
                std::fprintf(stderr, "record %zu differs in %s\n", k, key);
                return 1;
            }
        if (b.contains("evaluation")) {
            CHECK(a["evaluation"]["checks"].size() == b["evaluation"]["checks"].size());
            CHECK(!a["evaluation"].contains("seams"));
            for (const auto& c : a["evaluation"]["checks"].asArray()) CHECK(c.asObject().size() == 4 && !c.contains("detail"));
        }
        CHECK(recs[k].provider == r.providerLabel);
        CHECK(recs[k].budget["cost_micros"].asInt() == 0 && recs[k].budget["evaluations"].isInt());
        if (a["kind"].asString() == "stage") CHECK(!recs[k].workspaceRevision.empty());
        else CHECK(recs[k].workspaceRevision.empty());
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_auto_decision_log_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_decision_log_check ROOT [EVIDENCE_JSONL]\n");
        return 2;
    }
    const fs::path root = argv[1];
    std::ofstream evidence;
    if (argc > 2) evidence.open(argv[2], std::ios::binary | std::ios::app);
    auto keep = [&](const std::string& id, const std::vector<DecisionRecord>& recs) {
        if (!evidence) return;
        JsonArray a;
        for (const auto& r : recs) a.push_back(r.toJson());
        evidence << Json(JsonObject{{"test", Json("core.r6_auto_decision_log")}, {"run", Json(id)}, {"records", Json(std::move(a))}}).dump() << "\n";
    };
    const auto cases = locatedCases(root, 1);
    CHECK(!cases.empty());
    const LocatedCase& c = cases.front();
    int runs = 0;

    {  // frozen-song run: one record per step; without a log the same steps and no record
        World w;
        CHECK(w.ok);
        DecisionLog log(w.store, w.ids, mgtest::StepClock{});
        auto o = frozenOptions(c);
        o.log = &log;
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        CHECK(run.value().logRun == 1);
        auto recs = runRecords(log.read(w.session).take(), 1);
        CHECK(sameAsSteps(recs, run.value()) == 0);
        CHECK(verifyDecisionChain(recs).intact);
        keep(c.song.id, recs);
        std::printf("%s: %zu steps, %zu records\n", c.song.id.c_str(), run.value().steps.size(), recs.size());
        ++runs;
        World w2;
        CHECK(w2.ok);
        auto plain = w2.loop->run(w2.session, frozenOptions(c));
        CHECK(plain.ok() && plain.value().logRun == 0);
        CHECK(plain.value().toJson().dump() == run.value().toJson().dump());
        DecisionLog log2(w2.store, w2.ids, mgtest::StepClock{});
        CHECK(log2.read(w2.session).take().empty());
    }
    for (const auto& s : mockScripts(root)) {  // every authored mock script
        World w(s.limits);
        CHECK(w.ok);
        DecisionLog log(w.store, w.ids, mgtest::StepClock{});
        auto mock = s.provider();
        auto o = s.options(mock.get());
        o.log = &log;
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        auto recs = runRecords(log.read(w.session).take(), run.value().logRun);
        CHECK(sameAsSteps(recs, run.value()) == 0);
        CHECK(verifyDecisionChain(recs).intact);
        keep(s.id, recs);
        std::printf("%s: %s, %zu records, provider %s\n", s.id.c_str(), run.value().outcome.c_str(), recs.size(), recs.front().provider.c_str());
        ++runs;
    }
    {  // a refused run writes no record
        World notStarted({10, 3600, 0}, ws::SessionMode::Autonomous, false);
        CHECK(notStarted.ok);
        DecisionLog log(notStarted.store, notStarted.ids, mgtest::StepClock{});
        auto o = frozenOptions(c);
        o.log = &log;
        CHECK(!notStarted.loop->run(notStarted.session, o).ok());
        CHECK(log.read(notStarted.session).take().empty());
    }
    {  // a run aborted during iteration 2 keeps the records it wrote, chain intact
        World w;
        CHECK(w.ok);
        DecisionLog log(w.store, w.ids, mgtest::StepClock{});
        auto o = frozenOptions(c);
        o.located[0].bound = 0;
        o.log = &log;
        o.candidateHook = [](mgl::Project&, int i) {
            if (i == 2) throw std::runtime_error("planted abort");
        };
        bool aborted = false;
        try {
            (void)w.loop->run(w.session, o);
        } catch (const std::runtime_error&) {
            aborted = true;
        }
        CHECK(aborted);
        auto recs = log.read(w.session).take();
        const ChainCheck cc = verifyDecisionChain(recs);
        CHECK(cc.intact && cc.checked == static_cast<int>(recs.size()));
        CHECK(recs.size() >= 4 && recs.back().step["iteration"].asInt() >= 1);
        bool stagedZero = false;
        for (const auto& r : recs)
            if (r.step["kind"].asString() == "stage" && r.step["iteration"].asInt() == 0) stagedZero = true;
        CHECK(stagedZero);
        std::printf("aborted run: %zu records kept, chain intact\n", recs.size());
    }
    {  // a secret planted in the mock's plan (title) and in a malformed reply appears in no record
        auto j = Json::parse(readFile(root / "tests/r6/autonomy/scripts/breaking_repair.json")).take();
        auto s = mockScriptFromJson(j).take();
        std::string plan = s.responses[0].text;
        const auto at = plan.find("\"Loop Fixture\"");
        CHECK(at != std::string::npos);
        plan.replace(at, std::string("\"Loop Fixture\"").size(), std::string("\"") + kSecret + "\"");
        s.responses[0].text = plan;
        s.responses[1].text = std::string("MGL 1\nTRACK ") + kSecret + " {\n";  // a malformed repair carrying the secret
        World w(s.limits);
        CHECK(w.ok);
        DecisionLog log(w.store, w.ids, mgtest::StepClock{});
        auto mock = s.provider();
        auto o = s.options(mock.get());
        o.log = &log;
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        auto reader = w.store.read().take();
        int scanned = 0;
        for (const auto& e : reader->eventsFor(w.session.str()).take()) {
            if (e.kind != kDecisionEventKind) continue;
            ++scanned;
            CHECK(e.payload.find(kSecret) == std::string::npos);
            CHECK(e.payload.find("PLANTED") == std::string::npos);
        }
        CHECK(scanned == static_cast<int>(run.value().steps.size()));
        std::printf("planted secret: %d records scanned, 0 contain it\n", scanned);
    }
    std::printf("r6_auto_decision_log_check: OK (%d runs)\n", runs);
    return 0;
}
