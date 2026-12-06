// MG-758 (R6-091) core.r6_auto_loop_mock_scripts: the five authored mock scripts under tests/r6/autonomy/scripts/
// (good plan, refusal, malformed MGL, repair that breaks a satisfied constraint, regressing repair) each end in their
// documented outcome with exactly their documented step sequence; refused and malformed plans stage nothing; every
// request is admitted first (request limit 0 ends not_admitted with orch.auto.limit, nothing sent to the mock); a
// non-mock provider is refused; two runs of each script are byte-identical; every record is labelled mock.
//   mg_core_tests r6_auto_loop_mock_scripts_check ROOT [EVIDENCE_JSONL]
// mg_core only (Qt-free), offline: the mock is the scripted test provider, nothing is sent anywhere, 0 USD.
#include "mg_test_main.h"

#include "auto_loop_common.h"

using namespace autoloop;

namespace {

std::string joined(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : ",") + x;
    return s;
}

class NotAMock : public ai::OfflineProvider {
public:
    std::string name() const override { return "not-a-mock"; }
};

}  // namespace

MG_TEST_MAIN_ARGS(r6_auto_loop_mock_scripts_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_loop_mock_scripts_check ROOT [EVIDENCE_JSONL]\n");
        return 2;
    }
    const fs::path root = argv[1];
    std::ofstream evidence;
    if (argc > 2) evidence.open(argv[2], std::ios::binary | std::ios::app);
    std::vector<fs::path> scripts;
    for (const auto& e : fs::directory_iterator(root / "tests/r6/autonomy/scripts"))
        if (e.path().extension() == ".json") scripts.push_back(e.path());
    std::sort(scripts.begin(), scripts.end());
    CHECK(scripts.size() == 5);
    std::vector<std::string> seen;
    for (const auto& p : scripts) {
        auto j = Json::parse(readFile(p));
        CHECK(j.ok());
        auto parsed = mockScriptFromJson(j.value());
        if (!parsed.ok()) std::fprintf(stderr, "%s: %s\n", p.string().c_str(), parsed.error().message.c_str());
        CHECK(parsed.ok());
        const MockScript& s = parsed.value();
        seen.push_back(s.id);
        std::string first;
        for (int rep = 0; rep < 2; ++rep) {
            World w(s.limits);
            CHECK(w.ok);
            const std::size_t draft0 = w.song->history("draft-auto", 1000).take().size();
            auto mock = s.provider();
            auto run = w.loop->run(w.session, s.options(mock.get()));
            if (!run.ok()) std::fprintf(stderr, "%s: %s %s\n", s.id.c_str(), run.error().code.c_str(), run.error().message.c_str());
            CHECK(run.ok());
            const LoopRun& r = run.value();
            if (r.outcome != s.expectOutcome || r.sequence() != s.expectSteps)
                std::fprintf(stderr, "%s: got %s [%s], expected %s [%s]\n", s.id.c_str(), r.outcome.c_str(), joined(r.sequence()).c_str(),
                             s.expectOutcome.c_str(), joined(s.expectSteps).c_str());
            CHECK(r.outcome == s.expectOutcome);
            CHECK(r.sequence() == s.expectSteps);
            CHECK(r.providerLabel == "mock");
            CHECK(r.providerRequests == mock->calls());
            if (r.outcome == "plan_refused" || r.outcome == "plan_malformed") {
                CHECK(r.staged.empty());
                CHECK(w.song->history("draft-auto", 1000).take().size() == draft0);
            }
            if (s.id == "breaking_repair")
                for (const auto& st : r.steps)
                    if (st.kind == "recheck") CHECK(st.code == kRecheckBrokenCode && st.reason.find("brief.tempo") != std::string::npos);
            if (s.id == "regressing_repair")
                for (const auto& st : r.steps)
                    if (st.kind == "select") CHECK(st.code == "not_better");
            if (s.id == "malformed_mgl") CHECK(r.steps[1].code.rfind("plan_malformed:", 0) == 0);
            const std::string dump = r.toJson().dump();
            if (rep == 0) {
                first = dump;
                std::printf("%s: %s, %zu steps, %d requests\n", s.id.c_str(), r.outcome.c_str(), r.steps.size(), r.providerRequests);
                if (evidence)
                    evidence << Json(JsonObject{{"test", Json("core.r6_auto_loop_mock_scripts")}, {"script", Json(s.id)}, {"run", r.toJson()}}).dump()
                             << "\n";
            } else {
                CHECK(dump == first);
            }
        }
    }
    CHECK((seen == std::vector<std::string>{"breaking_repair", "good_plan", "malformed_mgl", "refusal", "regressing_repair"}));

    {  // admission: request limit 0 -> not_admitted, nothing sent to the mock
        auto j = Json::parse(readFile(root / "tests/r6/autonomy/scripts/good_plan.json")).take();
        auto s = mockScriptFromJson(j).take();
        World w(AutonomyLimits{0, 3600, 0});
        CHECK(w.ok);
        auto mock = s.provider();
        auto run = w.loop->run(w.session, s.options(mock.get()));
        CHECK(run.ok());
        CHECK(run.value().outcome == "not_admitted");
        CHECK(run.value().steps.front().code == "not_admitted:orch.auto.limit");
        CHECK(mock->calls() == 0);
        CHECK(w.autonomy->usage(w.session).take().stopped == AutonomyStop::Calls);
    }
    {  // only the mock may be used
        auto j = Json::parse(readFile(root / "tests/r6/autonomy/scripts/good_plan.json")).take();
        auto s = mockScriptFromJson(j).take();
        World w;
        CHECK(w.ok);
        NotAMock other;
        auto run = w.loop->run(w.session, s.options(&other));
        CHECK(!run.ok() && run.error().code == "orch.auto.loop.options");
    }
    {  // malformed scripts are refused
        CHECK(!mockScriptFromJson(Json::parse(R"({"schema":"x"})").take()).ok());
        CHECK(!mockScriptFromJson(Json::parse(R"({"schema":"mg.auto.mock_script/1","id":"a","responses":[{"kind":"nope"}]})").take()).ok());
    }
    std::printf("r6_auto_loop_mock_scripts_check: OK (%zu scripts)\n", seen.size());
    return 0;
}
