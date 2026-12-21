// MG-1228: provider call identity records. See include/midigenesis/ai/call_identity.h.
#include "midigenesis/ai/call_identity.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <fstream>
#include <limits>
#include <thread>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace mg::ai {

namespace {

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
    } else if (name == "context_length") {  // MG-1693
        if (source != "settings") return malformed("runtime.context_length: source must be settings");
        bool digits = value.size() <= 9 && value.front() != '0';
        for (char c : value) digits = digits && c >= '0' && c <= '9';
        if (!digits) return malformed("runtime.context_length: not a positive whole number");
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
    r.contextLength = RuntimeField::unavailable(kCloudRuntimeReason);
    return r;
}

RuntimeIdentity localRuntime(int contextTokens) {
    RuntimeIdentity r;
    r.contextLength = contextTokens > 0 ? RuntimeField::of(std::to_string(contextTokens), "settings")
                                        : RuntimeField::unavailable(kContextNotReportedReason);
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
    rt["context_length"] = runtimeJson(r.contextLength);
    j["runtime"] = rt;
    return j;
}

Result<CallIdentityRecord> callIdentityFromJson(const Json& j) {
    using R = Result<CallIdentityRecord>;
    const bool v1 = j.isObject() && j["schema"].asString() == kCallIdentitySchemaV1;  // MG-1693: still read
    if (!j.isObject() || (!v1 && j["schema"].asString() != kCallIdentitySchema))
        return R(malformed("schema is not " + std::string(kCallIdentitySchema) + " or " + kCallIdentitySchemaV1));
    CallIdentityRecord r;
    if (!j["call"].isInt() || j["call"].asInt() < 1) return R(malformed("call must be an integer >= 1"));
    r.call = j["call"].asInt();
    for (const char* k : {"provider_kind", "model"})
        if (!j[k].isString()) return R(malformed(std::string(k) + " must be a string"));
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
    if (v1) {
        r.contextLength = RuntimeField::unavailable(kSchema1ContextReason);
    } else {
        auto v = runtimeFrom(rt["context_length"], "context_length");
        if (!v.ok()) return R(v.error());
        r.contextLength = v.value();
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
    if (!(a.contextLength == b.contextLength)) out.push_back("runtime.context_length");
    return out;
}

CallIdentityRecord resolveCallIdentity(std::int64_t call, const ModelProvider& provider, const StructuredRequest& req,
                                       const SamplerSettings& sampler, const RuntimeIdentity& runtime) {
    CallIdentityRecord r;
    r.call = call;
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
    r.contextLength = runtime.contextLength;
    return r;
}

namespace {

// Waits a bounded time for the other programs that use the same log.
bool waitFor(platform::NamedProcessLock& lock) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (!lock.acquire(false)) {
        if (std::chrono::steady_clock::now() >= end) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return true;
}

}  // namespace

// Names the file only, not its folder: this text also reaches the workspace's audit records.
Error CallIdentityLog::writeFailed(const std::string& why) const {
    return Error{"identity.write_failed",
                 "nothing was sent, because the AI call log '" + pathToUtf8(path_.filename()) + "' could not be written (" + why +
                     "). The studio keeps this file next to the song library. Check that the disk has space and the file is not read-only or "
                     "open elsewhere; or move the file to another folder, and a new one is started. Then send again"};
}

std::string CallIdentityLog::lockName() const {
    std::error_code ec;
    auto full = std::filesystem::weakly_canonical(path_, ec);
    return "call-identity-" + sha256Hex(pathToUtf8(ec ? path_ : full)).substr(0, 24);
}

Result<CallIdentityLog::Scan> CallIdentityLog::scan() const {
    using R = Result<Scan>;
    Scan out;
    std::error_code ec;
    if (!std::filesystem::exists(path_, ec)) return ec ? R::fail("io.open", "the call identity log cannot be opened") : R(std::move(out));
    std::ifstream in(path_, std::ios::binary);
    if (!in) return R::fail("io.open", "the call identity log cannot be opened");
    std::int64_t highest = 0, used = 0;
    std::size_t line = 0;
    std::string text;
    while (std::getline(in, text)) {
        ++line;
        if (text.empty()) continue;
        ++used;
        const bool torn = in.eof();  // no line end after this text
        auto bad = [&](const std::string& why) { out.contents.badLines.push_back({line, torn ? "torn (no line end): " + why : why}); };
        auto j = Json::parse(text);
        if (!j.ok()) {
            bad("not JSON");
            continue;
        }
        auto rec = callIdentityFromJson(j.value());
        if (!rec.ok()) {
            bad(rec.error().message);
            continue;
        }
        highest = std::max(highest, rec.value().call);
        out.contents.records.push_back(std::move(rec).take());
    }
    if (in.bad()) return R::fail("io.read", "the call identity log cannot be read");
    highest = std::max(highest, used);
    // A damaged or edited log can hold the largest number there is: refuse instead of wrapping to a negative one.
    out.nextCall = highest == std::numeric_limits<std::int64_t>::max() ? 0 : highest + 1;
    return out;
}

Status CallIdentityLog::appendLocked(const CallIdentityRecord& r) {
    platform::AppendOptions o;
    if (failNextAppend.exchange(false)) o.failAt = platform::AppendFault::Write;
    // Never glue onto a torn line: start on a fresh line when the file does not end with a line end.
    std::string bytes;
    std::error_code ec;
    if (std::filesystem::exists(path_, ec) && std::filesystem::file_size(path_, ec) > 0) {
        std::ifstream in(path_, std::ios::binary);
        char last = 0;
        if (!in.seekg(-1, std::ios::end) || !in.get(last)) return Status(writeFailed("io.read"));
        if (last != '\n') bytes = "\n";
    }
    bytes += callIdentityToJson(r).dump() + "\n";
    auto st = platform::appendDurable(path_, bytes, o);
    if (!st.ok()) return Status(writeFailed(st.error().code));
    return okStatus();
}

Status CallIdentityLog::append(const CallIdentityRecord& r) {
    std::lock_guard guard(mutex_);
    platform::NamedProcessLock lock(lockName());
    if (!waitFor(lock)) return Status(writeFailed("another program holds the log"));
    nextCall_ = 0;  // the caller chose the number: scan again before the next one is given out
    return appendLocked(r);
}

Result<CallIdentityRecord> CallIdentityLog::appendNext(const std::function<CallIdentityRecord(std::int64_t call)>& make) {
    using R = Result<CallIdentityRecord>;
    std::lock_guard guard(mutex_);
    platform::NamedProcessLock lock(lockName());
    if (!waitFor(lock)) return R(writeFailed("another program holds the log"));
    auto sizeNow = [this] {
        std::error_code ec;
        const auto n = std::filesystem::file_size(path_, ec);
        return ec ? std::uintmax_t{0} : n;
    };
    if (nextCall_ == 0 || sizeNow() != knownSize_) {
        auto s = scan();
        if (!s.ok()) return R(writeFailed(s.error().code));
        if (s.value().nextCall == 0) return R(writeFailed("it already holds the largest call number"));
        nextCall_ = s.value().nextCall;
    }
    const CallIdentityRecord rec = make(nextCall_);
    const std::int64_t given = nextCall_;
    nextCall_ = 0;  // unknown until this append has succeeded
    if (auto st = appendLocked(rec); !st.ok()) return R(st.error());
    nextCall_ = given == std::numeric_limits<std::int64_t>::max() ? 0 : given + 1;  // 0: scan again, which then refuses
    knownSize_ = sizeNow();
    return rec;
}

Result<CallIdentityLogContents> CallIdentityLog::readAll() const {
    std::lock_guard guard(mutex_);
    auto s = scan();
    if (!s.ok()) return Result<CallIdentityLogContents>(s.error());
    return std::move(s.value().contents);
}

CallIdentityResolver fixedSettingsResolver(SamplerSettings sampler, RuntimeIdentity runtime) {
    return [sampler, runtime](std::int64_t call, const ModelProvider& p, const StructuredRequest& req) {
        return resolveCallIdentity(call, p, req, sampler, runtime);
    };
}

IdentityRecordingProvider::IdentityRecordingProvider(ModelProvider& inner, CallIdentityLog& log, CallIdentityResolver resolver)
    : inner_(inner), log_(log), resolver_(std::move(resolver)) {}

StructuredResponse IdentityRecordingProvider::send(const StructuredRequest& req) {
    auto rec = log_.appendNext([&](std::int64_t call) { return resolver_(call, inner_, req); });
    if (!rec.ok()) return failedResponse(*this, makeFailure(FailureKind::InvalidRequest, "identity.write_failed", rec.error().message));
    ++calls_;
    return inner_.send(req);
}

}  // namespace mg::ai
