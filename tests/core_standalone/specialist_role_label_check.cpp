// MG-3843 Qt-free check (core.mg3843_specialist_role_label): the five generation specialists of the AI song session (form,
// melody, bass, rhythm, orchestrator; runSpecialist, MG-614) send provider requests that carry their MG-833 role label;
// the song's provider ledger records name that role; the role run summary finds a cut request by the label alone; the
// label leaves the request hash unchanged and an offline run sends nothing; a planted empty label is caught.
// Scripted mock providers only (protocol tests, not real models); nothing leaves the machine, 0 USD.
#include "mg_test_main.h"

#include <atomic>
#include <cstdio>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role_run_report.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kAnswer = R"j({"commentary":"mock commentary (scripted, not a real model)"})j";
constexpr int kAnswerTokens = 100;
constexpr const char* kLabel = "studio 2026-12-21 00:00:00Z";

const std::vector<std::string>& generationRoles() {
    static const std::vector<std::string> r = {"form_specialist", "melody_specialist", "bass_specialist", "rhythm_specialist", "orchestrator"};
    return r;
}

// Keeps every request; `cutRole`'s first request (found by its label only) stops at max_tokens with half an answer.
class LabelMock : public ai::ModelProvider {
public:
    std::string name() const override { return "role-label-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = ai::ProviderKind::Mock;
        c.remote = false;
        c.requiresConsent = false;
        c.requiresCredential = false;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        seen.push_back(req);
        const bool cut = !cutRole.empty() && req.role == cutRole && ++cutSeen == 1;
        ai::StructuredResponse r;
        r.ok = true;
        r.providerName = name();
        r.isMock = true;
        r.model = "mock-model";
        if (cut) {
            r.text = std::string(kAnswer).substr(0, 20);
            r.stopReason = ai::StopReason::MaxTokens;
            r.stopReasonRaw = "max_tokens";
        } else {
            r.text = kAnswer;
            r.stopReason = ai::StopReason::EndTurn;
            r.stopReasonRaw = "end_turn";
        }
        r.usage = {50, kAnswerTokens, 0, 0, true};
        return r;
    }
    std::string cutRole;
    int cutSeen = 0;
    std::vector<ai::StructuredRequest> seen;
};

// The label check: the requests whose role label is empty or not the expected role.
std::vector<std::string> unlabelled(const std::vector<ai::StructuredRequest>& reqs, const std::string& expected) {
    std::vector<std::string> bad;
    for (std::size_t i = 0; i < reqs.size(); ++i)
        if (reqs[i].role.empty() || reqs[i].role != expected) bad.push_back("request " + std::to_string(i + 1) + " role '" + reqs[i].role + "'");
    return bad;
}

mgl::Project project() {
    mgl::Project p;
    auto parsed = mgl::parseText(
        "MGL 1\nCOMPOSITION \"Role label check\"\nPPQ 96\nTEMPO 110\nKEY A_MINOR\nMETER 4/4\n"
        "SECTION VERSE 8 BARS\nSECTION CHORUS 8 BARS\nHARMONY main { Am | F | C | G }\n"
        "TRACK LEAD { ENGINE contour_arch; ROLE LEAD }\nTRACK BASS { ENGINE bass_octave; ROLE BASS }\n"
        "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\nTRACK PAD { ENGINE pad_voice_led; ROLE PAD }\n");
    if (!parsed.document) return p;
    p.plan = *parsed.document;
    auto compiled = mgl::compile(p.plan);
    if (compiled.composition) p.score = *compiled.composition;
    return p;
}

ProviderBudget budget() {
    ProviderBudget b;
    b.maxCalls = 4;
    b.maxOutputTokens = 1024;
    return b;
}

// US1 scenario 1 + FR-004: every request of each specialist carries its label; the label is not part of the hash.
void labelCases() {
    auto st = CompositionState::create(project());
    const auto snap = st.state->current();
    for (const auto& role : generationRoles()) {
        LabelMock mock;
        RoleContext ctx;
        ctx.snapshot = snap;
        ctx.provider = &mock;
        ctx.budget = budget();
        const auto out = runSpecialist(role, *snap, ctx, 7);
        check(!mock.seen.empty(), role + " sends at least one request");
        const auto bad = unlabelled(mock.seen, role);
        for (const auto& b : bad) std::printf("unlabelled %s: %s\n", role.c_str(), b.c_str());
        check(bad.empty(), role + " requests all carry the role label");
        check(out.provenance.role == role, role + " provenance names the role");
        for (const auto& r : mock.seen) {
            ai::StructuredRequest cleared = r;
            cleared.role.clear();
            check(ai::requestHash(r) == ai::requestHash(cleared), role + " label leaves the request hash unchanged");
        }
        // Offline: nothing is sent.
        LabelMock idle;
        RoleContext off;
        off.snapshot = snap;
        off.budget = budget();
        (void)runSpecialist(role, *snap, off, 7);
        check(idle.seen.empty(), role + " offline sends nothing");
    }
    // Not a specialist role: nothing sent, no label.
    LabelMock mock;
    RoleContext ctx;
    ctx.snapshot = snap;
    ctx.provider = &mock;
    ctx.budget = budget();
    const auto out = runSpecialist("no_such_role", *snap, ctx, 7);
    check(mock.seen.empty() && out.provenance.role.empty(), "not a specialist role: nothing sent, no label");
}

// US1 scenario 2: the provider ledger record of each specialist's request names its role.
void recordCases() {
    auto st = CompositionState::create(project());
    const auto snap = st.state->current();
    for (const auto& role : generationRoles()) {
        auto mem = std::make_shared<ws::MemoryWorkspaceStore>();
        check(ws::WorkspaceService::create(*mem, "role label").ok(), "song created");
        LabelMock mock;
        ws::OpenOnUseBudgetPort port([mem]() -> Result<std::shared_ptr<ws::WorkspaceStore>> { return std::shared_ptr<ws::WorkspaceStore>(mem); }, kLabel);
        ws::PersistentBudgetProvider recorded(mock, port, ws::BudgetBinding{kLabel, "composer_session", "mock", "mock-model"});
        RoleContext ctx;
        ctx.snapshot = snap;
        ctx.provider = &recorded;
        ctx.budget = budget();
        (void)runSpecialist(role, *snap, ctx, 7);
        auto atts = ws::ProviderBudgetLedger(*mem).attempts(kLabel);
        check(atts.ok() && !atts.value().empty(), role + " has provider records");
        int named = 0, other = 0;
        if (atts.ok())
            for (const auto& a : atts.value()) (a.role == role ? named : other) += 1;
        if (other) std::printf("records of %s: %d named, %d other\n", role.c_str(), named, other);
        check(named >= 1 && other == 0, role + " records are found by the role label");
    }
}

// US1 scenario 3: a session whose bass request is cut, found by the label alone, gives the summary line.
void summaryCase() {
    auto st = CompositionState::create(project());
    LabelMock mock;
    mock.cutRole = "bass_specialist";
    SessionConfig cfg;
    cfg.roles = aiSongSessionRoles();
    cfg.provider = &mock;
    cfg.seed = 7;
    cfg.budget.maxSteps = 16;
    cfg.budget.providerCallsPerSession = 32;
    cfg.budget.outputTokensPerSession = 8192;
    Coordinator coord(*st.state, cfg);
    coord.run();
    check(mock.cutSeen >= 1, "the bass specialist's request was found by its label");
    const Json s = roleRunSummary(coord.roleOutcomes(), false);
    int bassLines = 0;
    for (const auto& l : s["lines"].asArray()) bassLines += l.asString() == "bass: truncated, fallback used" ? 1 : 0;
    check(bassLines == 1, "summary says 'bass: truncated, fallback used' once");
    std::set<std::string> empty;
    for (const auto& r : mock.seen)
        if (r.role.empty()) empty.insert(r.system.substr(0, 40));
    for (const auto& e : empty) std::printf("session request without label: %s\n", e.c_str());
    check(empty.empty(), "every session request carries a role label");
}

// US2: a planted empty label is caught.
void plantedCase() {
    std::vector<ai::StructuredRequest> reqs(3);
    for (auto& r : reqs) r.role = "melody_specialist";
    reqs[1].role.clear();
    const auto bad = unlabelled(reqs, "melody_specialist");
    check(bad.size() == 1 && bad.front().rfind("request 2 ", 0) == 0, "the planted empty label is reported");
}
}  // namespace

MG_TEST_MAIN(specialist_role_label_check) {
    labelCases();
    recordCases();
    summaryCase();
    plantedCase();
    if (failures) {
        std::printf("mg3843_specialist_role_label_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("mg3843_specialist_role_label_check: OK\n");
    return 0;
}
