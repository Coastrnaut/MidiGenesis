// MG-592 AI song creation flow, Qt-free part (memory store). The flow step is derived from the durable records only
// (brief draft, MG-593 plan attempts, adoption); deriving it writes nothing. The reviewed plan is written back into the
// proposed MGL for the roles and must validate; an edit the roles cannot run is refused with a reason. Scripted mock
// providers only (labelled mock); no network.
#include "mg_test_main.h"
#include <cstdio>
#include <memory>
#include <string>

#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

using namespace mg;
using namespace mg::composer;

#define AF_CHECK(x) do { if (!(x)) { std::printf("ai_song_flow_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
struct StepClock {
    std::int64_t ms = 1700000000000;
    ws::UtcTime operator()() { ms += 1000; return ws::UtcTime{ms}; }
};
std::string exampleMgl(const char* id) {
    for (const auto& e : mgl::modelExamples())
        if (e.id == id) return e.text;
    return {};
}
ai::StructuredResponse reply(std::string text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(text);
    r.stopReason = ai::StopReason::EndTurn;
    return r;
}
std::size_t eventCount(ws::WorkspaceStore& s) { return std::move(s.read()).take()->events(100000).value().size(); }
}  // namespace

MG_TEST_MAIN(ai_song_flow_check) {
    static_assert(kAiFlowStepCount == 5);
    AF_CHECK(aiFlowStepName(AiFlowStep::Review) == "review" && aiFlowStepNumber(AiFlowStep::Approve) == 5);
    AF_CHECK(aiFlowStepLabel(AiFlowStep::Plan) == "AI plan");
    const std::string mglText = exampleMgl("minimal_form");
    AF_CHECK(!mglText.empty());

    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "flow", ids).take();

    // ---- step derivation ----
    auto s0 = flowSnapshot(song, "main");
    AF_CHECK(s0.ok() && s0.value().step == AiFlowStep::Brief && !s0.value().briefSaved && !s0.value().latest);
    SongBrief b;
    b.prompt = "A bright pop song with a warm bass line.";
    b.tempo = 110;
    auto ticket = saveForDispatch(song, "main", b);
    AF_CHECK(ticket.ok());
    const std::size_t events = eventCount(store);
    auto s1 = flowSnapshot(song, "main");
    AF_CHECK(s1.ok() && s1.value().step == AiFlowStep::Plan && s1.value().briefSaved);
    AF_CHECK(eventCount(store) == events);  // deriving writes nothing

    orch::SongSessionPlanner planner(song, ids, StepClock{});
    const orch::PlanDraft base = planDraftFromBrief(b);
    auto mock = std::make_shared<ai::ScriptedModelProvider>("scripted-planner", ai::claudeCapabilities(),
                                                            std::vector<ai::StructuredResponse>{reply(mglText)});
    // uncertain: a recorded request without a result
    auto ask = planner.begin(base, ticket.value().hash, orch::labelOf(*mock));
    AF_CHECK(ask.ok());
    auto s2 = flowSnapshot(song, "main").take();
    AF_CHECK(s2.step == AiFlowStep::Plan && s2.latest && s2.latest->status == orch::LlmPlanStatus::Uncertain && !s2.note.empty());
    AF_CHECK(mock->calls() == 0);
    // refused
    auto bad = std::make_shared<ai::ScriptedModelProvider>("scripted-planner", ai::claudeCapabilities(),
                                                           std::vector<ai::StructuredResponse>{reply("no plan"), reply("still no plan")});
    auto refused = planner.run(*bad, base, ticket.value().hash);
    AF_CHECK(refused.ok() && refused.value().status == orch::LlmPlanStatus::Refused);
    auto s3 = flowSnapshot(song, "main").take();
    AF_CHECK(s3.step == AiFlowStep::Plan && s3.note.find("plan.llm.no_mgl") != std::string::npos);
    // proposed
    auto proposed = planner.run(*mock, base, ticket.value().hash);
    AF_CHECK(proposed.ok() && proposed.value().status == orch::LlmPlanStatus::Proposed);
    auto s4 = flowSnapshot(song, "main").take();
    AF_CHECK(s4.step == AiFlowStep::Review && s4.latest && s4.latest->draft && s4.latest->mgl == mglText);
    // adopted
    orch::SessionService sessions(song.store(), ids, StepClock{});
    orch::DurableSessionConfig cfg;
    cfg.branch = "main";
    auto adopted = planner.adoptAndStart(proposed.value().attempt, proposed.value().draft, cfg, sessions, orch::TaskActor::user(), true);
    AF_CHECK(adopted.ok());
    auto s5 = flowSnapshot(song, "main").take();
    AF_CHECK(s5.step == AiFlowStep::Generate && s5.latest->adoptedPlan);

    // ---- MG-4871 (second outside reading, N1): what else in the song tells that the approved plan's generation has run ----
    {
        const std::string mine = s5.latest->session->str();
        const auto record = [&](const std::string& session, const char* rest) {
            return ws::saveDraft(song, "main", kRunRecordDraftKey, "{\"session\":\"" + session + "\"," + rest + "}").ok();
        };
        AF_CHECK(planRunTrace(song, *s5.latest) == PlanRunTrace::None);
        AF_CHECK(record(ids.next<ws::IdKind::Session>().take().str(), "\"state\":\"done\"") && planRunTrace(song, *s5.latest) == PlanRunTrace::None);  // another plan's run
        AF_CHECK(record(mine, "\"state\":\"done\",\"never_ran\":true") && planRunTrace(song, *s5.latest) == PlanRunTrace::None);  // a refused start
        for (const char* state : {"\"state\":\"running\"", "\"state\":\"interrupted\"", "\"state\":\"done\""})
            AF_CHECK(record(mine, state) && planRunTrace(song, *s5.latest) == PlanRunTrace::Ran);
        AF_CHECK(record("", "\"state\":\"done\"") && planRunTrace(song, *s5.latest) == PlanRunTrace::None);
        // The command line's own record: with a version it has made the song, without one it was only approved.
        AF_CHECK(ws::saveDraft(song, "main", "studio.song", "{\"session\":\"" + mine + "\"}").ok() && planRunTrace(song, *s5.latest) == PlanRunTrace::None);
        AF_CHECK(ws::saveDraft(song, "main", "studio.song", "{\"session\":\"" + mine + "\",\"revision\":\"r\"}").ok() && planRunTrace(song, *s5.latest) == PlanRunTrace::Ran);
        AF_CHECK(ws::saveDraft(song, "main", "studio.song", "{}").ok());
        // Ruling 502: an approval of an earlier version has no word on noted runs, so a missing note tells nothing.
        AF_CHECK(s5.latest->runsNoted);
        auto older = *s5.latest;
        older.runsNoted = false;
        AF_CHECK(planRunTrace(song, older) == PlanRunTrace::Unclear);
        // A change that a composer session stored after the approval names no plan: nobody can say whose it is.
        const auto head = song.snapshot("main").take();
        const auto generated = orch::wb::loadPlan(mglText, 1);  // a candidate equal to the head is refused (ws.service.noop)
        AF_CHECK(generated.ok());
        const auto candidate = ws::envelopeFromScore(*generated.composition);
        AF_CHECK(candidate.ok() && ws::saveCandidate(song, head, "session/p1", candidate.value(), "bassist", "composer session candidate p1 (bass)").ok());
        AF_CHECK(planRunTrace(song, *s5.latest) == PlanRunTrace::Unclear);
    }

    // ---- MG-1978: the note of the review names a plan of another length than the brief asked for ----
    {
        const std::string oneMinute =
            "MGL 1\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 30 BARS\nHARMONY main { C | F | G | C }\n"
            "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6 }\n";
        const auto noteFor = [&](double seconds, const std::string& text) -> std::string {
            ws::MemoryWorkspaceStore own;
            auto other = ws::WorkspaceService::create(own, "length", ids).take();
            SongBrief asked;
            asked.prompt = "A bright pop song with a warm bass line.";
            asked.tempo = 120;
            asked.durationSeconds = seconds;
            auto saved = saveForDispatch(other, "main", asked);
            if (!saved.ok()) return "brief not saved";
            orch::SongSessionPlanner planning(other, ids, StepClock{});
            ai::ScriptedModelProvider answers("scripted-planner", ai::claudeCapabilities(), std::vector<ai::StructuredResponse>{reply(text)});
            auto got = planning.run(answers, planDraftFromBrief(asked), saved.value().hash);
            if (!got.ok() || got.value().status != orch::LlmPlanStatus::Proposed) return "no proposal";
            auto snap = flowSnapshot(other, "main");
            return snap.ok() && snap.value().step == AiFlowStep::Review ? snap.value().note : std::string("no review");
        };
        const std::string length = "The plan lasts 1:00; your brief asked for 3:00 (allowed 2:42 to 3:18).";
        const std::string wrong = noteFor(180, oneMinute);
        std::printf("note of a 1:00 plan for 3:00: %s\n", wrong.c_str());
        AF_CHECK(wrong.find(length) != std::string::npos);
        // Beside another difference both sentences are there (the plan's tempo 100, the brief's 120 is kept and so the length).
        std::string slower = oneMinute;
        slower.replace(slower.find("TEMPO 120"), 9, "TEMPO 100");
        const std::string both = noteFor(180, slower);
        AF_CHECK(both.find("The plan proposes tempo 100 BPM; your brief's 120 BPM is kept") != std::string::npos && both.find(length) != std::string::npos);
        const std::string fits = noteFor(60, oneMinute);
        AF_CHECK(fits != "brief not saved" && fits != "no proposal" && fits != "no review" && fits.find("The plan lasts") == std::string::npos);
    }

    // ---- generation plan text ----
    const orch::PlanDraft& d = proposed.value().draft;
    auto same = generationPlanText(mglText, d);
    AF_CHECK(same.ok() && mgl::checkPlan(same.value()).ok());
    auto sameDoc = mgl::loadPlanSource(same.value());
    AF_CHECK(sameDoc.document && sameDoc.document->sections.size() == 2 && sameDoc.document->tempos.front().bpm == static_cast<double>(d.brief.tempoBpm));  // item 11b: the brief's tempo, not the plan's 96
    orch::PlanDraft edited = d;
    edited.name = "Evening edit";
    edited.brief.tempoBpm = 104;
    edited.sections[1].bars = 12;
    edited.sections.push_back(orch::PlanSection{"C", 4});
    auto ed = generationPlanText(mglText, edited);
    AF_CHECK(ed.ok());
    auto edDoc = mgl::loadPlanSource(ed.value()).document;
    AF_CHECK(edDoc && edDoc->title && *edDoc->title == "Evening edit" && edDoc->tempos.front().bpm == 104.0);
    AF_CHECK(edDoc->sections.size() == 3 && edDoc->sections[1].bars == 12 && edDoc->sections[2].name == "C");
    AF_CHECK(edDoc->sections[1].type && edDoc->sections[1].type == sameDoc.document->sections[1].type);  // the model's section type is kept
    orch::PlanDraft broken = d;
    broken.sections[0].bars = 0;
    auto br = generationPlanText(mglText, broken);
    AF_CHECK(!br.ok() && br.error().code == "composer.flow.plan");
    auto unl = generationPlanText("not mgl at all", d);
    AF_CHECK(!unl.ok() && unl.error().code == "composer.flow.mgl");

    // ---- MG-4043: the plan that is tried before one is paid for ----
    const std::size_t before = eventCount(store);
    SongBrief slow = b;
    slow.tempo = 73;
    const std::string standIn = standInPlanText(planDraftFromBrief(slow));
    auto standInDoc = mgl::loadPlanSource(standIn).document;
    AF_CHECK(standInDoc && standInDoc->tempos.front().bpm == 73.0 && standInDoc->meters.front().numerator == 4);
    AF_CHECK(!standInDoc->tracks.empty() && !standInDoc->sections.empty());
    AF_CHECK(standIn == standInPlanText(planDraftFromBrief(slow)));
    orch::PlanDraft impossible = planDraftFromBrief(slow);
    impossible.brief.tempoBpm = -1;
    AF_CHECK(standInPlanText(impossible).empty());
    AF_CHECK(eventCount(store) == before);

    std::printf("ai_song_flow_check: step derivation (6 states) and generation plan text (4 cases) passed; scripted mocks only; network requests: 0\n");
    std::printf("ai_song_flow_check: OK\n");
    return 0;
}
