// MG-834 (R6-258): core.r6_approval_provenance (RP-178 F5-08). Each composer-session proposal names its author: the
// provider (name, model, mock flag) only when the proposal's content came from the provider's answer, "offline engine"
// for every proposal the offline engines made (also after the provider budget is spent or when the provider only wrote
// commentary) and "person" for a caller's submission; an approval records that author (profile "offline" for the
// offline engine, never the session's provider). Scripted mock provider only (protocol test, not a real model),
// Qt-free, in-memory workspace, no network, 0 USD.
#include "mg_test_main.h"

#include <cstdio>
#include <memory>
#include <string>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/theorist.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;

#define AP_CHECK(x) do { if (!(x)) { std::printf("r6_approval_provenance_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

const char* kFixture =
    "MGL 1\nCOMPOSITION \"Provenance fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";

std::unique_ptr<orch::CompositionState> makeState() {
    auto r = mgl::parseText(kFixture);
    if (!r.ok()) return nullptr;
    mgl::Project p;
    p.plan = *r.document;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) return nullptr;
    p.score = *c.composition;
    auto s = orch::CompositionState::create(std::move(p));
    return s.ok() ? std::move(s.state) : nullptr;
}

ai::ProviderCapabilities mockCaps() {
    auto c = ai::claudeCapabilities();
    c.kind = ai::ProviderKind::Mock;
    c.remote = false;
    c.requiresConsent = false;
    c.requiresCredential = false;
    c.toolUse = false;  // single-request role path
    return c;
}

ai::StructuredResponse answer(std::string text) {
    ai::StructuredResponse r;
    r.text = std::move(text);
    r.stopReason = ai::StopReason::EndTurn;
    r.isMock = true;
    r.usage.reported = true;
    r.usage.inputTokens = 100;
    r.usage.outputTokens = 20;
    return r;
}

// The lead composer's suggestion (form and narrative) followed by role commentary answers.
ai::ScriptedModelProvider scripted() {
    return ai::ScriptedModelProvider(
        "scripted-mock", mockCaps(),
        {answer(R"({"form":[{"type":"intro","weight":1},{"type":"verse","weight":2},{"type":"chorus","weight":2},{"type":"outro","weight":1}],)"
                R"("energy_shape":"arch","narrative":["Opens quietly.","States the idea.","Lifts the hook.","Settles."]})"),
         answer(R"({"commentary":"Symbolic findings summarized."})")});
}

bool allOffline(const orch::Coordinator& c, const std::string& exceptId = {}) {
    for (const auto& p : c.proposals())
        if (p.id != exceptId && p.author.kind != orch::ProposalAuthorKind::OfflineEngine) return false;
    return true;
}

}  // namespace

MG_TEST_MAIN(r6_approval_provenance_check) {
    // (1) AI session with a provider budget of one call: the plan is the provider's, everything later is offline.
    {
        auto st = makeState();
        AP_CHECK(st);
        auto mock = scripted();
        orch::SessionConfig cfg;
        orch::CompositionBrief brief;
        brief.genre = "pop";
        brief.durationSeconds = 40;
        cfg.brief = brief;
        cfg.provider = &mock;
        cfg.model = "scripted-model-1";
        cfg.budget.providerCallsPerSession = 1;
        orch::Coordinator c(*st, cfg);
        AP_CHECK(c.run() == orch::SessionStatus::AwaitingApproval);
        AP_CHECK(mock.calls() == 1);
        const orch::SessionProposal* plan = nullptr;
        for (const auto& p : c.proposals())
            if (p.role == orch::kLeadComposerRole) plan = &p;
        AP_CHECK(plan && !plan->pendingId.empty());
        AP_CHECK(plan->author.kind == orch::ProposalAuthorKind::Provider);
        AP_CHECK(plan->author.mock);
        AP_CHECK(plan->author.provider == "scripted-mock");
        AP_CHECK(plan->author.label().find("scripted-mock") != std::string::npos);
        const auto planRef = orch::approvalProviderRef(plan->author, "mock", "session-model");
        AP_CHECK(planRef && planRef->profile == "mock");  // a mock stays labelled as the mock profile, never a real model
        std::string base;
        for (const auto& i : st->pending())
            if (i.id == plan->pendingId) base = i.baseRevision;
        AP_CHECK(st->approve({plan->pendingId, base, orch::kUserAuthor}).ok());
        const std::string planId = plan->id;
        c.run();
        AP_CHECK(mock.calls() == 1);  // the budget is spent: every later role ran offline
        std::size_t later = 0;
        for (const auto& p : c.proposals())
            if (p.id != planId) ++later;
        AP_CHECK(later >= 1);
        AP_CHECK(allOffline(c, planId));
        for (const auto& p : c.proposals()) {
            if (p.id == planId) continue;
            const auto ref = orch::approvalProviderRef(p.author, "mock", "session-model");
            AP_CHECK(ref && ref->profile == "offline" && ref->model == "offline-engine");
            AP_CHECK(p.author.label() == "offline engine");
        }
        const Json j = c.toJson();
        AP_CHECK(j.dump().find("\"author\"") != std::string::npos);
    }
    // (2) The provider is consulted for commentary only: the proposals are still the offline engines'.
    {
        auto st = makeState();
        AP_CHECK(st);
        ai::ScriptedModelProvider mock("scripted-mock", mockCaps(), {answer(R"({"commentary":"Symbolic findings summarized."})")});
        orch::SessionConfig cfg;
        cfg.provider = &mock;
        orch::Coordinator c(*st, cfg);
        c.run();
        AP_CHECK(mock.calls() >= 1);
        AP_CHECK(!c.proposals().empty());
        AP_CHECK(allOffline(c));
    }
    // (3) No provider at all: offline engine.
    {
        auto st = makeState();
        AP_CHECK(st);
        orch::Coordinator c(*st, {});
        c.run();
        AP_CHECK(!c.proposals().empty());
        AP_CHECK(allOffline(c));
    }
    // (4) A caller's submission is the person's.
    {
        auto st = makeState();
        AP_CHECK(st);
        orch::Coordinator c(*st, {});
        auto req = orch::requestOn(*st->current(), orch::kMusicTheoristRole, orch::ChangeKind::Transaction);
        mgl::TxOp o;
        o.kind = mgl::TxOpKind::AdjustTrack;
        o.track = "LEAD";
        o.velocityOffset = -4;
        req.transaction.ops = {o};
        const std::string id = c.submit(orch::kMusicTheoristRole, req, "softer lead");
        AP_CHECK(!id.empty());
        bool found = false;
        for (const auto& p : c.proposals()) {
            if (p.id != id) continue;
            found = true;
            AP_CHECK(p.author.kind == orch::ProposalAuthorKind::Person);
            AP_CHECK(p.author.label() == "person");
            AP_CHECK(!orch::approvalProviderRef(p.author, "claude", "m").has_value());
        }
        // queued proposals join at the next merge; run once to merge them
        if (!found) {
            c.run();
            for (const auto& p : c.proposals())
                if (p.id == id) {
                    found = true;
                    AP_CHECK(p.author.kind == orch::ProposalAuthorKind::Person);
                    AP_CHECK(!orch::approvalProviderRef(p.author, "claude", "m").has_value());
                }
        }
        AP_CHECK(found);
    }
    // (5) A provider-made proposal records the session profile and the author's model (session model when unreported).
    {
        orch::ProposalAuthor a;
        a.kind = orch::ProposalAuthorKind::Provider;
        a.provider = "claude-messages";
        a.model = "";
        auto ref = orch::approvalProviderRef(a, "claude", "claude-opus-x");
        AP_CHECK(ref && ref->profile == "claude" && ref->model == "claude-opus-x");
        a.model = "claude-opus-y";
        ref = orch::approvalProviderRef(a, "claude", "claude-opus-x");
        AP_CHECK(ref && ref->model == "claude-opus-y");
    }
    // (6) The approval stores the author with the version: an offline-engine change in an AI session is "offline".
    {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "prov", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        auto st = makeState();
        AP_CHECK(st);
        AP_CHECK(person.edit(st->current()->project.score, "seed").ok());
        orch::ProposalAuthor offline;  // default: offline engine
        Composition changed = st->current()->project.score;
        AP_CHECK(!changed.tracks.empty() && !changed.tracks[0].notes.empty());
        changed.tracks[0].notes[0].velocity = changed.tracks[0].notes[0].velocity > 10 ? changed.tracks[0].notes[0].velocity - 5 : 60;
        auto r = person.approve(changed, person.token(), "approve s1", std::nullopt, orch::approvalProviderRef(offline, "claude", "claude-opus-x"));
        AP_CHECK(r.ok());
        auto meta = song.revisionMetadata(r.value().revision.str());
        AP_CHECK(meta.ok() && meta->provider && meta->provider->profile == "offline" && meta->provider->model == "offline-engine");
    }
    std::printf("r6_approval_provenance_check: OK\n");
    return 0;
}
