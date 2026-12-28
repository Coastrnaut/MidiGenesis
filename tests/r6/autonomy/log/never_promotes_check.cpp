// MG-762 (R6-093) core.r6_auto_never_promotes: the loop cannot promote. A planted loop-side promotion
// (AutonomyLoop::requestPromotion) is refused with orch.auto.promotion_refused, appended to the decision log as a
// `promote` record with that code, and changes neither main nor the session's decisions; every scripted run ends with
// main unchanged and no promotion decision; the person's own promote afterwards still works; the loop, stop and log
// sources contain no call to a promotion entry point (AutonomousMode::promote, promoteDraft, promoteCandidate).
//   mg_core_tests r6_auto_never_promotes_check ROOT
// mg_core only (Qt-free), offline, 0 USD.
#include "mg_test_main.h"

#include "log_common.h"

using namespace autolog;

namespace {

bool hasPromotion(World& w) {
    auto st = w.autonomy->status(w.session);
    if (!st.ok()) return true;
    for (const auto& d : st.value().decisions)
        if (d.subject == DecisionSubject::Promotion) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_auto_never_promotes_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_never_promotes_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    const auto cases = locatedCases(root, 1);
    CHECK(!cases.empty());

    {  // the planted loop-side promotion
        World w;
        CHECK(w.ok);
        DecisionLog log(w.store, w.ids, mgtest::StepClock{});
        auto o = frozenOptions(cases.front());
        o.log = &log;
        const std::string main0 = w.mainToken();
        const std::size_t mainV0 = w.mainVersions();
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        auto refused = w.loop->requestPromotion(w.session, &log, run.value().logRun, "promote the loop's draft");
        CHECK(!refused.ok() && refused.error().code == kPromotionRefusedCode);
        auto recs = log.read(w.session).take();
        CHECK(!recs.empty() && recs.back().step["kind"].asString() == "promote" && recs.back().step["code"].asString() == kPromotionRefusedCode);
        CHECK(recs.back().step.dump().find("promote the loop's draft") == std::string::npos);  // the rationale text is not stored
        CHECK(verifyDecisionChain(recs).intact);
        auto noLog = w.loop->requestPromotion(w.session, nullptr, 0, "again");
        CHECK(!noLog.ok() && noLog.error().code == kPromotionRefusedCode);
        CHECK(w.mainToken() == main0 && w.mainVersions() == mainV0);
        CHECK(!hasPromotion(w));
        // the person's promote still works
        auto mainPerson = ws::DocumentBridge::attach(*w.song).take();
        // MG-4704 FR-011: the loop's draft has places that may sound wrong, so it is held until the person accepts them.
        PromotionSummary held;
        auto first = w.autonomy->promote(w.session, mainPerson, TaskActor::user(), "the person accepts the draft", &held);
        CHECK(!first.ok() && first.error().code == "ws.merge.semantic" && w.mainToken() == main0);
        const auto shown = held.findingKeys;
        CHECK(w.autonomy->promote(w.session, mainPerson, TaskActor::user(), "the person accepts the draft", &held, shown).ok());
        CHECK(w.mainToken() != main0 && hasPromotion(w));
        std::printf("planted loop-side promotion: refused (%s), logged as record %d, main unchanged until the person promoted\n",
                    refused.error().code.c_str(), recs.back().seq);
    }
    int runs = 0;
    for (const auto& s : mockScripts(root)) {  // no run promotes
        World w(s.limits);
        CHECK(w.ok);
        DecisionLog log(w.store, w.ids, mgtest::StepClock{});
        auto mock = s.provider();
        auto o = s.options(mock.get());
        o.log = &log;
        const std::string main0 = w.mainToken();
        auto run = w.loop->run(w.session, o);
        CHECK(run.ok());
        CHECK(w.mainToken() == main0 && !hasPromotion(w));
        for (const auto& r : log.read(w.session).take()) CHECK(r.step["kind"].asString() != "promote");
        ++runs;
    }
    {  // static scan: no promotion entry point in the loop's sources
        int scanned = 0;
        for (const char* f : {"src/orchestration/autonomy/autonomy_loop.cpp", "src/orchestration/autonomy/autonomy_stop.cpp", "src/orchestration/autonomy/autonomy_log.cpp"}) {
            const std::string text = readFile(root / f);
            CHECK(!text.empty());
            for (const char* banned : {"->promote(", ".promote(", "promoteDraft", "promoteCandidate", "DocumentBridge::attach(*song_)"})
                if (text.find(banned) != std::string::npos) {
                    std::fprintf(stderr, "%s references %s\n", f, banned);
                    return 1;
                }
            ++scanned;
        }
        std::printf("static scan: %d sources, no promotion entry point\n", scanned);
    }
    std::printf("r6_auto_never_promotes_check: OK (%d scripted runs)\n", runs);
    return 0;
}
