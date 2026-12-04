// MG-180 session audit and replay: canonical hashes, recording wrapper, JSON form and offline replay.
// Core module: no Qt, no network, no I/O.
#include "midigenesis/ai/audit.h"

#include <chrono>

#include "midigenesis/core/project.h"

namespace mg::ai {

namespace {
Json toolCallsJson(const std::vector<ToolCall>& calls) {
    JsonArray arr;
    for (const auto& c : calls) arr.push_back(Json(JsonObject{{"id", Json(c.id)}, {"input", c.input}, {"name", Json(c.name)}}));
    return Json(arr);
}
std::vector<ToolCall> toolCallsFrom(const Json& j) {
    std::vector<ToolCall> out;
    if (!j.isArray()) return out;
    for (const auto& v : j.asArray()) out.push_back({v["id"].asString(), v["name"].asString(), v["input"]});
    return out;
}
Json usageJson(const TokenUsage& u) {
    return Json(JsonObject{{"input", Json(u.inputTokens)},           {"output", Json(u.outputTokens)},
                           {"cache_creation", Json(u.cacheCreationInputTokens)}, {"cache_read", Json(u.cacheReadInputTokens)},
                           {"reasoning", Json(u.reasoningTokens)},  {"reported", Json(u.reported)}});
}
TokenUsage usageFrom(const Json& j) {
    TokenUsage u;
    u.inputTokens = j["input"].asInt();
    u.outputTokens = j["output"].asInt();
    u.cacheCreationInputTokens = j["cache_creation"].asInt();
    u.cacheReadInputTokens = j["cache_read"].asInt();
    u.reasoningTokens = j["reasoning"].asInt();
    u.reported = j["reported"].asBool();
    return u;
}
std::string redactedRequestText(const StructuredRequest& r, const PrivacyPolicy& p) {
    std::string s = "system: " + redactText(r.system, p) + "\n";
    for (const auto& t : r.turns) s += t.role + ": " + redactText(t.text, p) + "\n";
    return s;
}
// Secret-only redaction for identifiers (no personal-term or path policy needed, but key-like strings must go).
std::string scrubId(const std::string& s) { return redactText(s, PrivacyPolicy{}); }
}  // namespace

std::string requestSchemaHash(const StructuredRequest& r) {
    JsonArray tools;
    for (const auto& t : r.tools) tools.push_back(Json(JsonObject{{"input_schema", t.inputSchema}, {"name", Json(t.name)}}));
    return sha256Hex(Json(JsonObject{{"output_schema", r.outputSchema ? *r.outputSchema : Json()}, {"tools", Json(tools)}}).dump());
}

std::string requestHash(const StructuredRequest& r) {
    JsonArray turns;
    for (const auto& t : r.turns) turns.push_back(Json(JsonObject{{"role", Json(t.role)}, {"text", Json(t.text)}}));
    JsonObject o{{"max_tokens", Json(r.maxTokens)}, {"model", Json(r.model)}, {"schema_hash", Json(requestSchemaHash(r))},
                 {"system", Json(r.system)}, {"turns", Json(turns)}};
    if (!r.reasoning.empty()) o["reasoning"] = Json(r.reasoning);  // MG-625: only when set, so earlier hashes stay
    return sha256Hex(Json(std::move(o)).dump());
}

std::string responseHash(const StructuredResponse& r) {
    return sha256Hex(Json(JsonObject{{"stop_reason", Json(stopReasonName(r.stopReason))}, {"text", Json(r.text)}, {"tool_calls", toolCallsJson(r.toolCalls)}})
                         .dump());
}

void markAccepted(SessionAudit& a, const std::string& scoreHash) { a.acceptedScoreHash = scoreHash; }

Json auditToJson(const SessionAudit& a) {
    JsonArray records;
    for (const auto& r : a.records) {
        JsonArray tools;
        for (const auto& t : r.tools) tools.push_back(Json(t));
        JsonObject o{{"seq", Json(r.seq)},
                     {"provider", Json(r.provider)},
                     {"provider_kind", Json(r.providerKind)},
                     {"mock", Json(r.mock)},
                     {"model", Json(r.model)},
                     {"schema_hash", Json(r.schemaHash)},
                     {"request_hash", Json(r.requestHash)},
                     {"response_hash", Json(r.responseHash)},
                     {"tools", Json(tools)},
                     {"stop_reason", Json(r.stopReason)},
                     {"stop_reason_raw", Json(r.stopReasonRaw)},
                     {"failure_code", Json(r.failureCode)},
                     {"failure_kind", Json(r.failureKind)},
                     {"failure_status", Json(r.failureStatus)},
                     {"request_id", Json(r.requestId)},
                     {"usage", usageJson(r.usage)}};
        if (r.latencyMs) o["latency_ms"] = Json(*r.latencyMs);  // unknown latency (format 1) is omitted, never 0
        if (r.transcript) {
            const auto& t = *r.transcript;
            o["transcript"] = Json(JsonObject{{"request", Json(t.request)},
                                              {"response_text", Json(t.responseText)},
                                              {"tool_calls", toolCallsJson(t.toolCalls)},
                                              {"stop_reason", Json(t.stopReason)},
                                              {"usage", usageJson(t.usage)},
                                              {"redaction_altered", Json(t.redactionAltered)}});
        }
        if (!r.requestedModel.empty()) o["requested_model"] = Json(r.requestedModel);
        o["selection"] = Json(r.selection);
        o["pinned_model"] = Json(r.pinnedModel);
        o["pin_held"] = Json(r.pinHeld);
        o["capability_probe"] = Json(r.capabilityProbe);
        records.push_back(Json(o));
    }
    return Json(JsonObject{{"version", Json(a.version)},
                           {"format", Json("midigenesis.session-audit")},
                           {"session", Json(a.sessionId)},
                           {"app_version", Json(a.appVersion)},
                           {"created_utc", Json(a.createdUtc)},
                           {"nondeterminism", Json(a.nondeterminism)},
                           {"transcript_included", Json(a.transcriptIncluded)},
                           {"capabilities", Json(JsonObject{{"max_output_tokens", Json(a.maxOutputTokens)},
                                                            {"tool_use", Json(a.toolUse)},
                                                            {"structured_output", Json(a.structuredOutput)},
                                                            {"system_prompt", Json(a.systemPrompt)}})},
                           {"records", Json(records)},
                           {"overflow", Json(a.overflow)},
                           {"accepted_score_hash", Json(a.acceptedScoreHash)},
                           {"model_selection", selectionRecordToJson(a.modelSelection)}});
}

Result<SessionAudit> auditFromJson(const Json& j) {
    using R = Result<SessionAudit>;
    if (!j.isObject() || j["format"].asString() != "midigenesis.session-audit" || !j["records"].isArray())
        return R::fail("audit.format", "not a MidiGenesis session audit");
    SessionAudit a;
    a.version = static_cast<int>(j["version"].asInt());
    if (a.version < 1 || a.version > kAuditFormatVersion)
        return R::fail("audit.version", "session audit version " + std::to_string(a.version) + " is not supported by this build");
    a.sessionId = j["session"].asString();
    a.appVersion = j["app_version"].asString();
    a.createdUtc = j["created_utc"].asString();
    a.nondeterminism = j["nondeterminism"].asString(kNondeterminismNote);
    a.transcriptIncluded = j["transcript_included"].asBool();
    const auto& caps = j["capabilities"];
    a.maxOutputTokens = static_cast<int>(caps["max_output_tokens"].asInt());
    a.toolUse = caps["tool_use"].asBool();
    a.structuredOutput = caps["structured_output"].asBool();
    a.systemPrompt = caps["system_prompt"].asBool(true);
    a.overflow = static_cast<int>(j["overflow"].asInt());
    a.acceptedScoreHash = j["accepted_score_hash"].asString();
    if (j.contains("model_selection")) {  // MG-657; absent in audits written before it: selection none
        auto sel = selectionRecordFromJson(j["model_selection"]);
        if (!sel.ok()) return R::fail(sel.error().code, sel.error().message);
        a.modelSelection = sel.value();
    }
    for (const auto& v : j["records"].asArray()) {
        if (!v.isObject()) return R::fail("audit.format", "an audit record is not an object");
        AuditRecord r;
        r.seq = static_cast<int>(v["seq"].asInt());
        r.provider = v["provider"].asString();
        r.providerKind = v["provider_kind"].asString();
        r.mock = v["mock"].asBool();
        r.model = v["model"].asString();
        if (v["requested_model"].isString()) r.requestedModel = v["requested_model"].asString();
        r.schemaHash = v["schema_hash"].asString();
        r.requestHash = v["request_hash"].asString();
        r.responseHash = v["response_hash"].asString();
        if (v["tools"].isArray())
            for (const auto& t : v["tools"].asArray()) r.tools.push_back(t.asString());
        r.stopReason = v["stop_reason"].asString();
        r.stopReasonRaw = v["stop_reason_raw"].asString();  // absent in format 1: unknown (empty)
        if (v.contains("latency_ms") && v["latency_ms"].isNumber()) r.latencyMs = v["latency_ms"].asInt();
        r.failureCode = v["failure_code"].asString();
        r.failureKind = v["failure_kind"].asString();
        r.failureStatus = static_cast<int>(v["failure_status"].asInt());
        r.requestId = v["request_id"].asString();
        r.usage = usageFrom(v["usage"]);
        if (v["selection"].isString()) r.selection = v["selection"].asString();  // MG-657 fields; older audits: defaults
        if (v["pinned_model"].isString()) r.pinnedModel = v["pinned_model"].asString();
        if (v["pin_held"].isBool()) r.pinHeld = v["pin_held"].asBool();
        if (v["capability_probe"].isString()) r.capabilityProbe = v["capability_probe"].asString();
        if (v.contains("transcript")) {
            const auto& t = v["transcript"];
            AuditTranscript tr;
            tr.request = t["request"].asString();
            tr.responseText = t["response_text"].asString();
            tr.toolCalls = toolCallsFrom(t["tool_calls"]);
            tr.stopReason = t["stop_reason"].asString();
            tr.usage = usageFrom(t["usage"]);
            tr.redactionAltered = t["redaction_altered"].asBool();
            r.transcript = tr;
        }
        a.records.push_back(std::move(r));
    }
    return a;
}

// ---------------- recording ----------------
RecordingProvider::RecordingProvider(ModelProvider& inner, SessionAudit& audit, bool recordTranscript, PrivacyPolicy policy)
    : inner_(inner), audit_(audit), transcript_(recordTranscript), policy_(std::move(policy)) {
    const auto caps = inner_.capabilities();
    audit_.maxOutputTokens = caps.maxOutputTokens;
    audit_.toolUse = caps.toolUse;
    audit_.structuredOutput = caps.structuredOutput;
    audit_.systemPrompt = caps.systemPrompt;
    if (transcript_) audit_.transcriptIncluded = true;
}

StructuredResponse RecordingProvider::send(const StructuredRequest& req) {
    const auto t0 = std::chrono::steady_clock::now();
    // MG-657: a pinned run never sends a request for another model; the refusal is recorded (pin_held false) and is
    // not retryable, so nothing resends it.
    const auto& sel = audit_.modelSelection;
    const bool pinned = sel.selection == SelectionReason::Pinned && !sel.pinnedModel.empty();
    StructuredResponse r;
    if (pinned && req.model != sel.pinnedModel) {
        r.ok = false;
        r.model = req.model;
        r.providerName = inner_.name();
        r.isMock = inner_.isMock();
        r.failure = makeFailure(FailureKind::PolicyRefused, "connect.pinned_unavailable",
                                "this run is pinned to " + sel.pinnedModel + "; a request for another model was not sent");
        r.failure.retryable = false;
    } else {
        r = inner_.send(req);
    }
    const auto latency = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    ++seq_;
    if (audit_.records.size() >= kMaxAuditRecords) {
        ++audit_.overflow;
        return r;
    }
    AuditRecord rec;
    rec.seq = seq_;
    rec.provider = r.providerName.empty() ? inner_.name() : r.providerName;
    rec.providerKind = providerKindName(inner_.capabilities().kind);
    rec.mock = inner_.isMock() || r.isMock;
    rec.model = r.model.empty() ? req.model : r.model;
    if (!r.model.empty() && !req.model.empty() && r.model != req.model) rec.requestedModel = req.model;  // served != requested
    rec.selection = selectionReasonName(sel.selection);
    rec.pinnedModel = sel.selection == SelectionReason::Pinned ? sel.pinnedModel : std::string();
    rec.capabilityProbe = sel.capabilityProbe.empty() ? std::string(kCapabilityProbeNotProbed) : sel.capabilityProbe;
    if (pinned) {
        rec.pinHeld = req.model == sel.pinnedModel && rec.model == sel.pinnedModel;
        if (!rec.pinHeld && rec.requestedModel.empty()) rec.requestedModel = sel.pinnedModel;
    }
    rec.schemaHash = requestSchemaHash(req);
    rec.requestHash = requestHash(req);
    for (const auto& t : req.tools) rec.tools.push_back(t.name);
    rec.stopReason = stopReasonName(r.stopReason);
    rec.stopReasonRaw = r.stopReasonRaw;
    rec.latencyMs = static_cast<std::int64_t>(latency);
    rec.usage = r.usage;
    rec.requestId = scrubId(r.requestId);
    if (r.ok) {
        rec.responseHash = responseHash(r);
    } else {
        rec.failureCode = r.failure.code;
        rec.failureKind = failureKindName(r.failure.kind);
        rec.failureStatus = r.failure.httpStatus;
    }
    if (transcript_) {
        AuditTranscript t;
        t.request = redactedRequestText(req, policy_);
        t.responseText = redactText(r.text, policy_);
        t.toolCalls = r.toolCalls;
        t.stopReason = rec.stopReason;
        t.usage = r.usage;
        t.redactionAltered = t.responseText != r.text;
        rec.transcript = std::move(t);
    }
    audit_.records.push_back(std::move(rec));
    return r;
}

// ---------------- replay ----------------
ReplayProvider::ReplayProvider(SessionAudit audit) : audit_(std::move(audit)) {
    name_ = "replay:" + (audit_.records.empty() ? std::string("empty") : audit_.records.front().provider);
}

ProviderCapabilities ReplayProvider::capabilities() const {
    ProviderCapabilities c;
    c.kind = ProviderKind::Mock;
    c.remote = false;
    c.toolUse = audit_.toolUse;
    c.structuredOutput = audit_.structuredOutput;
    c.systemPrompt = audit_.systemPrompt;
    c.maxOutputTokens = audit_.maxOutputTokens;
    return c;
}

StructuredResponse ReplayProvider::send(const StructuredRequest& req) {
    auto fail = [&](const std::string& code, const std::string& msg) {
        return failedResponse(*this, makeFailure(FailureKind::InvalidRequest, code, msg));
    };
    if (audit_.overflow > 0) return fail("replay.truncated_audit", "the audit was truncated (record cap reached); it cannot be replayed");
    if (!audit_.transcriptIncluded) return fail("replay.no_transcript", "the audit has no transcript; hashes alone cannot reproduce answers");
    if (next_ >= static_cast<int>(audit_.records.size()))
        return fail("replay.exhausted", "the session asked for more answers than were recorded (" + std::to_string(audit_.records.size()) + ")");
    const auto& rec = audit_.records[static_cast<std::size_t>(next_)];
    if (!rec.transcript) return fail("replay.no_transcript", "record " + std::to_string(rec.seq) + " has no transcript");
    if (requestHash(req) != rec.requestHash)
        return fail("replay.diverged", "the request differs from record " + std::to_string(rec.seq) + " (request hash mismatch); replay stopped");
    ++next_;
    const auto& t = *rec.transcript;
    altered_ = altered_ || t.redactionAltered;
    StructuredResponse out;
    out.providerName = name_;
    out.providerKind = ProviderKind::Mock;
    out.isMock = true;
    out.model = rec.model;
    out.usage = t.usage;
    out.stopReasonRaw = rec.stopReasonRaw.empty() ? t.stopReason : rec.stopReasonRaw;
    out.stopReason = parseStopReason(t.stopReason);
    if (!rec.failureCode.empty()) {
        FailureKind kind = FailureKind::InvalidRequest;  // unknown recorded kinds replay as invalid_request
        for (int k = static_cast<int>(FailureKind::Offline); k <= static_cast<int>(FailureKind::ContextExhausted); ++k)
            if (failureKindName(static_cast<FailureKind>(k)) == rec.failureKind) kind = static_cast<FailureKind>(k);
        out.failure = makeFailure(kind, rec.failureCode, "replayed failure (" + rec.failureCode + ")", rec.failureStatus);
        return out;
    }
    out.ok = true;
    out.text = t.responseText;
    out.toolCalls = t.toolCalls;
    return out;
}

}  // namespace mg::ai
