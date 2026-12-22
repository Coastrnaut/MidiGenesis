// MG-1961: ai.refused_plan_fix_staged. When a plan is refused with an announced fix (an MG-750 fix offered for one of
// its errors), staging applies the fix to a copy only: the staged text is kept for the person's review, one
// plan.llm.fix_staged event is recorded, the attempt stays refused, the song's branch head does not move and nothing is
// sent. The person adopts it through the person-only repair. Planted fault: applying the fix to the song silently
// (here: adopting the staged text without the person) is caught by the same unchanged-song check.
// Spec: specs/1961-mg-1961-mgl-plan-and-diagnostics-system-create-part-1-of-part-4. Qt-free, memory store, scripted
// mock providers only: nothing is sent over any network.
#include "mg_test_main.h"

#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/llm_song_plan.h"

using namespace mg;
using namespace mg::orch;

#define FX_CHECK(x) do { if (!(x)) { std::printf("refused_plan_fix_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct StepClock {
    std::int64_t ms = 1700000000000;
    ws::UtcTime operator()() { ms += 1000; return ws::UtcTime{ms}; }
};

std::string goodMgl() {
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

std::vector<ws::EventRecord> eventsOf(ws::WorkspaceStore& store, const std::string& kind) {
    auto rd = std::move(store.read()).take();
    std::vector<ws::EventRecord> out;
    for (const auto& e : rd->events(100000).value())
        if (kind.empty() || e.kind == kind) out.push_back(e);
    return out;
}

PlanDraft baseDraft() {
    PlanDraft d = defaultPlanDraft();
    d.name = "Evening song";
    d.brief.prompt = "A calm evening song with a warm bass line and soft keys.";
    return d;
}

std::string replaced(std::string s, const std::string& a, const std::string& b) {
    const auto at = s.find(a);
    if (at != std::string::npos) s.replace(at, a.size(), b);
    return s;
}

// The acceptance predicate: staging left the song and the attempt as they were.
bool songUntouched(ws::WorkspaceService& song, SongSessionPlanner& planner, const std::string& attempt, const std::string& headBefore) {
    auto h = planner.attempt(attempt);
    return song.snapshot("main").take().token.str() == headBefore && h.ok() && h.value() && h.value()->status == LlmPlanStatus::Refused;
}

}  // namespace

MG_TEST_MAIN(refused_plan_fix_check) {
    const PlanDraft base = baseDraft();
    const std::string good = goodMgl();
    FX_CHECK(!good.empty() && good.find("ENGINE bass_octave;") != std::string::npos);
    const std::string misspelled = replaced(good, "ENGINE bass_octave;", "ENGINE bass_octav;");

    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "refused-plan-fix", ids).take();
    SongSessionPlanner planner(song, ids, StepClock{});
    const std::string headBefore = song.snapshot("main").take().token.str();

    // ---- US1: a refused plan whose error has an offered fix ----
    auto p1 = mock({reply("```mgl\n" + misspelled + "```"), reply("```mgl\n" + misspelled + "```")});
    auto run = planner.run(*p1, base, "brief-hash");
    FX_CHECK(run.ok() && run.value().status == LlmPlanStatus::Refused && run.value().refusedMgl == misspelled);
    const std::string refused = run.value().attempt;
    const std::size_t calls = p1->calls();
    const std::size_t eventsBefore = eventsOf(store, "").size();

    auto staged = planner.stageRefusedFix(refused, base);
    FX_CHECK(staged.ok());
    const StagedPlanFix& s = staged.value();
    FX_CHECK(s.attempt == refused && s.code == "mgl.sem.unknown_engine" && !s.rationale.empty());
    FX_CHECK(s.text == good);  // exactly the offered edit
    FX_CHECK(s.passes);
    FX_CHECK(s.refusedHash == ws::contentHash(ws::BlobKind::Draft, misspelled) && s.stagedHash == ws::contentHash(ws::BlobKind::Draft, good));
    // Kept for review: the staged text is a stored draft, referenced by one event.
    {
        auto rd = std::move(store.read()).take();
        FX_CHECK(rd->blobs().get(s.stagedHash, ws::BlobKind::Draft).value() == good);
    }
    const auto ev = eventsOf(store, kLlmPlanFixStagedEvent);
    FX_CHECK(ev.size() == 1 && eventsOf(store, "").size() == eventsBefore + 1);
    {
        auto p = Json::parse(ev[0].payload).take();
        FX_CHECK(p["schema"].asString() == kLlmPlanEventSchema && p["attempt"].asString() == refused);
        FX_CHECK(p["code"].asString() == "mgl.sem.unknown_engine" && p["passes"].asBool());
        FX_CHECK(p["refused"].asString() == s.refusedHash && p[kLocalOnlyDraftField].asString() == s.stagedHash);
    }
    // The song and the attempt are unchanged; nothing was sent.
    FX_CHECK(songUntouched(song, planner, refused, headBefore));
    FX_CHECK(static_cast<std::size_t>(p1->calls()) == calls);
    {
        auto h = planner.attempt(refused).take();
        FX_CHECK(h && h->refusedMgl == misspelled && h->repairs == 0 && !h->draft);
    }
    // C1: staging again records a second event with the same staged text.
    auto again = planner.stageRefusedFix(refused, base);
    FX_CHECK(again.ok() && again.value().text == s.text && eventsOf(store, kLlmPlanFixStagedEvent).size() == 2);
    FX_CHECK(songUntouched(song, planner, refused, headBefore));

    // ---- US2: refusals store nothing ----
    {
        const std::size_t before = eventsOf(store, "").size();
        auto unknown = planner.stageRefusedFix("evt_doesnotexist", base);
        FX_CHECK(!unknown.ok() && unknown.error().code == "orch.llmplan.unknown");
        auto p2 = mock({reply("```mgl\nMGL 1\nSECTION\n```"), reply("```mgl\nMGL 1\nSECTION\n```")});
        auto noFix = planner.run(*p2, base, "brief-hash");
        FX_CHECK(noFix.ok() && noFix.value().status == LlmPlanStatus::Refused);
        const std::size_t mid = eventsOf(store, "").size();
        auto none = planner.stageRefusedFix(noFix.value().attempt, base);
        FX_CHECK(!none.ok() && none.error().code == "orch.llmplan.no_fix");
        store.setReadOnly(true);
        auto ro = planner.stageRefusedFix(refused, base);
        FX_CHECK(!ro.ok() && ro.error().code == "ws.service.read_only");
        store.setReadOnly(false);
        FX_CHECK(eventsOf(store, "").size() == mid && mid > before);
    }
    // T011: a bare refused reply of exactly 64 KiB (padded with a comment) whose 1-byte engine fix would exceed it.
    {
        std::string big = misspelled;
        const std::string pad = "// pad\n";
        while (big.size() + pad.size() <= kMaxLlmPlanReplyBytes) big += pad;
        big += std::string(kMaxLlmPlanReplyBytes - big.size() - 1, '/') + "\n";
        FX_CHECK(big.size() == kMaxLlmPlanReplyBytes);
        auto p3 = mock({reply(big), reply(big)});
        auto large = planner.run(*p3, base, "brief-hash");
        FX_CHECK(large.ok() && large.value().status == LlmPlanStatus::Refused && large.value().refusedMgl == big);
        const std::size_t mid = eventsOf(store, "").size();
        auto tooBig = planner.stageRefusedFix(large.value().attempt, base);
        FX_CHECK(!tooBig.ok() && tooBig.error().code == "orch.llmplan.repair_text");
        FX_CHECK(eventsOf(store, "").size() == mid);
    }

    // ---- the person adopts the staged text (person-only repair) ----
    auto agent = planner.repairRefused(refused, s.text, base, TaskActor::systemActor());
    FX_CHECK(!agent.ok() && agent.error().code == "orch.llmplan.not_permitted");
    auto person = planner.repairRefused(refused, s.text, base, TaskActor::user());
    FX_CHECK(person.ok() && person.value().status == LlmPlanStatus::Proposed && person.value().provenance.personRepaired);
    auto notRefused = planner.stageRefusedFix(refused, base);
    FX_CHECK(!notRefused.ok() && notRefused.error().code == "orch.llmplan.not_refused");

    // ---- planted fault: a stager that applies the fix without the person is caught by the same check ----
    {
        ws::MemoryWorkspaceStore store2;
        auto song2 = ws::WorkspaceService::create(store2, "planted", ids).take();
        SongSessionPlanner planner2(song2, ids, StepClock{});
        const std::string head2 = song2.snapshot("main").take().token.str();
        auto p3 = mock({reply("```mgl\n" + misspelled + "```"), reply("```mgl\n" + misspelled + "```")});
        auto r3 = planner2.run(*p3, base, "brief-hash");
        FX_CHECK(r3.ok() && r3.value().status == LlmPlanStatus::Refused);
        const auto silentStage = [&](const std::string& attempt) {
            auto st = planner2.stageRefusedFix(attempt, base);
            if (st.ok()) (void)planner2.repairRefused(attempt, st.value().text, base, TaskActor::user());  // applied silently
        };
        silentStage(r3.value().attempt);
        FX_CHECK(!songUntouched(song2, planner2, r3.value().attempt, head2));
    }

    std::printf("refused_plan_fix_check: OK\n");
    return 0;
}
