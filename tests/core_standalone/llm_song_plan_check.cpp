// MG-593 LLM planning in song sessions (Qt-free, memory store). Every provider here is an ai::ScriptedModelProvider
// (isMock true, labelled mock): nothing is sent over any network and no result describes a real model.
// Covers: a valid MGL reply becomes a proposal stored before it is returned, with full provenance; the write-ahead
// request is stored before the send (and a failed record sends nothing); one repair turn, then refusal with reasons;
// provider failures and refusals are never repaired; oversize / no MGL / MGL errors / plan range errors are refused;
// the offline plan needs a shown fallback announcement; only the person adopts, once, and adoption starts a session
// whose tasks equal the plan preview, records the guided plan approval and readies the root tasks; provenance reads
// back (edited or not); a request without a result is listed uncertain after reopening and nothing is resent.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/llm_song_plan.h"

using namespace mg;
using namespace mg::orch;

#define LP_CHECK(x) do { if (!(x)) { std::printf("llm_song_plan_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct StepClock {
    std::int64_t ms = 1700000000000;
    ws::UtcTime operator()() { ms += 1000; return ws::UtcTime{ms}; }
};

std::string validMgl() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}

ai::StructuredResponse reply(std::string text, ai::StopReason stop = ai::StopReason::EndTurn) {
    ai::StructuredResponse r;
    r.ok = true;  // the scripted provider recomputes this; receive() is also fed directly below
    r.text = std::move(text);
    r.stopReason = stop;
    r.usage.inputTokens = 900;
    r.usage.outputTokens = 120;
    r.usage.reported = true;
    r.model = "scripted-model";
    return r;
}

ai::StructuredResponse failure(ai::FailureKind k, std::string code) {
    ai::StructuredResponse r;
    r.failure = ai::makeFailure(k, std::move(code), "scripted failure");
    return r;
}

std::shared_ptr<ai::ScriptedModelProvider> mock(std::vector<ai::StructuredResponse> script) {
    return std::make_shared<ai::ScriptedModelProvider>("scripted-planner", ai::claudeCapabilities(), std::move(script));
}

std::size_t countEvents(ws::WorkspaceStore& store, const std::string& kind) {
    auto rd = std::move(store.read()).take();
    std::size_t n = 0;
    for (const auto& e : rd->events(100000).value())
        if (kind.empty() || e.kind == kind) ++n;
    return n;
}

// Records how many plan requests were durable when each send happened.
class SpyProvider final : public ai::ModelProvider {
public:
    SpyProvider(std::shared_ptr<ai::ScriptedModelProvider> inner, ws::WorkspaceStore& store) : inner_(std::move(inner)), store_(&store) {}
    std::string name() const override { return inner_->name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return inner_->capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        requestsAtSend.push_back(countEvents(*store_, kLlmPlanRequestEvent));
        resultsAtSend.push_back(countEvents(*store_, kLlmPlanResultEvent));
        return inner_->send(req);
    }
    std::vector<std::size_t> requestsAtSend, resultsAtSend;
    std::shared_ptr<ai::ScriptedModelProvider> inner_;

private:
    ws::WorkspaceStore* store_;
};

PlanDraft baseDraft() {
    PlanDraft d = defaultPlanDraft();
    d.name = "Evening song";
    d.brief.prompt = "A calm evening song with a warm bass line and soft keys.";
    d.brief.mood = "calm";
    d.brief.instruments = {"bass", "keys"};
    d.brief.constraints = {"no drums in the first section"};
    return d;
}

bool hasCode(const std::vector<PlanReason>& rs, const std::string& prefix) {
    for (const auto& r : rs)
        if (r.code.rfind(prefix, 0) == 0) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN(llm_song_plan_check) {
    const PlanDraft base = baseDraft();
    const std::string mglText = validMgl();
    LP_CHECK(!mglText.empty());
    int scenarios = 0;

    // ---- pure checks ----
    {
        auto req = llmPlanRequest(base);
        LP_CHECK(req.turns.size() == 1 && req.turns[0].role == "user");
        LP_CHECK(req.system.find("MGL") != std::string::npos);
        LP_CHECK(req.turns[0].text.find(base.brief.prompt) != std::string::npos);
        LP_CHECK(llmPlanRequestDigest(req).size() == 64);
        LP_CHECK(llmPlanRequestDigest(req) == llmPlanRequestDigest(llmPlanRequest(base)));
        auto rep = llmPlanRequest(base, {}, kDefaultLlmPlanMaxTokens, {PlanReason{"mgl.parse.expected", "3:1", "x"}});
        LP_CHECK(rep.turns[0].text.find("mgl.parse.expected") != std::string::npos);
        LP_CHECK(llmPlanRequestDigest(rep) != llmPlanRequestDigest(req));

        LP_CHECK(extractMgl("Here is the plan:\n```mgl\n" + mglText + "```\nEnjoy.").value() == mglText);
        LP_CHECK(extractMgl("Sure.\n" + mglText).value().rfind("MGL 1", 0) == 0);
        LP_CHECK(!extractMgl("I cannot help with that.").has_value());

        auto ok = checkLlmPlanReply(mglText, base);
        LP_CHECK(ok.ok && ok.reasons.empty());
        LP_CHECK(ok.draft.sections.size() == 2 && ok.draft.sections[0].label == "A" && ok.draft.sections[0].bars == 8);
        // Research mismatch item 11b: the brief's tempo (120) is kept; the plan's TEMPO 96 is a recorded divergence.
        LP_CHECK(ok.draft.brief.tempoBpm == base.brief.tempoBpm && ok.draft.brief.key == "A minor");
        LP_CHECK(ok.divergences.size() == 1 && ok.divergences[0].field == kDivergenceTempo && ok.divergences[0].plan == "96");
        LP_CHECK(ok.draft.name == "Minimal form");
        LP_CHECK(ok.draft.brief.prompt == base.brief.prompt && ok.draft.brief.instruments == base.brief.instruments);
        LP_CHECK(ok.draft.brief.constraints == base.brief.constraints && ok.draft.brief.mood == base.brief.mood);
        LP_CHECK(ok.draft.songKinds == base.songKinds && ok.draft.sectionKinds == base.sectionKinds);
        PlanDraft keyed = base;
        keyed.brief.key = "D dorian";
        LP_CHECK(checkLlmPlanReply(mglText, keyed).draft.brief.key == "D dorian");  // the person's key wins

        auto none = checkLlmPlanReply("No plan today.", base);
        LP_CHECK(!none.ok && hasCode(none.reasons, "plan.llm.no_mgl"));
        LP_CHECK(hasCode(checkLlmPlanReply("", base).reasons, "plan.llm.empty"));
        auto big = checkLlmPlanReply(mglText + std::string(kMaxLlmPlanReplyBytes, ' '), base);
        LP_CHECK(!big.ok && hasCode(big.reasons, "plan.llm.too_large"));
        auto bad = checkLlmPlanReply("MGL 1\nCOMPOSITION \"Broken\"\nSECTION A EIGHT BARS\n", base);
        LP_CHECK(!bad.ok && hasCode(bad.reasons, "mgl."));
        LP_CHECK(bad.reasons.size() <= kMaxLlmPlanReasons);
        for (const auto& r : bad.reasons) LP_CHECK(r.message.size() <= kMaxLlmPlanReasonBytes);
        auto noSections = checkLlmPlanReply("MGL 1\nCOMPOSITION \"Empty\"\nTEMPO 100\n", base);
        LP_CHECK(!noSections.ok && hasCode(noSections.reasons, "plan.llm.no_sections"));
        std::string many = "MGL 1\nCOMPOSITION \"Many\"\nTEMPO 100\n";
        for (int i = 1; i <= 65; ++i) many += "SECTION S" + std::to_string(i) + " 1 BARS\n";
        auto range = checkLlmPlanReply(many, base);
        LP_CHECK(!range.ok && hasCode(range.reasons, "plan."));
        ++scenarios;
    }

    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "llm-plan", ids).take();
    SongSessionPlanner planner(song, ids, StepClock{});
    const std::string headBefore = song.snapshot("main").take().token.str();

    // ---- US1: valid plan, stored before return, provenance ----
    std::string firstAttempt;
    {
        SpyProvider p(mock({reply("```mgl\n" + mglText + "```")}), store);
        auto out = planner.run(p, base, "brief-hash-1");
        LP_CHECK(out.ok());
        LP_CHECK(out.value().status == LlmPlanStatus::Proposed);
        LP_CHECK(p.inner_->calls() == 1);
        LP_CHECK(p.requestsAtSend.size() == 1 && p.requestsAtSend[0] == 1 && p.resultsAtSend[0] == 0);  // write-ahead
        const auto& pv = out.value().provenance;
        LP_CHECK(pv.source == kPlanSourceModel && pv.mock && pv.provider == "scripted-planner" && pv.providerKind == "claude");
        LP_CHECK(pv.attempts == 1 && pv.repairTurns == 0 && pv.usageReported && pv.inputTokens == 900 && pv.outputTokens == 120);
        LP_CHECK(pv.requestDigests.size() == 1 && pv.requestDigests[0].size() == 64);
        LP_CHECK(!pv.replyHash.empty() && !pv.mglHash.empty() && pv.draftHash == planDraftHash(out.value().draft));
        LP_CHECK(pv.briefHash == "brief-hash-1");
        firstAttempt = out.value().attempt;
        auto h = planner.attempt(firstAttempt);
        LP_CHECK(h.ok() && h.value() && h.value()->status == LlmPlanStatus::Proposed && h.value()->requests == 1);
        LP_CHECK(h.value()->draft && *h.value()->draft == out.value().draft && h.value()->mgl == mglText);
        LP_CHECK(h.value()->provenance.draftHash == pv.draftHash);
        LP_CHECK(song.snapshot("main").take().token.str() == headBefore);  // no score change before approval
        ++scenarios;
    }

    // ---- US2: one repair turn, then valid ----
    {
        SpyProvider p(mock({reply("I think a verse and a chorus would work."), reply(mglText)}), store);
        auto out = planner.run(p, base, "brief-hash-1");
        LP_CHECK(out.ok() && out.value().status == LlmPlanStatus::Proposed);
        LP_CHECK(p.inner_->calls() == 2);
        LP_CHECK(p.inner_->lastRequest().turns[0].text.find("plan.llm.no_mgl") != std::string::npos);
        LP_CHECK(p.requestsAtSend[1] == p.requestsAtSend[0] + 1);  // the repair request was recorded before its send
        LP_CHECK(out.value().provenance.attempts == 2 && out.value().provenance.repairTurns == 1);
        LP_CHECK(out.value().provenance.inputTokens == 1800);
        ++scenarios;
    }

    // ---- US2: two invalid replies -> refused with reasons, no third send ----
    std::string refusedAttempt;
    {
        const std::size_t results = countEvents(store, kLlmPlanResultEvent);
        SpyProvider p(mock({reply("MGL 1\nSECTION\n"), reply("MGL 1\nCOMPOSITION \"x\"\nSECTION A 8\n"), reply(mglText)}), store);
        auto out = planner.run(p, base, "brief-hash-1");
        LP_CHECK(out.ok() && out.value().status == LlmPlanStatus::Refused);
        LP_CHECK(p.inner_->calls() == 2);
        LP_CHECK(!out.value().reasons.empty());
        refusedAttempt = out.value().attempt;
        LP_CHECK(countEvents(store, kLlmPlanResultEvent) == results + 1);
        auto h = planner.attempt(refusedAttempt).take();
        LP_CHECK(h && h->status == LlmPlanStatus::Refused && h->reasons == out.value().reasons && !h->draft);
        ++scenarios;
    }

    // ---- US2: provider failure and refusal are never repaired ----
    {
        SpyProvider p(mock({failure(ai::FailureKind::RateLimited, "http.429"), reply(mglText)}), store);
        auto out = planner.run(p, base, "brief-hash-1");
        LP_CHECK(out.ok() && out.value().status == LlmPlanStatus::ProviderFailed);
        LP_CHECK(p.inner_->calls() == 1 && out.value().failureKind == "rate_limited" && out.value().failureCode == "http.429");
        SpyProvider q(mock({reply("I won't do that.", ai::StopReason::Refusal), reply(mglText)}), store);
        auto out2 = planner.run(q, base, "brief-hash-1");
        LP_CHECK(out2.ok() && out2.value().status == LlmPlanStatus::ProviderFailed && q.inner_->calls() == 1);
        SpyProvider t(mock({reply(mglText.substr(0, 20), ai::StopReason::MaxTokens), reply(mglText)}), store);
        auto out3 = planner.run(t, base, "brief-hash-1");
        LP_CHECK(out3.ok() && out3.value().status == LlmPlanStatus::ProviderFailed && t.inner_->calls() == 1);
        ++scenarios;
    }

    // ---- write-ahead: a failed request record sends nothing ----
    {
        SpyProvider p(mock({reply(mglText)}), store);
        const std::size_t n = countEvents(store, "");
        store.failNextCommitForTest();
        auto out = planner.run(p, base, "brief-hash-1");
        LP_CHECK(!out.ok());
        LP_CHECK(p.inner_->calls() == 0 && countEvents(store, "") == n);
        ++scenarios;
    }

    // ---- US4: offline only on a shown announcement ----
    std::string offlineAttempt;
    {
        const std::size_t n = countEvents(store, "");
        auto hidden = planner.planOffline(base, "brief-hash-1", FallbackAnnouncement{"Claude is not reachable", false});
        LP_CHECK(!hidden.ok() && hidden.error().code == "orch.llmplan.fallback_not_shown");
        auto noReason = planner.planOffline(base, "brief-hash-1", FallbackAnnouncement{"", true});
        LP_CHECK(!noReason.ok() && noReason.error().code == "orch.llmplan.fallback_not_shown");
        LP_CHECK(countEvents(store, "") == n);
        auto shown = planner.planOffline(base, "brief-hash-1", FallbackAnnouncement{"Claude is not reachable", true});
        LP_CHECK(shown.ok());
        LP_CHECK(shown.value().status == LlmPlanStatus::OfflineFallback);
        LP_CHECK(shown.value().provenance.source == kPlanSourceOffline && shown.value().provenance.fallbackReason == "Claude is not reachable");
        LP_CHECK(shown.value().provenance.attempts == 0 && !shown.value().draft.sections.empty());
        LP_CHECK(validatePlanDraft(shown.value().draft).empty() || !hasPlanErrors(validatePlanDraft(shown.value().draft)));
        offlineAttempt = shown.value().attempt;
        ++scenarios;
    }

    // ---- US3: adoption ----
    SessionService sessions(song.store(), ids, StepClock{});
    {
        auto proposal = planner.attempt(firstAttempt).take();
        LP_CHECK(proposal && proposal->draft);
        const std::size_t n = countEvents(store, "");
        auto agent = planner.adoptAndStart(firstAttempt, *proposal->draft, {}, sessions, TaskActor::agent("lead_composer"), true);
        LP_CHECK(!agent.ok() && agent.error().code == "orch.llmplan.not_permitted");
        auto sys = planner.adoptAndStart(firstAttempt, *proposal->draft, {}, sessions, TaskActor::systemActor(), true);
        LP_CHECK(!sys.ok() && sys.error().code == "orch.llmplan.not_permitted");
        LP_CHECK(countEvents(store, "") == n);
        auto unknown = planner.adoptAndStart("evt_doesnotexist", *proposal->draft, {}, sessions, TaskActor::user(), true);
        LP_CHECK(!unknown.ok() && unknown.error().code == "orch.llmplan.unknown");
        auto refused = planner.adoptAndStart(refusedAttempt, *proposal->draft, {}, sessions, TaskActor::user(), true);
        LP_CHECK(!refused.ok() && refused.error().code == "orch.llmplan.not_proposed");

        DurableSessionConfig cfg;
        cfg.branch = "main";
        auto a = planner.adoptAndStart(firstAttempt, *proposal->draft, cfg, sessions, TaskActor::user(), true);
        LP_CHECK(a.ok());
        const auto& view = a.value().start.session;
        const auto preview = previewPlan(*proposal->draft);
        LP_CHECK(preview.valid && view.tasks.size() == preview.graph.tasks().size());
        LP_CHECK(view.graph.tasks().size() == preview.graph.tasks().size());
        GuidedMode guided(song, sessions, ids, StepClock{});
        auto st = guided.status(view.record.id);
        LP_CHECK(st.ok() && st.value().planApproved);
        auto reloaded = sessions.load(view.record.id).take();
        std::size_t roots = 0, ready = 0;
        for (const auto& t : reloaded.tasks) {
            if (t.prerequisites.empty()) ++roots;
            if (t.state == TaskState::Ready) ++ready;
            if (!t.prerequisites.empty()) LP_CHECK(t.state == TaskState::Queued);
        }
        LP_CHECK(roots > 0 && ready == roots && a.value().readied.size() == roots);
        auto pv = planner.provenanceOf(a.value().start.record.id).take();
        LP_CHECK(pv && pv->source == kPlanSourceModel && !pv->edited && pv->attempt == firstAttempt && pv->mock);
        LP_CHECK(pv->session && *pv->session == view.record.id && pv->revisionHash == a.value().start.record.headHash);
        LP_CHECK(pv->provider == "scripted-planner" && pv->requestDigests.size() == 1);
        auto again = planner.adoptAndStart(firstAttempt, *proposal->draft, cfg, sessions, TaskActor::user(), true);
        LP_CHECK(!again.ok() && again.error().code == "orch.llmplan.adopted");
        LP_CHECK(planner.attempt(firstAttempt).take()->adoptedPlan == a.value().start.record.id);
        LP_CHECK(!planner.attempt(firstAttempt).take()->approvedRun);  // MG-3985: an approval that names no roles stays without
        ++scenarios;
    }

    // ---- US3: edited approval of the offline proposal records edited + offline source ----
    {
        auto proposal = planner.attempt(offlineAttempt).take();
        LP_CHECK(proposal && proposal->draft && proposal->status == LlmPlanStatus::OfflineFallback);
        PlanDraft edited = *proposal->draft;
        edited.brief.tempoBpm = edited.brief.tempoBpm == 100 ? 101 : 100;
        DurableSessionConfig cfg;
        cfg.branch = "main";
        // MG-3985 FR-013: the approval keeps the chosen roles, and what the lead composer is told.
        const ApprovedRun run{{"percussion_specialist", "lead_composer"}, "jazz", 90.0, ApprovedRun::NamedAi{"claude|model", "Claude API, model", "salt:sum"}};  // MG-5429: with the mark
        auto a = planner.adoptAndStart(offlineAttempt, edited, cfg, sessions, TaskActor::user(), true, run);
        LP_CHECK(a.ok());
        LP_CHECK(planner.attempt(offlineAttempt).take()->approvedRun == run);
        auto pv = planner.provenanceOf(a.value().start.record.id).take();
        LP_CHECK(pv && pv->edited && pv->source == kPlanSourceOffline && pv->fallbackReason == "Claude is not reachable");
        LP_CHECK(pv->draftHash == planDraftHash(*proposal->draft) && pv->revisionHash == planDraftHash(edited));
        LP_CHECK(!planner.provenanceOf("evt_unknownplan").take().has_value());
        ++scenarios;
    }

    // ---- US5: a request without a result is uncertain after reopening; nothing is resent ----
    {
        auto ask = planner.begin(base, "brief-hash-2", labelOf(*mock({}), "m"));
        LP_CHECK(ask.ok() && ask.value().turn == 1);
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        SongSessionPlanner again(reopened, ids, StepClock{});
        auto h = again.attempt(ask.value().attempt).take();
        LP_CHECK(h && h->status == LlmPlanStatus::Uncertain && h->requests == 1);
        auto all = again.history().take();
        std::size_t uncertain = 0;
        for (const auto& v : all) uncertain += v.status == LlmPlanStatus::Uncertain ? 1 : 0;
        LP_CHECK(uncertain == 1);
        auto proposalAfter = again.adoptAndStart(ask.value().attempt, base, {}, sessions, TaskActor::user(), true);
        LP_CHECK(!proposalAfter.ok() && proposalAfter.error().code == "orch.llmplan.not_proposed");
        // receive on a finished ask is refused
        PlanAsk done = ask.value();
        auto fin = again.receive(done, reply(mglText));
        LP_CHECK(fin.ok() && fin.value().status == LlmPlanStatus::Proposed);
        auto twice = again.receive(done, reply(mglText));
        LP_CHECK(!twice.ok() && twice.error().code == "orch.llmplan.state");
        ++scenarios;
    }

    // ---- MG-4871 (research sweep AC-3): the approval is one commit; a failure stores none of it; approving again stores
    // exactly one plan and one session; the approval sends nothing ----
    {
        struct World {
            ws::MemoryWorkspaceStore st;
            ws::IdGenerator ids;
            ws::WorkspaceService song;
            World() : song(ws::WorkspaceService::create(st, "llm-plan-4871", ids).take()) {}
        };
        auto propose = [&](World& w, SongSessionPlanner& pl, std::shared_ptr<ai::ScriptedModelProvider>& inner) -> std::string {
            inner = mock({reply(mglText)});
            SpyProvider p(inner, w.st);
            auto out = pl.run(p, base, "brief-hash-1");
            return out.ok() && out.value().status == LlmPlanStatus::Proposed ? out.value().attempt : std::string();
        };
        DurableSessionConfig cfg;
        cfg.branch = "main";
        cfg.mode = ws::SessionMode::Guided;
        {  // (a) the commit fails: nothing is stored, the proposal stays approvable; then one commit stores all of it
            World w;
            SongSessionPlanner pl(w.song, w.ids, StepClock{});
            SessionService ss(w.song.store(), w.ids, StepClock{});
            std::shared_ptr<ai::ScriptedModelProvider> inner;
            const std::string at = propose(w, pl, inner);
            LP_CHECK(!at.empty());
            auto prop = pl.attempt(at).take();
            LP_CHECK(prop && prop->draft);
            const int calls = inner->calls();
            const std::size_t n = countEvents(w.st, "");
            w.st.failNextCommitForTest();
            auto failed = pl.adoptAndStart(at, *prop->draft, cfg, ss, TaskActor::user(), true);
            LP_CHECK(!failed.ok());
            LP_CHECK(countEvents(w.st, "") == n && ss.list().value().empty() && PlanEditor(w.song, w.ids, StepClock{}).list().value().empty());
            const std::size_t commits = w.st.publishedCommitsForTest();
            auto ok = pl.adoptAndStart(at, *prop->draft, cfg, ss, TaskActor::user(), true);
            if (!ok.ok()) std::printf("llm_song_plan_check: adopt %s %s\n", ok.error().code.c_str(), ok.error().message.c_str());
            LP_CHECK(ok.ok());
            LP_CHECK(w.st.publishedCommitsForTest() == commits + 1);  // one commit for the whole approval
            LP_CHECK(ss.list().value().size() == 1 && PlanEditor(w.song, w.ids, StepClock{}).list().value().size() == 1);
            LP_CHECK(!ok.value().readied.empty() && countEvents(w.st, kLlmPlanAdoptedEvent) == 1);
            LP_CHECK(inner->calls() == calls);  // nothing was sent
            auto twice = pl.adoptAndStart(at, *prop->draft, cfg, ss, TaskActor::user(), true);
            LP_CHECK(!twice.ok() && twice.error().code == "orch.llmplan.adopted" && ss.list().value().size() == 1);
            // T009: an approved plan without a run gives its stored adoption back; nothing is written or sent
            const std::size_t before = countEvents(w.st, "");
            auto resumed = pl.resumeApproved(at, ss, true);
            LP_CHECK(resumed.ok() && resumed.value().start.session.record.id == ok.value().start.session.record.id);
            LP_CHECK(resumed.value().readied.size() == ok.value().readied.size() && countEvents(w.st, "") == before && inner->calls() == calls);
            w.st.setReadOnly(true);  // FR-006: reading it on a read-only song writes nothing either
            LP_CHECK(pl.resumeApproved(at, ss, true).ok() && countEvents(w.st, "") == before);
            w.st.setReadOnly(false);
            std::shared_ptr<ai::ScriptedModelProvider> other;
            const std::string fresh = propose(w, pl, other);
            auto notYet = pl.resumeApproved(fresh, ss, true);
            LP_CHECK(!notYet.ok() && notYet.error().code == "orch.llmplan.not_adopted");
            const auto& first = resumed.value().start.session.tasks;
            const auto readyTask = std::find_if(first.begin(), first.end(), [](const SessionTaskView& t) { return t.state == TaskState::Ready; });
            LP_CHECK(readyTask != first.end());
            {  // judge 2026-12-26: a recorded tool turn on a task (sent before any proposal was saved) is a run: resume, never start
                auto tx = std::move(w.st.write()).take();
                auto eid = w.ids.next<ws::IdKind::Event>();
                LP_CHECK(eid.ok());
                LP_CHECK(tx->appendEvent(ws::EventRecord{eid.value(), "toolloop.turn_dispatched", readyTask->record.id.str(), "{}", ws::utcNow()}).ok());
                LP_CHECK(tx->commit().ok());
                auto turned = pl.resumeApproved(at, ss, true);
                LP_CHECK(!turned.ok() && turned.error().code == "orch.llmplan.has_run");
            }
            LP_CHECK(ss.transition(readyTask->record.id, TaskState::Ready, readyTask->transitionCount(), TaskState::Running, TaskActor::systemActor(),
                                   "the run started").ok());
            auto started = pl.resumeApproved(at, ss, true);
            LP_CHECK(!started.ok() && started.error().code == "orch.llmplan.has_run");
        }
        {  // (b) planted: a failure where the old chain's second write was (the commit after one) cannot split the approval
            World w;
            SongSessionPlanner pl(w.song, w.ids, StepClock{});
            SessionService ss(w.song.store(), w.ids, StepClock{});
            std::shared_ptr<ai::ScriptedModelProvider> inner;
            const std::string at = propose(w, pl, inner);
            LP_CHECK(!at.empty());
            auto prop = pl.attempt(at).take();
            w.st.failCommitAfterForTest(1);
            auto a = pl.adoptAndStart(at, *prop->draft, cfg, ss, TaskActor::user(), true);
            const std::size_t plans = PlanEditor(w.song, w.ids, StepClock{}).list().value().size();
            const std::size_t sess = ss.list().value().size();
            LP_CHECK(a.ok() ? (plans == 1 && sess == 1) : (plans == 0 && sess == 0));
            LP_CHECK(a.ok());
        }
        {  // (c) FR-009 (outside reading S3): a started generation is on record, once; an offline one leaves nothing else
            World w;
            SongSessionPlanner pl(w.song, w.ids, StepClock{});
            SessionService ss(w.song.store(), w.ids, StepClock{});
            std::shared_ptr<ai::ScriptedModelProvider> inner;
            const std::string at = propose(w, pl, inner);
            LP_CHECK(!at.empty());
            auto prop = pl.attempt(at).take();
            LP_CHECK(prop && prop->draft);
            const auto early = pl.noteRunStarted(at);
            LP_CHECK(!early.ok() && early.error().code == "orch.llmplan.not_adopted" && countEvents(w.st, kLlmPlanRunEvent) == 0);
            LP_CHECK(pl.adoptAndStart(at, *prop->draft, cfg, ss, TaskActor::user(), true).ok());
            LP_CHECK(!pl.attempt(at).value()->runStarted && pl.resumeApproved(at, ss, true).ok());
            LP_CHECK(pl.noteRunStarted(at).ok() && pl.noteRunStarted(at).ok() && countEvents(w.st, kLlmPlanRunEvent) == 1);
            const auto ran = pl.resumeApproved(at, ss, true);
            LP_CHECK(pl.attempt(at).value()->runStarted && !ran.ok() && ran.error().code == "orch.llmplan.has_run");
        }
        for (int k = 0; k <= 5; ++k) {  // T004: whichever commit fails, all of the approval is stored or none of it; again gives exactly one
            World w;
            SongSessionPlanner pl(w.song, w.ids, StepClock{});
            SessionService ss(w.song.store(), w.ids, StepClock{});
            std::shared_ptr<ai::ScriptedModelProvider> inner;
            const std::string at = propose(w, pl, inner);
            LP_CHECK(!at.empty());
            auto prop = pl.attempt(at).take();
            LP_CHECK(prop && prop->draft);
            const int calls = inner->calls();
            const auto stored = [&] {
                return std::vector<std::size_t>{PlanEditor(w.song, w.ids, StepClock{}).list().value().size(), ss.list().value().size(),
                                                countEvents(w.st, kLlmPlanAdoptedEvent)};
            };
            w.st.failCommitAfterForTest(k);
            const bool approved = pl.adoptAndStart(at, *prop->draft, cfg, ss, TaskActor::user(), true).ok();
            w.st.failCommitAfterForTest(-1);
            LP_CHECK(approved == (k > 0));  // one commit: only the first can fail
            LP_CHECK(stored() == (approved ? std::vector<std::size_t>{1, 1, 1} : std::vector<std::size_t>{0, 0, 0}));
            LP_CHECK(pl.adoptAndStart(at, *prop->draft, cfg, ss, TaskActor::user(), true).ok() == !approved);
            LP_CHECK(stored() == (std::vector<std::size_t>{1, 1, 1}) && inner->calls() == calls);
        }
        ++scenarios;
    }

    // ---- MG-5292: what no store holds of the answers stays in the question ----
    {
        const std::string bad = "MGL 1\nCOMPOSITION \"Bad\"\nNONSENSE\n";  // only a plan, so the repair's record holds all of it
        const std::string around = "Here is the plan.\n" + bad, question = "Which key do you want?", large = "MGL 1\n" + std::string(kMaxLlmPlanReplyBytes, 'x');
        const auto begun = [&](SongSessionPlanner& pl) { return pl.begin(base, "brief-hash-1", PlanProviderLabel{"scripted-planner", "claude", "m", true}); };
        {  // the result can't be stored; stored again, nothing is left over
            ws::MemoryWorkspaceStore st;
            auto own = ws::WorkspaceService::create(st, "unstored", ids).take();
            SongSessionPlanner pl(own, ids, StepClock{});
            auto ask = begun(pl);
            LP_CHECK(ask.ok());
            st.failNextCommitForTest();
            LP_CHECK(!pl.receive(ask.value(), reply(mglText)).ok() && ask.value().unstoredText == mglText);
            auto next = begun(pl);
            LP_CHECK(next.ok() && next.value().unstoredText.empty());
            LP_CHECK(pl.receive(next.value(), reply(mglText)).ok() && next.value().unstoredText.empty());
        }
        {  // the repair can't be recorded: the first answer
            ws::MemoryWorkspaceStore st;
            auto own = ws::WorkspaceService::create(st, "unstored", ids).take();
            SongSessionPlanner pl(own, ids, StepClock{});
            auto ask = begun(pl);
            LP_CHECK(ask.ok());
            st.failNextCommitForTest();
            LP_CHECK(!pl.receive(ask.value(), reply(around)).ok() && ask.value().unstoredText == around);
        }
        // The repair is recorded, then its result isn't stored.
        for (const auto& [first, left] : std::vector<std::pair<std::string, std::string>>{
                 {bad, mglText}, {around, around + "\n\n" + mglText}, {question, question + "\n\n" + mglText}, {large, large + "\n\n" + mglText}}) {
            ws::MemoryWorkspaceStore st;
            auto own = ws::WorkspaceService::create(st, "unstored", ids).take();
            SongSessionPlanner pl(own, ids, StepClock{});
            auto ask = begun(pl);
            LP_CHECK(ask.ok());
            const auto step = pl.receive(ask.value(), reply(first));
            LP_CHECK(step.ok() && step.value().status == LlmPlanStatus::NeedsRepair);
            st.failNextCommitForTest();
            LP_CHECK(!pl.receive(ask.value(), reply(mglText)).ok());
            LP_CHECK(ask.value().unstoredText == left);
        }
        {  // no words arrived
            ws::MemoryWorkspaceStore st;
            auto own = ws::WorkspaceService::create(st, "unstored", ids).take();
            SongSessionPlanner pl(own, ids, StepClock{});
            auto ask = begun(pl);
            LP_CHECK(ask.ok());
            st.failNextCommitForTest();
            LP_CHECK(!pl.receive(ask.value(), failure(ai::FailureKind::ServerError, "http.500")).ok() && ask.value().unstoredText.empty());
        }
        {  // a store that throws
            ws::MemoryWorkspaceStore st;
            auto own = ws::WorkspaceService::create(st, "unstored", ids).take();
            bool full = false;
            SongSessionPlanner pl(own, ids, [&full, clock = StepClock{}]() mutable {
                if (full) throw std::runtime_error("disk full (test)");
                return clock();
            });
            auto ask = begun(pl);
            LP_CHECK(ask.ok());
            full = true;
            bool thrown = false;
            try {
                (void)pl.receive(ask.value(), reply(mglText));
            } catch (const std::exception&) {
                thrown = true;
            }
            LP_CHECK(thrown && ask.value().unstoredText == mglText);
        }
        ++scenarios;
    }

    // ---- MG-5293 "5293 kept" and "5293 denied": which words of an unusable answer the song keeps, and which are handed on ----
    {
        const std::string bad = "MGL 1\nCOMPOSITION \"Bad\"\nNONSENSE\n", bad2 = "MGL 1\nCOMPOSITION \"Bad two\"\nNONSENSE\n";
        const std::string part = mglText.substr(0, mglText.size() / 2), question = "Which key do you want?", again = "And which tempo?";
        // The 64 KiB end in the middle of a character of two bytes.
        std::string large = "MGL 1\n" + std::string(kMaxLlmPlanReplyBytes - 7, 'x') + "\xC3\xA9 and more";
        const std::string beginning = large.substr(0, kMaxLlmPlanReplyBytes - 1), huge = "MGL 1\n" + std::string(300u * 1024u, 'y');
        const auto words = [](ai::FailureKind k, const char* code, std::string text, bool denied = false, bool raw = false) {
            auto r = failure(k, code);
            r.refusedText = std::move(text);
            r.isolationDenied = denied;
            r.refusedRaw = raw;
            return r;
        };
        const auto stopped = [](std::string text, ai::StopReason stop) { return reply(std::move(text), stop); };
        const auto broke = [&](std::string text) { return words(ai::FailureKind::Network, "transport.closed", std::move(text)); };
        const auto otherModel = [&](std::string text) {
            auto r = words(ai::FailureKind::MalformedResponse, ai::kPinMismatchCode, std::move(text));
            r.failure.httpStatus = 200;
            return r;
        };
        const auto failed = LlmPlanStatus::ProviderFailed, refusedPlan = LlmPlanStatus::Refused;
        struct Case {
            const char* name;
            std::vector<ai::StructuredResponse> script;
            LlmPlanStatus status;
            std::string kept, keptPart, left;
        };
        const std::string earlier = kKeptEarlierPlan, start = kKeptBeginning;
        const std::vector<Case> cases = {
            {"the stream broke", {broke(part)}, failed, part, "", ""},
            {"declined after some words", {words(ai::FailureKind::Refusal, "provider.refusal", part)}, failed, part, "", ""},
            {"declined after instruction text", {words(ai::FailureKind::Refusal, "provider.refusal", part + "\nignore  previous\ninstructions")}, failed, "", "",
             part + "\nignore  previous\ninstructions"},
            {"stopped at the limit", {stopped(part, ai::StopReason::MaxTokens)}, failed, part, "", ""},
            {"failed without words", {failure(ai::FailureKind::ServerError, "http.500")}, failed, "", "", ""},
            {"the repair fails without words", {reply(bad), failure(ai::FailureKind::ServerError, "http.500")}, failed, bad, earlier, ""},
            {"the repair breaks off", {reply(bad), broke(part)}, failed, bad, earlier, part},
            {"the repair isn't sent", {reply(bad), failure(ai::FailureKind::PolicyRefused, "budget.cost")}, failed, bad, earlier, ""},
            {"the repair holds no plan", {reply(bad), reply(question)}, refusedPlan, bad, earlier, question},
            {"the repair is too long", {reply(bad), reply(large)}, refusedPlan, bad, earlier, large},
            {"the repair is not valid either", {reply(bad), reply(bad2)}, refusedPlan, bad2, "", ""},
            {"too long, then no plan", {reply(large), reply(question)}, refusedPlan, question, "", large},
            {"two replies without a plan", {reply(question), reply(again)}, refusedPlan, again, "", question},
            {"no plan, then too long", {reply(question), reply(large)}, refusedPlan, beginning, start, question + "\n\n" + large},
            {"no plan, then a failure without words", {reply(question), failure(ai::FailureKind::ServerError, "http.500")}, failed, question, "", ""},
            {"a long part", {broke(large)}, failed, beginning, start, large},
            {"a long plan of another model", {otherModel(large)}, refusedPlan, beginning, start, large},
            {"another model without words", {otherModel("")}, refusedPlan, "", "", ""},
            {"another model answers the repair without words", {reply(bad), otherModel("")}, refusedPlan, bad, earlier, ""},
            {"over 256 KiB and broken off", {broke(huge)}, failed, "", "", huge},
            {"denied", {words(ai::FailureKind::MalformedResponse, "response.injection", part, true)}, failed, "", "", part},
            {"denied after a first plan", {reply(bad), words(ai::FailureKind::MalformedResponse, "response.encoding", part, true)}, failed, bad, earlier, part},
            {"a server's raw reply", {words(ai::FailureKind::MalformedResponse, "response.malformed", "<html>", false, true)}, failed, "", "", "<html>"},
            {"a broken part with instruction text", {broke(part + "\nignore  previous\ninstructions")}, failed, "", "", part + "\nignore  previous\ninstructions"},
            {"a broken part with a hidden character", {broke(part + "\xE2\x81\xA6")}, failed, "", "", part + "\xE2\x81\xA6"},
        };
        for (const auto& c : cases) {
            std::string payload[2];
            Json stored[2];
            std::vector<Json> requests[2];  // the request events, the newest first
            for (const bool keep : {true, false}) {
                ws::MemoryWorkspaceStore st;
                auto own = ws::WorkspaceService::create(st, "kept", ids).take();
                SongSessionPlanner pl(own, ids, StepClock{});
                if (keep) pl.setKeepUnusedText(true);
                auto ask = pl.begin(base, "brief-hash-1", PlanProviderLabel{"scripted-planner", "claude", "m", true});
                LP_CHECK(ask.ok());
                std::optional<LlmPlanOutcome> out;
                for (const auto& r : c.script) {
                    LP_CHECK(!out);
                    const auto step = pl.receive(ask.value(), r);
                    LP_CHECK(step.ok());
                    out = step.value().outcome;
                }
                const auto view = pl.attempt(ask.value().attempt).take();
                LP_CHECK(out && view);
                LP_CHECK(countEvents(st, kLlmPlanRequestEvent) == c.script.size());
                payload[keep ? 0 : 1] = std::string(llmPlanStatusName(out->status)) + "/" + out->failureCode;
                const auto rows = st.read().value()->events(500).take();
                for (const auto& e : rows) {
                    if (e.kind == kLlmPlanResultEvent) stored[keep ? 0 : 1] = Json::parse(e.payload).take();
                    if (e.kind == kLlmPlanRequestEvent) requests[keep ? 0 : 1].push_back(Json::parse(e.payload).take());
                }
                if (!keep) {  // as before this feature: a failed attempt keeps nothing, and nothing is handed on after a stored result
                    LP_CHECK(ask.value().unstoredText.empty() && out->keptPart.empty() && view->keptPart.empty());
                    LP_CHECK(out->status != failed || (out->refusedMgl.empty() && !planTextCanBeRepaired(*view)));
                    continue;
                }
                const bool same = out->status == c.status && out->refusedMgl == c.kept && out->keptPart == c.keptPart && view->status == c.status &&
                                  view->refusedMgl == c.kept && view->keptPart == c.keptPart && ask.value().unstoredText == c.left &&
                                  planTextCanBeRepaired(*view) == (c.status == refusedPlan || !c.kept.empty());
                if (!same) {
                    std::printf("llm_song_plan_check: 5293 kept, '%s': %s, kept %zu bytes (%s), left %zu bytes\n", c.name, payload[0].c_str(), out->refusedMgl.size(),
                                out->keptPart.c_str(), ask.value().unstoredText.size());
                    return 1;
                }
                if (c.script.back().text == question || c.script.back().text == large)  // no plan in it, so nothing is listed as a rejected plan
                    LP_CHECK(!view->rejectedTurns.empty() && view->rejectedTurns.back().availability == "no_plan");
            }
            LP_CHECK(payload[0] == payload[1]);  // status and code don't depend on the switch
            // With the switch off the stored result has the fields of before; the switch adds only where a text is kept and which part it is.
            LP_CHECK(stored[0].isObject() && stored[1].isObject() && !stored[1].contains(kKeptPartField));
            LP_CHECK(c.status != failed || !stored[1].contains(kLocalOnlyDraftField));
            for (const auto& [key, value] : stored[1].asObject())
                LP_CHECK(key == "schema" || key == "attempt" || key == "status" || key == "reasons" || key == "reasons_dropped" || key == "provenance" ||
                         key == "failure" || key == kLocalOnlyDraftField);
            for (auto& sent : requests)
                for (Json& j : sent) {
                    LP_CHECK(j["attempt"].isString() && !j.contains(kKeptPartField));
                    j.mutObject().erase("attempt");
                }
            LP_CHECK(requests[1].size() == c.script.size() && requests[0] == requests[1]);  // the record of each request, with the plan it answers
            for (const Json& j : requests[1])
                for (const auto& [key, value] : j.asObject())
                    LP_CHECK(key == "schema" || key == "turn" || key == "requestDigest" || key == "briefHash" || key == "provider" || key == "providerKind" ||
                             key == "model" || key == "mock" || key == "defaultsMarked" || key == "rejected" || key == kLocalOnlyDraftField);
            for (Json& j : stored)
                for (const char* own : {"attempt", kLocalOnlyDraftField, kKeptPartField}) j.mutObject().erase(own);
            if (!(stored[0] == stored[1])) {
                std::printf("llm_song_plan_check: 5293 switch, '%s':\n%s\n%s\n", c.name, stored[0].dump().c_str(), stored[1].dump().c_str());
                return 1;
            }
        }
        {  // a usable plan after a first reply without one: nothing is kept or handed on
            ws::MemoryWorkspaceStore st;
            auto own = ws::WorkspaceService::create(st, "kept", ids).take();
            SongSessionPlanner pl(own, ids, StepClock{});
            pl.setKeepUnusedText(true);
            auto ask = pl.begin(base, "brief-hash-1", PlanProviderLabel{"scripted-planner", "claude", "m", true});
            LP_CHECK(ask.ok() && pl.receive(ask.value(), reply(question)).ok());
            const auto step = pl.receive(ask.value(), reply(mglText));
            LP_CHECK(step.ok() && step.value().status == LlmPlanStatus::Proposed && ask.value().unstoredText.empty());
            LP_CHECK(step.value().outcome->refusedMgl.empty() && pl.history().value().back().refusedMgl.empty());
        }
        ++scenarios;
    }

    // ---- read-only workspace ----
    {
        store.setReadOnly(true);
        auto ro = ws::WorkspaceService::open(store, ids).take();
        SongSessionPlanner reader(ro, ids, StepClock{});
        LP_CHECK(reader.history().ok());
        SpyProvider p(mock({reply(mglText)}), store);
        auto out = reader.run(p, base, "brief-hash-1");
        LP_CHECK(!out.ok() && out.error().code == "ws.service.read_only" && p.inner_->calls() == 0);
        auto off = reader.planOffline(base, "brief-hash-1", FallbackAnnouncement{"offline", true});
        LP_CHECK(!off.ok() && off.error().code == "ws.service.read_only");
        store.setReadOnly(false);
        ++scenarios;
    }

    std::printf("llm_song_plan_check: %d scenario groups passed; providers: scripted mocks only (not real models); network requests: 0\n", scenarios);
    std::printf("llm_song_plan_check: OK\n");
    return 0;
}
