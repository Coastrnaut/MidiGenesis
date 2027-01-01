// MG-1338 (CAP-0052 AC-3): `studio budget show` names role budgets that are one role written in two ways (upper and lower case, or
// spaces around the name). In process, songs in memory, 0 outbound connections. A view without the check fails "one diagnostic".
#include "mg_test_main.h"

#include <cstdio>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/role_budget_diagnostics.h"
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

struct Song {
    std::shared_ptr<ws::MemoryWorkspaceStore> store = std::make_shared<ws::MemoryWorkspaceStore>();
    st::Host host;
    Song() {
        if (!ws::WorkspaceService::create(*store, "Duplicate role check").ok()) std::printf("FAIL create\n");
        host.program = "studio_budget_duplicate_role_check";
        auto s = store;
        host.openProject = [s](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
            st::ProjectAccess a;
            a.store = s;
            return a;
        };
    }
    void budgets(const std::string& session, const std::vector<std::string>& roles) {
        ws::ProviderBudgetLedger ledger(*store);
        ws::BudgetLimitValues limits;
        limits.maxRequests = 10;
        EXPECT(ledger.openSession(session, limits).ok(), "open " + session);
        for (const auto& r : roles) EXPECT(ledger.setRoleBudget(session, r, limits).ok(), "role budget '" + r + "'");
    }
    std::string rows() {
        ws::ProviderBudgetLedger ledger(*store);
        std::string out = std::to_string(store->read().value()->events(100000).value().size());
        for (const char* s : {"pair", "single", "secret"}) {
            const auto all = ledger.roleBudgets(s);
            for (const auto& b : all.value()) out += "|" + b.id.str() + b.role;
        }
        return out;
    }
    int show(std::vector<std::string> more, Json& result, std::string& text) {
        std::ostringstream out, err;
        std::istringstream in;
        std::vector<std::string> args{"studio", "budget", "show"};
        args.insert(args.end(), more.begin(), more.end());
        for (const char* a : {"--project", "p", "--json"}) args.push_back(a);
        const int code = st::run(args, host, out, err, in);
        text = out.str();
        auto j = Json::parse(text);
        result = j.ok() ? j.value()["result"] : Json();
        return code;
    }
};
}  // namespace

MG_TEST_MAIN_ARGS(studio_budget_duplicate_role_check, int, char**) {
    // The rule: only upper and lower case and spaces around the name fold.
    EXPECT(ws::foldRoleKey("  Lead_Composer ") == "lead_composer", "case and outer spaces fold");
    EXPECT(ws::foldRoleKey("lead composer") != ws::foldRoleKey("lead_composer"), "a space inside the name does not");

    Song song;
    song.budgets("pair", {"Lead_Composer ", "bass_specialist", "lead_composer", "LEAD_COMPOSER"});
    song.budgets("single", {"lead composer", "lead_composer"});
    song.budgets("secret", {"sk-planted-1", "SK-planted-1"});
    const std::string before = song.rows();
    Json r;
    std::string text;
    EXPECT(song.show({}, r, text) == 0, "the exit status stays 0: " + text.substr(0, 400));
    EXPECT(r["sessions"].size() == 3, "three sessions");
    for (const auto& s : r["sessions"].asArray()) {
        const std::string label = s["label"].asString();
        EXPECT(s["diagnostics"].isArray(), label + ": there is a list");
        if (label == "single") EXPECT(s["diagnostics"].size() == 0, "no diagnostic for different roles: " + s["diagnostics"].dump());
        if (label == "pair") {
            EXPECT(s["diagnostics"].size() == 1, "one diagnostic for the one group: " + s["diagnostics"].dump());
            if (s["diagnostics"].size() != 1) continue;
            const Json& d = s["diagnostics"].asArray()[0];
            EXPECT(d["code"].asString() == "studio.budget.duplicate_role" && d["session"].asString() == "pair" && d["key"].asString() == "lead_composer", "code, session and key: " + d.dump());
            EXPECT(d["roles"].dump() == R"(["LEAD_COMPOSER","Lead_Composer ","lead_composer"])", "every role of the group as it is stored: " + d["roles"].dump());
            EXPECT(d["message"].asString() == "The budgets of \"LEAD_COMPOSER\", \"Lead_Composer \", \"lead_composer\" differ only in upper and lower case or in spaces around the name, "
                                              "so session \"pair\" holds 3 limits for one role. Nothing was changed.",
                   "the message: " + d["message"].asString());
        }
        if (label == "secret") EXPECT(s["diagnostics"].size() == 1, "the pair that looks like a key is named too");
    }
    EXPECT(text.find("planted-1") == std::string::npos && text.find("(not shown)") != std::string::npos, "a role that looks like a key isn't printed");
    EXPECT(song.show({"--session", "pair"}, r, text) == 0 && r["sessions"].size() == 1 && r["sessions"].asArray()[0]["diagnostics"].size() == 1, "the same for one session");
    std::ostringstream words, err;
    std::istringstream in;
    EXPECT(st::run({"studio", "budget", "show", "--project", "p"}, song.host, words, err, in) == 0, "without --json the exit status is 0 too");
    EXPECT(words.str().find("so session \\\"pair\\\" holds 3 limits for one role. Nothing was changed.") != std::string::npos,
           "the person reads the message without --json: " + words.str().substr(0, 600));
    EXPECT(words.str().find("planted-1") == std::string::npos, "a role that looks like a key isn't printed there either");
    EXPECT(song.rows() == before, "no budget was changed, joined or removed");

    if (g_failures) return 1;
    std::printf("studio_budget_duplicate_role_check: OK\n");
    return 0;
}
