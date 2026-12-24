// MG-1980: ai.repair_turn_record (specs/1980-mg-1980-mgl-plan-and-diagnostics-system-persist-part-3).
// A repair request records the rejected turn it answers (turn, refusal codes in order, the text as a local-only Draft
// blob in the same transaction), and the attempt view lists every rejected turn: repaired and refused attempts, a reply
// without a plan, more codes than the limit, a reopened workspace, a provider that fails on the repair, old events
// without the keys, and a person's later repair. Qt-free, memory store, scripted mock replies only (nothing is sent).
#include "mg_test_main.h"

#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/llm_song_plan.h"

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

struct StepClock {
    std::int64_t ms = 1700000000000;
    ws::UtcTime operator()() {
        ms += 1000;
        return ws::UtcTime{ms};
    }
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

ai::StructuredResponse failed() {
    ai::StructuredResponse r;
    r.ok = false;
    r.failure = ai::makeFailure(ai::FailureKind::ServerError, "http.500", "mock server error", 500);
    return r;
}

PlanDraft baseDraft() {
    PlanDraft d = defaultPlanDraft();
    d.name = "Evening song";
    d.brief.prompt = "A calm evening song with a warm bass line and soft keys.";
    return d;
}

const PlanProviderLabel kWho{"scripted-planner", "mock", "mock-model", true};

// The check the planner applies to a model reply (same options as the planner's ask).
LlmPlanCheck checkAs(const PlanAsk& ask, const std::string& text) {
    return checkLlmPlanReply(text, ask.base, PlanCheckOptions{ask.options.version != kPlanPromptVersionMg593, ask.options.enforceKit, {}});
}

std::vector<std::string> codesOf(const LlmPlanCheck& c) {
    std::vector<std::string> out;
    for (const auto& r : c.reasons) out.push_back(r.code);
    return out;
}

// Runs replies through begin/receive until the attempt ends; returns the attempt id.
std::string runReplies(SongSessionPlanner& planner, const PlanDraft& base, std::vector<ai::StructuredResponse> replies, PlanAsk* keep = nullptr) {
    auto ask = planner.begin(base, "brief-hash", kWho);
    if (!ask.ok()) return {};
    PlanAsk a = ask.value();
    for (auto& r : replies) {
        if (keep) *keep = a;
        auto step = planner.receive(a, r);
        if (!step.ok() || step.value().status != LlmPlanStatus::NeedsRepair) break;
    }
    return a.attempt;
}

const char* kBad1 = "MGL 1\nCOMPOSITION \"Broken\"\nTEMPO 100\nSECTION A EIGHT BARS\nFOOBAR 3\nTRACK LEAD { ENGINE nope_engine; ROLE LEAD }\n";
const char* kBad2 = "MGL 1\nSECTION\n";
}  // namespace

MG_TEST_MAIN(repair_turn_record_check) {
    const PlanDraft base = baseDraft();
    const std::string good = validMgl();
    check(!good.empty(), "the minimal example plan");

    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "repair-turns", ids).take();
    SongSessionPlanner planner(song, ids, StepClock{});

    // repaired: reply 1 fails, reply 2 passes; one turn with reply 1's codes in order and its text byte-equal.
    std::string repaired;
    {
        auto p = std::make_shared<ai::ScriptedModelProvider>("scripted-planner", ai::claudeCapabilities(),
                                                             std::vector<ai::StructuredResponse>{reply(std::string("```mgl\n") + kBad1 + "```"), reply(good)});
        auto out = planner.run(*p, base, "brief-hash");
        check(out.ok() && out.value().status == LlmPlanStatus::Proposed, "repaired: proposed after one repair");
        repaired = out.ok() ? out.value().attempt : std::string();
        auto ask = planner.begin(base, "brief-hash", kWho);  // only for the options the planner applies
        const LlmPlanCheck c = checkAs(ask.value(), kBad1);
        check(c.reasons.size() >= 2, "repaired: reply 1 fails with at least two codes (" + std::to_string(c.reasons.size()) + ")");
        auto v = planner.attempt(repaired).take();
        check(v && v->rejectedTurns.size() == 1, "repaired: one rejected turn");
        if (v && v->rejectedTurns.size() == 1) {
            const auto& t = v->rejectedTurns[0];
            check(t.turn == 1 && t.codes == codesOf(c) && t.droppedCodes == 0, "repaired: turn 1 with the codes in order");
            check(t.availability == "present" && t.text == kBad1 && t.textHash == ws::contentHash(ws::BlobKind::Draft, kBad1),
                  "repaired: the rejected text is byte-equal and hashed");
        }
    }

    // The record changes no request: the recorded repair digest equals llmPlanRepairRequest + llmPlanRequestDigest.
    {
        PlanAsk before;
        const std::string id = runReplies(planner, base, {reply(kBad1), reply(good)}, &before);
        const LlmPlanCheck c = checkAs(before, kBad1);
        const auto next = llmPlanRepairRequest(before.base, before.who.model, before.request.maxTokens,
                                               PlanRepairPayload{c.reasons, c.advisories, c.sentMgl, c.lintText}, before.options);
        auto v = planner.attempt(id).take();
        check(v && v->provenance.requestDigests.size() == 2 && v->provenance.requestDigests[1] == llmPlanRequestDigest(next),
              "repaired: the repair request digest is unchanged by the record");
    }

    // reopen: the same turn after the workspace is opened again.
    {
        auto again = ws::WorkspaceService::open(store).take();
        SongSessionPlanner reopened(again, ids, StepClock{});
        auto v = reopened.attempt(repaired).take();
        check(v && v->rejectedTurns.size() == 1 && v->rejectedTurns[0].text == kBad1 && v->rejectedTurns[0].availability == "present",
              "reopen: the rejected turn is read back");
    }

    // provider_fails_on_repair: the repair send fails; turn 1 is still recorded.
    {
        const std::string id = runReplies(planner, base, {reply(kBad1), failed()});
        auto v = planner.attempt(id).take();
        check(v && v->status == LlmPlanStatus::ProviderFailed && v->rejectedTurns.size() == 1 && v->rejectedTurns[0].turn == 1,
              "provider_fails_on_repair: turn 1 recorded");
    }

    // refused: two failing replies, turns 1 and 2, each with its own codes and text.
    std::string refused;
    {
        PlanAsk second;
        refused = runReplies(planner, base, {reply(kBad1), reply(kBad2)}, &second);
        auto v = planner.attempt(refused).take();
        check(v && v->status == LlmPlanStatus::Refused && v->rejectedTurns.size() == 2, "refused: two rejected turns");
        if (v && v->rejectedTurns.size() == 2) {
            const LlmPlanCheck c1 = checkAs(second, kBad1), c2 = checkAs(second, kBad2);
            check(v->rejectedTurns[0].turn == 1 && v->rejectedTurns[0].codes == codesOf(c1) && v->rejectedTurns[0].text == kBad1, "refused: turn 1");
            check(v->rejectedTurns[1].turn == 2 && v->rejectedTurns[1].codes == codesOf(c2) && v->rejectedTurns[1].text == v->refusedMgl &&
                      v->rejectedTurns[1].availability == "present",
                  "refused: turn 2 from the result event");
            check(v->rejectedTurns[0].codes != v->rejectedTurns[1].codes, "refused: each turn has its own codes");
        }
    }

    // person_repair: a person's local repair changes refusedMgl but never the final model turn.
    {
        auto before = planner.attempt(refused).take();
        auto r = planner.repairRefused(refused, "MGL 1\nTEMPO\n", base, TaskActor::user());
        check(r.ok() && r.value().status == LlmPlanStatus::Refused, "person_repair: still refused");
        auto v = planner.attempt(refused).take();
        check(v && before && v->refusedMgl != before->refusedMgl, "person_repair: the kept text is the person's");
        check(v && before && v->rejectedTurns.size() == 2 && v->rejectedTurns[1].text == before->rejectedTurns[1].text &&
                  v->rejectedTurns[1].codes == before->rejectedTurns[1].codes,
              "person_repair: the final model turn keeps the model's text and codes");
    }

    // no_plan: reply 1 is prose only; turn 1 has codes and no_plan.
    {
        const std::string id = runReplies(planner, base, {reply("No plan from me, sorry."), reply(good)});
        auto v = planner.attempt(id).take();
        check(v && v->rejectedTurns.size() == 1 && !v->rejectedTurns[0].codes.empty() && v->rejectedTurns[0].availability == "no_plan" &&
                  v->rejectedTurns[0].text.empty() && v->rejectedTurns[0].textHash.empty(),
              "no_plan: turn 1 has codes and no_plan");
        const std::string id2 = runReplies(planner, base, {reply("Still no plan."), reply("None again.")});
        auto v2 = planner.attempt(id2).take();
        check(v2 && v2->rejectedTurns.size() == 2 && v2->rejectedTurns[1].availability == "no_plan", "no_plan: a refused final turn without text");
    }

    // many_codes: more codes than kMaxLlmPlanReasons; the limit is kept and the rest is counted.
    {
        std::string many = "MGL 1\nKEY C_MAJOR\nTEMPO 100\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\n";
        for (int i = 0; i < 30; ++i) many += "TRACK T" + std::to_string(i) + " { ENGINE nope_" + std::to_string(i) + "; ROLE LEAD }\n";
        const std::string id = runReplies(planner, base, {reply(many), reply(many)});
        auto v = planner.attempt(id).take();
        check(v && v->rejectedTurns.size() == 2, "many_codes: two turns");
        if (v && v->rejectedTurns.size() == 2)
            for (const auto& t : v->rejectedTurns)
                check(t.codes.size() == kMaxLlmPlanReasons && t.droppedCodes > 0,
                      "many_codes: turn " + std::to_string(t.turn) + " keeps " + std::to_string(t.codes.size()) + " codes, drops " + std::to_string(t.droppedCodes));
    }

    // old_events: request events written without the keys give no turns; the view is otherwise the same.
    {
        ws::MemoryWorkspaceStore oldStore;
        ws::IdGenerator oldIds;
        auto oldSong = ws::WorkspaceService::create(oldStore, "old-events", oldIds).take();
        auto write = [&](const std::string& attempt, bool withRejected) {
            std::int64_t at = 1700000000000;
            for (int turn = 1; turn <= 2; ++turn) {
                Json p = Json::object();
                p["schema"] = Json(kLlmPlanEventSchema);
                p["attempt"] = Json(attempt);
                p["turn"] = Json(turn);
                p["requestDigest"] = Json(std::string(64, turn == 1 ? 'a' : 'b'));
                p["briefHash"] = Json("brief-hash");
                p["provider"] = Json("scripted-planner");
                p["providerKind"] = Json("mock");
                p["model"] = Json("mock-model");
                p["mock"] = Json(true);
                if (withRejected && turn == 2) {
                    Json r = Json::object();
                    r["turn"] = Json(1);
                    Json codes = Json::array();
                    codes.push(Json("mgl.parse.expected"));
                    r["codes"] = codes;
                    r["no_plan"] = Json(true);
                    p["rejected"] = r;
                }
                auto tx = oldStore.write().take();
                tx->appendEvent(ws::EventRecord{oldIds.next<ws::IdKind::Event>().take(), kLlmPlanRequestEvent, oldSong.info().id.str(), p.dump(), ws::UtcTime{at += 1000}});
                tx->commit();
            }
            Json res = Json::object();
            res["schema"] = Json(kLlmPlanEventSchema);
            res["attempt"] = Json(attempt);
            res["status"] = Json("provider_failed");
            res["reasons"] = Json::array();
            res["provenance"] = Json::object();
            Json f = Json::object();
            f["kind"] = Json("server_error");
            f["code"] = Json("http.500");
            res["failure"] = f;
            auto tx = oldStore.write().take();
            tx->appendEvent(ws::EventRecord{oldIds.next<ws::IdKind::Event>().take(), kLlmPlanResultEvent, oldSong.info().id.str(), res.dump(), ws::UtcTime{at + 1000}});
            tx->commit();
        };
        write("evt_old", false);
        write("evt_new", true);
        SongSessionPlanner oldPlanner(oldSong, oldIds, StepClock{});
        auto o = oldPlanner.attempt("evt_old").take();
        auto n = oldPlanner.attempt("evt_new").take();
        check(o && o->rejectedTurns.empty(), "old_events: no rejected turn without the keys");
        check(n && n->rejectedTurns.size() == 1, "old_events: the keyed event gives one turn");
        check(o && n && o->requests == n->requests && o->status == n->status && o->failureCode == n->failureCode &&
                  o->provenance.requestDigests == n->provenance.requestDigests,
              "old_events: the view is otherwise equal");
    }

    if (failures) return 1;
    std::printf("repair_turn_record_check: OK\n");
    return 0;
}
