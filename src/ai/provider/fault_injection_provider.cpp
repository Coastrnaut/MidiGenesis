// Fault-injection decorator over the scripted mock provider (MG-656, R6-032). See the header for the contract.
#include "midigenesis/ai/fault_injection_provider.h"

#include <algorithm>
#include <set>
#include <utility>

namespace mg::ai {
namespace {

struct ClassName {
    FaultClass c;
    const char* name;
};
constexpr ClassName kClassNames[] = {
    {FaultClass::None, "none"},
    {FaultClass::Refusal, "refusal"},
    {FaultClass::MalformedOutput, "malformed_output"},
    {FaultClass::TruncatedStream, "truncated_stream"},
    {FaultClass::Timeout, "timeout"},
    {FaultClass::RateLimited, "rate_limited"},
    {FaultClass::ServerError, "server_error"},
    {FaultClass::UncertainDelivery, "uncertain_delivery"},
    {FaultClass::Latency, "latency"},
    {FaultClass::Usage, "usage"},
    {FaultClass::OutputLimit, "output_limit"},
};

constexpr const char* kDefaultMalformedText = "{\"malformed\": ";

// Parameters each class accepts besides "call" and "fault"; latency_ms and cost_usd are accepted everywhere.
std::set<std::string> allowedKeys(FaultClass c) {
    std::set<std::string> k = {"call", "fault", "latency_ms", "cost_usd"};
    switch (c) {
        case FaultClass::RateLimited: k.insert({"http_status", "retry_after_ms"}); break;
        case FaultClass::ServerError: k.insert("http_status"); break;
        case FaultClass::Usage: k.insert({"input_tokens", "output_tokens"}); break;
        case FaultClass::MalformedOutput: k.insert("text"); break;
        default: break;
    }
    return k;
}

template <class T>
Result<T> scheduleError(const std::string& code, std::size_t index, const std::string& what) {
    return Result<T>::fail(code, "fault schedule entry " + std::to_string(index) + ": " + what);
}

std::string entryLabel(std::size_t index) { return "entry " + std::to_string(index); }

}  // namespace

std::string faultClassName(FaultClass c) {
    for (const auto& n : kClassNames)
        if (n.c == c) return n.name;
    return "none";
}

std::optional<FaultClass> parseFaultClass(std::string_view s) {
    for (const auto& n : kClassNames)
        if (n.c != FaultClass::None && s == n.name) return n.c;
    return std::nullopt;
}

std::string deliveryOutcomeName(DeliveryOutcome d) {
    switch (d) {
        case DeliveryOutcome::Delivered: return "delivered";
        case DeliveryOutcome::Failed: return "failed";
        case DeliveryOutcome::Uncertain: return "uncertain";
    }
    return "failed";
}

Result<FaultSchedule> faultScheduleFromJson(const Json& j) {
    using R = Result<FaultSchedule>;
    if (!j.isObject()) return R::fail("fault.schedule_format", "fault schedule: not a JSON object");
    if (j["format"].asString() != kFaultScheduleFormat) return R::fail("fault.schedule_format", "fault schedule: format must be mg.fault_schedule");
    if (!j["version"].isInt() || j["version"].asInt() != kFaultFormatVersion) return R::fail("fault.schedule_format", "fault schedule: version must be 1");
    if (j.contains("id") && !j["id"].isString()) return R::fail("fault.schedule_format", "fault schedule: id must be a string");
    if (!j["faults"].isArray()) return R::fail("fault.schedule_format", "fault schedule: faults must be an array");
    FaultSchedule s;
    s.id = j["id"].asString();
    std::set<int> calls;
    const auto& arr = j["faults"].asArray();
    for (std::size_t i = 0; i < arr.size(); ++i) {
        const Json& e = arr[i];
        if (!e.isObject()) return scheduleError<FaultSchedule>("fault.schedule_format", i, "not a JSON object");
        if (!e["fault"].isString()) return scheduleError<FaultSchedule>("fault.unknown_class", i, "fault class missing");
        auto cls = parseFaultClass(e["fault"].asString());
        if (!cls) return scheduleError<FaultSchedule>("fault.unknown_class", i, "unknown fault class '" + e["fault"].asString() + "'");
        const auto allowed = allowedKeys(*cls);
        for (const auto& [key, value] : e.asObject())
            if (!allowed.count(key)) return scheduleError<FaultSchedule>("fault.unknown_key", i, "parameter '" + key + "' is not allowed for " + faultClassName(*cls));
        if (!e["call"].isInt() || e["call"].asInt() < 1 || e["call"].asInt() > 1'000'000)
            return scheduleError<FaultSchedule>("fault.call_range", i, "call must be an integer from 1");
        FaultEntry fe;
        fe.call = static_cast<int>(e["call"].asInt());
        fe.fault = *cls;
        if (!calls.insert(fe.call).second) return scheduleError<FaultSchedule>("fault.duplicate_call", i, "call " + std::to_string(fe.call) + " is scheduled twice");
        auto nonNegative = [&](const char* key, std::int64_t& out) -> std::optional<Error> {
            if (!e.contains(key)) return std::nullopt;
            if (!e[key].isInt()) return Error{"fault.schedule_format", "fault schedule " + entryLabel(i) + ": " + key + " must be an integer"};
            if (e[key].asInt() < 0) return Error{"fault.negative_value", "fault schedule " + entryLabel(i) + ": " + key + " must not be negative"};
            out = e[key].asInt();
            return std::nullopt;
        };
        if (auto err = nonNegative("latency_ms", fe.latencyMs)) return *err;
        if (e.contains("cost_usd")) {
            if (!e["cost_usd"].isNumber() || e["cost_usd"].asDouble(1.0) != 0.0)
                return scheduleError<FaultSchedule>("fault.cost_nonzero", i, "a mock costs 0 USD; cost_usd must be 0");
        }
        switch (fe.fault) {
            case FaultClass::RateLimited:
            case FaultClass::ServerError: {
                const bool rl = fe.fault == FaultClass::RateLimited;
                fe.httpStatus = rl ? 429 : 500;
                if (e.contains("http_status")) {
                    if (!e["http_status"].isInt()) return scheduleError<FaultSchedule>("fault.schedule_format", i, "http_status must be an integer");
                    const auto st = e["http_status"].asInt();
                    if (rl ? st != 429 : (st < 500 || st > 599))
                        return scheduleError<FaultSchedule>("fault.status_range", i, std::string("http_status must be ") + (rl ? "429" : "500-599"));
                    fe.httpStatus = static_cast<int>(st);
                }
                if (rl) {
                    std::int64_t ra = -1;
                    if (auto err = nonNegative("retry_after_ms", ra)) return *err;
                    if (e.contains("retry_after_ms")) fe.retryAfterMs = static_cast<int>(std::min<std::int64_t>(ra, 86'400'000));
                }
                break;
            }
            case FaultClass::Usage: {
                if (!e.contains("input_tokens") || !e.contains("output_tokens"))
                    return scheduleError<FaultSchedule>("fault.missing_tokens", i, "usage needs input_tokens and output_tokens");
                if (auto err = nonNegative("input_tokens", fe.inputTokens)) return *err;
                if (auto err = nonNegative("output_tokens", fe.outputTokens)) return *err;
                break;
            }
            case FaultClass::MalformedOutput:
                if (e.contains("text")) {
                    if (!e["text"].isString()) return scheduleError<FaultSchedule>("fault.schedule_format", i, "text must be a string");
                    fe.text = e["text"].asString();
                }
                break;
            default: break;
        }
        s.entries.push_back(std::move(fe));
    }
    std::sort(s.entries.begin(), s.entries.end(), [](const FaultEntry& a, const FaultEntry& b) { return a.call < b.call; });
    return s;
}

Result<FaultSchedule> parseFaultSchedule(std::string_view text) {
    auto j = Json::parse(text);
    if (!j.ok()) return Result<FaultSchedule>::fail("fault.schedule_format", "fault schedule: not valid JSON (" + j.error().message + ")");
    return faultScheduleFromJson(j.value());
}

Result<std::vector<StructuredResponse>> authoredRepliesFromJson(const Json& j) {
    using R = Result<std::vector<StructuredResponse>>;
    if (!j.isObject() || j["format"].asString() != kAuthoredRepliesFormat || j["version"].asInt() != kFaultFormatVersion || !j["replies"].isArray())
        return R::fail("replies.format", "authored replies: expected {\"format\":\"mg.authored_replies\",\"version\":1,\"replies\":[...]}");
    std::vector<StructuredResponse> out;
    const auto& arr = j["replies"].asArray();
    for (std::size_t i = 0; i < arr.size(); ++i) {
        const Json& r = arr[i];
        if (!r.isObject() || !r["text"].isString()) return R::fail("replies.format", "authored reply " + std::to_string(i) + ": text must be a string");
        StructuredResponse s;
        s.ok = true;
        s.text = r["text"].asString();
        s.stopReasonRaw = r["stop_reason"].asString("end_turn");
        s.stopReason = parseStopReason(s.stopReasonRaw);
        if (r.contains("usage")) {  // MG-1260: reported usage of a scripted reply
            const Json& u = r["usage"];
            if (!u.isObject() || !u["input_tokens"].isInt() || !u["output_tokens"].isInt() || u["input_tokens"].asInt() < 0 ||
                u["output_tokens"].asInt() < 0)
                return R::fail("replies.format", "authored reply " + std::to_string(i) + ": usage needs whole input_tokens and output_tokens >= 0");
            s.usage.inputTokens = u["input_tokens"].asInt();
            s.usage.outputTokens = u["output_tokens"].asInt();
            s.usage.reported = true;
        }
        if (r.contains("tool_calls")) {
            if (!r["tool_calls"].isArray()) return R::fail("replies.format", "authored reply " + std::to_string(i) + ": tool_calls must be an array");
            for (const auto& c : r["tool_calls"].asArray()) {
                if (!c.isObject()) return R::fail("replies.format", "authored reply " + std::to_string(i) + ": tool call must be an object");
                s.toolCalls.push_back(ToolCall{c["id"].asString(), c["name"].asString(), c["input"].isObject() ? c["input"] : Json::object()});
            }
        }
        out.push_back(std::move(s));
    }
    return out;
}

FaultInjectionProvider::FaultInjectionProvider(std::unique_ptr<ScriptedModelProvider> inner, FaultSchedule schedule)
    : inner_(std::move(inner)), schedule_(std::move(schedule)) {
    std::sort(schedule_.entries.begin(), schedule_.entries.end(), [](const FaultEntry& a, const FaultEntry& b) { return a.call < b.call; });
}

ProviderCapabilities FaultInjectionProvider::capabilities() const {
    auto c = inner_->capabilities();
    c.kind = ProviderKind::Mock;
    c.remote = false;
    c.requiresCredential = false;
    c.requiresConsent = false;
    return c;
}

StructuredResponse FaultInjectionProvider::send(const StructuredRequest& req) {
    auto stamp = [this](StructuredResponse r) {
        r.providerName = inner_->name();
        r.providerKind = ProviderKind::Mock;
        r.isMock = true;
        return r;
    };
    // Invalid and cancelled requests are not counted calls: no fault, no authored reply, no record.
    if (auto f = validateRequest(req, inner_->capabilities())) return stamp(failedResponse(*this, *f));
    if (cancelled_) return stamp(failedResponse(*this, makeFailure(FailureKind::Cancelled, "provider.cancelled", "cancelled before request")));

    const int call = ++counted_;
    StructuredResponse r = inner_->send(req);  // consumes exactly one authored reply
    const FaultEntry* e = nullptr;
    for (const auto& x : schedule_.entries)
        if (x.call == call) e = &x;

    FaultRecord rec;
    rec.call = call;
    if (e) {
        rec.fault = e->fault;
        rec.latencyMs = e->latencyMs;
        auto fail = [&](ProviderFailure f, StopReason stop = StopReason::None) {
            r.ok = false;
            r.text.clear();
            r.toolCalls.clear();
            r.stopReason = stop;
            r.stopReasonRaw = stop == StopReason::Refusal ? "refusal" : "";
            r.usage = TokenUsage{};
            r.failure = std::move(f);
        };
        switch (e->fault) {
            case FaultClass::Refusal:
                fail(makeFailure(FailureKind::Refusal, "mock.refusal", "injected refusal (mock fault schedule)"), StopReason::Refusal);
                break;
            case FaultClass::MalformedOutput:
                if (r.ok) {
                    r.text = e->text.value_or(kDefaultMalformedText);
                    r.toolCalls.clear();
                    r.stopReason = StopReason::EndTurn;
                    r.stopReasonRaw = "end_turn";
                }
                break;
            case FaultClass::TruncatedStream:
                fail(makeFailure(FailureKind::MalformedResponse, "stream.incomplete", "the stream ended before message_stop; partial output is discarded (injected)"));
                break;
            case FaultClass::OutputLimit:
                fail(makeFailure(FailureKind::LimitExceeded, "response.truncated", "the output limit was reached before any answer was produced (injected)", 200));
                break;
            case FaultClass::Timeout:
                fail(makeFailure(FailureKind::Timeout, "provider.timeout", "injected timeout after " + std::to_string(e->latencyMs) + " ms (simulated)"));
                break;
            case FaultClass::RateLimited:
                fail(makeFailure(FailureKind::RateLimited, "http.429", "HTTP 429 (injected)", 429, e->retryAfterMs));
                break;
            case FaultClass::ServerError: {
                const int st = e->httpStatus ? e->httpStatus : 500;
                fail(makeFailure(failureKindForHttpStatus(st), "http." + std::to_string(st), "HTTP " + std::to_string(st) + " (injected)", st));
                break;
            }
            case FaultClass::UncertainDelivery: {
                auto f = makeFailure(FailureKind::Network, "mock.uncertain_delivery",
                                     "injected uncertain delivery: the request may have been delivered; it is never resent automatically");
                f.retryable = false;
                fail(std::move(f));
                break;
            }
            case FaultClass::Latency: break;
            case FaultClass::Usage:
                if (r.ok) {
                    r.usage = TokenUsage{};
                    r.usage.inputTokens = e->inputTokens;
                    r.usage.outputTokens = e->outputTokens;
                    r.usage.reported = true;
                }
                break;
            case FaultClass::None: break;
        }
    }
    rec.failureKind = r.ok ? FailureKind::None : r.failure.kind;
    rec.failureCode = r.ok ? std::string() : r.failure.code;
    rec.httpStatus = r.ok ? 0 : r.failure.httpStatus;
    rec.usage = r.usage;
    rec.delivery = r.ok ? DeliveryOutcome::Delivered : (e && e->fault == FaultClass::UncertainDelivery ? DeliveryOutcome::Uncertain : DeliveryOutcome::Failed);
    records_.push_back(rec);
    return stamp(std::move(r));
}

std::vector<int> FaultInjectionProvider::notReached() const {
    std::vector<int> out;
    for (const auto& e : schedule_.entries)
        if (e.call > counted_) out.push_back(e.call);
    return out;
}

Json faultRecordsToJson(const FaultInjectionProvider& p) {
    Json out = Json::object();
    out["format"] = Json(kFaultRecordsFormat);
    out["version"] = Json(kFaultFormatVersion);
    out["label"] = Json(kMockLabel);
    out["provider"] = Json(p.name());
    out["schedule_id"] = Json(p.schedule().id);
    out["cost_usd"] = Json(0);
    Json recs = Json::array();
    for (const auto& r : p.records()) {
        Json x = Json::object();
        x["call"] = Json(r.call);
        x["fault"] = Json(faultClassName(r.fault));
        x["failure_kind"] = Json(failureKindName(r.failureKind));
        x["failure_code"] = Json(r.failureCode);
        x["http_status"] = Json(r.httpStatus);
        x["latency_ms"] = Json(r.latencyMs);
        Json u = Json::object();
        u["input_tokens"] = Json(r.usage.inputTokens);
        u["output_tokens"] = Json(r.usage.outputTokens);
        u["reported"] = Json(r.usage.reported);
        x["usage"] = u;
        x["cost_usd"] = Json(0);
        x["delivery"] = Json(deliveryOutcomeName(r.delivery));
        x["label"] = Json(kMockLabel);
        recs.push(x);
    }
    out["records"] = recs;
    Json nr = Json::array();
    for (int c : p.notReached()) nr.push(Json(c));
    out["not_reached"] = nr;
    return out;
}

std::vector<std::string> mockLabelViolations(const StructuredResponse& r) {
    std::vector<std::string> v;
    if (!r.isMock) v.push_back("response from '" + r.providerName + "' is not labelled mock (isMock false)");
    if (r.providerKind != ProviderKind::Mock) v.push_back("response from '" + r.providerName + "' has provider kind " + providerKindName(r.providerKind) + ", not mock");
    return v;
}

std::vector<std::string> mockLabelViolations(const Json& j) {
    std::vector<std::string> v;
    auto isZero = [](const Json& x) { return x.isNumber() && x.asDouble(1.0) == 0.0; };
    if (!j.isObject()) return {"fault records: not a JSON object"};
    if (j["label"].asString() != kMockLabel) v.push_back("fault records: label is not mock");
    if (!isZero(j["cost_usd"])) v.push_back("fault records: cost_usd is not 0");
    if (!j["records"].isArray()) {
        v.push_back("fault records: records missing");
        return v;
    }
    const auto& arr = j["records"].asArray();
    for (std::size_t i = 0; i < arr.size(); ++i) {
        if (arr[i]["label"].asString() != kMockLabel) v.push_back("fault record " + std::to_string(i) + ": label is not mock");
        if (!isZero(arr[i]["cost_usd"])) v.push_back("fault record " + std::to_string(i) + ": cost_usd is not 0");
    }
    return v;
}

std::vector<std::string> mockLabelViolations(const SessionAudit& audit) {
    std::vector<std::string> v;
    for (const auto& r : audit.records) {
        if (!r.mock) v.push_back("audit record " + std::to_string(r.seq) + ": mock is false");
        if (r.providerKind != kMockLabel) v.push_back("audit record " + std::to_string(r.seq) + ": provider kind " + r.providerKind + ", not mock");
    }
    return v;
}

ModelProviderFactory faultInjectionProviderFactory(std::string name, ProviderCapabilities caps, std::vector<StructuredResponse> authoredReplies,
                                                   FaultSchedule schedule) {
    caps.kind = ProviderKind::Mock;
    return [name = std::move(name), caps, replies = std::move(authoredReplies), schedule = std::move(schedule)]() -> std::unique_ptr<ModelProvider> {
        return std::make_unique<FaultInjectionProvider>(std::make_unique<ScriptedModelProvider>(name, caps, replies), schedule);
    };
}

}  // namespace mg::ai
