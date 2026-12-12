// MG-1236 Qt-free check core.workspace_plan_origin: a version compiled from an MGL plan that a provider exchange wrote
// records that exchange's model label and audit id (revision metadata and the history index), a plan the person typed
// records none (never the label of an earlier exchange), and invalid audit references or origins are refused with
// nothing stored.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/workspace/history_search.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/provider_audit.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;
namespace ai = mg::ai;

const char* kProviderPlan =
    "MGL 1\nCOMPOSITION \"Origin\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
const char* kTypedPlan =
    "MGL 1\nCOMPOSITION \"Origin\"\nPPQ 96\nTEMPO 92\nKEY A_MINOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { Am | F | C | G }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

// A mock of Claude that answers with an MGL plan.
class MockClaude : public ai::ModelProvider {
public:
    std::string name() const override { return "mock:claude"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        if (fail) return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Overloaded, "http.529", "overloaded", 529));
        ai::StructuredResponse r;
        r.ok = true;
        r.text = kProviderPlan;
        r.providerName = name();
        r.isMock = true;
        r.model = "claude-mock-opus";
        r.stopReason = ai::StopReason::EndTurn;
        return r;
    }
    bool fail = false;
};

ai::StructuredRequest planRequest() {
    ai::StructuredRequest r;
    r.model = "claude-mock-opus";
    r.system = "write an MGL plan";
    r.turns.push_back(ai::ChatTurn{"user", "a short song", {}, {}});
    r.maxTokens = 512;
    return r;
}

std::int64_t audited(ProviderAuditLog& log, MockClaude& p, std::string* answer) {
    auto resp = p.send(planRequest());
    if (answer) *answer = resp.text;
    auto seq = log.append(auditEntryFromExchange(AuditBinding{"song", "composer", "prof_mock"}, p, planRequest(), resp, std::nullopt, utcNow()));
    return seq.ok() ? seq.value() : -1;
}

const HistoryEntry* entryOf(const HistoryIndex& index, const RevisionId& id) {
    for (const auto& e : index.entries())
        if (e.revision == id) return &e;
    return nullptr;
}

int run() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "origin").take();
    auto bridge = DocumentBridge::attach(svc).take();
    ProviderAuditLog log(store);
    MockClaude claude;
    std::string plan;
    const std::int64_t okRow = audited(log, claude, &plan);
    CHECK(okRow >= 1 && plan == kProviderPlan);
    claude.fail = true;
    const std::int64_t failedRow = audited(log, claude, nullptr);
    CHECK(failedRow > okRow);
    auto versions = [&] { return svc.history("main", 100).value().size(); };

    // Refusals: unknown row, a failed exchange. Nothing is compiled.
    const std::size_t before = versions();
    CompileRequest bad{plan, 5, bridge.token(), "compile"};
    bad.planAuditId = okRow + 100;
    CHECK(CODE(compilePlan(bridge, bad), "ws.plan.audit"));
    bad.planAuditId = failedRow;
    CHECK(CODE(compilePlan(bridge, bad), "ws.plan.audit"));
    CHECK(versions() == before);

    // AC-1: the provider's plan compiled with its audit id records the model label and the id.
    CompileRequest req{plan, 5, bridge.token(), "compile the model's plan"};
    req.planAuditId = okRow;
    auto compiled = compilePlan(bridge, req);
    CHECK(compiled.ok());
    auto meta = svc.revisionMetadata(compiled->revision.str());
    CHECK(meta.ok() && meta->operation == "mgl_compile" && meta->author == "user");
    CHECK(meta->planOrigin.has_value() && meta->planOrigin->model == "claude-mock-opus" && meta->planOrigin->auditId == okRow);

    // AC-2: a plan the person typed records no origin, although the last exchange named a model.
    CompileRequest typed{kTypedPlan, 5, bridge.token(), "compile the typed plan"};
    auto own = compilePlan(bridge, typed);
    CHECK(own.ok());
    auto ownMeta = svc.revisionMetadata(own->revision.str());
    CHECK(ownMeta.ok() && ownMeta->operation == "mgl_compile" && !ownMeta->planOrigin.has_value());

    // The history index (what the studio history JSON prints) shows the same facts.
    auto index = HistoryIndex::build(svc);
    CHECK(index.ok());
    const HistoryEntry* withModel = entryOf(index.value(), compiled->revision);
    const HistoryEntry* withoutModel = entryOf(index.value(), own->revision);
    CHECK(withModel && withModel->planOrigin && withModel->planOrigin->model == "claude-mock-opus" && withModel->planOrigin->auditId == okRow);
    CHECK(withoutModel && !withoutModel->planOrigin);

    // The service refuses an origin on another kind, and an invalid origin; nothing stored.
    auto head = svc.snapshot("main").value();
    ChangeRequest manual;
    manual.branch = "main";
    manual.baseToken = head.token.str();
    manual.proposed = head.envelope;
    manual.proposed.score.title = "Origin edited";
    manual.kind = ChangeKind::ManualEdit;
    manual.reason = "edit";
    manual.planOrigin = PlanOrigin{"claude-mock-opus", okRow};
    const std::size_t mid = versions();
    CHECK(CODE(svc.commit(manual, Actor::user()), "ws.service.plan_origin"));
    CHECK(!validatePlanOrigin(PlanOrigin{"sk-ant-secret", 1}).ok());
    CHECK(!validatePlanOrigin(PlanOrigin{"model label", 1}).ok());
    CHECK(!validatePlanOrigin(PlanOrigin{"claude-mock-opus", 0}).ok());
    CHECK(validatePlanOrigin(PlanOrigin{"claude-mock-opus", 1}).ok());
    CHECK(versions() == mid);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_plan_origin_check) {
    if (run() != 0) return 1;
    std::puts("workspace_plan_origin_check: OK");
    return 0;
}
