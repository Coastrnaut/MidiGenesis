// MG-2518: cli.r8_245_handoff_show. `studio handoff show` lists the handoffs the person approved in a session, read-only.
// Qt-free, in-memory song with the MG-367 session fixture and one applied handoff to a planted provider profile; nothing is sent anywhere.
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/provider_handoff.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"
#include "../../../core_standalone/session_mode_fixture.h"

using mg::Json;
namespace st = mg::studio;
namespace ws = mg::ws;
namespace orch = mg::orch;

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
        (void)ws::WorkspaceService::create(*store, "Handoff show check");
        host.program = "handoff_show_check";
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

MG_TEST_MAIN(handoff_show_check) {
    Song song;
    ws::IdGenerator ids;
    ws::SessionId sid;
    {
        auto svc = ws::WorkspaceService::open(*song.store);
        EXPECT(svc.ok(), "open");
        auto person = ws::DocumentBridge::attach(svc.value());
        EXPECT(person.ok() && person.value().edit(mgtest::modeSong(), "seed").ok(), "seed");
        orch::SessionService sessions(*song.store, ids, mgtest::StepClock{});
        auto s = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
        EXPECT(s.ok(), "session");
        sid = s.value();
        const std::string role = sessions.load(sid).value().task("bass@s01")->record.role;
        ws::ProviderBudgetLedger ledger(*song.store, ids);
        ws::BudgetLimitValues limits;
        limits.maxRequests = 10;
        EXPECT(ledger.openSession("song-1", limits).ok(), "budget");
        // The bass tasks start offline: hand them to a planted provider profile (no provider exists here; nothing is sent).
        const orch::HandoffTarget target{"pp_00112233aabbccdd", "planted test profile", "test-model"};
        auto applied = orch::applyHandoff(svc.value(), sessions, orch::HandoffScope{sid, role, {}}, target, "song-1", true,
                                          orch::TaskActor::user(), ids);
        EXPECT(applied.ok() && applied->approval, "handoff applied");
    }
    const std::uint64_t seqBefore = song.store->read().value()->maxSequence().value();
    auto shown = song.run({"studio", "handoff", "show", "--session", sid.str()});
    EXPECT(shown.code == 0, "show: " + shown.out);
    const Json& list = shown.result()["approvals"];
    EXPECT(shown.result()["session"].asString() == sid.str() && list.isArray() && list.size() == 1, "one approval: " + shown.out);
    if (list.isArray() && list.size() == 1) {
        const Json& a = list.asArray()[0];
        EXPECT(a["schema"].asString() == "mg.handoff.approval/1" && a["actor"].asString() == "user", "approval fields: " + shown.out);
        EXPECT(a["scope"]["target"]["profile"].asString() == "pp_00112233aabbccdd" && a["scope"]["moved"].size() >= 1, "scope: " + shown.out);
        EXPECT(mg::sha256Hex(a["scope"].dump()) == a["scope_sha256"].asString(), "the scope hash holds");
    }
    EXPECT(song.store->read().value()->maxSequence().value() == seqBefore, "reads only");
    auto again = song.run({"studio", "handoff", "show", "--session", sid.str()});
    EXPECT(again.out == shown.out, "byte-identical rerun");
    auto bad = song.run({"studio", "handoff", "show", "--session", "nosuch"});
    EXPECT(bad.code == 2 && bad.errCode() == "studio.usage.session", "not a session id: " + bad.out);
    auto unknown = song.run({"studio", "handoff", "show", "--session", ids.next<ws::IdKind::Session>().value().str()});
    EXPECT(unknown.code == 7 && unknown.errCode() == "orch.session.not_found", "unknown session: " + unknown.out);
    if (g_failures) {
        std::printf("handoff_show_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("handoff_show_check: OK\n");
    return 0;
}
