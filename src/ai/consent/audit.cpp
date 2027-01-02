// MG-180 session audit and replay: canonical hashes, recording wrapper, JSON form and offline replay.
// Core module: no Qt, no network, no I/O.
#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/cache_marks.h"

#include <algorithm>
#include <chrono>
#include <map>
#include <set>
#include <optional>
#include <utility>

#include "midigenesis/ai/model_support.h"
#include "midigenesis/ai/record_text.h"
#include "midigenesis/ai/redaction_surfaces.h"
#include "midigenesis/core/project.h"

namespace mg::ai {

namespace {
// MG-2620: an effort setting is a short word; keep at most 16 printable ASCII characters, anything else becomes '?'.
std::string boundedEffort(const std::string& v) {
    std::string out;
    for (char c : v) {
        if (out.size() >= 16) break;
        out.push_back(c >= 0x20 && c < 0x7f ? c : '?');
    }
    return out;
}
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
    // MG-3474: the CLI transcript's free text is the one shared surface redaction. MG-4171: a turn's tool calls and tool
    // results follow its line; a tool call's input goes through the send path's own redactJson (privacy.h). Thinking blocks
    // are never written (MG-1214).
    std::string s = "system: " + redactSurfaceText(r.system, p) + "\n";
    for (const auto& t : r.turns) {
        s += t.role + ": " + redactSurfaceText(t.text, p) + "\n";
        for (const auto& c : t.toolCalls) s += "  tool_call " + c.name + " " + c.id + ": " + redactJson(c.input, p).dump() + "\n";
        for (const auto& tr : t.toolResults)
            s += "  tool_result " + tr.toolUseId + (tr.isError ? " (error)" : "") + ": " + redactSurfaceText(tr.content, p) + "\n";
    }
    return s;
}

// MG-677: the three telemetry values of a record of class `cls` under declaration `d`.
void stampTelemetry(AuditRecord& rec, const LocalModelDeclaration& d) {
    if (rec.providerClass != "local") {
        rec.runtime = rec.weightFormat = rec.quantisation = kTelemetryNotApplicable;
        return;
    }
    auto value = [](const std::string& v) { return v.empty() ? std::string(kTelemetryUnknown) : redactTelemetryValue(v); };
    rec.runtime = value(d.runtime);
    rec.weightFormat = value(d.weightFormat);
    rec.quantisation = value(d.quantisation);
}
std::string telemetryOr(const Json& v) {
    return v.isString() && !v.asString().empty() ? v.asString() : std::string(kTelemetryUnknown);
}
// ---------------- run setup (MG-2357) ----------------
std::string toolSetHash(const std::vector<ToolDefinition>& tools) {
    JsonArray arr;
    for (const auto& t : tools)
        arr.push_back(Json(JsonObject{{"name", Json(t.name)}, {"description", Json(t.description)}, {"input_schema", t.inputSchema}}));
    return sha256Hex(Json(std::move(arr)).dump());
}
std::string outputSchemaHashOf(const StructuredRequest& r) { return r.outputSchema ? sha256Hex(r.outputSchema->dump()) : std::string(); }
std::string briefTextOf(const StructuredRequest& r) {
    for (const auto& t : r.turns)
        if (t.role == "user") return t.text;
    return {};
}
Json textOrNull(const std::string& s) { return s.empty() ? Json() : Json(s); }
Json promptFormatJson(const PromptFormatDeclaration& f) {
    return f.name.empty() ? Json() : Json(JsonObject{{"name", Json(f.name)}, {"version", Json(f.version)}});
}
Json budgetJson(const std::optional<BudgetLimits>& b) {
    if (!b) return Json();
    return Json(JsonObject{{"max_requests", Json(b->maxRequests)},
                           {"max_input_tokens", Json(b->maxInputTokens)},
                           {"max_output_tokens", Json(b->maxOutputTokens)},
                           {"max_total_tokens", Json(b->maxTotalTokens)},
                           {"max_cost", Json(b->maxCost)},
                           {"max_duration_ms", Json(b->maxDurationMs)}});
}
// The task contract, one entry per field, in the order the reasons are listed.
std::vector<std::pair<std::string, Json>> contractFields(const RunSetup& s) {
    return {{"prompt_format", promptFormatJson(s.promptFormat)}, {"system_hash", Json(s.systemHash)},
            {"brief_hash", Json(s.briefHash)},                   {"tool_schema_hash", Json(s.toolSchemaHash)},
            {"output_schema_hash", textOrNull(s.outputSchemaHash)}, {"budget", budgetJson(s.budget)}};
}
Json runSetupJson(const RunSetup& s) {
    JsonObject o;
    for (const auto& [name, value] : contractFields(s)) o[name] = value;
    JsonArray tools;
    for (const auto& t : s.tools) tools.push_back(Json(t));
    o["tools"] = Json(std::move(tools));
    o["model_requested"] = Json(s.modelRequested);
    o["effort"] = textOrNull(s.effort);
    o["temperature"] = s.temperature ? Json(*s.temperature) : Json();
    o["max_output_tokens"] = Json(s.maxOutputTokens);
    o["provider_class"] = Json(s.providerClass);
    o["mock"] = Json(s.mock);
    o["contract_changed"] = Json(s.contractChanged);
    o["contract_fingerprint"] = Json(contractFingerprint(s));
    return Json(std::move(o));
}
Result<RunSetup> runSetupFrom(const Json& j) {
    auto bad = [](const std::string& what) { return Result<RunSetup>::fail("audit.format", "the audit's run setup is not valid: " + what); };
    if (!j.isObject()) return bad("not an object");
    for (const char* f : kRunSetupFields)
        if (!j.contains(f)) return bad(std::string(f) + " is missing");
    RunSetup s;
    if (const Json& f = j["prompt_format"]; f.isObject()) s.promptFormat = {f["name"].asString(), f["version"].asString()};
    s.systemHash = j["system_hash"].asString();
    s.briefHash = j["brief_hash"].asString();
    if (!j["tools"].isArray()) return bad("tools is not a list");
    for (const auto& t : j["tools"].asArray()) s.tools.push_back(t.asString());
    s.toolSchemaHash = j["tool_schema_hash"].asString();
    if (j["output_schema_hash"].isString()) s.outputSchemaHash = j["output_schema_hash"].asString();
    if (const Json& b = j["budget"]; b.isObject()) {
        BudgetLimits l;
        l.maxRequests = static_cast<int>(b["max_requests"].asInt());
        l.maxInputTokens = b["max_input_tokens"].asInt();
        l.maxOutputTokens = b["max_output_tokens"].asInt();
        l.maxTotalTokens = b["max_total_tokens"].asInt();
        l.maxCost = b["max_cost"].asDouble();
        l.maxDurationMs = b["max_duration_ms"].asInt();
        s.budget = l;
    }
    s.modelRequested = j["model_requested"].asString();
    if (j["effort"].isString()) s.effort = j["effort"].asString();
    if (j["temperature"].isNumber()) s.temperature = j["temperature"].asDouble();
    s.maxOutputTokens = static_cast<int>(j["max_output_tokens"].asInt());
    s.providerClass = j["provider_class"].asString();
    s.mock = j["mock"].asBool();
    s.contractChanged = j["contract_changed"].asBool();
    if (j["contract_fingerprint"].asString() != contractFingerprint(s)) return bad("contract_fingerprint does not match its fields");
    return s;
}
}  // namespace

std::string contractFingerprint(const RunSetup& s) {
    JsonObject o;
    for (const auto& [name, value] : contractFields(s)) o[name] = value;
    return sha256Hex(Json(std::move(o)).dump());
}

std::string providerClassFor(const std::string& providerKind, bool remote, bool mock, const std::string& providerName) {
    if (mock) return providerName.rfind("replay:", 0) == 0 ? "replay" : "mock";
    if (providerKind == "local-compatible") return remote ? "cloud" : "local";
    if (providerKind == "claude") return "cloud";
    if (providerKind == "mock") return "mock";
    return "offline";
}

std::string redactTelemetryValue(const std::string& value) {
    std::string v = redactText(value, PrivacyPolicy{});
    if (v.size() > kTelemetryMaxChars) {
        std::size_t cut = kTelemetryMaxChars;
        while (cut > 0 && (static_cast<unsigned char>(v[cut]) & 0xC0) == 0x80) --cut;  // never split a UTF-8 sequence
        v.resize(cut);
    }
    return v;
}

std::string requestSchemaHash(const StructuredRequest& r) {
    JsonArray tools;
    for (const auto& t : r.tools) tools.push_back(Json(JsonObject{{"input_schema", t.inputSchema}, {"name", Json(t.name)}}));
    return sha256Hex(Json(JsonObject{{"output_schema", r.outputSchema ? *r.outputSchema : Json()}, {"tools", Json(tools)}}).dump());
}

std::string requestHash(const StructuredRequest& r) { return requestHash(r, 1); }

std::string requestHash(const StructuredRequest& r, int version) {
    JsonArray turns;
    for (const auto& t : r.turns) {
        JsonObject turn{{"role", Json(t.role)}, {"text", Json(t.text)}};
        if (version >= 2) {  // MG-4170: tool calls and results, only for turns that have them (content blocks never)
            if (!t.toolCalls.empty()) turn["tool_calls"] = toolCallsJson(t.toolCalls);
            if (!t.toolResults.empty()) {
                JsonArray results;
                for (const auto& x : t.toolResults)
                    results.push_back(Json(JsonObject{{"content", Json(x.content)}, {"error", Json(x.isError)}, {"for", Json(x.toolUseId)}}));
                turn["tool_results"] = Json(std::move(results));
            }
        }
        turns.push_back(Json(std::move(turn)));
    }
    JsonObject o{{"max_tokens", Json(r.maxTokens)}, {"model", Json(r.model)}, {"schema_hash", Json(requestSchemaHash(r))},
                 {"system", Json(r.system)}, {"turns", Json(turns)}};
    if (!r.reasoning.empty()) o["reasoning"] = Json(r.reasoning);  // MG-625: only when set, so earlier hashes stay
    if (r.grammar) o["grammar_sha256"] = Json(r.grammar->sha256);  // MG-1254: only when attached
    if (r.cachePrefix) o["cache_prefix"] = Json(true);  // MG-1330: only when asked for
    if (r.cachePrefix && r.stableContextTurn) o["stable_turn"] = Json(static_cast<std::int64_t>(*r.stableContextTurn));  // MG-1368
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
                     {"request_hash_version", Json(r.requestHashVersion)},  // MG-4170
                     {"request_hash_v1", Json(r.requestHashV1)},            // MG-4170 FR-008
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
        if (r.connectMs) o["connect_ms"] = Json(*r.connectMs);         // MG-1357: only when measured
        if (r.firstByteMs) o["first_byte_ms"] = Json(*r.firstByteMs);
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
        if (r.cache) o["cache"] = *r.cache;  // MG-1368: only on a Claude call with caching on
        if (!r.modelReported) o["model_reported"] = Json(false);  // MG-3798
        o["selection"] = Json(r.selection);
        o["pinned_model"] = Json(r.pinnedModel);
        o["pin_held"] = Json(r.pinHeld);
        o["capability_probe"] = Json(r.capabilityProbe);
        o["provider_class"] = Json(r.providerClass);
        o["runtime"] = Json(r.runtime);
        o["weight_format"] = Json(r.weightFormat);
        o["quantisation"] = Json(r.quantisation);
        o["effort_sent"] = r.effortSent.empty() ? Json() : Json(r.effortSent);  // MG-2620: null when none was sent
        if (!r.effortAccepted.empty()) o["effort_accepted"] = Json(r.effortAccepted);  // MG-2596: only with a verdict
        o["capability_fingerprint"] = Json(r.capabilityFingerprint);  // MG-1155
        if (!r.previousCapabilityFingerprint.empty()) o["previous_capability_fingerprint"] = Json(r.previousCapabilityFingerprint);
        records.push_back(Json(o));
    }
    JsonObject out{{"version", Json(a.version)},
                           {"capability_fingerprints", capabilityFingerprintsJson({&a})},  // MG-1155 (FR-003)
                           {"model_support", modelSupportJson(a)},                          // MG-2322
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
                           {"model_selection", selectionRecordToJson(a.modelSelection)}};
    if (a.runSetup) out["run_setup"] = runSetupJson(*a.runSetup);  // MG-2357; an older audit is written back without it
    return Json(std::move(out));
}

Json modelSupportJson(const SessionAudit& a) {
    // One record per provider and model (std::map: sorted by provider, then model). The adapter values are the audit's
    // declared capabilities with the record's provider kind; streaming is that kind's adapter default. The hints are the
    // run's model metadata (not serialised, so an audit read back from JSON says "not recorded").
    const CapabilityHints& h = a.capabilityHints;
    const bool hintsRecorded = h.contextTokens || h.maxOutputTokens || h.toolUse || h.structuredOutput || h.reasoning || h.effortLevels;
    std::map<std::pair<std::string, std::string>, std::vector<const AuditRecord*>> byModel;
    for (const auto& r : a.records) byModel[{r.provider, r.requestedModel.empty() ? r.model : r.requestedModel}].push_back(&r);
    Json out = Json::array();
    for (const auto& [key, recs] : byModel) {
        const ProviderKind kind = providerKindFromName(recs.front()->providerKind).value_or(ProviderKind::Offline);
        ProviderCapabilities caps = adapterCapabilitiesFor(kind, false);
        if (kind != ProviderKind::Offline) {
            caps.toolUse = a.toolUse;
            caps.structuredOutput = a.structuredOutput;
            caps.systemPrompt = a.systemPrompt;
            caps.maxOutputTokens = a.maxOutputTokens;
        }
        std::vector<SupportObservation> obs;
        for (const AuditRecord* r : recs) obs.push_back(observationOf(*r));
        out.push(modelSupportToJson(modelSupportRecord(key.first, kind, key.second, caps, h, hintsRecorded, obs)));
    }
    return out;
}

Json capabilityFingerprintsJson(const std::vector<const SessionAudit*>& audits) {
    std::map<std::string, std::set<std::string>> byModel;
    for (const SessionAudit* a : audits)
        for (const auto& r : a->records) byModel[r.provider + "\n" + r.model].insert(r.capabilityFingerprint);
    Json capfps = Json::array();
    for (const auto& [key, fps] : byModel)
        for (const auto& fp : fps) {
            const auto cut = key.find('\n');
            capfps.push(Json(JsonObject{{"provider", Json(key.substr(0, cut))}, {"model", Json(key.substr(cut + 1))}, {"fingerprint", Json(fp)}}));
        }
    return capfps;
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
    if (j.contains("run_setup")) {  // MG-2357; absent in audits written before it: setup unknown
        auto setup = runSetupFrom(j["run_setup"]);
        if (!setup.ok()) return R(setup.error());
        a.runSetup = std::move(setup).take();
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
        if (v.contains("cache") && v["cache"].isObject()) r.cache = v["cache"];  // MG-1368: absent = no cache settings
        r.modelReported = v["model_reported"].asBool(true);  // MG-3798: absent = reported
        if (v["effort_sent"].isString()) r.effortSent = v["effort_sent"].asString();  // MG-2620: absent or null = none
        if (v["effort_accepted"].isString()) {  // MG-2596: absent = no verdict; only the three words are read
            const std::string e = v["effort_accepted"].asString();
            if (e == "honoured" || e == "ignored" || e == "unknown") r.effortAccepted = e;
        }
        r.schemaHash = v["schema_hash"].asString();
        r.requestHash = v["request_hash"].asString();
        r.requestHashVersion = 1;  // MG-4170: audits written before the field fingerprinted role and text only
        if (v.contains("request_hash_version")) {
            const Json& hv = v["request_hash_version"];
            if (!hv.isInt() || (hv.asInt() != 1 && hv.asInt() != 2))
                return R::fail("audit.format", "audit record " + std::to_string(r.seq) + " has an unknown request_hash_version");
            r.requestHashVersion = static_cast<int>(hv.asInt());
        }
        r.requestHashV1 = v["request_hash_v1"].asString();  // empty when absent
        r.responseHash = v["response_hash"].asString();
        if (v["tools"].isArray())
            for (const auto& t : v["tools"].asArray()) r.tools.push_back(t.asString());
        r.stopReason = v["stop_reason"].asString();
        r.stopReasonRaw = v["stop_reason_raw"].asString();  // absent in format 1: unknown (empty)
        if (v.contains("latency_ms") && v["latency_ms"].isNumber()) r.latencyMs = v["latency_ms"].asInt();
        if (v.contains("connect_ms") && v["connect_ms"].isNumber()) r.connectMs = v["connect_ms"].asInt();  // MG-1357
        if (v.contains("first_byte_ms") && v["first_byte_ms"].isNumber()) r.firstByteMs = v["first_byte_ms"].asInt();
        r.failureCode = v["failure_code"].asString();
        r.failureKind = v["failure_kind"].asString();
        r.failureStatus = static_cast<int>(v["failure_status"].asInt());
        r.requestId = v["request_id"].asString();
        r.usage = usageFrom(v["usage"]);
        if (v["selection"].isString()) r.selection = v["selection"].asString();  // MG-657 fields; older audits: defaults
        if (v["pinned_model"].isString()) r.pinnedModel = v["pinned_model"].asString();
        if (v["pin_held"].isBool()) r.pinHeld = v["pin_held"].asBool();
        if (v["capability_probe"].isString()) r.capabilityProbe = v["capability_probe"].asString();
        // MG-677 fields; older audits: class derived (remote unknown), telemetry unknown
        r.providerClass = v["provider_class"].isString() && !v["provider_class"].asString().empty()
                              ? v["provider_class"].asString()
                              : providerClassFor(r.providerKind, false, r.mock, r.provider);
        r.runtime = telemetryOr(v["runtime"]);
        r.weightFormat = telemetryOr(v["weight_format"]);
        r.quantisation = telemetryOr(v["quantisation"]);
        if (v["capability_fingerprint"].isString()) r.capabilityFingerprint = v["capability_fingerprint"].asString();  // MG-1155
        if (v["previous_capability_fingerprint"].isString()) r.previousCapabilityFingerprint = v["previous_capability_fingerprint"].asString();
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

std::string_view pinStatus(const AuditRecord& r) {
    if (r.pinnedModel.empty()) return {};
    if (!r.modelReported) return r.pinHeld ? "not proven" : "not reported";
    if (!r.pinHeld) return "not held";
    return r.failureCode.empty() ? "held" : "not reported";
}

// ---------------- recording ----------------
namespace {
// MG-1329/MG-1331: not retryable, so nothing resends it and no other model or provider is tried.
ProviderFailure pinFailure(PinStopReason why, std::string message) {
    auto f = makeFailure(FailureKind::PolicyRefused, why == PinStopReason::Mismatch ? kPinMismatchCode : kPinNotReportedCode, std::move(message));
    f.retryable = false;
    return f;
}
}  // namespace

bool answeredByOtherModel(const StructuredResponse& r) {
    return !r.ok && r.failure.httpStatus != 0 && (r.failure.code == kPinMismatchCode || r.failure.code == kPinNotReportedCode);
}

RecordingProvider::RecordingProvider(ModelProvider& inner, SessionAudit& audit, bool recordTranscript, PrivacyPolicy policy)
    : inner_(inner), audit_(audit), transcript_(recordTranscript), policy_(std::move(policy)) {
    const auto caps = inner_.capabilities();
    audit_.maxOutputTokens = caps.maxOutputTokens;
    audit_.toolUse = caps.toolUse;
    audit_.structuredOutput = caps.structuredOutput;
    audit_.systemPrompt = caps.systemPrompt;
    if (transcript_) audit_.transcriptIncluded = true;
}

namespace {
// MG-4612 FR-008: validateRequest's refusal (its two codes, src/ai/provider/provider.cpp) comes before anything is sent.
bool refusedBeforeSend(const StructuredResponse& r) {
    return !r.ok && (r.failure.code == "request.invalid" || r.failure.code == "request.unsupported");
}
}  // namespace

AuditTranscript keptTranscript(const StructuredRequest& req, const StructuredResponse& r, const PrivacyPolicy& policy) {
    AuditTranscript t;
    t.request = redactedRequestText(req, policy);
    // MG-4612: a denied answer keeps the request, stop reason and usage only; none of its words or tool calls are kept
    if (r.isolationDenied) {
        t.stopReason = stopReasonName(r.stopReason);
        t.usage = r.usage;
        return t;
    }
    t.responseText = redactSurfaceText(r.text, policy);
    t.partText = redactSurfaceText(r.refusedText, policy);
    // MG-4171: tool calls are redacted like the text, and the flag covers everything a replay serves back (the text and
    // the tool calls). Request redaction shows by its markers in `request` and does not set it.
    bool callsAltered = false;
    for (const auto& c : r.toolCalls) {
        ToolCall kept{c.id, c.name, redactJson(c.input, policy)};
        callsAltered = callsAltered || kept.input.dump() != c.input.dump();
        t.toolCalls.push_back(std::move(kept));
    }
    t.stopReason = stopReasonName(r.stopReason);
    t.usage = r.usage;
    t.redactionAltered = t.responseText != r.text || callsAltered;
    return t;
}

std::string keptAnswerText(const AuditTranscript& t) {
    std::string s = t.responseText.empty() ? t.partText : t.responseText;
    for (const auto& c : t.toolCalls) {
        if (!s.empty() && s.back() != '\n') s += "\n";
        s += "tool_call " + c.name + " " + c.id + ": " + c.input.dump() + "\n";
    }
    return s;
}

bool exchangeHasText(const StructuredRequest& req, const StructuredResponse& resp) {
    if (refusedBeforeSend(resp)) return false;  // MG-4612 FR-008: nothing was sent, so nothing is kept (song hook)
    if (!req.system.empty() || !resp.text.empty() || !resp.refusedText.empty() || !resp.toolCalls.empty()) return true;
    for (const auto& t : req.turns)
        if (!t.text.empty() || !t.toolCalls.empty() || !t.toolResults.empty()) return true;
    return false;
}

StructuredResponse RecordingProvider::send(const StructuredRequest& req) {
    const auto t0 = std::chrono::steady_clock::now();
    // MG-657: a pinned run never sends a request for another model; the refusal is recorded (pin_held false) and is
    // not retryable, so nothing resends it.
    const auto& sel = audit_.modelSelection;
    const bool pinned = sel.selection == SelectionReason::Pinned && !sel.pinnedModel.empty();
    StructuredResponse r;
    bool served = true;  // MG-1331: the answer named its model
    // MG-1155: the capability facts of this provider and model; an asked setting they mark unsupported or unknown is
    // refused here, before the provider sees the request (never dropped, never sent elsewhere). A run whose provider
    // and model facts change stops its sends with capability.changed; nothing is resent.
    const auto capCaps = inner_.capabilities();
    const bool offline = capCaps.kind == ProviderKind::Offline;
    const CapabilityFacts facts = capabilityFactsFor(inner_.name(), capCaps, req.model, audit_.capabilityHints, req.tools);
    std::string fingerprint = offline ? std::string(kCapabilityNone) : capabilityFingerprint(facts);
    std::string previousFingerprint;
    std::optional<ProviderFailure> capRefusal;
    if (!offline) {
        const std::string key = inner_.name() + "\n" + req.model;
        const std::string base = capabilityBaseFingerprint(facts);
        auto [it, first] = audit_.capabilityBase.emplace(key, base);
        if (audit_.capabilityStopped || (!first && it->second != base)) {
            audit_.capabilityStopped = true;
            // both values are provider-and-model fingerprints (tool_schemas left out), so they compare like for like
            previousFingerprint = it->second;
            fingerprint = base;
            capRefusal = capabilityFailure({"capability.changed", "",
                                            "the provider's capability facts changed during this run (" + previousFingerprint + " -> " + base + ")"});
        } else if (auto refusal = checkRequestAgainstFacts(facts, req)) {
            capRefusal = capabilityFailure(*refusal);
        }
    }
    if (capRefusal) {
        r.ok = false;
        r.model = req.model;
        r.providerName = inner_.name();
        r.isMock = inner_.isMock();
        r.failure = *capRefusal;
        r.failure.retryable = false;
    } else if (pinned && !req.model.empty() && req.model != sel.pinnedModel) {  // no name: the connection's own model, which is the pin
        r.ok = false;
        r.model = req.model;
        r.providerName = inner_.name();
        r.isMock = inner_.isMock();
        r.failure = makeFailure(FailureKind::PolicyRefused, "connect.pinned_unavailable",
                                "this run is pinned to " + sel.pinnedModel + "; a request for another model was not sent");
        r.failure.retryable = false;
    } else if (pinned && audit_.pinStop && audit_.pinStop->load() != PinStopReason::None) {
        served = false;
        r.model = req.model;
        r.providerName = inner_.name();
        r.isMock = inner_.isMock();
        r.failure = pinFailure(audit_.pinStop->load(), "this run is pinned to " + sel.pinnedModel +
                                                           " and an earlier answer did not name that model; nothing was sent. Connect "
                                                           "again or change the pinned model to go on");
    } else {
        r = inner_.send(req);
        noteRunSetup(req, r);
        served = !(r.ok && r.model.empty());
        // MG-1329: only an answer that names exactly the pinned model is used. Its tokens stay counted (it was billed).
        if (pinned && r.ok && r.model != sel.pinnedModel) {
            const auto why = served ? PinStopReason::Mismatch : PinStopReason::NotReported;
            if (!audit_.pinStop) audit_.pinStop = std::make_shared<PinStop>(PinStopReason::None);
            audit_.pinStop->store(why);
            r.ok = false;
            r.refusedText = answerForThePerson(r);  // MG-4969, MG-5293: paid for, so the caller keeps it as refused
            r.text.clear();
            r.toolCalls.clear();
            r.contentBlocks.clear();
            r.failure = pinFailure(why, "this run is pinned to " + sel.pinnedModel + "; the answer " +
                                            (served ? "came from " + boundedRedacted(r.model, kRecordIdBytes) : std::string("did not name its model")) +
                                            " and was not used. Nothing was sent again");
            r.failure.httpStatus = 200;  // MG-4969: it was answered, so no layer takes it for a request that never left
        }
    }
    // MG-1356: the provider's time only; the adapter's key lookup (secure storage) is not provider latency.
    const auto latency = std::max<std::int64_t>(
        0, static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count()) -
               r.credentialReadMs);
    ++seq_;
    if (audit_.records.size() >= kMaxAuditRecords) {
        ++audit_.overflow;
        return r;
    }
    AuditRecord rec;
    rec.seq = seq_;
    rec.provider = r.providerName.empty() ? inner_.name() : r.providerName;
    const auto innerCaps = inner_.capabilities();
    rec.providerKind = providerKindName(innerCaps.kind);
    rec.mock = inner_.isMock() || r.isMock;
    rec.providerClass = providerClassFor(rec.providerKind, innerCaps.remote, rec.mock, rec.provider);
    stampTelemetry(rec, audit_.localModel);
    const std::string asked = pinned && req.model.empty() ? sel.pinnedModel : req.model;  // MG-4969: no name asks for the connection's own
    rec.model = r.model.empty() ? asked : r.model;
    rec.modelReported = served;  // MG-3798: false when the requested id above is not a served one
    if (!r.model.empty() && !asked.empty() && r.model != asked) rec.requestedModel = asked;  // served != requested
    rec.effortSent = boundedEffort(r.sentEffort);  // MG-2620: the effort this call carried, beside the served model
    if (rec.providerKind == providerKindName(ProviderKind::LocalCompatible) && !rec.mock)
        rec.effortAccepted = reasoningVerdict(rec.effortSent, r.usage);  // MG-2596
    rec.selection = selectionReasonName(sel.selection);
    rec.pinnedModel = sel.selection == SelectionReason::Pinned ? sel.pinnedModel : std::string();
    rec.capabilityProbe = sel.capabilityProbe.empty() ? std::string(kCapabilityProbeNotProbed) : sel.capabilityProbe;
    rec.capabilityFingerprint = fingerprint;
    rec.previousCapabilityFingerprint = previousFingerprint;
    if (pinned) {
        // MG-1331: an answer that named no model proves nothing about the pin (`model` then holds the requested id).
        rec.pinHeld = rec.modelReported && asked == sel.pinnedModel && rec.model == sel.pinnedModel;
        if (!rec.pinHeld && rec.requestedModel.empty()) rec.requestedModel = sel.pinnedModel;
    }
    rec.schemaHash = requestSchemaHash(req);
    rec.requestHashVersion = kRequestHashVersion;  // MG-4170: tool calls and results are part of the fingerprint
    rec.requestHash = requestHash(req, rec.requestHashVersion);
    rec.requestHashV1 = requestHash(req, 1);  // FR-008: lets a diverged replay name the cause
    for (const auto& t : req.tools) rec.tools.push_back(t.name);
    if (req.cachePrefix && rec.providerKind == providerKindName(ProviderKind::Claude)) {  // MG-1368: what was marked
        JsonArray marked;
        for (const auto& m : cacheBreakpoints(req)) marked.push_back(Json(m));
        rec.cache = Json(JsonObject{{"prefix", Json(true)}, {"kind", Json("ephemeral")}, {"marked", Json(std::move(marked))}});
    }
    rec.stopReason = stopReasonName(r.stopReason);
    rec.stopReasonRaw = boundedRedacted(r.stopReasonRaw, kRecordIdBytes);  // MG-1080 T010: provider text, bounded
    rec.latencyMs = static_cast<std::int64_t>(latency);
    // MG-1357: the transport's figures, kept in order and never past the latency (the key lookup is in none of them).
    if (r.transportFirstByteMs) rec.firstByteMs = std::clamp<std::int64_t>(*r.transportFirstByteMs, 0, *rec.latencyMs);
    if (r.transportConnectMs) rec.connectMs = std::clamp<std::int64_t>(*r.transportConnectMs, 0, rec.firstByteMs ? *rec.firstByteMs : *rec.latencyMs);
    rec.usage = r.usage;
    rec.requestId = boundedRedacted(r.requestId, kRecordIdBytes);  // MG-1080 T010 (same value under 128 bytes)
    if (r.ok) {
        rec.responseHash = responseHash(r);
    } else {
        rec.failureCode = r.failure.code;
        rec.failureKind = failureKindName(r.failure.kind);
        rec.failureStatus = r.failure.httpStatus;
    }
    // MG-4207: the shared builder. MG-4612 FR-008: a request refused before sending keeps no transcript.
    if (transcript_ && !refusedBeforeSend(r)) rec.transcript = keptTranscript(req, r, policy_);
    audit_.records.push_back(std::move(rec));
    return r;
}

// MG-2357: the first request of the run sets the run setup; a later one with another contract marks it as changed. A
// follow-up turn keeps the first user turn, so a conversation is one contract; another brief is not.
void RecordingProvider::noteRunSetup(const StructuredRequest& req, const StructuredResponse& answer) {
    const std::string systemHash = sha256Hex(redactText(req.system, policy_));
    const std::string briefHash = sha256Hex(redactText(briefTextOf(req), policy_));
    const std::string toolHash = toolSetHash(req.tools);
    const std::string outputHash = outputSchemaHashOf(req);
    if (audit_.runSetup) {
        RunSetup& s = *audit_.runSetup;
        if (s.systemHash != systemHash || s.briefHash != briefHash || s.toolSchemaHash != toolHash || s.outputSchemaHash != outputHash)
            s.contractChanged = true;
        if (s.effort.empty()) s.effort = boundedEffort(answer.sentEffort);
        return;
    }
    const auto caps = inner_.capabilities();
    RunSetup s;
    s.promptFormat = {redactTelemetryValue(audit_.promptFormat.name), redactTelemetryValue(audit_.promptFormat.version)};
    s.systemHash = systemHash;
    s.briefHash = briefHash;
    for (const auto& t : req.tools) s.tools.push_back(redactTelemetryValue(t.name));
    s.toolSchemaHash = toolHash;
    s.outputSchemaHash = outputHash;
    s.budget = audit_.declaredBudget;
    s.modelRequested = redactTelemetryValue(req.model);
    s.effort = boundedEffort(answer.sentEffort);
    s.temperature = audit_.declaredTemperature;
    s.maxOutputTokens = req.maxTokens;
    s.mock = inner_.isMock() || answer.isMock;
    s.providerClass = providerClassFor(providerKindName(caps.kind), caps.remote, s.mock, inner_.name());
    audit_.runSetup = std::move(s);
}

// ---------------- comparison (MG-2357) ----------------
namespace {
Json runFacts(const SessionAudit& a) {
    const RunSetup& s = *a.runSetup;
    TokenUsage sum;
    std::int64_t latency = 0;
    int failures = 0, unreported = 0;
    bool latencyKnown = true;
    std::set<std::string> served;
    for (const auto& r : a.records) {
        if (!r.failureCode.empty()) ++failures;
        else if (r.modelReported) served.insert(redactTelemetryValue(r.model));
        if (!r.usage.reported) ++unreported;
        sum.inputTokens += r.usage.inputTokens;
        sum.outputTokens += r.usage.outputTokens;
        sum.cacheCreationInputTokens += r.usage.cacheCreationInputTokens;
        sum.cacheReadInputTokens += r.usage.cacheReadInputTokens;
        sum.reasoningTokens += r.usage.reasoningTokens;
        if (r.latencyMs) latency += *r.latencyMs;
        else latencyKnown = false;
    }
    std::string outcome = "answered";
    if (a.records.empty()) outcome = "no_calls";
    else if (!a.records.back().failureCode.empty()) outcome = redactTelemetryValue(a.records.back().failureCode);
    else if (!a.acceptedScoreHash.empty()) outcome = "accepted";
    JsonArray models;
    for (const auto& m : served) models.push_back(Json(m));
    return Json(JsonObject{{"provider", Json(a.records.empty() ? std::string() : redactTelemetryValue(a.records.back().provider))},
                           {"provider_class", Json(redactTelemetryValue(s.providerClass))},
                           {"mock", Json(s.mock)},
                           {"model_requested", Json(redactTelemetryValue(s.modelRequested))},
                           {"models_served", Json(std::move(models))},
                           {"effort", textOrNull(boundedEffort(s.effort))},
                           {"temperature", s.temperature ? Json(*s.temperature) : Json()},
                           {"max_output_tokens", Json(s.maxOutputTokens)},
                           {"calls", Json(static_cast<std::int64_t>(a.records.size()) + a.overflow)},
                           {"failures", Json(failures)},
                           {"usage", Json(JsonObject{{"input", Json(sum.inputTokens)},
                                                     {"output", Json(sum.outputTokens)},
                                                     {"cache_creation", Json(sum.cacheCreationInputTokens)},
                                                     {"cache_read", Json(sum.cacheReadInputTokens)},
                                                     {"reasoning", Json(sum.reasoningTokens)}})},
                           {"usage_unreported_calls", Json(unreported + a.overflow)},
                           {"latency_ms_total", latencyKnown && a.overflow == 0 ? Json(latency) : Json()},
                           {"outcome", Json(outcome)},
                           {"accepted_score_hash", textOrNull(redactTelemetryValue(a.acceptedScoreHash))}});
}
bool usesMock(const SessionAudit& a) {
    return (a.runSetup && a.runSetup->mock) || std::any_of(a.records.begin(), a.records.end(), [](const AuditRecord& r) { return r.mock; });
}
}  // namespace

AuditComparison compareAudits(const SessionAudit& a, const SessionAudit& b) {
    AuditComparison c;
    c.mock = usesMock(a) || usesMock(b);
    if (!a.runSetup || !b.runSetup) {
        c.reasons = {"setup_unknown"};
        return c;
    }
    const auto left = contractFields(*a.runSetup), right = contractFields(*b.runSetup);
    for (std::size_t i = 0; i < left.size(); ++i) {
        // an undeclared prompt format or budget is unknown, and unknown equals nothing; no output schema is a known fact
        const bool unknown = left[i].first != "output_schema_hash" && (left[i].second.isNull() || right[i].second.isNull());
        if (unknown || left[i].second != right[i].second) c.reasons.push_back(left[i].first);
    }
    if (a.runSetup->contractChanged || b.runSetup->contractChanged) c.reasons.push_back("contract_changed");
    c.comparable = c.reasons.empty();
    if (c.comparable) {
        c.runs.push(runFacts(a));
        c.runs.push(runFacts(b));
    }
    return c;
}

Json auditComparisonJson(const AuditComparison& c) {
    JsonArray reasons;
    for (const auto& r : c.reasons) reasons.push_back(Json(r));
    return Json(JsonObject{{"comparable", Json(c.comparable)}, {"reasons", Json(std::move(reasons))}, {"runs", c.runs}, {"mock", Json(c.mock)}});
}

// ---------------- replay ----------------
namespace {
// MG-4362 US6: the settings of a request that differ from the recorded one. A record keeps no setting in plain form, only the
// fingerprint they went into, so a difference is named only when the request with that recorded setting has the stored fingerprint.
struct SettingDifference {
    bool proven = false;     // nothing else differs, except a tool call or tool result when `toolToo`
    bool toolToo = false;
    std::vector<std::string> named;
};
std::string outputLimitText(int recorded, int now) {
    return "output limit (" + std::to_string(recorded) + " recorded, " + std::to_string(now) + " now)";
}
SettingDifference settingDifference(const StructuredRequest& req, const AuditRecord& rec, std::optional<int> runLimit) {
    std::vector<int> limits{req.maxTokens};
    if (runLimit && *runLimit != req.maxTokens) limits.push_back(*runLimit);
    std::vector<std::string> reasonings{req.reasoning};
    for (const std::string& r : {std::string(), rec.effortSent, std::string("off"), std::string("low"), std::string("medium"), std::string("high"), std::string("xhigh"), std::string("max")})
        if (std::find(reasonings.begin(), reasonings.end(), r) == reasonings.end()) reasonings.push_back(r);
    const auto orNone = [](const std::string& s) { return s.empty() ? std::string("none") : s; };
    StructuredRequest t = req;
    for (const int limit : limits)
        for (const bool dropGrammar : {false, true}) {
            if (dropGrammar && !req.grammar) continue;
            for (const bool otherMark : {false, true})
                for (const std::string& reasoning : reasonings) {
                    t.maxTokens = limit;
                    t.grammar = dropGrammar ? std::nullopt : req.grammar;
                    t.cachePrefix = req.cachePrefix != otherMark;
                    t.reasoning = reasoning;
                    SettingDifference d;
                    if (requestHash(t, rec.requestHashVersion) == rec.requestHash) d.proven = true;
                    else if (rec.requestHashVersion >= 2 && !rec.requestHashV1.empty() && requestHash(t, 1) == rec.requestHashV1) d.proven = d.toolToo = true;
                    else continue;
                    if (limit != req.maxTokens) d.named.push_back(outputLimitText(limit, req.maxTokens));
                    if (reasoning != req.reasoning) d.named.push_back("reasoning setting (" + orNone(reasoning) + " recorded, " + orNone(req.reasoning) + " now)");
                    if (dropGrammar) d.named.push_back("grammar (none recorded, one now)");
                    if (otherMark) d.named.push_back(req.cachePrefix ? "cache mark (not set recorded, set now)" : "cache mark (set recorded, not set now)");
                    return d;
                }
        }
    SettingDifference none;
    if (limits.size() > 1) none.named.push_back(outputLimitText(limits.back(), req.maxTokens));
    return none;
}
std::string joinedWithAnd(const std::vector<std::string>& parts) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) out += (i == 0 ? "" : i + 1 == parts.size() ? " and " : ", ") + parts[i];
    return out;
}
}  // namespace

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
    if (requestHash(req, rec.requestHashVersion) != rec.requestHash) {  // MG-4170: compared in the record's own version
        const std::string seq = std::to_string(rec.seq);
        const std::string version = std::to_string(rec.requestHashVersion);
        // FR-008: an answer this replay served was redacted when it was recorded, so the request built from it can differ
        // although nothing else changed; that cause comes first.
        const std::string redacted = altered_ ? "; an earlier answer was redacted when this session was recorded (private text such as a path or a "
                                                "password was replaced), so the replay sends the replaced text back and the request can differ "
                                                "even if the song is unchanged"
                                              : "";
        // The run's output limit is the one of its first request, so it says nothing sure about a later record; a fingerprint proves it.
        const SettingDifference d = settingDifference(req, rec, audit_.runSetup ? std::optional<int>(audit_.runSetup->maxOutputTokens) : std::nullopt);
        if (d.proven && !d.named.empty())
            return fail("replay.diverged", "the request differs from record " + seq + " only in its " + joinedWithAnd(d.named) +
                                               (d.toolToo ? " and in a tool call or tool result" : "") + " (request hash mismatch, fingerprint version " + version +
                                               (d.toolToo ? "; prompt and text match)" + redacted : "; prompt, text, model and tools match)") + "; replay stopped");
        // With the version-1 values equal, only a tool call or tool result differs.
        if (d.proven)
            return fail("replay.diverged", "the request differs from record " + seq + " only in a tool call or tool result (request hash mismatch, fingerprint version " +
                                               version + "; prompt and text match)" +
                                               (altered_ ? redacted : "; a tool that returns a new id or revision on each run causes this") + "; replay stopped");
        return fail("replay.diverged", "the request differs from record " + seq + " in its prompt, text, model or offered tools, or in a setting (output limit, reasoning setting, grammar or cache mark) (request hash mismatch, fingerprint version " +
                                           version + ")" + (next_ == 0 && !d.named.empty() ? "; it differs in its " + joinedWithAnd(d.named) : "") + redacted + "; replay stopped");
    }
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

// ---------------- MG-677 export ----------------
namespace mg::ai {

namespace {
Json tokensJson(const TokenUsage& u) {
    Json t = Json::object();
    t["input"] = Json(u.inputTokens);
    t["output"] = Json(u.outputTokens);
    t["cache_creation"] = Json(u.cacheCreationInputTokens);
    t["cache_read"] = Json(u.cacheReadInputTokens);
    t["reasoning"] = Json(u.reasoningTokens);
    t["reported"] = Json(u.reported);
    return t;
}

}  // namespace

// MG-5035: the call was refused before it was sent, so it cost nothing. Only what the record proves: a program of Claude Code that
// may have run, a stop whose moment isn't recorded and every unknown kind stay "unknown".
bool neverSent(const AuditRecord& r) {
    if (r.failureCode.empty() || r.usage.reported || cliEndedAfterStart(r.failureCode)) return false;
    const auto kind = failureKindFromName(r.failureKind);
    return kind && failedBeforeSending(makeFailure(*kind, r.failureCode, {}, r.failureStatus));
}

namespace {
struct Totals {
    Json configuration;
    std::int64_t calls = 0, failures = 0;
    std::int64_t input = 0, output = 0, cacheCreation = 0, cacheRead = 0, reasoning = 0, unreported = 0;
    double usd = 0;
    std::int64_t usdUnknown = 0;
    std::int64_t notSent = 0;  // MG-5035
    std::int64_t millisTotal = 0, millisKnown = 0;
    std::map<std::string, std::int64_t> stopReasons;
    std::map<std::string, std::int64_t> effortSent;  // MG-2646: by sent effort; "none" for calls that sent none
    std::int64_t servedMismatch = 0;                  // MG-2646: calls served another model than requested
};

// MG-2647: the capability fingerprint is copied only in its own form (mg.capfp/1:<lowercase hex>, none, unknown); it is
// generated, 75 characters long, so it is not passed through the 64-character telemetry cut. Anything else: unknown.
std::string exportFingerprint(const std::string& f) {
    if (f == kCapabilityNone || f == kCapabilityUnknown) return f;
    const std::string prefix = "mg.capfp/1:";
    if (f.size() <= prefix.size() || f.size() > prefix.size() + 128 || f.compare(0, prefix.size(), prefix) != 0) return kCapabilityUnknown;
    for (std::size_t i = prefix.size(); i < f.size(); ++i)
        if (!((f[i] >= '0' && f[i] <= '9') || (f[i] >= 'a' && f[i] <= 'f'))) return kCapabilityUnknown;
    return f;
}
}  // namespace

AuditExport exportAudit(const SessionAudit& a, const PriceTable& prices) {
    AuditExport e;
    std::vector<const AuditRecord*> recs;
    for (const auto& r : a.records) recs.push_back(&r);
    std::stable_sort(recs.begin(), recs.end(), [](const AuditRecord* x, const AuditRecord* y) { return x->seq < y->seq; });
    std::map<std::string, Totals> byConfig;  // key: canonical JSON of the configuration (sorted)
    std::string callLines;
    for (const AuditRecord* rp : recs) {
        const AuditRecord& r = *rp;
        const std::string cls = redactTelemetryValue(r.providerClass);
        Json c = Json::object();
        c["seq"] = Json(r.seq);
        c["provider"] = Json(redactTelemetryValue(r.provider));
        c["class"] = Json(cls);
        c["model"] = Json(redactTelemetryValue(r.model));
        // MG-3798: the pinned id beside the served one (empty when the run pinned none).
        c["pinned_model"] = Json(r.pinnedModel.empty() ? std::string() : redactTelemetryValue(r.pinnedModel));
        if (!r.modelReported) c["model_reported"] = Json(false);
        c["runtime"] = Json(redactTelemetryValue(r.runtime));
        c["weight_format"] = Json(redactTelemetryValue(r.weightFormat));
        c["quantisation"] = Json(redactTelemetryValue(r.quantisation));
        c["stop_reason"] = Json(redactTelemetryValue(r.stopReason));
        c["stop_reason_raw"] = Json(redactTelemetryValue(r.stopReasonRaw));
        c["failure_code"] = Json(redactTelemetryValue(r.failureCode));
        c["failure_kind"] = Json(redactTelemetryValue(r.failureKind));
        c["tokens"] = tokensJson(r.usage);
        std::optional<double> usd;
        std::string pricedAs;
        if (cls == "mock" || cls == "replay" || cls == "offline") {
            usd = 0.0;
        } else if (neverSent(r)) {
            usd = 0.0;
            c["not_sent"] = Json(true);  // MG-5035: written only for such a call
        } else if (r.usage.reported) {
            const std::string priced = billedModel(prices, r.requestedModel, r.model);  // MG-4842: the same rule as the song's record
            const auto est = estimateCost(r.usage, prices, priced);
            if (est.known) usd = est.amount;
            if (est.known && priced != r.model) pricedAs = priced;
        }
        c["usd"] = usd ? Json(*usd) : Json();
        if (!pricedAs.empty()) c["priced_as"] = Json(redactTelemetryValue(pricedAs));
        c["millis"] = r.latencyMs ? Json(*r.latencyMs) : Json();
        c["tool_count"] = Json(static_cast<std::int64_t>(r.tools.size()));
        // MG-2646: the effort actually sent (null when none was sent or the audit predates it) and the served identity
        // beside the requested one (the record keeps requestedModel only when the served id differs).
        const std::string requested = r.requestedModel.empty() ? r.model : r.requestedModel;
        const bool servedMatches = requested == r.model;
        c["effort_sent"] = r.effortSent.empty() ? Json() : Json(redactTelemetryValue(r.effortSent));
        c["requested_model"] = Json(redactTelemetryValue(requested));
        c["served_matches_requested"] = Json(servedMatches);
        // MG-2647 (AC-7, AC-1 per call): the recorded fingerprint, the build that wrote the audit, the model selection,
        // and the names of every exported field whose value is unknown for this call, in a fixed order.
        c["capability_fingerprint"] = Json(exportFingerprint(r.capabilityFingerprint));
        c["app_version"] = Json(a.appVersion.empty() ? std::string(kTelemetryUnknown) : redactTelemetryValue(a.appVersion));
        c["selection"] = Json(redactTelemetryValue(r.selection));
        c["pin_held"] = Json(r.pinHeld);
        if (const auto status = pinStatus(r); !status.empty()) c["pin_status"] = Json(std::string(status));  // MG-1331
        Json unavailable = Json::array();
        const auto unknown = [](const Json& v) { return v.isString() && v.asString() == kTelemetryUnknown; };
        if (!r.modelReported) unavailable.push(Json("model"));
        if (c["millis"].isNull()) unavailable.push(Json("millis"));
        if (c["usd"].isNull()) unavailable.push(Json("usd"));
        if (!r.usage.reported) unavailable.push(Json("tokens"));
        if (r.stopReasonRaw.empty()) unavailable.push(Json("stop_reason_raw"));
        if (c["effort_sent"].isNull()) unavailable.push(Json("effort_sent"));
        for (const char* k : {"runtime", "weight_format", "quantisation", "capability_fingerprint", "app_version"})
            if (unknown(c[k])) unavailable.push(Json(k));
        c["unavailable"] = unavailable;

        Json cfg = Json::object();
        for (const char* k : {"provider", "class", "model", "pinned_model", "runtime", "weight_format", "quantisation"}) cfg[k] = c[k];
        Totals& t = byConfig[cfg.dump()];
        t.configuration = cfg;
        ++t.calls;
        if (!r.failureCode.empty()) ++t.failures;
        t.input += r.usage.inputTokens;
        t.output += r.usage.outputTokens;
        t.cacheCreation += r.usage.cacheCreationInputTokens;
        t.cacheRead += r.usage.cacheReadInputTokens;
        t.reasoning += r.usage.reasoningTokens;
        if (!r.usage.reported) ++t.unreported;
        if (usd) t.usd += *usd; else ++t.usdUnknown;
        if (c.contains("not_sent")) ++t.notSent;
        if (r.latencyMs) {
            t.millisTotal += *r.latencyMs;
            ++t.millisKnown;
        }
        ++t.stopReasons[c["stop_reason"].asString()];
        ++t.effortSent[c["effort_sent"].isNull() ? std::string("none") : c["effort_sent"].asString()];
        if (!servedMatches) ++t.servedMismatch;

        e.calls.push(c);
        Json line = c;
        line["line"] = Json("call");
        callLines += line.dump() + "\n";
    }
    std::string summaryLines;
    for (const auto& [key, t] : byConfig) {
        Json s = Json::object();
        s["configuration"] = t.configuration;
        s["calls"] = Json(t.calls);
        s["failures"] = Json(t.failures);
        Json tok = Json::object();
        tok["input"] = Json(t.input);
        tok["output"] = Json(t.output);
        tok["cache_creation"] = Json(t.cacheCreation);
        tok["cache_read"] = Json(t.cacheRead);
        tok["reasoning"] = Json(t.reasoning);
        tok["unreported_calls"] = Json(t.unreported);
        s["tokens"] = tok;
        s["usd"] = t.usdUnknown == 0 ? Json(t.usd) : Json();
        s["usd_unknown_calls"] = Json(t.usdUnknown);
        if (t.notSent > 0) s["not_sent_calls"] = Json(t.notSent);  // MG-5035
        s["millis_total"] = Json(t.millisTotal);
        s["millis_known_calls"] = Json(t.millisKnown);
        Json sr = Json::object();
        for (const auto& [name, n] : t.stopReasons) sr[name] = Json(n);
        s["stop_reasons"] = sr;
        Json ef = Json::object();
        for (const auto& [name, n] : t.effortSent) ef[name] = Json(n);
        s["effort_sent"] = ef;
        s["served_mismatch_calls"] = Json(t.servedMismatch);
        e.summary.push(s);
        Json line = s;
        line["line"] = Json("summary");
        summaryLines += line.dump() + "\n";
    }
    e.jsonl = callLines + summaryLines;
    return e;
}

std::string reasoningVerdict(const std::string& effortSent, const TokenUsage& usage) {
    if (effortSent.empty()) return {};
    if (!usage.reasoningReported) return "unknown";
    if (effortSent == "off") return usage.reasoningTokens == 0 ? "honoured" : "ignored";
    if (effortSent == "low" || effortSent == "medium" || effortSent == "high") return usage.reasoningTokens > 0 ? "honoured" : "unknown";
    return "unknown";
}

}  // namespace mg::ai
