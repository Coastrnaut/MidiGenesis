// MG-2529: cli.r8_256_budget_uncertainty. The studio budget commands over the ledger's guards: `budget set` takes the
// per-call cost ceiling and the breaker threshold (person, an existing session changes only its guards), `budget check
// --calls N` reports the read-only plan eligibility, `budget uncertainty` groups the attempts, and `budget breaker-reset`
// closes the breaker. Qt-free, in-memory song, mock profiles and planted ledger rows only; 0 outbound connections.
#include "mg_test_main.h"

#include <cstdio>
#include <map>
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
        (void)ws::WorkspaceService::create(*store, "Budget uncertainty check");
        host.program = "budget_uncertainty_check";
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

ws::ReservationRequest planted(const std::string& label) {
    ws::ReservationRequest r;
    r.sessionLabel = label;
    r.role = "studio";
    r.providerProfile = "cli-mock";
    r.model = "studio-cli";
    r.inputTokens = 10;
    r.outputTokens = 10;
    r.costMicros = 0;
    return r;
}

std::string head(const RunOut& r) { return "exit " + std::to_string(r.code) + " " + r.out.substr(0, 500); }

}  // namespace

MG_TEST_MAIN(budget_uncertainty_check) {
    Song song;
    // No session yet.
    auto none = song.run({"studio", "budget", "uncertainty", "--session", "s1"});
    EXPECT(none.code == 9 && none.errCode() == "studio.budget.no_session", "uncertainty without a session: " + head(none));

    // Open with limits and guards; guards are reported.
    auto opened = song.run({"studio", "budget", "set", "--session", "s1", "--max-requests", "4", "--breaker-threshold", "2"});
    EXPECT(opened.code == 0 && opened.result()["outcome"].asString() == "opened", "open with guards: " + head(opened));
    EXPECT(opened.result()["guards"]["breaker_threshold"].asInt() == 2, "guards in the result: " + head(opened));
    // An existing session keeps its limits; only its guards can change.
    auto again = song.run({"studio", "budget", "set", "--session", "s1", "--max-requests", "9"});
    EXPECT(again.code != 0 && again.errCode() == "ws.service.exists", "limits stay: " + head(again));
    auto guards = song.run({"studio", "budget", "set", "--session", "s1", "--max-call-cost-micros", "5000"});
    EXPECT(guards.code == 0 && guards.result()["outcome"].asString() == "guards_set", "guards only: " + head(guards));
    EXPECT(guards.result()["guards"]["breaker_threshold"].asInt() == 2 && guards.result()["guards"]["max_call_cost_micros"].asInt() == 5000,
           "the other guard is kept: " + head(guards));
    auto bad = song.run({"studio", "budget", "set", "--session", "s1", "--breaker-threshold", "1001"});
    EXPECT(bad.code != 0, "a threshold above 1000 is refused: " + head(bad));

    // Plan eligibility: 4 requests allowed, a plan of 6 fits 4; reserves nothing.
    auto plan = song.run({"studio", "budget", "check", "--session", "s1", "--prompt", "hello", "--calls", "6"});
    EXPECT(plan.code == 0 && plan.result()["outcome"].asString() == "admitted", "plan check: " + head(plan));
    EXPECT(plan.result()["eligibility"]["eligible"].asBool() == false && plan.result()["eligibility"]["calls_that_fit"].asInt() == 4 &&
               plan.result()["eligibility"]["binding_limit"].asString() == "requests",
           "plan eligibility: " + head(plan));
    auto zero = song.run({"studio", "budget", "check", "--session", "s1", "--prompt", "hello", "--calls", "0"});
    EXPECT(zero.code != 0, "a plan of 0 calls is refused: " + head(zero));
    {
        ws::ProviderBudgetLedger l(*song.store);
        auto u = l.usage("s1");
        EXPECT(u.ok() && u->attempts == 0, "check reserved nothing");
    }

    // Two failed-after-send calls open the breaker (threshold 2); budget check reports it.
    {
        ws::ProviderBudgetLedger l(*song.store);
        for (int i = 0; i < 2; ++i) {
            auto a = l.reserve(planted("s1"));
            EXPECT(a.ok(), "planted reserve");
            if (!a.ok()) continue;
            (void)l.markDispatched(a->id);
            ws::Settlement s;
            s.outcome = ws::SettleOutcome::FailedSent;
            s.failureCode = "mock.failure";
            EXPECT(l.settle(a->id, s).ok(), "planted settle");
        }
    }
    auto open = song.run({"studio", "budget", "check", "--session", "s1", "--prompt", "hello"});
    EXPECT(open.code == 0 && open.result()["outcome"].asString() == "refused" && open.result()["dimension"].asString() == "breaker",
           "breaker open: " + head(open));

    // The uncertainty view: the 2 failed calls, every other group empty.
    auto view = song.run({"studio", "budget", "uncertainty", "--session", "s1"});
    EXPECT(view.code == 0 && view.result()["groups"]["failed"]["count"].asInt() == 2, "view groups: " + head(view));
    for (const char* g : {"uncertain", "retained", "completed_no_result", "cancelled", "open"})
        EXPECT(view.result()["groups"][g]["count"].asInt() == 0, std::string("empty group ") + g + ": " + head(view));
    EXPECT(view.result()["groups"]["failed"]["charge"]["requests"].asInt() == 2, "failed charge: " + head(view));

    // The person resets the breaker; the next check is admitted.
    auto missing = song.run({"studio", "budget", "breaker-reset", "--session", "nosuch"});
    EXPECT(missing.code == 9 && missing.errCode() == "studio.budget.no_session", "reset of a missing session: " + head(missing));
    auto reset = song.run({"studio", "budget", "breaker-reset", "--session", "s1"});
    EXPECT(reset.code == 0 && reset.result()["outcome"].asString() == "reset", "reset: " + head(reset));
    auto closed = song.run({"studio", "budget", "check", "--session", "s1", "--prompt", "hello"});
    EXPECT(closed.code == 0 && closed.result()["outcome"].asString() == "admitted", "breaker closed: " + head(closed));

    if (g_failures) {
        std::printf("budget_uncertainty_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("budget_uncertainty_check: OK\n");
    return 0;
}
