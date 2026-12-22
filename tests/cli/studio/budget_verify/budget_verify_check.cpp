// MG-2725: cli.r8_452_budget_verify. `studio budget verify` checks a session's uncertain calls against stored proof and
// holds the rest; it sends nothing. Qt-free, in-memory song, planted mock ledger rows only; 0 outbound connections.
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
        (void)ws::WorkspaceService::create(*store, "Budget verify check");
        host.program = "budget_verify_check";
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

MG_TEST_MAIN(budget_verify_check) {
    Song song;
    auto none = song.run({"studio", "budget", "verify", "--session", "s1"});
    EXPECT(none.code == 9 && none.errCode() == "studio.budget.no_session", "verify without a session: " + head(none));
    auto opened = song.run({"studio", "budget", "set", "--session", "s1", "--max-requests", "10"});
    EXPECT(opened.code == 0, "open: " + head(opened));
    {
        ws::ProviderBudgetLedger l(*song.store);
        auto a = l.reserve(planted("s1"));
        EXPECT(a.ok() && l.markDispatched(a->id).ok(), "planted dispatch");
        EXPECT(l.recoverInterrupted().value() == 1, "planted crash");
    }
    auto v = song.run({"studio", "budget", "verify", "--session", "s1"});
    EXPECT(v.code == 0 && v.result()["sent"].asInt() == 0, "verify: " + head(v));
    EXPECT(v.result()["reconciled"].size() == 0 && v.result()["held"].size() == 1, "no proof: held: " + head(v));
    if (v.result()["held"].size() == 1)
        EXPECT(v.result()["held"].asArray()[0]["reason"].asString().find("no stored proof") != std::string::npos, "held reason: " + head(v));
    {
        ws::ProviderBudgetLedger l(*song.store);
        auto atts = l.attempts("s1");
        EXPECT(atts.ok() && atts->size() == 1 && atts->front().state == ws::AttemptState::Uncertain, "still uncertain");
    }
    if (g_failures) {
        std::printf("budget_verify_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("budget_verify_check: OK\n");
    return 0;
}
