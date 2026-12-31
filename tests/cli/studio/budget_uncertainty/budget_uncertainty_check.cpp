// MG-2529: cli.r8_256_budget_uncertainty. The studio budget commands over the ledger's guards: `budget set` takes the
// per-call cost ceiling and the breaker threshold (person, an existing session changes only its guards), `budget check
// --calls N` reports the read-only plan eligibility, `budget uncertainty` groups the attempts, and `budget breaker-reset`
// closes the breaker. `--retained-tokens N` of `budget check` and `provider send` counts the context that the provider keeps:
// a call that fits without N is refused with it, and the stored attempt holds N. Qt-free, in-memory song, mock profiles and planted ledger rows only; 0 outbound connections.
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
#include "studio_provider.h"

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
    RunOut run(std::vector<std::string> args, const st::Registry& registry = st::builtinRegistry()) {
        std::ostringstream out, err;
        std::istringstream in;
        RunOut r;
        args.push_back("--project");
        args.push_back("p");
        args.push_back("--json");
        r.code = st::run(args, host, out, err, in, registry);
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

// The early check of `studio song create` (launchRefusal), asked with a kept context: "budget check" gives its verdict here.
st::Registry earlyCheckRegistry() {
    st::Registry r;
    for (st::CommandRow row : st::builtinRegistry().rows()) {
        if (row.name == "budget check")
            row.handler = [](st::Invocation& inv) -> mg::Result<Json> {
                auto p = st::resolveProvider(inv.params["provider"].asString());
                if (!p.ok()) return p.error();
                const auto req = st::providerRequest(inv.params["prompt"].asString(), "studio-cli", 256);
                if (auto no = st::launchRefusal(inv, p.value(), req, inv.params["session"].asString(), inv.params["retained_tokens"].asInt())) return no->error;
                return mg::Error{"test.admitted", "the early check lets it through"};
            };
        r.add(row);
    }
    return r;
}

std::string head(const RunOut& r) { return "exit " + std::to_string(r.code) + " " + r.out.substr(0, 500); }

}  // namespace

MG_TEST_MAIN_ARGS(budget_uncertainty_check, int argc, char** argv) {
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

    // FR-011 (T021): the context that the provider keeps counts as input, in the check and in the send.
    if (argc < 2) {
        std::printf("usage: budget_uncertainty_check <ok.mock.json>\n");
        return 2;
    }
    const std::string mock = std::string("mock:") + argv[1];
    const auto probe = song.run({"studio", "budget", "check", "--session", "none", "--prompt", "hello"});
    const std::int64_t own = probe.result()["reservation"]["input_tokens"].asInt();
    EXPECT(own > 0 && !probe.result()["reservation"].contains("retained_context_tokens"), "without the option nothing is added: " + head(probe));
    const std::int64_t limit = 3 * own + 100;
    const std::string fits = std::to_string(limit - own), over = std::to_string(limit - own + 1);
    EXPECT(song.run({"studio", "budget", "set", "--session", "kept", "--max-input-tokens", std::to_string(limit)}).code == 0, "open the session");
    EXPECT(song.run({"studio", "consent", "record", "--scope", "mock", "--i-agree"}).code == 0, "consent for the mock");
    const auto check = [&](const std::string& n) {
        std::vector<std::string> args{"studio", "budget", "check", "--session", "kept", "--prompt", "hello"};
        if (!n.empty()) args.insert(args.end(), {"--retained-tokens", n});
        return song.run(args);
    };
    const auto send = [&](const std::string& n) {
        std::vector<std::string> args{"studio", "provider", "send", "--session", "kept", "--prompt", "hello", "--provider", mock};
        if (!n.empty()) args.insert(args.end(), {"--retained-tokens", n});
        return song.run(args);
    };
    const auto stored = [&] {
        std::vector<std::int64_t> kept;
        auto rd = song.store->read();
        if (!rd.ok()) return kept;
        auto budgets = rd.value()->sessionBudgets();
        if (!budgets.ok()) return kept;
        for (const auto& b : budgets.value())
            if (b.sessionLabel == "kept")
                if (auto all = rd.value()->providerAttempts(b.id); all.ok())
                    for (const auto& a : all.value()) {
                        EXPECT(a.reservedInputTokens == own, "the request's own input tokens stay apart");
                        kept.push_back(a.retainedContextTokens);
                    }
        return kept;
    };
    EXPECT(check("").result()["outcome"].asString() == "admitted", "it fits without the kept context: " + head(check("")));
    const auto just = check(fits);
    EXPECT(just.result()["outcome"].asString() == "admitted" && just.result()["reservation"]["input_tokens"].asInt() == own &&
               just.result()["reservation"]["retained_context_tokens"].asInt() == limit - own,
           "the last count that fits, named beside the input tokens: " + head(just));
    const auto tooMuch = check(over);
    EXPECT(tooMuch.code == 0 && tooMuch.result()["outcome"].asString() == "refused" && tooMuch.result()["dimension"].asString() == "input_tokens",
           "one more is refused: " + head(tooMuch));
    for (const char* n : {"-1", "1000000000001", "many"}) {
        EXPECT(check(n).code != 0, std::string("check refuses --retained-tokens ") + n);
        EXPECT(send(n).code != 0, std::string("send refuses --retained-tokens ") + n);
    }
    const auto notSent = send(over);
    EXPECT(notSent.code == 9 && notSent.errCode() == "studio.budget.exhausted", "the send is refused as the check said: " + head(notSent));
    EXPECT(stored().empty(), "nothing is stored by checks and refused sends");
    // MG-1379 and MG-2529 together: the early check counts the kept context as the reservation does, so a dry run and the
    // check before a draft refuse too, with the same code; with 0 kept tokens the same budget is enough.
    const auto dry = [&](const std::string& n) {
        return song.run({"studio", "provider", "send", "--session", "kept", "--prompt", "hello", "--provider", mock, "--retained-tokens", n, "--dry-run"});
    };
    const auto branches = [&] {
        auto rd = song.store->read();
        auto all = rd.ok() ? rd.value()->branches() : mg::Result<std::vector<ws::BranchRecord>>(rd.error());
        return all.ok() ? static_cast<int>(all->size()) : -1;
    };
    const int before = branches();
    const auto dryNo = dry(over);
    EXPECT(dryNo.code == 9 && dryNo.errCode() == "studio.budget.exhausted", "the dry run is refused as the send is: " + head(dryNo));
    const auto dryYes = dry("0");
    EXPECT(dryYes.code == 0 && dryYes.result()["outcome"].asString() == "would_send", "with 0 kept tokens the dry run would send: " + head(dryYes));
    const st::Registry early = earlyCheckRegistry();
    const auto ask = [&](const std::string& n) {
        return song.run({"studio", "budget", "check", "--session", "kept", "--prompt", "hello", "--provider", mock, "--retained-tokens", n}, early).errCode();
    };
    EXPECT(ask(over) == "studio.budget.exhausted", "the check before a draft counts the kept context: " + ask(over));
    EXPECT(ask(fits) == "test.admitted" && ask("0") == "test.admitted", "the check before a draft lets through what fits: " + ask(fits) + ", " + ask("0"));
    EXPECT(before > 0 && branches() == before, "no draft branch comes from a refusal or a dry run");
    EXPECT(stored().empty(), "nothing is reserved by the early check or a dry run");

    const auto sent = send("40");
    EXPECT(sent.code == 0 && sent.result()["outcome"].asString() == "sent" && sent.result()["retained_context_tokens"].asInt() == 40,
           "sent, and the answer names the count: " + head(sent));
    const auto plain = send("");
    EXPECT(plain.code == 0 && plain.result()["outcome"].asString() == "sent" && !plain.result().contains("retained_context_tokens"),
           "without the option the answer is as before: " + head(plain));
    EXPECT((stored() == std::vector<std::int64_t>{40, 0}), "the stored attempts hold the count");

    if (g_failures) {
        std::printf("budget_uncertainty_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("budget_uncertainty_check: OK\n");
    return 0;
}
