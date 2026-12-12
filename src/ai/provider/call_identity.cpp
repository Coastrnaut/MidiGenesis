// MG-1228: provider call identity records. See include/midigenesis/ai/call_identity.h.
#include "midigenesis/ai/call_identity.h"

#include <cctype>
#include <cmath>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace mg::ai {

namespace {

constexpr std::size_t kMaxLogBytes = 64u * 1024u * 1024u;

Error malformed(std::string what) { return Error{"identity.malformed", std::move(what)}; }

bool isHex64Lower(const std::string& s) {
    if (s.size() != 64) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

Json samplerJson(const SamplerField& f) {
    Json j = Json::object();
    j["state"] = f.requested ? "requested" : "provider_default";
    if (f.requested) {
        // integers stay integers (top_k, seed, max_tokens); other values as the shortest round-trip double
        if (std::isfinite(f.value) && std::floor(f.value) == f.value && std::fabs(f.value) < 9.0e15)
            j["value"] = Json(static_cast<std::int64_t>(f.value));
        else
            j["value"] = Json(f.value);
    }
    return j;
}

Json runtimeJson(const RuntimeField& f) {
    Json j = Json::object();
    j["state"] = f.known ? "known" : "unavailable";
    if (f.known) {
        j["value"] = f.value;
        if (!f.source.empty()) j["source"] = f.source;
    } else {
        j["reason"] = f.reason;
    }
    return j;
}

Result<SamplerField> samplerFrom(const Json& j, const std::string& name) {
    if (!j.isObject()) return malformed("sampler." + name + " is missing");
    const std::string st = j["state"].asString();
    if (st == "provider_default") {
        if (j.contains("value")) return malformed("sampler." + name + ": provider_default carries no value");
        return SamplerField::providerDefault();
    }
    if (st != "requested") return malformed("sampler." + name + ": unknown state '" + st + "'");
    if (!j["value"].isNumber()) return malformed("sampler." + name + ": requested needs a number");
    return SamplerField::sent(j["value"].asDouble());
}

Result<RuntimeField> runtimeFrom(const Json& j, const std::string& name) {
    if (!j.isObject()) return malformed("runtime." + name + " is missing");
    const std::string st = j["state"].asString();
    if (st == "unavailable") {
        const std::string reason = j["reason"].asString();
        if (reason.empty() || j.contains("value")) return malformed("runtime." + name + ": unavailable needs a reason and no value");
        return RuntimeField::unavailable(reason);
    }
    if (st != "known") return malformed("runtime." + name + ": unknown state '" + st + "'");
    const std::string value = j["value"].asString();
    if (value.empty() || j.contains("reason")) return malformed("runtime." + name + ": known needs a value and no reason");
    const std::string source = j["source"].asString();
    if (name == "weights_sha256") {
        if (!isHex64Lower(value)) return malformed("runtime.weights_sha256: not 64 lowercase hex");
        if (source != "file" && source != "server") return malformed("runtime.weights_sha256: source must be file or server");
    } else if (j.contains("source")) {
        return malformed("runtime." + name + ": only the weights hash has a source");
    }
    return RuntimeField::of(value, source);
}

}  // namespace

SamplerSettings compatibleSampler(double temperature, double topP) {
    SamplerSettings s;
    s.temperature = temperature;
    s.topP = topP;
    return s;
}

SamplerSettings claudeSampler() { return {}; }

RuntimeIdentity cloudRuntime() {
    RuntimeIdentity r;
    r.weightsSha256 = RuntimeField::unavailable(kCloudRuntimeReason);
    r.runtimeName = RuntimeField::unavailable(kCloudRuntimeReason);
    r.runtimeVersion = RuntimeField::unavailable(kCloudRuntimeReason);
    return r;
}

RuntimeField weightsFromFile(const std::filesystem::path& path) {
    auto h = sha256File(pathToUtf8(path));
    if (!h.ok()) return RuntimeField::unavailable("weights file not readable (" + h.error().code + ")");  // no path kept
    return RuntimeField::of(h.value().first, "file");
}

RuntimeField serverWeights(std::string_view hash) {
    std::string lower(hash);
    for (auto& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (!isHex64Lower(lower)) return RuntimeField::unavailable(kServerHashReason);
    return RuntimeField::of(lower, "server");
}

Json callIdentityToJson(const CallIdentityRecord& r) {
    Json j = Json::object();
    j["schema"] = kCallIdentitySchema;
    j["call"] = Json(r.call);
    j["provider"] = r.provider;
    j["provider_kind"] = r.providerKind;
    j["model"] = r.model;
    Json s = Json::object();
    s["temperature"] = samplerJson(r.temperature);
    s["top_p"] = samplerJson(r.topP);
    s["top_k"] = samplerJson(r.topK);
    s["seed"] = samplerJson(r.seed);
    s["max_tokens"] = samplerJson(r.maxTokens);
    j["sampler"] = s;
    Json rt = Json::object();
    rt["weights_sha256"] = runtimeJson(r.weightsSha256);
    rt["runtime_name"] = runtimeJson(r.runtimeName);
    rt["runtime_version"] = runtimeJson(r.runtimeVersion);
    j["runtime"] = rt;
    return j;
}

Result<CallIdentityRecord> callIdentityFromJson(const Json& j) {
    using R = Result<CallIdentityRecord>;
    if (!j.isObject() || j["schema"].asString() != kCallIdentitySchema) return R(malformed("schema is not " + std::string(kCallIdentitySchema)));
    CallIdentityRecord r;
    if (!j["call"].isInt() || j["call"].asInt() < 1) return R(malformed("call must be an integer >= 1"));
    r.call = j["call"].asInt();
    for (const char* k : {"provider", "provider_kind", "model"})
        if (!j[k].isString()) return R(malformed(std::string(k) + " must be a string"));
    r.provider = j["provider"].asString();
    r.providerKind = j["provider_kind"].asString();
    r.model = j["model"].asString();
    const Json& s = j["sampler"];
    const Json& rt = j["runtime"];
    struct SF {
        const char* name;
        SamplerField* field;
    };
    for (const SF& f : {SF{"temperature", &r.temperature}, SF{"top_p", &r.topP}, SF{"top_k", &r.topK}, SF{"seed", &r.seed},
                        SF{"max_tokens", &r.maxTokens}}) {
        auto v = samplerFrom(s[f.name], f.name);
        if (!v.ok()) return R(v.error());
        *f.field = v.value();
    }
    struct RF {
        const char* name;
        RuntimeField* field;
    };
    for (const RF& f : {RF{"weights_sha256", &r.weightsSha256}, RF{"runtime_name", &r.runtimeName}, RF{"runtime_version", &r.runtimeVersion}}) {
        auto v = runtimeFrom(rt[f.name], f.name);
        if (!v.ok()) return R(v.error());
        *f.field = v.value();
    }
    return r;
}

std::vector<std::string> differingIdentityFields(const CallIdentityRecord& a, const CallIdentityRecord& b) {
    std::vector<std::string> out;
    if (!(a.temperature == b.temperature)) out.push_back("sampler.temperature");
    if (!(a.topP == b.topP)) out.push_back("sampler.top_p");
    if (!(a.topK == b.topK)) out.push_back("sampler.top_k");
    if (!(a.seed == b.seed)) out.push_back("sampler.seed");
    if (!(a.maxTokens == b.maxTokens)) out.push_back("sampler.max_tokens");
    if (!(a.weightsSha256 == b.weightsSha256)) out.push_back("runtime.weights_sha256");
    if (!(a.runtimeName == b.runtimeName)) out.push_back("runtime.runtime_name");
    if (!(a.runtimeVersion == b.runtimeVersion)) out.push_back("runtime.runtime_version");
    return out;
}

CallIdentityRecord resolveCallIdentity(std::int64_t call, const ModelProvider& provider, const StructuredRequest& req,
                                       const SamplerSettings& sampler, const RuntimeIdentity& runtime) {
    CallIdentityRecord r;
    r.call = call;
    r.provider = provider.name();
    r.providerKind = providerKindName(provider.capabilities().kind);
    r.model = req.model;
    auto f = [](const auto& o) { return o ? SamplerField::sent(static_cast<double>(*o)) : SamplerField::providerDefault(); };
    r.temperature = f(sampler.temperature);
    r.topP = f(sampler.topP);
    r.topK = f(sampler.topK);
    r.seed = f(sampler.seed);
    r.maxTokens = SamplerField::sent(req.maxTokens);  // every route sends max tokens
    r.weightsSha256 = runtime.weightsSha256;
    r.runtimeName = runtime.runtimeName;
    r.runtimeVersion = runtime.runtimeVersion;
    return r;
}

Status CallIdentityLog::append(const CallIdentityRecord& r) {
    platform::AppendOptions o;
    if (failNextAppend) o.failAt = platform::AppendFault::Write;
    failNextAppend = false;
    // Never glue onto a torn line: start on a fresh line when the file does not end with a newline.
    std::string bytes;
    std::error_code ec;
    if (std::filesystem::exists(path_, ec) && std::filesystem::file_size(path_, ec) > 0) {
        auto cur = platform::readLimited(path_, kMaxLogBytes);
        if (cur.ok() && !cur.value().empty() && cur.value().back() != '\n') bytes = "\n";
    }
    bytes += callIdentityToJson(r).dump() + "\n";
    auto st = platform::appendDurable(path_, bytes, o);
    if (!st.ok()) return Status::fail("identity.write_failed", "the call identity record was not written (" + st.error().code + "); nothing was sent");
    return okStatus();
}

Result<std::vector<CallIdentityRecord>> CallIdentityLog::readAll() const {
    using R = Result<std::vector<CallIdentityRecord>>;
    std::vector<CallIdentityRecord> out;
    std::error_code ec;
    if (!std::filesystem::exists(path_, ec)) return out;
    auto text = platform::readLimited(path_, kMaxLogBytes);
    if (!text.ok()) return R(text.error());
    std::size_t start = 0, line = 0;
    const std::string& t = text.value();
    while (start < t.size()) {
        const std::size_t nl = t.find('\n', start);
        ++line;
        if (nl == std::string::npos) return R(malformed("line " + std::to_string(line) + " is torn (no line end)"));
        const std::string_view body(t.data() + start, nl - start);
        start = nl + 1;
        if (body.empty()) continue;  // the fresh-line separator after a torn line
        auto j = Json::parse(body);
        if (!j.ok()) return R(malformed("line " + std::to_string(line) + " is not JSON"));
        auto rec = callIdentityFromJson(j.value());
        if (!rec.ok()) return R(malformed("line " + std::to_string(line) + ": " + rec.error().message));
        out.push_back(rec.value());
    }
    return out;
}

CallIdentityResolver fixedSettingsResolver(SamplerSettings sampler, RuntimeIdentity runtime) {
    return [sampler, runtime](std::int64_t call, const ModelProvider& p, const StructuredRequest& req) {
        return resolveCallIdentity(call, p, req, sampler, runtime);
    };
}

IdentityRecordingProvider::IdentityRecordingProvider(ModelProvider& inner, CallIdentityLog& log, CallIdentityResolver resolver)
    : inner_(inner), log_(log), resolver_(std::move(resolver)) {}

StructuredResponse IdentityRecordingProvider::send(const StructuredRequest& req) {
    const CallIdentityRecord rec = resolver_(calls_ + 1, inner_, req);
    auto st = log_.append(rec);
    if (!st.ok()) return failedResponse(*this, makeFailure(FailureKind::InvalidRequest, "identity.write_failed", st.error().message));
    ++calls_;
    return inner_.send(req);
}

}  // namespace mg::ai
