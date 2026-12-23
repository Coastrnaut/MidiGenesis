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
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/provider_handoff.h"
#include "midigenesis/orchestration/result_ingestion.h"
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

// FR-012: a result row shows the handoff block equal to its approval and never the route the task moved away from.
std::string resultVerdict(const Json& row, const Json& approval) {
    const Json& p = row["provenance"];
    if (!p.contains("handoff")) return "the result has no handoff block";
    const Json& h = p["handoff"];
    if (h["approval"].asString() != approval["approval"].asString()) return "the handoff block names another approval";
    if (h["scope_sha256"].asString() != approval["scope_sha256"].asString()) return "the scope hash differs from the approval";
    for (const auto& m : approval["scope"]["moved"].asArray()) {
        if (m["task"].asString() != row["task"].asString()) continue;
        if (h["assignment_version"].asInt() != m["assignment_version"].asInt()) return "the assignment version differs";
        if (p["providerProfile"].asString() == m["from_profile"].asString()) return "the old route is named";
    }
    if (p["providerProfile"].asString() != approval["scope"]["target"]["profile"].asString()) return "the route is not the approved target";
    return "";
}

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
        // One stamped result of the first moved task, and one planted result on the old route without the stamp.
        if (applied.ok() && applied->approval && !applied->approval->moved.empty()) {
            const orch::HandoffApproval& a = *applied->approval;
            const orch::HandoffMovedTask& m = a.moved.front();
            auto base = svc.value().snapshot("main");
            EXPECT(base.ok(), "base");
            auto store = [&](int pitch, orch::CandidateProvenance prov) {
                orch::NotePatch patch;
                patch.add = {orch::NoteAdd{"Bass", pitch, 960, 240, 90}};
                const auto accepted = orch::checkNotePatch(base.value().envelope.score, orch::IngestScope::bars(role, 1, 4, {"Bass"}), patch);
                return orch::storeIngestedCandidate(svc.value(), ids, m.task, prov, base.value(), accepted, ws::UtcTime{1765670400000});
            };
            orch::CandidateProvenance stamped{role, a.targetProfile, a.targetModel, false, "", orch::HandoffStamp{a.approval, m.assignmentVersion, a.scopeSha256}};
            EXPECT(store(40, stamped).ok(), "stamped result stored");
            orch::CandidateProvenance oldRoute{role, m.fromProfile, "old-model", false, "", std::nullopt};
            EXPECT(store(41, oldRoute).ok(), "planted unstamped result stored");
        }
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
        // The results of the moved task: the stamped one passes, the planted one on the old route is rejected.
        const Json& results = shown.result()["results"];
        EXPECT(results.isArray() && results.size() == 2, "two results: " + shown.out);
        int pass = 0, rejected = 0;
        if (results.isArray())
            for (const auto& row : results.asArray()) {
                EXPECT(row["approval"].asString() == a["approval"].asString() && !row["record_hash"].asString().empty(), "result row: " + row.dump());
                (resultVerdict(row, a).empty() ? pass : rejected) += 1;
            }
        EXPECT(pass == 1 && rejected == 1, "one stamped result passes, the planted one is rejected");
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
