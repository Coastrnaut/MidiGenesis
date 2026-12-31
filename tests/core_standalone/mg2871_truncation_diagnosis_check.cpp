// MG-2871 (capability MG-1141) Qt-free check of the truncation diagnosis unit. Modes:
//   reply  (backlog.mg2871.ac01): one diagnosis per role reply: status, interrupted material, cause, recoverable notes.
//   batch  (backlog.mg2871.ac02): briefs without a route-ok plan are no_candidate with no role reasons; lineages counted once.
//   stages (backlog.mg2871.ac03): the fallback says notes or commentary only; separate stage lines; the reasoning share.
// Synthetic facts only (codes and counts): no provider is called, no reply text exists here, and these fixtures are not
// evidence of any real run. Each mode rejects planted wrong diagnoses.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/orchestration/truncation_diagnosis.h"

namespace {
using namespace mg;
using namespace mg::orch;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
void planted(const std::string& name, bool caught) {
    std::printf("planted fault (%s): %s\n", name.c_str(), caught ? "caught" : "MISSED");
    check(caught, "planted " + name + " rejected");
}

ReplyFacts cut(const std::string& role, std::int64_t visible, int notes, std::int64_t out = 4096, std::int64_t reasoning = 300) {
    ReplyFacts r;
    r.role = role;
    r.material = InterruptedMaterial::RoleAnswer;
    r.stopReason = "max_tokens";
    r.usageReported = true;
    r.outputTokens = out;
    r.reasoningTokens = reasoning;
    r.visibleChars = visible;
    r.parseableNotes = notes;
    return r;
}
ReplyFacts complete(const std::string& role, bool valid = true) {
    ReplyFacts r;
    r.role = role;
    r.usageReported = true;
    r.outputTokens = 900;
    r.visibleChars = 2400;
    r.parseableNotes = 64;
    r.musicValid = valid;
    return r;
}

using DiagFn = std::function<RoleDiagnosis(const ReplyFacts&)>;
// True when the diagnosis function meets US1 on the fixed cases.
bool replyHolds(const DiagFn& fn) {
    const auto partialYes = fn(cut("bass_specialist", 1800, 24));
    const auto partialNo = fn(cut("drums_specialist", 1800, 0));
    const auto empty = fn(cut("melody_specialist", 0, 0));
    ReplyFacts noCand = complete("lead_composer");
    noCand.candidateCount = 0;
    const auto reasoning = fn(cut("harmony_specialist", 0, 0, 4096, 3900));
    const auto invalid = fn(complete("arranger", false));
    ReplyFacts planCut = cut("lead_composer", 600, 0);
    planCut.material = InterruptedMaterial::Plan;
    ReplyFacts toolCut = cut("bass_specialist", 300, 0);
    toolCut.material = InterruptedMaterial::RoleToolCall;
    // The material is not given: unknown, never guessed.
    ReplyFacts notGiven = cut("bass_specialist", 300, 0);
    notGiven.material = InterruptedMaterial::None;
    if (fn(notGiven).material != InterruptedMaterial::Unknown || interruptedMaterialName(fn(notGiven).material) != "unknown") return false;
    // An HTTP error is no cut at the output limit, whatever else the facts say: nothing was delivered.
    ReplyFacts httpError = cut("bass_specialist", 1800, 24);
    httpError.httpStatus = 529;
    const auto error = fn(httpError);
    if (error.status != DeliveryStatus::NoAnswer || error.cause != ClipCause::ProviderError || error.material != InterruptedMaterial::None ||
        error.recoverable || error.recoveredNotes != 0)
        return false;
    // Ended normally with nothing to see: no answer, unless the reply is a tool call.
    ReplyFacts nothing = complete("arranger");
    nothing.visibleChars = 0;
    ReplyFacts callOnly = nothing;
    callOnly.toolCall = true;
    const auto none = fn(nothing);
    if (none.status != DeliveryStatus::NoAnswer || none.recoveredNotes != 0 || none.recoverable || none.cause != ClipCause::None ||
        fn(callOnly).status != DeliveryStatus::Delivered)
        return false;
    // The same without a candidate: still no answer. "No viable candidate" is for an answer that came and holds none.
    ReplyFacts nothingNoCandidate = nothing;
    nothingNoCandidate.candidateCount = 0;
    if (fn(nothingNoCandidate).status != DeliveryStatus::NoAnswer) return false;
    // A refusal delivers nothing, also when it says why.
    ReplyFacts refused = complete("lead_composer");
    refused.stopReason = "refusal";
    const auto no = fn(refused);
    if (no.status != DeliveryStatus::NoAnswer || no.cause != ClipCause::Refusal || no.recoveredNotes != 0 || no.material != InterruptedMaterial::None) return false;
    // Cut by the context window: cut off, with its own cause, also when the answer is empty.
    ReplyFacts window = cut("bass_specialist", 1800, 24), windowEmpty = cut("bass_specialist", 0, 0, 4096, 3900);
    window.stopReason = windowEmpty.stopReason = "model_context_window_exceeded";
    if (fn(window).status != DeliveryStatus::DeliveredPartial || !fn(window).recoverable || fn(window).cause != ClipCause::ContextExhausted ||
        fn(window).material != InterruptedMaterial::RoleAnswer || fn(windowEmpty).status != DeliveryStatus::NoAnswer ||
        fn(windowEmpty).cause != ClipCause::ContextExhausted)
        return false;
    // Cut off inside a tool call, no visible text: a part arrived.
    ReplyFacts callCut = cut("bass_specialist", 0, 0, 4096, 3900);
    callCut.toolCall = true;
    if (fn(callCut).status != DeliveryStatus::DeliveredPartial || fn(callCut).recoverable || fn(callCut).cause != ClipCause::OutputLimit) return false;
    // Cut off without usage: the status is still set, the use is not reported and no reasoning share is claimed.
    ReplyFacts noUsage = cut("bass_specialist", 1800, 24);
    noUsage.usageReported = false;
    ReplyFacts noUsageEmpty = cut("bass_specialist", 0, 0, 4096, 3900);
    noUsageEmpty.usageReported = false;
    const auto quiet = fn(noUsage), quietEmpty = fn(noUsageEmpty);
    if (quiet.status != DeliveryStatus::DeliveredPartial || !quiet.recoverable || quiet.usageReported || quiet.outputTokens != 0 ||
        quietEmpty.status != DeliveryStatus::NoAnswer || quietEmpty.cause != ClipCause::OutputLimit)
        return false;
    const Json quietJson = roleDiagnosisToJson(quiet), usedJson = roleDiagnosisToJson(reasoning);
    if (quietJson["output_tokens"].dump() != "\"not reported\"" || quietJson["reasoning_tokens"].dump() != "\"not reported\"" ||
        usedJson["output_tokens"].dump() != "4096" || usedJson["reasoning_tokens"].dump() != "3900")
        return false;
    return partialYes.status == DeliveryStatus::DeliveredPartial && partialYes.recoverable && partialYes.recoveredNotes == 24 &&
           partialNo.status == DeliveryStatus::DeliveredPartial && !partialNo.recoverable &&
           empty.status == DeliveryStatus::NoAnswer && empty.recoveredNotes == 0 && empty.cause == ClipCause::OutputLimit &&
           fn(noCand).status == DeliveryStatus::NoViableCandidate &&
           reasoning.status == DeliveryStatus::NoAnswer && reasoning.cause == ClipCause::ReasoningExhausted &&
           invalid.status == DeliveryStatus::Delivered && invalid.cause == ClipCause::InvalidMusic &&
           fn(complete("arranger")).cause == ClipCause::None && fn(complete("arranger")).material == InterruptedMaterial::None &&
           fn(planCut).material == InterruptedMaterial::Plan && fn(toolCut).material == InterruptedMaterial::RoleToolCall &&
           partialYes.material == InterruptedMaterial::RoleAnswer;
}

int replyMode() {
    check(replyHolds(diagnoseReply), "US1 diagnoses");
    // A long reply that ended normally is delivered, whatever its length; a reply without usage still gets a status.
    ReplyFacts longReply = complete("arranger");
    longReply.outputTokens = 4096;
    longReply.usageReported = false;
    check(diagnoseReply(longReply).status == DeliveryStatus::Delivered, "normal end is delivered");
    const Json j = roleDiagnosisToJson(diagnoseReply(cut("bass_specialist", 1800, 24)));
    check(j["status"].asString() == "delivered_partial" && j["recoverable_notes"].asString() == "yes" && j["recovered_notes"].asInt() == 24 &&
              j["material"].asString() == "role_answer" && j["cause"].asString() == "output_limit",
          "diagnosis JSON");
    std::printf("reply: %s\n", j.dump().c_str());
    planted("truncated reply reported as delivered", !replyHolds([](const ReplyFacts& r) {
        RoleDiagnosis d = diagnoseReply(r);
        if (d.status == DeliveryStatus::DeliveredPartial) d.status = DeliveryStatus::Delivered;
        return d;
    }));
    planted("HTTP error reported as a partial answer", !replyHolds([](const ReplyFacts& r) {
        ReplyFacts f = r;
        f.httpStatus = 200;
        return diagnoseReply(f);
    }));
    planted("0 characters reported as delivered", !replyHolds([](const ReplyFacts& r) {
        RoleDiagnosis d = diagnoseReply(r);
        if (r.stopReason == "end_turn" && d.status == DeliveryStatus::NoAnswer && d.cause == ClipCause::None) d.status = DeliveryStatus::Delivered;
        return d;
    }));
    planted("refusal reported as an answer", !replyHolds([](const ReplyFacts& r) {
        ReplyFacts f = r;
        if (f.stopReason == "refusal") f.stopReason = "end_turn";
        return diagnoseReply(f);
    }));
    planted("provider error without its cause", !replyHolds([](const ReplyFacts& r) {
        RoleDiagnosis d = diagnoseReply(r);
        if (d.cause == ClipCause::ProviderError) d.cause = ClipCause::None;
        return d;
    }));
    planted("context window reported as the output limit", !replyHolds([](const ReplyFacts& r) {
        ReplyFacts f = r;
        if (f.stopReason == "model_context_window_exceeded") f.stopReason = "max_tokens";
        return diagnoseReply(f);
    }));
    planted("material not given reported as the role's answer", !replyHolds([](const ReplyFacts& r) {
        RoleDiagnosis d = diagnoseReply(r);
        if (d.material == InterruptedMaterial::Unknown) d.material = InterruptedMaterial::RoleAnswer;
        return d;
    }));
    planted("use not reported shown as 0", !replyHolds([](const ReplyFacts& r) {
        RoleDiagnosis d = diagnoseReply(r);
        d.usageReported = true;
        return d;
    }));
    planted("empty answer counted with notes", !replyHolds([](const ReplyFacts& r) {
        RoleDiagnosis d = diagnoseReply(r);
        if (d.status == DeliveryStatus::NoAnswer) d.recoveredNotes = 8;
        return d;
    }));
    planted("reasoning exhaustion reported as invalid music", !replyHolds([](const ReplyFacts& r) {
        RoleDiagnosis d = diagnoseReply(r);
        if (d.cause == ClipCause::ReasoningExhausted) d.cause = ClipCause::InvalidMusic;
        return d;
    }));
    if (failures) return 1;
    std::printf("mg2871_truncation_diagnosis_check reply: OK\n");
    return 0;
}

std::vector<BriefOutcome> plantedBatch() {
    std::vector<BriefOutcome> b;
    for (int i = 0; i < 30; ++i) {
        BriefOutcome o;
        o.briefId = "brief-" + std::to_string(i + 1);
        o.routeOkPlan = i % 4 != 3 || i >= 28;  // briefs 4, 8, ..., 28 (7 of 30) have no route-ok plan
        if (o.routeOkPlan) {
            o.reached.push_back(complete("lead_composer"));
            o.reached.push_back(i % 5 == 0 ? cut("bass_specialist", 0, 0) : complete("bass_specialist"));
        }
        b.push_back(o);
    }
    return b;
}

using BatchFn = std::function<Json(const std::vector<BriefOutcome>&)>;
bool batchHolds(const BatchFn& fn) {
    const auto briefs = plantedBatch();
    const Json r = fn(briefs);
    int noCand = 0;
    for (std::size_t i = 0; i < briefs.size(); ++i) {
        const Json& e = r["briefs"].asArray()[i];
        if (!briefs[i].routeOkPlan) {
            if (e["status"].asString() != "no_candidate" || e["roles"].asArray().size() != 0) return false;
            ++noCand;
        } else if (e["roles"].asArray().size() != briefs[i].reached.size()) {
            return false;
        }
    }
    return noCand == 7 && r["totals"]["no_candidate"].asInt() == 7;
}

using CountFn = std::function<int(const std::vector<ReplyFacts>&)>;
// A resumed project: 5 replies over 3 lineages. Replies without an id are not counted, neither as one lineage nor as one each.
bool lineagesHold(const CountFn& fn) {
    std::vector<ReplyFacts> resumed;
    for (const char* id : {"lin-a", "lin-b", "lin-a", "lin-c", "lin-b"}) {
        ReplyFacts f = complete("lead_composer");
        f.lineageId = id;
        resumed.push_back(f);
    }
    auto withUnnamed = resumed;
    withUnnamed.push_back(complete("lead_composer"));
    withUnnamed.push_back(complete("arranger"));
    return fn(resumed) == 3 && fn(withUnnamed) == 3 && fn({complete("lead_composer"), complete("arranger")}) == 0;
}

int batchMode() {
    const auto briefs = plantedBatch();
    int without = 0;
    for (const auto& b : briefs) without += b.routeOkPlan ? 0 : 1;
    check(without == 7, "fixture has 7 of 30 without a route-ok plan");
    check(batchHolds(batchReport), "US2 batch report");
    const Json r = batchReport(briefs);
    std::printf("batch totals: %s\n", r["totals"].dump().c_str());
    check(r["totals"]["no_answer"].asInt() == 5 && r["totals"]["delivered"].asInt() == 41, "batch totals");
    check(lineagesHold(countLineages), "US2 lineages counted once");
    planted("role reasons for briefs without a route-ok plan", !batchHolds([](const std::vector<BriefOutcome>& in) {
        auto copy = in;
        for (auto& b : copy)
            if (!b.routeOkPlan) {
                b.routeOkPlan = true;
                b.reached.push_back(cut("lead_composer", 0, 0));  // an invented stop reason
            }
        return batchReport(copy);
    }));
    planted("lineage counted twice", !lineagesHold([](const std::vector<ReplyFacts>& r) {
        int named = 0;
        for (const auto& f : r) named += f.lineageId.empty() ? 0 : 1;
        return named;
    }));
    if (failures) return 1;
    std::printf("mg2871_truncation_diagnosis_check batch: OK\n");
    return 0;
}

std::vector<StageFacts> allStages() {
    return {{RunStage::StoredResult, true, "", 0},
            {RunStage::OfflineFallback, true, "", -1},
            {RunStage::NoAnswerTruncation, true, "claude-fixture-model", 4096},
            {RunStage::ModelAcceptedPlan, true, "claude-fixture-model", 2100},
            {RunStage::Repair, true, "claude-fixture-model", 1300}};
}

using StageFn = std::function<std::vector<std::string>(const std::vector<StageFacts>&)>;
bool stagesHold(const StageFn& fn) {
    const std::vector<std::string> want{"no_answer_truncation: model claude-fixture-model, 4096 tokens",
                                        "repair: model claude-fixture-model, 1300 tokens",
                                        "model_accepted_plan: model claude-fixture-model, 2100 tokens",
                                        "offline_fallback: model unknown, tokens not reported", "stored_result: model unknown, 0 tokens"};
    auto some = allStages();
    some[1].happened = false;  // no fallback this time: no line, never shown as done
    return fn(allStages()) == want && fn(some).size() == 4;
}

using SupplyFn = std::function<Json(const FallbackRecord&)>;
bool supplyHolds(const SupplyFn& fn) {
    FallbackRecord notes{"bass_specialist", FallbackSupply::Notes, true, "", 0, 0};
    FallbackRecord words{"bass_specialist", FallbackSupply::CommentaryOnly, true, "claude-fixture-model", 4096, 200000};
    const Json a = fn(notes), b = fn(words);
    return a["supply"].asString() == "notes" && a["source"].asString() == "pinned_local_build" && a["model"].asString() == "unknown" &&
           a["output_limit"].asString() == "not reported" && b["supply"].asString() == "commentary_only" &&
           b["model"].asString() == "claude-fixture-model" && b["output_limit"].asInt() == 4096;
}

int stagesMode() {
    check(supplyHolds(fallbackRecordToJson), "US3 fallback record");
    check(stagesHold(stageLines), "US3 stage lines");
    for (const auto& l : stageLines(allStages())) std::printf("stage: %s\n", l.c_str());
    const std::string share = reasoningShareLine(3900, 4096, 4096);
    std::printf("%s\n", share.c_str());
    check(share == "reasoning 3900 of 4096 output tokens (95%), limit 4096", "reasoning share wording");
    check(reasoningShareLine(10, 0, 4096) == "reasoning share: not reported", "share without output tokens");
    check(reasoningShareLine(1, 100, 0) == "reasoning 1 of 100 output tokens (1%), limit not reported", "share without a limit");
    planted("commentary reported as notes", !supplyHolds([](const FallbackRecord& f) {
        FallbackRecord g = f;
        if (g.supply == FallbackSupply::CommentaryOnly) g.supply = FallbackSupply::Notes;
        return fallbackRecordToJson(g);
    }));
    planted("stages merged into one line", !stagesHold([](const std::vector<StageFacts>& s) {
        return std::vector<std::string>{"completed: " + std::to_string(s.size()) + " stages"};
    }));
    if (failures) return 1;
    std::printf("mg2871_truncation_diagnosis_check stages: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2871_truncation_diagnosis_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "reply") return replyMode();
    if (mode == "batch") return batchMode();
    if (mode == "stages") return stagesMode();
    std::printf("usage: mg2871_truncation_diagnosis_check reply|batch|stages\n");
    return 2;
}
