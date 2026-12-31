// MG-1375 (CAP-0089 AC-3): cli.cap_0089_budget_overruns. `studio budget overruns --session <label>` reads how often and by
// how much reported usage passed the preflight estimate, input and output apart, as mg.budget.overruns/1. Qt-free,
// in-memory song with planted mock attempts; nothing is sent anywhere and nothing is written.
#include "mg_test_main.h"

#include <cstdio>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

using mg::Json;
namespace st = mg::studio;
namespace ws = mg::ws;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

struct RunOut {
    int code = -1;
    std::string out;
    Json env;
    std::string errCode() const { return env["error"]["code"].asString(); }
    const Json& result() const { return env["result"]; }
};

struct Song {
    std::shared_ptr<ws::MemoryWorkspaceStore> store = std::make_shared<ws::MemoryWorkspaceStore>();
    st::Host host;
    Song() {
        (void)ws::WorkspaceService::create(*store, "Budget overruns check");
        host.program = "budget_overruns_check";
        auto s = store;
        host.openProject = [s](const std::string& dir, bool, bool) -> mg::Result<st::ProjectAccess> {
            if (dir != "p") return mg::Result<st::ProjectAccess>::fail("ws.cli.not_found", "no such test project");
            st::ProjectAccess a;
            a.store = s;
            return a;
        };
    }
    RunOut run(std::vector<std::string> args) {
        std::ostringstream out, err;
        std::istringstream in;
        RunOut r;
        args.push_back("--project");
        args.push_back("p");
        args.push_back("--json");
        r.code = st::run(args, host, out, err, in);
        r.out = out.str();
        auto j = Json::parse(r.out);
        if (j.ok()) r.env = j.value();
        return r;
    }
};

}  // namespace

MG_TEST_MAIN(budget_overruns_check) {
    Song song;
    ws::IdGenerator ids;
    {
        ws::ProviderBudgetLedger ledger(*song.store, ids);
        ws::BudgetLimitValues limits;
        limits.maxRequests = 10;
        EXPECT(ledger.openSession("song", limits).ok(), "open session");
        ws::ReservationRequest q;
        q.sessionLabel = "song";
        q.role = "melody";
        q.providerProfile = "pp_00112233aabbccdd";
        q.model = "mock-model";
        q.inputTokens = 100;
        q.outputTokens = 200;
        // three sent with usage: input 150 (50 over), 90, 300 (200 over); output 180, 260 (60 over), 200; one left open
        const long long in[] = {150, 90, 300}, out[] = {180, 260, 200};
        for (int i = 0; i < 3; ++i) {
            auto a = ledger.reserve(q);
            EXPECT(a.ok() && ledger.markDispatched(a->id).ok(), "reserve");
            if (a.ok()) EXPECT(ledger.settle(a->id, ws::Settlement{ws::SettleOutcome::Completed, true, in[i], out[i], std::nullopt, ""}).ok(), "settle");
        }
        EXPECT(ledger.reserve(q).ok(), "an open reservation");
    }
    const std::size_t eventsBefore = song.store->read().value()->events(100000).value().size();
    auto r = song.run({"studio", "budget", "overruns", "--session", "song"});
    std::printf("budget overruns: %s\n", r.out.c_str());
    EXPECT(r.code == 0 && r.result()["schema"].asString() == "mg.budget.overruns/1", "exit 0 with the schema: " + r.out);
    const Json& i = r.result()["input"];
    const Json& o = r.result()["output"];
    EXPECT(i["comparable"].asInt() == 3 && i["overruns"].asInt() == 2 && i["sizes"].dump() == "[50,200]" && i["largest"].asInt() == 200 &&
               i["median"].asInt() == 50 && i["p95"].asInt() == 200,
           "input: 2 of 3, sizes 50 and 200: " + i.dump());
    EXPECT(o["overruns"].asInt() == 1 && o["sizes"].dump() == "[60]", "output: 1 of 3, size 60: " + o.dump());
    EXPECT(r.result()["not_comparable"].asInt() == 1, "the open reservation is not comparable");
    EXPECT(song.store->read().value()->events(100000).value().size() == eventsBefore, "reading wrote nothing");
    auto none = song.run({"studio", "budget", "overruns", "--session", "nosuch"});
    EXPECT(none.code != 0 && none.errCode() == "studio.budget.no_session", "an unknown session is refused: " + none.out);
    auto usage = song.run({"studio", "budget", "overruns"});
    EXPECT(usage.code == 2, "--session is required: " + usage.out);
    if (g_failures) {
        std::printf("budget_overruns_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("budget_overruns_check: OK\n");
    return 0;
}
