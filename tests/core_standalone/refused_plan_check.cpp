// MG-624 refused plan retention (Qt-free, memory store, scripted mock providers only: nothing is sent over any network
// and no result describes a real model).
// Covers: a refused attempt keeps the MGL text of its last reply beside its reasons, stored before it is returned, and
// every reason's line number points into that text; a reply without MGL keeps no text (raw replies are never stored);
// the person repairs locally (invalid: new reasons and text kept, still refused; valid: proposed, marked repaired by the
// person, adoptable); only the person repairs; not-refused / unknown / empty / oversize / read-only are refused; no
// provider request is sent by keeping, reading or repairing; no revision or branch head changes before adoption.
#include "mg_test_main.h"
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/llm_song_plan.h"

using namespace mg;
using namespace mg::orch;

#define RP_CHECK(x) do { if (!(x)) { std::printf("refused_plan_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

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

ai::StructuredResponse reply(std::string text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(text);
    r.stopReason = ai::StopReason::EndTurn;
    r.usage.inputTokens = 10;
    r.usage.outputTokens = 10;
    r.usage.reported = true;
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

std::size_t lineCount(const std::string& s) {
    std::size_t n = 1;
    for (char c : s)
        if (c == '\n') ++n;
    return n;
}

// Every reason with a "line:col" position points to a line of `text`; returns how many reasons had a line.
int linesInside(const std::vector<PlanReason>& rs, const std::string& text, bool& ok) {
    int withLine = 0;
    ok = true;
    for (const auto& r : rs) {
        const auto colon = r.where.find(':');
        if (r.where.empty() || colon == std::string::npos || colon == 0) continue;
        bool digits = true;
        for (std::size_t i = 0; i < colon; ++i)
            if (r.where[i] < '0' || r.where[i] > '9') digits = false;
        if (!digits) continue;
        ++withLine;
        const std::size_t line = static_cast<std::size_t>(std::stoul(r.where.substr(0, colon)));
        if (line < 1 || line > lineCount(text)) ok = false;
    }
    return withLine;
}

PlanDraft baseDraft() {
    PlanDraft d = defaultPlanDraft();
    d.name = "Evening song";
    d.brief.prompt = "A calm evening song with a warm bass line and soft keys.";
    d.brief.mood = "calm";
    return d;
}

}  // namespace

MG_TEST_MAIN(refused_plan_check) {
    const PlanDraft base = baseDraft();
    const std::string good = validMgl();
    RP_CHECK(!good.empty());
    const std::string bad1 = "MGL 1\nSECTION\n";
    const std::string bad2 = "MGL 1\nCOMPOSITION \"Broken\"\nTEMPO 100\nSECTION A EIGHT BARS\n";
    int scenarios = 0;

    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "refused-plan", ids).take();
    SongSessionPlanner planner(song, ids, StepClock{});
    const std::string headBefore = song.snapshot("main").take().token.str();

    // ---- US1: the refused text is kept beside its reasons ----
    std::string refused;
    std::shared_ptr<ai::ScriptedModelProvider> p1 = mock({reply("```mgl\n" + bad1 + "```"), reply("Here:\n```mgl\n" + bad2 + "```"), reply(good)});
    {
        auto out = planner.run(*p1, base, "brief-hash");
        RP_CHECK(out.ok() && out.value().status == LlmPlanStatus::Refused);
        RP_CHECK(p1->calls() == 2);
        RP_CHECK(out.value().refusedMgl == bad2);  // the last reply's extracted MGL, not the raw reply
        RP_CHECK(!out.value().reasons.empty());
        bool inside = false;
        RP_CHECK(linesInside(out.value().reasons, out.value().refusedMgl, inside) >= 1 && inside);
        refused = out.value().attempt;
        auto h = planner.attempt(refused).take();
        RP_CHECK(h && h->status == LlmPlanStatus::Refused);
        RP_CHECK(h->refusedMgl == bad2 && !h->refusedMglMissing);
        RP_CHECK(h->refusedMglHash == ws::contentHash(ws::BlobKind::Draft, bad2));
        RP_CHECK(h->reasons == out.value().reasons && !h->draft && h->repairs == 0);
        // Stored as a draft blob next to the result event that references it as local-only.
        auto rd = std::move(store.read()).take();
        RP_CHECK(rd->blobs().get(h->refusedMglHash, ws::BlobKind::Draft).value() == bad2);
        bool referenced = false;
        for (const auto& e : rd->events(100000).value())
            if (e.kind == kLlmPlanResultEvent && e.payload.find(std::string("\"") + kLocalOnlyDraftField + "\":\"" + h->refusedMglHash) != std::string::npos)
                referenced = true;
        RP_CHECK(referenced);
        // The raw reply text (with its prose) is not stored anywhere.
        for (const auto& e : rd->events(100000).value()) RP_CHECK(e.payload.find("Here:") == std::string::npos);
        ++scenarios;
    }

    // ---- US1: a reply without MGL keeps no text ----
    std::string noText;
    {
        auto p = mock({reply("No plan from me."), reply("Still no plan.")});
        auto out = planner.run(*p, base, "brief-hash");
        RP_CHECK(out.ok() && out.value().status == LlmPlanStatus::Refused && out.value().refusedMgl.empty());
        noText = out.value().attempt;
        auto h = planner.attempt(noText).take();
        RP_CHECK(h && h->refusedMgl.empty() && h->refusedMglHash.empty() && !h->refusedMglMissing);
        ++scenarios;
    }

    // ---- US2: repair is the person's, checked locally ----
    {
        const std::size_t before = countEvents(store, "");
        auto agent = planner.repairRefused(refused, good, base, TaskActor::agent("lead_composer"));
        RP_CHECK(!agent.ok() && agent.error().code == "orch.llmplan.not_permitted");
        auto sys = planner.repairRefused(refused, good, base, TaskActor::systemActor());
        RP_CHECK(!sys.ok() && sys.error().code == "orch.llmplan.not_permitted");
        auto unknown = planner.repairRefused("evt_doesnotexist", good, base, TaskActor::user());
        RP_CHECK(!unknown.ok() && unknown.error().code == "orch.llmplan.unknown");
        auto empty = planner.repairRefused(refused, "  \n", base, TaskActor::user());
        RP_CHECK(!empty.ok() && empty.error().code == "orch.llmplan.repair_text");
        auto huge = planner.repairRefused(refused, good + std::string(kMaxLlmPlanReplyBytes, ' '), base, TaskActor::user());
        RP_CHECK(!huge.ok() && huge.error().code == "orch.llmplan.repair_text");
        auto key = planner.repairRefused(refused, good + "\n# sk-ant-fake0123456789\n", base, TaskActor::user());  // MG-5023; made up
        RP_CHECK(!key.ok() && key.error().message.find("access key") != std::string::npos && key.error().message.find("sk-ant") == std::string::npos);
        RP_CHECK(countEvents(store, "") == before);
        ++scenarios;
    }
    {
        // Still invalid: the edited text and its new reasons are stored; the attempt stays refused.
        const std::string edit = "MGL 1\nCOMPOSITION \"Broken\"\nTEMPO 100\n\nSECTION A EIGHT\n";
        auto out = planner.repairRefused(refused, edit, base, TaskActor::user());
        RP_CHECK(out.ok() && out.value().status == LlmPlanStatus::Refused && !out.value().reasons.empty());
        RP_CHECK(out.value().refusedMgl == edit);
        auto h = planner.attempt(refused).take();
        RP_CHECK(h && h->status == LlmPlanStatus::Refused && h->refusedMgl == edit && h->repairs == 1);
        RP_CHECK(h->reasons == out.value().reasons);
        bool inside = false;
        linesInside(h->reasons, h->refusedMgl, inside);
        RP_CHECK(inside);
        ++scenarios;
    }
    std::string repairedHash;
    {
        auto out = planner.repairRefused(refused, good, base, TaskActor::user());
        RP_CHECK(out.ok() && out.value().status == LlmPlanStatus::Proposed && out.value().reasons.empty());
        RP_CHECK(out.value().mgl == good && out.value().provenance.personRepaired);
        RP_CHECK(out.value().provenance.draftHash == planDraftHash(out.value().draft));
        RP_CHECK(out.value().draft.brief.prompt == base.brief.prompt);
        auto h = planner.attempt(refused).take();
        RP_CHECK(h && h->status == LlmPlanStatus::Proposed && h->draft && h->mgl == good && h->repairs == 2);
        RP_CHECK(h->provenance.personRepaired && h->provenance.source == kPlanSourceModel);
        RP_CHECK(h->provenance.toJson().dump().find("personRepaired") != std::string::npos);
        repairedHash = h->provenance.draftHash;
        // A proposed attempt is no longer repairable.
        auto again = planner.repairRefused(refused, good, base, TaskActor::user());
        RP_CHECK(!again.ok() && again.error().code == "orch.llmplan.not_refused");
        ++scenarios;
    }
    {
        // Provenance of ordinary model plans does not carry the field (existing hashes and fixtures unchanged).
        PlanProvenance plain;
        RP_CHECK(plain.toJson().dump().find("personRepaired") == std::string::npos);
        ++scenarios;
    }

    // ---- no sends, no score change, adoption still the person's ----
    RP_CHECK(p1->calls() == 2);
    RP_CHECK(song.snapshot("main").take().token.str() == headBefore);
    {
        SessionService sessions(song.store(), ids, StepClock{});
        auto view = planner.attempt(refused).take();
        DurableSessionConfig cfg;
        cfg.branch = "main";
        auto adopted = planner.adoptAndStart(refused, *view->draft, cfg, sessions, TaskActor::user(), true);
        RP_CHECK(adopted.ok());
        RP_CHECK(!adopted.value().provenance.edited && adopted.value().provenance.personRepaired);
        auto pv = planner.provenanceOf(adopted.value().start.record.id).take();
        RP_CHECK(pv && pv->personRepaired && pv->draftHash == repairedHash);
        ++scenarios;
    }

    // ---- MG-5293 "5293 repair": a failed attempt with a kept text takes the person's repair ----
    {
        ws::MemoryWorkspaceStore st;
        auto own = ws::WorkspaceService::create(st, "failed-plan", ids).take();
        SongSessionPlanner pl(own, ids, StepClock{});
        const std::string half = good.substr(0, good.size() / 2);
        const auto run = [&](bool keep) -> std::string {  // one request that breaks off after half of the plan
            pl.setKeepUnusedText(keep);
            auto ask = pl.begin(base, "brief-hash", PlanProviderLabel{"scripted-planner", "claude", "m", true});
            if (!ask.ok()) return {};
            ai::StructuredResponse r;
            r.failure = ai::makeFailure(ai::FailureKind::Network, "transport.closed", "scripted failure");
            r.refusedText = half;
            const auto step = pl.receive(ask.value(), r);
            return step.ok() && step.value().status == LlmPlanStatus::ProviderFailed ? ask.value().attempt : std::string();
        };
        const std::string without = run(false), kept = run(true);
        RP_CHECK(!without.empty() && !kept.empty());
        auto no = pl.repairRefused(without, good, base, TaskActor::user());
        RP_CHECK(!no.ok() && no.error().code == "orch.llmplan.not_refused");
        auto agent = pl.repairRefused(kept, good, base, TaskActor::agent("lead_composer"));
        RP_CHECK(!agent.ok() && agent.error().code == "orch.llmplan.not_permitted");
        {  // stored as a local draft that the result event names, which is what a portable archive leaves out
            RP_CHECK(pl.attempt(kept).take()->refusedMglHash == ws::contentHash(ws::BlobKind::Draft, half));
            auto rd = std::move(st.read()).take();
            int named = 0;
            for (const auto& e : rd->events(100000).value())
                if (e.kind == kLlmPlanResultEvent && e.payload.find(std::string("\"") + kLocalOnlyDraftField + "\":\"" + ws::contentHash(ws::BlobKind::Draft, half)) != std::string::npos) ++named;
            RP_CHECK(named == 1);
        }
        const std::string edit = "MGL 1\nCOMPOSITION \"Broken\"\nTEMPO 100\nSECTION A EIGHT\n";
        auto still = pl.repairRefused(kept, edit, base, TaskActor::user());
        RP_CHECK(still.ok() && still.value().status == LlmPlanStatus::ProviderFailed && still.value().failureCode == "transport.closed" && !still.value().reasons.empty());
        auto h = pl.attempt(kept).take();
        RP_CHECK(h && h->status == LlmPlanStatus::ProviderFailed && h->failureCode == "transport.closed" && h->refusedMgl == edit && h->repairs == 1);
        RP_CHECK(h->reasons == still.value().reasons && planTextCanBeRepaired(*h));
        auto done = pl.repairRefused(kept, good, base, TaskActor::user());
        RP_CHECK(done.ok() && done.value().status == LlmPlanStatus::Proposed && done.value().provenance.personRepaired);
        h = pl.attempt(kept).take();
        RP_CHECK(h && h->status == LlmPlanStatus::Proposed && h->mgl == good && h->repairs == 2 && !planTextCanBeRepaired(*h));
        RP_CHECK(countEvents(st, kLlmPlanRequestEvent) == 2);  // nothing more was asked
        ++scenarios;
    }

    // ---- read-only: nothing stored ----
    {
        store.setReadOnly(true);
        auto ro = planner.repairRefused(noText, good, base, TaskActor::user());
        RP_CHECK(!ro.ok() && ro.error().code == "ws.service.read_only");
        store.setReadOnly(false);
        ++scenarios;
    }

    // ---- reopen: a new planner over the same store reads the kept text; nothing is sent ----
    {
        SongSessionPlanner reopened(song, ids, StepClock{});
        auto h = reopened.history().take();
        bool sawNoText = false;
        for (const auto& v : h)
            if (v.attempt == noText) sawNoText = v.status == LlmPlanStatus::Refused && v.refusedMgl.empty();
        RP_CHECK(sawNoText);
        RP_CHECK(p1->calls() == 2);
        ++scenarios;
    }

    std::printf("refused_plan_check: OK (%d scenarios)\n", scenarios);
    return 0;
}
