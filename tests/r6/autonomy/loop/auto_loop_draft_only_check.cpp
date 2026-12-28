// MG-758 (R6-091) core.r6_auto_loop_draft_only: the loop never touches accepted main. For a frozen-song run and every
// authored mock script, the main head token and the main history are equal before and after the run, the run record
// says main_unchanged, the draft head equals the last staged revision (or is untouched when nothing was staged), the
// session holds no promotion decision after the run, and the person's own promotion afterwards still works.
//   mg_core_tests r6_auto_loop_draft_only_check ROOT
// mg_core only (Qt-free), offline, writes nothing outside memory.
#include "mg_test_main.h"

#include "auto_loop_common.h"

using namespace autoloop;

namespace {

bool hasPromotion(World& w) {
    auto st = w.autonomy->status(w.session);
    if (!st.ok()) return true;
    for (const auto& d : st.value().decisions)
        if (d.subject == DecisionSubject::Promotion) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_auto_loop_draft_only_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_auto_loop_draft_only_check ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    int runs = 0;

    auto checkRun = [&](World& w, const LoopOptions& o, const char* label) -> int {
        const std::string main0 = w.mainToken();
        const std::size_t mainV0 = w.mainVersions();
        const std::size_t draftV0 = w.song->history("draft-auto", 1000).take().size();
        auto run = w.loop->run(w.session, o);
        if (!run.ok()) std::fprintf(stderr, "%s: %s\n", label, run.error().code.c_str());
        CHECK(run.ok());
        const LoopRun& r = run.value();
        CHECK(w.mainToken() == main0);
        CHECK(w.mainVersions() == mainV0);
        CHECK(r.mainBefore == r.mainAfter && r.mainBefore == main0);
        CHECK(r.toJson()["main_unchanged"].asBool());
        if (r.staged.empty()) CHECK(w.song->history("draft-auto", 1000).take().size() == draftV0);
        else CHECK(w.draftRevision() == r.staged.back());
        CHECK(!hasPromotion(w));
        std::printf("%s: %s, main unchanged, %zu staged on the draft\n", label, r.outcome.c_str(), r.staged.size());
        ++runs;
        return 0;
    };

    const auto cases = locatedCases(root, 1);
    CHECK(!cases.empty());
    {
        World w;
        CHECK(w.ok);
        CHECK(checkRun(w, frozenOptions(cases.front()), cases.front().song.id.c_str()) == 0);
        // the person promotes afterwards: main changes only then
        const std::string main0 = w.mainToken();
        auto mainPerson = ws::DocumentBridge::attach(*w.song).take();
        // MG-4704 FR-011: the loop's draft has places that may sound wrong, so it is held until the person accepts them.
        PromotionSummary held;
        auto first = w.autonomy->promote(w.session, mainPerson, TaskActor::user(), "accept the loop's draft", &held);
        CHECK(!first.ok() && first.error().code == "ws.merge.semantic" && w.mainToken() == main0);
        const auto shown = held.findingKeys;
        CHECK(w.autonomy->promote(w.session, mainPerson, TaskActor::user(), "accept the loop's draft", &held, shown).ok());
        CHECK(w.mainToken() != main0);
    }
    std::vector<fs::path> scripts;
    for (const auto& e : fs::directory_iterator(root / "tests/r6/autonomy/scripts"))
        if (e.path().extension() == ".json") scripts.push_back(e.path());
    std::sort(scripts.begin(), scripts.end());
    CHECK(scripts.size() >= 5);
    for (const auto& p : scripts) {
        auto j = Json::parse(readFile(p));
        CHECK(j.ok());
        auto script = mockScriptFromJson(j.value());
        CHECK(script.ok());
        World w(script.value().limits);
        CHECK(w.ok);
        auto mock = script.value().provider();
        CHECK(checkRun(w, script.value().options(mock.get()), script.value().id.c_str()) == 0);
    }
    std::printf("r6_auto_loop_draft_only_check: OK (%d runs)\n", runs);
    return 0;
}
