// MG-2871: see include/midigenesis/orchestration/truncation_diagnosis.h.
#include "midigenesis/orchestration/truncation_diagnosis.h"

#include <algorithm>
#include <set>

namespace mg::orch {

std::string interruptedMaterialName(InterruptedMaterial m) {
    switch (m) {
    case InterruptedMaterial::Plan: return "plan";
    case InterruptedMaterial::RoleToolCall: return "role_tool_call";
    case InterruptedMaterial::RoleAnswer: return "role_answer";
    case InterruptedMaterial::Unknown: return "unknown";
    case InterruptedMaterial::None: break;
    }
    return "none";
}

std::string deliveryStatusName(DeliveryStatus s) {
    switch (s) {
    case DeliveryStatus::DeliveredPartial: return "delivered_partial";
    case DeliveryStatus::NoAnswer: return "no_answer";
    case DeliveryStatus::NoViableCandidate: return "no_viable_candidate";
    case DeliveryStatus::Delivered: break;
    }
    return "delivered";
}

std::string clipCauseName(ClipCause c) {
    switch (c) {
    case ClipCause::OutputLimit: return "output_limit";
    case ClipCause::ReasoningExhausted: return "reasoning_exhausted";
    case ClipCause::InvalidMusic: return "invalid_music";
    case ClipCause::ContextExhausted: return "context_exhausted";
    case ClipCause::Refusal: return "refusal";
    case ClipCause::ProviderError: return "provider_error";
    case ClipCause::None: break;
    }
    return "none";
}

RoleDiagnosis diagnoseReply(const ReplyFacts& r) {
    RoleDiagnosis d;
    d.role = r.role;
    d.usageReported = r.usageReported;
    if (r.usageReported) {
        d.outputTokens = r.outputTokens;
        d.reasoningTokens = r.reasoningTokens;
    }
    if (r.httpStatus != 200 || r.stopReason == "refusal") {  // nothing was delivered, and nothing was cut off
        d.status = DeliveryStatus::NoAnswer;
        d.cause = r.httpStatus != 200 ? ClipCause::ProviderError : ClipCause::Refusal;
        return d;
    }
    const bool contextCut = r.stopReason == "model_context_window_exceeded";
    const bool cutOff = contextCut || r.stopReason == "max_tokens";
    const bool empty = r.visibleChars == 0 && !r.toolCall;
    if (cutOff) {
        d.material = r.material == InterruptedMaterial::None ? InterruptedMaterial::Unknown : r.material;
        const bool reasoningOnly = r.usageReported && empty && r.outputTokens > 0 && r.reasoningTokens * 10 >= r.outputTokens * 9;
        d.cause = contextCut ? ClipCause::ContextExhausted : reasoningOnly ? ClipCause::ReasoningExhausted : ClipCause::OutputLimit;
    }
    if (empty) {
        d.status = DeliveryStatus::NoAnswer;  // recovered notes stay 0
        return d;
    }
    if (!cutOff && !r.musicValid) d.cause = ClipCause::InvalidMusic;
    if (r.candidateCount == 0) {
        d.status = DeliveryStatus::NoViableCandidate;
        return d;
    }
    if (cutOff) {
        d.status = DeliveryStatus::DeliveredPartial;
        d.recoverable = r.parseableNotes > 0;
        d.recoveredNotes = std::max(0, r.parseableNotes);
        return d;
    }
    d.status = DeliveryStatus::Delivered;
    d.recoveredNotes = std::max(0, r.parseableNotes);
    return d;
}

Json roleDiagnosisToJson(const RoleDiagnosis& d) {
    Json j = Json::object();
    j["role"] = d.role;
    j["status"] = deliveryStatusName(d.status);
    j["material"] = interruptedMaterialName(d.material);
    j["cause"] = clipCauseName(d.cause);
    j["recoverable_notes"] = std::string(d.recoverable ? "yes" : "no");
    j["recovered_notes"] = d.recoveredNotes;
    j["output_tokens"] = d.usageReported ? Json(d.outputTokens) : Json(std::string("not reported"));
    j["reasoning_tokens"] = d.usageReported ? Json(d.reasoningTokens) : Json(std::string("not reported"));
    return j;
}

Json batchReport(const std::vector<BriefOutcome>& briefs) {
    int delivered = 0, partial = 0, noAnswer = 0, noViable = 0, noCandidate = 0;
    Json list = Json::array();
    for (const auto& b : briefs) {
        Json e = Json::object();
        e["brief"] = b.briefId;
        Json roles = Json::array();
        if (!b.routeOkPlan) {
            e["status"] = std::string("no_candidate");
            ++noCandidate;
        } else {
            e["status"] = std::string("reached");
            for (const auto& r : b.reached) {
                const RoleDiagnosis d = diagnoseReply(r);
                Json rj = Json::object();
                rj["role"] = d.role;
                rj["status"] = deliveryStatusName(d.status);
                rj["cause"] = clipCauseName(d.cause);
                roles.push(rj);
                switch (d.status) {
                case DeliveryStatus::Delivered: ++delivered; break;
                case DeliveryStatus::DeliveredPartial: ++partial; break;
                case DeliveryStatus::NoAnswer: ++noAnswer; break;
                case DeliveryStatus::NoViableCandidate: ++noViable; break;
                }
            }
        }
        e["roles"] = roles;
        list.push(e);
    }
    Json totals = Json::object();
    totals["delivered"] = delivered;
    totals["delivered_partial"] = partial;
    totals["no_answer"] = noAnswer;
    totals["no_viable_candidate"] = noViable;
    totals["no_candidate"] = noCandidate;
    Json j = Json::object();
    j["briefs"] = list;
    j["totals"] = totals;
    return j;
}

int countLineages(const std::vector<ReplyFacts>& replies) {
    std::set<std::string> ids;
    for (const auto& r : replies)
        if (!r.lineageId.empty()) ids.insert(r.lineageId);
    return static_cast<int>(ids.size());
}

std::string fallbackSupplyName(FallbackSupply s) {
    switch (s) {
    case FallbackSupply::Notes: return "notes";
    case FallbackSupply::CommentaryOnly: return "commentary_only";
    case FallbackSupply::None: break;
    }
    return "none";
}

namespace {
Json limitJson(std::int64_t v) { return v > 0 ? Json(v) : Json(std::string("not reported")); }
}  // namespace

Json fallbackRecordToJson(const FallbackRecord& f) {
    Json j = Json::object();
    j["role"] = f.role;
    j["supply"] = fallbackSupplyName(f.supply);
    j["source"] = std::string(f.fromPinnedLocalBuild ? "pinned_local_build" : "remote");
    j["model"] = f.remoteModel.empty() ? std::string("unknown") : f.remoteModel;
    j["output_limit"] = limitJson(f.remoteOutputLimit);
    j["context_limit"] = limitJson(f.remoteContextLimit);
    return j;
}

std::string runStageName(RunStage s) {
    switch (s) {
    case RunStage::NoAnswerTruncation: return "no_answer_truncation";
    case RunStage::Repair: return "repair";
    case RunStage::ModelAcceptedPlan: return "model_accepted_plan";
    case RunStage::OfflineFallback: return "offline_fallback";
    case RunStage::StoredResult: break;
    }
    return "stored_result";
}

std::vector<std::string> stageLines(const std::vector<StageFacts>& stages) {
    std::vector<std::string> out;
    for (const RunStage s : {RunStage::NoAnswerTruncation, RunStage::Repair, RunStage::ModelAcceptedPlan, RunStage::OfflineFallback,
                             RunStage::StoredResult}) {
        for (const auto& f : stages) {
            if (f.stage != s || !f.happened) continue;
            out.push_back(runStageName(s) + ": model " + (f.model.empty() ? std::string("unknown") : f.model) + ", " +
                          (f.tokens >= 0 ? std::to_string(f.tokens) + " tokens" : std::string("tokens not reported")));
        }
    }
    return out;
}

std::string reasoningShareLine(std::int64_t reasoning, std::int64_t output, std::int64_t limit) {
    if (output <= 0) return "reasoning share: not reported";
    const std::int64_t pct = (std::max<std::int64_t>(0, reasoning) * 100) / output;
    return "reasoning " + std::to_string(reasoning) + " of " + std::to_string(output) + " output tokens (" + std::to_string(pct) +
           "%), limit " + (limit > 0 ? std::to_string(limit) : std::string("not reported"));
}

}  // namespace mg::orch
